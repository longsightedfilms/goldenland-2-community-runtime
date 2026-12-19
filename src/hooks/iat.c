
#include <windows.h>
#include <string.h>

#include "gl2runtime_internal.h"
#include "version.h"

typedef int (WINAPI *DrawTextA_fn)(
    HDC hdc,
    LPCSTR text,
    int count,
    LPRECT rect,
    UINT format
);

static DrawTextA_fn g_original_draw_text_a = NULL;
static volatile LONG g_hook_log_written = 0;
static volatile LONG g_copyright_log_written = 0;

static int WINAPI hook_draw_text_a(
    HDC hdc,
    LPCSTR text,
    int count,
    LPRECT rect,
    UINT format
)
{
    static const char replacement[] =
        "Goldenland 2 1.3, Community Patch "
        GL2RUNTIME_VERSION
        ". Copyright 2026 Burut CT, Goldenland Community Patch Team";

    if (text != NULL &&
        count < 0 &&
        strstr(text, "Copyright 2003 Burut CT") != NULL)
    {
        text = replacement;
        count = -1;
    }

    if (InterlockedCompareExchange(&g_hook_log_written, 1, 0) == 0)
    {
        gl2_log_write("DrawTextA hook intercepted its first call.");
    }

    return g_original_draw_text_a(
        hdc,
        text,
        count,
        rect,
        format
    );
}


BOOL gl2_iat_hook_draw_text_a(void)
{
    HMODULE client = GetModuleHandleW(L"Client.dll");

    if (client == NULL)
    {
        gl2_log_write("Client.dll is NOT loaded yet.");
        return FALSE;
    }

    gl2_log_write("Client.dll is already loaded.");

    BYTE *base = (BYTE *)client;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;

    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
    {
        return FALSE;
    }

    IMAGE_NT_HEADERS32 *nt =
        (IMAGE_NT_HEADERS32 *)(base + dos->e_lfanew);

    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    {
        return FALSE;
    }

    IMAGE_DATA_DIRECTORY imports =
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    if (imports.VirtualAddress == 0)
    {
        return FALSE;
    }

    IMAGE_IMPORT_DESCRIPTOR *descriptor =
        (IMAGE_IMPORT_DESCRIPTOR *)(base + imports.VirtualAddress);

    for (; descriptor->Name != 0; ++descriptor)
    {
        const char *dll_name = (const char *)(base + descriptor->Name);

        if (_stricmp(dll_name, "USER32.dll") != 0)
        {
            continue;
        }

        if (descriptor->OriginalFirstThunk == 0)
        {
            gl2_log_write("IAT hook failed: OriginalFirstThunk is missing.");
            return FALSE;
        }

        IMAGE_THUNK_DATA32 *names =
            (IMAGE_THUNK_DATA32 *)(base + descriptor->OriginalFirstThunk);

        IMAGE_THUNK_DATA32 *iat =
            (IMAGE_THUNK_DATA32 *)(base + descriptor->FirstThunk);

        for (; names->u1.AddressOfData != 0; ++names, ++iat)
        {
            if (IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal))
            {
                continue;
            }

            IMAGE_IMPORT_BY_NAME *import =
                (IMAGE_IMPORT_BY_NAME *)(base + names->u1.AddressOfData);

            if (strcmp((const char *)import->Name, "DrawTextA") != 0)
            {
                continue;
            }

            if ((DrawTextA_fn)iat->u1.Function == hook_draw_text_a)
            {
                return TRUE;
            }

            DWORD old_protection;

            if (!VirtualProtect(
                    &iat->u1.Function,
                    sizeof(iat->u1.Function),
                    PAGE_READWRITE,
                    &old_protection))
            {
                gl2_log_write("IAT hook failed: VirtualProtect failed.");
                return FALSE;
            }

            g_original_draw_text_a =
                (DrawTextA_fn)iat->u1.Function;

            iat->u1.Function =
                (DWORD)(ULONG_PTR)hook_draw_text_a;

            DWORD ignored;
            VirtualProtect(
                &iat->u1.Function,
                sizeof(iat->u1.Function),
                old_protection,
                &ignored
            );

            gl2_log_write("DrawTextA IAT hook installed.");
            return TRUE;
        }
    }

    gl2_log_write("IAT hook failed: DrawTextA import not found.");
    return FALSE;
}
