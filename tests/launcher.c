#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>

static BOOL get_directory(const wchar_t *path, wchar_t *directory, DWORD size)
{
    if (wcsncpy_s(directory, size, path, _TRUNCATE) != 0)
        return FALSE;

    wchar_t *last_slash = wcsrchr(directory, L'\\');
    wchar_t *last_forward_slash = wcsrchr(directory, L'/');

    if (last_forward_slash &&
        (!last_slash || last_forward_slash > last_slash))
        last_slash = last_forward_slash;

    if (!last_slash)
        return FALSE;

    *last_slash = L'\0';
    return TRUE;
}

static uintptr_t find_remote_module(
    DWORD process_id,
    const wchar_t *module_name)
{
    wprintf(L"[Launcher] find_remote_module entered. PID: %lu\n", process_id);
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE,
        process_id
    );

    wprintf(L"[Launcher] Snapshot handle: %p\n", snapshot);

    if (snapshot == INVALID_HANDLE_VALUE)
    {
        wprintf(L"[Launcher] Snapshot failed: %lu\n", GetLastError());
        return 0;
    }

    MODULEENTRY32W entry = { 0 };
    entry.dwSize = sizeof(entry);

    uintptr_t result = 0;

    if (Module32FirstW(snapshot, &entry))
    {
        wprintf(L"[Launcher] Modules in target process:\n");

        do
        {
            wprintf(L"  %s | base: %p\n",
                entry.szModule,
                entry.modBaseAddr);

            if (_wcsicmp(entry.szModule, module_name) == 0)
            {
                result = (uintptr_t)entry.modBaseAddr;
                break;
            }
        }
        while (Module32NextW(snapshot, &entry));
    }
    else
    {
        wprintf(
            L"[Launcher] Module32FirstW failed: %lu\n",
            GetLastError()
        );
    }

    CloseHandle(snapshot);
    return result;
}


