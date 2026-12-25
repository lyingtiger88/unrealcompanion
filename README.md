# Unreal Companion

**Mobile Unreal Development Environment**

Unreal Companion is a mobile development environment for editing selected parts of Unreal Engine projects on Android and safely transferring changes back to the Windows-based Unreal Editor through the Unreal Companion Bridge.

- Target engine: Unreal Engine 5.8
- Android target: ARM64
- Desktop target: Windows
- Primary implementation language: C++
- Exchange package: encrypted binary `.umproj` (UCP)

## Architecture

The Android application is a lightweight editor, not a port of the complete Unreal Editor. A shared portable C++ core owns package serialization, encryption, validation and change tracking. The Windows Unreal Editor plugin remains the authoritative project integration point.

## Encrypted package

The UCP v0.1 core is a standalone C++17 library. It uses libsodium (Argon2id and XChaCha20-Poly1305) and Zstandard. The package is a binary authenticated-encryption container, not ZIP/7z/TAR and not a renamed archive.

See:
- [UCP Format v0.1](Documentation/UCP_FORMAT_V0.1.md)
- [UCP Core Build](Documentation/UCP_CORE_BUILD.md)
- [Implementation Status](Documentation/IMPLEMENTATION_STATUS.md)

## Repository layout

- `Android/` - Android application and mobile editing modules
- `Shared/UCPCore/` - portable encrypted package library
- `UnrealBridge/` - Windows Unreal Editor plugin
- `Specifications/` - architecture and project scope
- `Tests/` - integration fixtures and tests
- `Documentation/` - format, build and implementation notes

## Important

The UCP Core is an initial implementation, not a completed security product. It has not yet been independently audited or integrated into the UE 5.8 Bridge/Android app. Do not use it as the sole copy of valuable project data. Never place Epic Games' Unreal Engine source code in this repository; comply with the applicable Unreal Engine EULA.
