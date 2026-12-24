# Development Roadmap

## Phase 0 - Source and toolchain audit

- Locate and verify Unreal Engine 5.8 source/build.
- Record Android SDK, NDK and compiler versions.
- Inspect Android build support and required modules.
- Map Editor versus Runtime dependencies.
- Inspect serialization and asset management APIs.
- Select a small representative test project.
- Measure a real baseline build size and memory use.
- Document risks and a recommended implementation path.

**Exit condition:** an evidence-based feasibility report and dependency map.

## Phase 1 - Shared core and UMProj

- Define package manifest and schema versioning.
- Define stable Actor and Asset identifiers.
- Define serialization rules.
- Define incremental operations.
- Define dependency and validation models.
- Add schema and round-trip tests.

**Exit condition:** a test package can be written, read and validated without data loss.

## Phase 2 - Windows Bridge

- Create the Unreal Companion Bridge plugin.
- Implement package validation.
- Resolve test project Actors.
- Preview supported changes.
- Apply Actor transform operations.
- Record results and failures.

**Exit condition:** a transform edit round-trips through UMProj and is verified in Unreal Editor.

## Phase 3 - Android foundation

- Create the Android application shell.
- Implement project/package browsing.
- Load the test package.
- Display a test scene.
- Persist package changes.

## Phase 4 - Level editing

- Actor hierarchy and selection
- Transform tools
- Actor creation
- Component editing
- Level and Sublevel management

## Phase 5 - Assets and materials

- Mesh and Texture import
- Asset browser
- Material properties
- Preview

## Phase 6 - Physics and animation

- Collision editing
- Physics Asset inspection/editing
- Skeletal Mesh preview
- Animation inspection and supported settings

## Phase 7 - Limited Blueprint support

- Blueprint structure inspection
- Supported-node identification
- Selective edits only
- Validation and safe preservation of unsupported graph data

## Phase 8 - Synchronization and reliability

- Incremental transfer
- Change comparison
- Conflict detection
- Undo/Redo and history
- Dependency validation
- Large-project selective loading
- Recovery tests

## Phase 9 - Optimization and release

- Android memory/GPU profiling
- Package and application size measurements
- Device compatibility tests
- Large-project tests
- Final APK/AAB and Windows plugin packaging

## Acceptance test for the first end-to-end milestone

1. Open a UE 5.8 test project.
2. Export one Level and a small set of Actors.
3. Change one Actor transform in the exchange package.
4. Validate and preview the package in the Windows Bridge.
5. Apply the operation.
6. Reopen the Level and verify the transform.
7. Verify unrelated assets and objects remain unchanged.
8. Test rollback/recovery.
