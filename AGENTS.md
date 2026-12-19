# AGENTS.md

# GoldenLand 2 Community Runtime

## 1. Project overview

GoldenLand 2 Community Runtime is a native extension layer for the original GoldenLand 2 game.

The goal is to provide a maintainable foundation for community patches, bug fixes, compatibility improvements and additional functionality without modifying the original game executable or DLL files on disk.

The Runtime is injected into the game process and can interact with the game through carefully selected native hooks.

### Supported target

- Original GoldenLand 2, version 1.3.
- Original `GoldenLand.exe`, `Client.dll` and `Server.dll`.
- 32-bit Windows process (x86).
- Cold Heaven is a source of potential fixes and improvements, not a separately supported runtime target.

Do not introduce separate engine adapters for Original and Cold Heaven unless explicitly requested.

## 2. Language and platform

- Primary implementation language: **C**.
- Language standard: **C11**.
- Target architecture: **x86 (32-bit)**.
- Platform: Windows.
- Primary compiler/toolchain: MSVC.
- Build system: CMake.

### Strict requirements

- Do not introduce C++.
- Do not rename C source files to `.cpp`.
- Do not introduce Lua or another scripting language.
- Do not introduce a new runtime dependency without explicit justification and approval.
- Prefer Windows API and existing project functionality over additional libraries.
- Keep the implementation understandable to developers who are familiar with C but may not have extensive Windows internals experience.

## 3. Architecture principles

The project should remain a small native Runtime with clearly separated responsibilities.

Prefer:
- Small, focused C modules.
- Explicit interfaces between modules.
- Minimal global state.
- Simple initialization and cleanup.
- Predictable behavior inside the game process.
- Minimal dependencies and abstractions.

Avoid:
- Unnecessary frameworks.
- Speculative plugin systems.
- Complex abstraction layers.
- Premature generalization for hypothetical game versions.
- Duplicating functionality already provided by Windows or the game.

Do not introduce architectural changes without a concrete requirement.

## 4. Target compatibility and binary safety

The Runtime targets a specific original game build.

The following facts are important:

- The game executable and relevant DLLs are PE32/x86.
- `GoldenLand.exe` is based at preferred image address `0x00400000`.
- `Client.dll` is based at preferred image address `0x12000000`.
- `Server.dll` is based at preferred image address `0x14000000`.

Preferred image addresses are not guaranteed runtime addresses. Always account for the actual module base when calculating runtime addresses.

### Binary modification rules

- Never modify the original game executable or DLL files on disk.
- Runtime hooks must operate in the game process.
- Validate PE structures before accessing them.
- Check pointers and module availability before dereferencing.
- Preserve original function pointers when installing hooks.
- Restore memory protection after modifying IAT entries.
- Do not assume that an address observed in Ghidra is automatically a valid runtime address.
- Do not apply a hook to an unknown binary build without appropriate validation.

When implementing a hook, document:
1. Target module.
2. Target function.
3. How the target is located.
4. How the original function is preserved.
5. How the hook is installed.
6. Known limitations and failure conditions.

Prefer import-table hooks when they are sufficient. Do not introduce inline hooks or more invasive patching techniques without a concrete reason.

## 5. Runtime initialization

`GL2Runtime_Initialize()` is the main Runtime initialization entry point.

Initialization must:
- Be safe against repeated calls.
- Avoid performing complex work inside `DllMain`.
- Initialize only the components required by the current build.
- Report meaningful failures through the Runtime logger.
- Avoid leaving partially installed hooks or inconsistent state after an initialization failure.

Do not assume that a failed initialization can be safely retried unless the initialization state and cleanup logic explicitly support it.

Keep `DllMain` minimal. Do not perform complex initialization, wait for other threads, or install hooks from `DllMain`.

## 6. Hook development

Hooks must preserve the behavior of the original function unless an intentional modification is required.

General rules:

- Match the original calling convention exactly.
- Match parameter types and return types.
- Preserve the original function pointer.
- Forward all unmodified arguments correctly.
- Return the original function's result when appropriate.
- Avoid unnecessary work inside frequently called hooks.
- Avoid logging every invocation of frequently called functions.
- Do not modify caller-owned memory unless explicitly required.
- Do not retain pointers to temporary buffers beyond their valid lifetime.
- Make text replacements safe for the expected encoding and string-length semantics.

Hooks should be narrowly scoped.

For example, a hook for `DrawTextA` should not modify unrelated text or alter the behavior of other drawing calls.

A diagnostic hook and a production replacement should be treated as separate development stages.

## 7. Memory management and thread safety

The Runtime executes inside a process it does not fully control.

Therefore:

- Do not assume that game-owned memory remains valid indefinitely.
- Do not free memory owned by the game unless ownership is established.
- Do not retain pointers to temporary game buffers.
- Use appropriate Windows synchronization primitives for shared state.
- Avoid unnecessary allocation inside frequently executed hooks.
- Do not assume hooks are called from a single thread.
- Be careful with static buffers and global mutable state.

