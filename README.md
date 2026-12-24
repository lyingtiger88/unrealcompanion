# Unreal Companion

**Mobile Unreal Development Environment**

Unreal Companion is a mobile development environment for editing selected parts of Unreal Engine projects on Android and safely transferring changes back to the Windows-based Unreal Editor through the Unreal Companion Bridge.

- Target engine: Unreal Engine 5.8
- Android target: ARM64
- Desktop target: Windows
- Primary implementation language: C++
- Exchange package: `.umproj`

## Project status

Architecture and feasibility planning. The repository currently contains project-owned specifications and scaffolding only. No Unreal Engine source code is included.

## Core approach

Unreal Companion is **not** a port of the complete Unreal Editor to Android. It is a modular mobile editor with a dedicated Windows bridge and a versioned, incremental exchange format.

## Repository layout

- `Android/` - Android application and mobile editing modules
- `Shared/` - exchange format, serialization, validation and change tracking
- `UnrealBridge/` - Windows Unreal Editor plugin
- `Specifications/` - architecture and format specifications
- `Tests/` - automated and integration tests
- `Tools/` - development and validation utilities
- `Documentation/` - project documentation

The layout is an initial scaffold and may be refined after the Unreal Engine 5.8 source and build audit.

## Current implementation

The repository includes an initial Unreal Engine Editor plugin scaffold, UMProj manifest parsing and validation, stable Actor ID tags, and preview-first Actor transform application. The implementation is not yet build-verified against Unreal Engine 5.8. See [Implementation Status](Documentation/IMPLEMENTATION_STATUS.md).

## First milestone

Complete a source and toolchain audit, define the first `.umproj` schema, then prove a minimal end-to-end workflow:

1. Read a test Level and its Actors in Unreal Editor on Windows.
2. Export a small, validated `.umproj` package.
3. Change an Actor transform in the package.
4. Import the change through Unreal Companion Bridge.
5. Verify the Level and confirm that unrelated assets remain untouched.

## Important

Do not place Epic Games' Unreal Engine source code in this repository. Configure the engine separately through Epic's authorized distribution/source access and comply with the applicable Unreal Engine EULA.
