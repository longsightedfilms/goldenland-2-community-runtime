# GoldenLand 2 Runtime

An experimental, community-oriented runtime extension for GoldenLand 2 (not Cold Heaven add-on).

**Current target:** Windows x86 (32-bit), C11.

This repository is being built incrementally. The current version is only a DLL
skeleton: it does not install hooks, patch game code, replace game resources,
or modify gameplay.

## Why we use Goldenland 2 as base

Based on my own testing, I discovered that the `Client.dll` and `Server.dll` files from the original game allow for loading both the add-on (with some minor UI glitches) and the base game itself. Furthermore, an analysis of these libraries in Ghidra revealed an extremely high degree of similarity—at least 95%. Consequently, I decided to use the original game as a foundation, with the intention of integrating the add-on later to create a single, large, seamless gaming experience.

## Current milestone

- Build a 32-bit Windows DLL with CMake.
- Keep `DllMain` minimal.
- Expose an explicit `GL2Runtime_Initialize` entry point.
- Write a small log file next to the Runtime DLL when initialization is called.

The log file is named `goldenland2-runtime.log`.

## Important architecture rule

GoldenLand 2's `GoldenLand.exe`, `Client.dll`, and `Server.dll` were verified as
32-bit x86 PE binaries. A DLL loaded into that process must also be 32-bit x86.

## Build

See [docs/building.md](docs/building.md).

## Project principles

- C11, not C++.
- Keep dependencies small.
- Separate the Runtime from the mechanism used to load it.
- Validate the target game binary before applying any patch or hook.
- Do not perform complex initialization from `DllMain`.
- Add functionality in small, testable milestones.

## Status

This is an early development scaffold, not a usable gameplay patch yet.

## License

This project is licensed under the MIT License; however, the game assets used during the reverse-engineering process are the property of Burut CT (even though the game is effectively considered abandonware).

## Discover other Goldenland 2 repositories

* [https://github.com/DarkContact/GoldenLandEditor/tree/master](https://github.com/DarkContact/GoldenLandEditor/tree/master) (by DarkContact) Level editor for Goldenland 2 and Cold Heaven
* [https://github.com/Cergx/zlato2/tree/master](https://github.com/Cergx/zlato2/tree/master) (by Cergx) Reimplementation of Goldenland 2 on React and Typescript
* [https://github.com/fersatgit/Goldenland-2-Cold-Heaven](https://github.com/fersatgit/Goldenland-2-Cold-Heaven) (by fersatgit) Useful info about engine internals