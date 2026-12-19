#include <windows.h>

#include "gl2runtime.h"
#include "gl2runtime_internal.h"

static volatile LONG g_initialized = 0;

BOOL WINAPI GL2Runtime_Initialize(void)
{
    LONG previous = InterlockedCompareExchange(&g_initialized, 1, 0);

    if (previous != 0)
    {
        return TRUE;
    }

    gl2_log_write("Initialization started.");
    gl2_log_write("Runtime skeleton loaded successfully.");

    if (!gl2_iat_hook_draw_text_a())
    {
        gl2_log_write("DrawTextA hook installation failed.");
        return FALSE;
    }

    return TRUE;
}
