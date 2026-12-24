# Build and Test

## Install the plugin in a test project

1. Copy the `UnrealBridge` directory into the test project's `Plugins` directory.
2. Confirm that the folder contains `UnrealCompanionBridge.uplugin` and `Source/UnrealCompanionBridge`.
3. Generate project files for the installed Unreal Engine 5.8 toolchain.
4. Build the project's Editor target in Development configuration.
5. Open the project and confirm that the Output Log contains the Bridge startup message.

Do not copy this repository's plugin into a production project before the test build succeeds.

## Run automation tests

In Unreal Editor, open the Automation window and run:

- `UnrealCompanion.UMProj.Validator.RejectsInvalidManifest`
- `UnrealCompanion.UMProj.Validator.RejectsUnsafePayloadPath`

The tests are compiled only when `WITH_DEV_AUTOMATION_TESTS` is enabled.

## Current limitations

- The plugin has not yet been built against an installed Unreal Engine 5.8 toolchain.
- Package archive extraction is not implemented. Current preview code accepts a directory-backed package root.
- The sample fixture's expected state hash is intentionally a placeholder and will conflict with a real Actor until generated from that Actor's current transform.
- Stable IDs are stored in Actor tags for the initial proof of concept. Duplicate-ID scanning and migration tooling are still required.
