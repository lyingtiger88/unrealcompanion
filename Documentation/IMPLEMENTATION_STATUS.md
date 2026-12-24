# Implementation Status

Last updated: 2026-12-24

## Implemented in repository

- Public repository scaffold, project scope and phased roadmap
- UMProj v0.1 format contract and machine-readable manifest schema
- Minimal directory-backed transform package fixture
- Unreal Engine Editor plugin descriptor and module build rules
- Editor tab and Window menu entry for Unreal Companion Bridge
- Selected-Actor baseline exporter with persistent project identity
- Stable Actor ID tags, duplicate-ID checks and world lookup
- JSON manifest reader with a 2 MiB input limit and 100000-operation limit
- Manifest validation for format/version, package/project UUIDs, UTC timestamp suffix, engine version, operation limits, duplicate operation IDs, safe relative payload paths and SHA-1 hash shape
- Read-only preview for `actor.transform.set` operations
- Expected-state hash conflict checks during preview and immediately before apply
- Explicit confirmation gate and Unreal Editor transaction for applying transform operations
- Automation test source for invalid manifests and path traversal
- Build and local test instructions

## Current implementation boundary

The first proof of concept supports one operation kind only:

- `actor.transform.set`

The exporter writes a directory-backed package. The editor panel can export selected Actors, select a package directory, validate it, preview the operations and request confirmation before applying.

ZIP archive support is not implemented. Android cannot yet read or write this package in the app.

Actor stable IDs are stored in Actor tags. The current code rejects duplicate IDs during ID lookup/export of an already-tagged Actor, but project-wide repair/migration tooling is not implemented.

## Not implemented yet

- ZIP archive reader/writer for .umproj packages
- Payload content-hash verification
- Project-wide Actor/Asset ID registry and duplicate-ID migration UI
- Android application, project browser and mobile scene editor
- Mobile-to-Windows package synchronization
- Asset, Material, Physics, Animation and Blueprint editing
- Conflict resolution UI and verified rollback for multi-operation batches
- CI build against Unreal Engine 5.8

## Verification status

GitHub file creation and repository contents have been verified. JSON syntax for the schema and sample fixture has been parsed successfully. No Unreal Engine build or Automation Test run has been performed from this environment. The plugin must be compiled and tested against the actual UE 5.8 installation before it is treated as build-verified.

## Immediate next implementation steps

1. Build the plugin against the installed UE 5.8 toolchain and resolve compiler errors.
2. Add ZIP package reading/writing with traversal, symlink and decompression-size protections.
3. Add a dedicated project-wide identity registry and migration/repair workflow.
4. Add end-to-end automation tests in a disposable UE 5.8 project.
5. Implement Android package browsing and the first scene viewport against the verified exchange contract.