static BOOL inject_runtime(
    HANDLE process,
    DWORD process_id,
    const wchar_t *dll_path)
{
    BOOL result = FALSE;
    DWORD error = ERROR_SUCCESS;

    HMODULE local_kernel32 = GetModuleHandleW(L"kernel32.dll");
    if (!local_kernel32)
    {
        error = GetLastError();
        goto cleanup;
    }

    FARPROC local_load_library =
        GetProcAddress(local_kernel32, "LoadLibraryW");

    if (!local_load_library)
    {
        error = GetLastError();
        goto cleanup;
    }

    // Find the module that actually contains LoadLibraryW.
    MEMORY_BASIC_INFORMATION mbi = { 0 };

    if (!VirtualQuery(
        (LPCVOID)local_load_library,
        &mbi,
        sizeof(mbi)))
    {
        error = GetLastError();
        goto cleanup;
    }

    wchar_t module_path[MAX_PATH];

    if (!GetModuleFileNameW(
        (HMODULE)mbi.AllocationBase,
        module_path,
        MAX_PATH))
    {
        error = GetLastError();
        goto cleanup;
    }

    wchar_t *module_name = wcsrchr(module_path, L'\\');
    module_name = module_name ? module_name + 1 : module_path;

    wprintf(L"[Launcher] LoadLibraryW address: %p\n", local_load_library);
    wprintf(L"[Launcher] Function module: %s\n", module_name);

    BOOL launcher_wow64 = FALSE;
    BOOL game_wow64 = FALSE;

    IsWow64Process(GetCurrentProcess(), &launcher_wow64);
    IsWow64Process(process, &game_wow64);

    wprintf(L"[Launcher] Launcher WOW64: %d\n", launcher_wow64);
    wprintf(L"[Launcher] Game WOW64: %d\n", game_wow64);

    DWORD idle_result = WaitForInputIdle(process, 5000);

    wprintf(
        L"[Launcher] WaitForInputIdle result: %lu\n",
        idle_result
    );

    uintptr_t remote_module =
        find_remote_module(process_id, module_name);

    wprintf(L"[Launcher] Remote module base: %p\n", (void *)remote_module);

    if (!remote_module)
    {
        error = ERROR_MOD_NOT_FOUND;
        goto cleanup;
    }

    uintptr_t remote_load_library_address =
        remote_module +
        ((uintptr_t)local_load_library - (uintptr_t)mbi.AllocationBase);

    SIZE_T path_size =
        (wcslen(dll_path) + 1) * sizeof(wchar_t);

    LPVOID remote_path = VirtualAllocEx(
        process,
        NULL,
        path_size,
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );

    if (!remote_path)
    {
        error = GetLastError();
        goto cleanup;
    }

    SIZE_T bytes_written = 0;

    if (!WriteProcessMemory(
        process,
        remote_path,
        dll_path,
        path_size,
        &bytes_written) ||
        bytes_written != path_size)
    {
        error = GetLastError();
        VirtualFreeEx(process, remote_path, 0, MEM_RELEASE);
        goto cleanup;
    }

    HANDLE load_thread = CreateRemoteThread(
        process,
        NULL,
        0,
        (LPTHREAD_START_ROUTINE)remote_load_library_address,
        remote_path,
        0,
        NULL
    );

    if (!load_thread)
    {
        error = GetLastError();
        VirtualFreeEx(process, remote_path, 0, MEM_RELEASE);
        goto cleanup;
    }

    printf("[Launcher] Loading Runtime DLL...\n");

    DWORD wait_result = WaitForSingleObject(load_thread, INFINITE);

    DWORD remote_runtime_base = 0;

    BOOL load_ok =
        wait_result == WAIT_OBJECT_0 &&
        GetExitCodeThread(load_thread, &remote_runtime_base) &&
        remote_runtime_base != 0;

    if (!load_ok)
    {
        error = GetLastError();
        CloseHandle(load_thread);

        // The caller will terminate the target process.
        // Do not free remote_path if the thread may still use it.
        goto cleanup;
    }

    CloseHandle(load_thread);
    VirtualFreeEx(process, remote_path, 0, MEM_RELEASE);

    printf("[Launcher] Runtime DLL loaded.\n");

    // Load the same DLL locally to resolve its exported initializer.
    HMODULE local_runtime = LoadLibraryW(dll_path);

    if (!local_runtime)
    {
        error = GetLastError();
        goto cleanup;
    }

    FARPROC local_initialize =
        GetProcAddress(local_runtime, "GL2Runtime_Initialize");

    if (!local_initialize)
    {
        error = GetLastError();
        FreeLibrary(local_runtime);
        goto cleanup;
    }

    uintptr_t remote_initialize_address =
        (uintptr_t)remote_runtime_base +
        ((uintptr_t)local_initialize - (uintptr_t)local_runtime);

    HANDLE init_thread = CreateRemoteThread(
        process,
        NULL,
        0,
        (LPTHREAD_START_ROUTINE)remote_initialize_address,
        NULL,
        0,
        NULL
    );

    if (!init_thread)
    {
        error = GetLastError();
        FreeLibrary(local_runtime);
        goto cleanup;
    }

    printf("[Launcher] Initializing Runtime...\n");

    wait_result = WaitForSingleObject(init_thread, INFINITE);

    DWORD init_result = 0;

    BOOL init_ok =
        wait_result == WAIT_OBJECT_0 &&
        GetExitCodeThread(init_thread, &init_result) &&
        init_result != 0;

    if (!init_ok)
        error = GetLastError();

    CloseHandle(init_thread);
    FreeLibrary(local_runtime);

    result = init_ok;

cleanup:
    if (!result)
        SetLastError(error ? error : ERROR_DLL_INIT_FAILED);

    return result;
}



