
#include <windows.h>
#include <stdio.h>

typedef BOOL (WINAPI *GL2RuntimeInitializeFn)(void);

int main(void)
{
    HMODULE runtime;
    FARPROC exported_function;
    GL2RuntimeInitializeFn initialize;
    BOOL result;

    wprintf(L"[Loader] Loading gl2runtime.dll...\n");

    runtime = LoadLibraryW(L".\\gl2runtime.dll");

    if (runtime == NULL)
    {
        wprintf(
            L"[Loader] LoadLibrary failed. Error: %lu\n",
            GetLastError()
        );
        return 1;
    }

    wprintf(L"[Loader] DLL loaded successfully.\n");

    /*
     * MSVC x86 decorates WINAPI exports.
     * This is the exact name reported by dumpbin /exports.
     */
    exported_function = GetProcAddress(
        runtime,
        "GL2Runtime_Initialize"
    );

    if (exported_function == NULL)
    {
        wprintf(
            L"[Loader] GetProcAddress failed. Error: %lu\n",
            GetLastError()
        );

        FreeLibrary(runtime);
        return 2;
    }

    initialize = (GL2RuntimeInitializeFn)exported_function;

    wprintf(L"[Loader] Calling GL2Runtime_Initialize...\n");

    result = initialize();

    if (!result)
    {
        wprintf(L"[Loader] Initialization failed.\n");
        FreeLibrary(runtime);
        return 3;
    }

    wprintf(L"[Loader] Initialization successful!\n");

    FreeLibrary(runtime);

    wprintf(L"[Loader] DLL unloaded.\n");

    return 0;
}
