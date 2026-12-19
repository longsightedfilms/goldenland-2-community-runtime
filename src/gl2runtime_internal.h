#ifndef GL2RUNTIME_INTERNAL_H
#define GL2RUNTIME_INTERNAL_H

#include <windows.h>

extern HMODULE g_gl2runtime_module;

void gl2_log_write(const char *message);
BOOL gl2_iat_hook_draw_text_a(void);

#endif /* GL2RUNTIME_INTERNAL_H */