int wmain(int argc, wchar_t *argv[])
{
    enum { PATH_CAPACITY = 32768 };

    wchar_t launcher_path[PATH_CAPACITY];
    wchar_t launcher_directory[PATH_CAPACITY];
    wchar_t game_path[PATH_CAPACITY];
    wchar_t game_directory[PATH_CAPACITY];
    wchar_t runtime_path[PATH_CAPACITY];
    wchar_t command_line[PATH_CAPACITY];

    // Find the launcher's own location.
    DWORD launcher_length = GetModuleFileNameW(
        NULL,
        launcher_path,
        PATH_CAPACITY
    );

    if (launcher_length == 0 || launcher_length >= PATH_CAPACITY)
    {
        wprintf(L"[Launcher] Cannot determine launcher location.\n");
        return 1;
    }

    if (!get_directory(
        launcher_path,
        launcher_directory,
        PATH_CAPACITY))
    {
        wprintf(L"[Launcher] Cannot determine launcher directory.\n");
        return 1;
    }

    // Runtime DLL is located next to the launcher.
    if (wcscpy_s(
        runtime_path,
        PATH_CAPACITY,
        launcher_directory) != 0 ||
        wcscat_s(
            runtime_path,
            PATH_CAPACITY,
            L"\\gl2runtime.dll") != 0)
    {
        wprintf(L"[Launcher] Runtime path is too long.\n");
        return 1;
    }

    // Use an explicitly supplied game path, if present.
    if (argc >= 2)
    {
        DWORD length = GetFullPathNameW(
            argv[1],
            PATH_CAPACITY,
            game_path,
            NULL
        );

        if (length == 0 || length >= PATH_CAPACITY)
        {
            wprintf(L"[Launcher] Invalid game path.\n");
            return 1;
        }
    }
    else
    {
        // Otherwise, look for GoldenLand.exe next to the launcher.
        if (wcscpy_s(
            game_path,
            PATH_CAPACITY,
            launcher_directory) != 0 ||
            wcscat_s(
                game_path,
                PATH_CAPACITY,
                L"\\GoldenLand.exe") != 0)
        {
            wprintf(L"[Launcher] Game path is too long.\n");
            return 1;
        }
    }

    // Verify that the selected executable exists.
    DWORD game_attributes = GetFileAttributesW(game_path);

    if (game_attributes == INVALID_FILE_ATTRIBUTES ||
        (game_attributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        wprintf(L"[Launcher] GoldenLand.exe not found:\n%s\n", game_path);
        return 1;
    }

    if (!get_directory(
        game_path,
        game_directory,
        PATH_CAPACITY))
    {
        wprintf(L"[Launcher] Cannot determine game directory.\n");
        return 1;
    }

    if (swprintf_s(
        command_line,
        PATH_CAPACITY,
        L"\"%s\"",
        game_path) < 0)
    {
        wprintf(L"[Launcher] Cannot build command line.\n");
        return 1;
    }

    wprintf(L"[Launcher] Game: %s\n", game_path);
    wprintf(L"[Launcher] Runtime: %s\n", runtime_path);

    STARTUPINFOW startup = { 0 };
    startup.cb = sizeof(startup);

    PROCESS_INFORMATION process_info = { 0 };

    BOOL created = CreateProcessW(
        game_path,
        command_line,
        NULL,
        NULL,
        FALSE,
        //CREATE_SUSPENDED,
        0,
        NULL,
        game_directory,
        &startup,
        &process_info
    );

    if (!created)
    {
        wprintf(
            L"[Launcher] CreateProcess failed: %lu\n",
            GetLastError()
        );
        return 1;
    }

    wprintf(L"[Launcher] Game process created.\n");

    BOOL injected = inject_runtime(
        process_info.hProcess,
        process_info.dwProcessId,
        runtime_path
    );

    if (!injected)
    {
        wprintf(
            L"[Launcher] Runtime injection failed: %lu\n",
            GetLastError()
        );

        TerminateProcess(process_info.hProcess, 1);
        CloseHandle(process_info.hThread);
        CloseHandle(process_info.hProcess);

        return 1;
    }

    wprintf(L"[Launcher] Runtime loaded successfully!\n");

    // ResumeThread(process_info.hThread);

    wprintf(L"[Launcher] Game resumed.\n");

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);

    return 0;
}

