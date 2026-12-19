#include <windows.h>

#include "gl2runtime_internal.h"

HMODULE g_gl2runtime_module = NULL;

BOOL WINAPI DllMain(
    HINSTANCE instance,
    DWORD reason,
    LPVOID reserved
)
{
    (void)reserved;

    if (reason == DLL_PROCESS_ATTACH)
    {
        g_gl2runtime_module = instance;

        /*
         * We do not need DLL_THREAD_ATTACH / DLL_THREAD_DETACH notifications.
         * Keep DllMain deliberately small: no file I/O, hooks, or worker threads.
         */
        DisableThreadLibraryCalls(instance);
    }

    return TRUE;
}
