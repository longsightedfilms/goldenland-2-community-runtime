# Initial architecture

## Runtime DLL

`gl2runtime.dll` is the code that will eventually contain the game's runtime
extensions. It should not depend on one particular DLL-loading technique.

## DllMain

`src/dllmain.c` only stores the module handle and disables thread notifications.
It deliberately avoids file I/O, hook installation, thread creation, and other
complex work while Windows holds the loader lock.

## Explicit initialization

`GL2Runtime_Initialize` is an exported function. A loader can call it after
`LoadLibrary` has completed. This keeps initialization outside `DllMain`.

## Logging

The initial logger writes `goldenland2-runtime.log` next to `gl2runtime.dll`.
Logging is intentionally small and uses Windows file APIs.

## Not implemented yet

- DLL loader / injector
- Version and hash validation
- Function hooks and trampolines
- Binary patching
- Resource overrides
- Script API extensions
