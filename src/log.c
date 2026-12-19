#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "gl2runtime_internal.h"

#define GL2_LOG_FILE_NAME L"goldenland2-runtime.log"

static BOOL gl2_build_log_path(wchar_t *buffer, DWORD buffer_count)
{
    DWORD length;
    wchar_t *last_separator;
    size_t file_name_length;

    if (buffer == NULL || buffer_count == 0 || g_gl2runtime_module == NULL)
    {
        return FALSE;
    }

    length = GetModuleFileNameW(
        g_gl2runtime_module,
        buffer,
        buffer_count
    );

    if (length == 0 || length >= buffer_count)
    {
        return FALSE;
    }

    last_separator = wcsrchr(buffer, L'\\');
    if (last_separator == NULL)
    {
        last_separator = wcsrchr(buffer, L'/');
    }

    if (last_separator == NULL)
    {
        return FALSE;
    }

    file_name_length = wcslen(GL2_LOG_FILE_NAME);

    if ((size_t)(buffer + buffer_count - (last_separator + 1)) <= file_name_length)
    {
        return FALSE;
    }

    last_separator[1] = L'\0';
    wcscat(buffer, GL2_LOG_FILE_NAME);

    return TRUE;
}

void gl2_log_write(const char *message)
{
    wchar_t path[MAX_PATH];
    HANDLE file;
    char line[1024];
    int line_length;
    DWORD bytes_written;

    if (message == NULL || !gl2_build_log_path(path, MAX_PATH))
    {
        return;
    }

    line_length = snprintf(
        line,
        sizeof(line),
        "[GL2Runtime] %s\r\n",
        message
    );

    if (line_length <= 0 || (size_t)line_length >= sizeof(line))
    {
        return;
    }

    file = CreateFileW(
        path,
        FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (file == INVALID_HANDLE_VALUE)
    {
        return;
    }

    WriteFile(
        file,
        line,
        (DWORD)line_length,
        &bytes_written,
        NULL
    );

    CloseHandle(file);
}
