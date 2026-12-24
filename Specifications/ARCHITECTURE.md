# Initial System Architecture

## 1. Android application

Owns the touch interface, project browser, scene viewport, mobile editing tools, local asset intake, preview and package creation.

## 2. Shared data layer

Must remain independent of the Android UI. Responsibilities:

- Stable Actor and Asset identifiers
- Serialization and deserialization
- Version compatibility
- Dependency tracking
- Change tracking
- Conflict detection
- Package validation

## 3. UMProj exchange package

The `.umproj` format is a versioned package, not a copy of the complete Unreal project.

Initial logical sections:

- Manifest
- ProjectInfo
- VersionInfo
- Maps / LevelData / ActorData
- Assets
- Components
- Physics
- Animation
- Blueprint
- Dependencies
- ChangeLog
- History
- ValidationReport

The physical archive layout, schema, operation model and compatibility policy must be specified before implementation is considered stable.

### Incremental operation model

Changes should be represented as explicit operations. For example, changing one Actor transform must not require exporting all project textures and meshes.

Every operation should identify its target, expected source state, payload, schema/version and validation requirements.

Unsupported operations and unknown fields must be preserved or rejected safely, never silently discarded.

## 4. Windows Unreal Companion Bridge

An Unreal Engine editor plugin responsible for:

- Opening and validating UMProj packages
- Checking engine and schema compatibility
- Resolving stable IDs to project objects
- Detecting conflicts
- Presenting a change preview
- Applying supported operations
- Reporting failures
- Recording reversible operations where possible

## 5. Engine integration constraints

Audit Unreal Engine 5.8 before selecting modules or implementation techniques.

Evaluate runtime/editor boundaries and dependencies, including Core, CoreUObject, Engine, RenderCore, RHI, AssetRegistry, AssetTools, UnrealEd, LevelEditor, PropertyEditor, BlueprintGraph, Kismet, AnimGraph and PhysicsCore.

Do not assume Editor modules are available on Android. Do not remove modules based only on their names; verify actual build dependencies.

Prefer existing Unreal rendering and platform capabilities. Avoid rewriting the renderer or forking the engine before evidence requires it.

## 6. Reliability

- Back up project data before mutation.
- Validate before import.
- Preview before applying.
- Keep an operation log.
- Provide rollback/recovery.
- Test that unrelated assets remain unchanged.
