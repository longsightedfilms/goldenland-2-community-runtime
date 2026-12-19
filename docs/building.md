# Building

## Requirements

- Windows
- CMake 3.20 or newer
- Ninja
- A 32-bit x86 C compiler environment

The compiler must target **x86**, not x64. Installing Visual Studio IDE is not
required. Microsoft's standalone Build Tools can provide the MSVC compiler.

## MSVC Build Tools + Ninja

Open the **x86 Native Tools Command Prompt** provided by the Visual Studio Build
Tools installation. This matters: the shell must configure the compiler for
32-bit output.

From the repository directory, run:

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

The resulting DLL should be:

```text
build/gl2runtime.dll
```

For a Release build, use a separate build directory:

```bat
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

## Visual Studio generator alternative

If using the Visual Studio CMake generator, explicitly select Win32:

```bat
cmake -S . -B build-vs -A Win32
cmake --build build-vs --config Debug
```

## Architecture guard

`CMakeLists.txt` checks `CMAKE_SIZEOF_VOID_P` and stops configuration if the
compiler targets anything other than 32-bit. This is intentional: it prevents
accidentally producing a 64-bit DLL for a 32-bit game process.

## Current limitation

Building the DLL does not load it into the game. The exported
`GL2Runtime_Initialize` function must be called by a loader after the DLL has
been loaded. The loader is a separate future milestone.
