# Iris
Cross-platform OpenGL/ES Game Engine with a wide variety of supported platforms.

[![Linux — GCC](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/linux_gcc.yml/badge.svg)](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/linux_gcc.yml)
[![Linux — Clang](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/linux_clang.yml/badge.svg)](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/linux_clang.yml)

[![macOS — Apple Clang](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/macos_apple_clang.yml/badge.svg)](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/macos_apple_clang.yml)

[![Android — Clang, Multiarch](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/android_clang_multiarch/badge.svg)](https://github.com/xNoerPlaysCodes/Iris/actions/workflows/android_clang_multiarch.yml)

## "IrisNative" Architecture
Platform-specific code is separated into IrisNative implementations, these are single-file C++ implementations of a single native.hpp header, platforms have to implement every single function, be it a no-op if not applicable.

Platforms are currently divided into 3 categories:
- First Class: Platforms who work with 100% of all Iris Features.
    - Linux
    - macOS
- Second Class: Platforms who work with most Iris Features.
    - Android
    - Windows
- Untested: Platforms who *probably* work with Iris, provided an implementation of IrisNative is made.
    - FreeBSD
    - NetBSD 
    - OpenBSD

## Ideology
***ALL*** logic that CAN go wrong WILL go wrong, and hence should be tested.

Tests go in the tests/ directory and are further subdivided into categories like "core" or "rendering"
