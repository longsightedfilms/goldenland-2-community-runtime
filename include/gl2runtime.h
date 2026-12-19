#ifndef GL2RUNTIME_H
#define GL2RUNTIME_H

#include <windows.h>

#ifdef __cplusplus
#error "GoldenLand 2 Runtime is a C project. Compile this header as C."
#endif

#ifdef GL2RUNTIME_BUILD
    #define GL2RUNTIME_API __declspec(dllexport)
#else
    #define GL2RUNTIME_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Explicit initialization entry point.
 *
 * The loader should call this after LoadLibrary has returned successfully.
 * Do not call it from DllMain: Windows holds the loader lock there.
 */
GL2RUNTIME_API BOOL WINAPI GL2Runtime_Initialize(void);

#ifdef __cplusplus
}
#endif

#endif /* GL2RUNTIME_H */