Prefer simple ownership rules and document non-obvious lifetime requirements.

## 8. Logging and diagnostics

Use the existing Runtime logging functionality.

Current logging interface:

`gl2_log_write(const char *message);`

Logging rules:

- Use concise, descriptive messages.
- Log initialization milestones and meaningful failures.
- Avoid excessive logging from frequently called functions.
- Use one-time diagnostic logging where repeated messages provide no additional value.
- Do not log sensitive information.
- Do not assume that all game strings are UTF-8.

GoldenLand 2 uses Windows-1251 for many text resources and scripts. Be explicit about character encoding when working with game strings.

Do not silently reinterpret Windows-1251 strings as UTF-8.

## 9. Reverse engineering and research

The project relies on reverse engineering of the original game.

Ghidra findings, decompiled functions, disassembly, runtime observations and experiments are valuable sources of information.

However, distinguish between:

- **Confirmed:** directly established through code analysis or reproducible testing.
- **Likely:** strongly supported by evidence but not fully verified.
- **Hypothesis:** a possible interpretation requiring further investigation.
- **Unknown:** insufficient evidence.

Do not turn a hypothesis into an established fact.

When documenting reverse-engineered functionality:
- Preserve original addresses where useful.
- Use descriptive function names when their behavior is sufficiently understood.
- Document important structure offsets and calling conventions.
- Record unresolved questions.
- Avoid inventing semantic names based only on superficial similarities.

Do not rename unrelated functions or restructure reverse-engineering notes unless requested.

## 10. Build system

CMake is the source of truth for build configuration.

Current build requirements:

- CMake 3.20 or newer.
- C11.
- Win32/x86 toolchain.
- MSVC static runtime (`/MT`) for the Runtime and Launcher.

The CMake configuration must reject 64-bit builds.

Do not remove the x86 architecture guard.

Do not change the CRT linkage model, compiler settings or target architecture without explicit approval.

Consult `CMakeLists.txt` and `docs/building.md` for the current build procedure.

When adding a source file:
1. Place it in the appropriate source directory.
2. Add it to the relevant CMake target.
3. Keep the module interface in the appropriate header.
4. Verify that the project builds.

Do not invent build commands if the existing build documentation already defines them.

## 11. Project organization

Current relevant structure:

```text
goldenland-2-community-runtime/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   └── gl2runtime.h
├── src/
│   ├── dllmain.c
│   ├── runtime.c
│   ├── log.c
│   ├── gl2runtime_internal.h
│   └── hooks/
│       └── iat.c
├── tests/
│   └── launcher.c
└── docs/
    ├── building.md
    └── architecture.md
    └── crossgame-compat.md
    └── variables-handoff.md
    └── goldenland2-session-handoff-yyyy-mm-dd.md
```

Keep public interfaces in `include/` and internal interfaces in `src/`.

Place hook implementations under `src/hooks/`.

Do not create directories or modules solely for hypothetical future functionality.

The actual repository structure takes precedence over this illustrative tree if the project evolves.

## 12. Development workflow

Before making changes:

1. Inspect the relevant source files.
2. Understand the existing implementation.
3. Check the current project documentation when relevant.
4. Identify the smallest change that satisfies the requirement.

While implementing:

- Modify only files relevant to the task.
- Preserve existing naming conventions.
- Avoid unrelated refactoring.
- Do not silently change public interfaces.
- Do not add dependencies without approval.
- Keep changes small and reviewable.

After implementing:

1. Build the affected target.
2. Check compiler warnings and errors.
3. Test the behavior when practical.
4. Report what was changed and what was actually verified.

A successful compilation does not prove that a runtime hook works correctly.

Do not claim runtime success without an actual runtime test.

## 13. Documentation and project decisions

Keep documentation consistent with the implementation.

Do not:
- Invent project requirements.
- Treat suggestions as approved architectural decisions.
- Remove unresolved questions without investigation.
- Rewrite existing research notes unnecessarily.
- Duplicate large amounts of reverse-engineering documentation in this file.

Use `AGENTS.md` for persistent development rules.

Use `docs/` for implementation and architecture documentation.

Use session handoff documents for temporary research context and progress between development sessions.

If documentation conflicts with the actual implementation or an explicitly confirmed decision, point out the conflict instead of silently choosing an interpretation.

## 14. Scope and approval

The following changes require explicit approval:

- Switching from C to C++.
- Introducing another scripting language.
- Changing the supported game executable or DLL baseline.
- Adding a second engine adapter.
- Changing the target architecture.
- Introducing third-party dependencies.
- Replacing the current hook mechanism with a substantially different approach.
- Performing broad refactoring.
- Modifying original game binaries or resources on disk.
- Creating or publishing remote repositories.
- Making changes unrelated to the requested task.

When requirements are unclear, ask before making assumptions.

Prefer a small, working and understandable implementation over a large speculative solution.

The primary goal is a reliable community Runtime for the original GoldenLand 2.

## 15. Commit conventions

This project is using Commitizen with cz_conventional_commits rulesets