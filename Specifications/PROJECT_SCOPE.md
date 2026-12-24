# Project Scope

## Vision

Build a lightweight Android environment for editing selected Unreal Engine project data, then transfer validated changes to the authoritative Windows project through Unreal Companion Bridge.

The Android application is not intended to run the complete Unreal Editor.

## Initial feature scope

1. Level and Sublevel structure editing
2. Actor transform editing
3. Component creation and editing
4. Import Mesh and Texture files from Android storage
5. Material editing and settings
6. Collision and Physics Asset editing
7. Animation inspection and configuration
8. Limited, selective Blueprint management
9. Lighting and Material preview
10. Incremental change packages
11. Mobile/Windows change comparison
12. Undo, Redo and change history
13. Selective loading for large projects

## Non-negotiable safety rules

- Preserve unknown and unsupported project data.
- Never silently delete or rewrite unsupported assets.
- Validate packages before applying changes.
- Preview changes before import.
- Keep backups and provide recovery/rollback mechanisms.
- Keep the Windows Unreal project as the source of truth.
- Do not claim a feature is complete until it builds and passes its acceptance tests.

## Platform targets

- Unreal Engine: 5.8
- Android: ARM64
- Desktop bridge: Windows
- Primary language: C++

## Out of scope for the initial architecture

- Porting the complete Unreal Editor to Android
- Forking the Unreal Engine before a source audit demonstrates that it is necessary
- Full Blueprint graph editing in the first release
