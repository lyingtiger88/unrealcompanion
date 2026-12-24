# UMProj Exchange Format v0.1

Status: Draft implementation contract  
Target engine: Unreal Engine 5.8

## Package container

A UMProj package is a ZIP-compatible archive with the `.umproj` extension. The first implementation supports a directory-backed package for tests and a ZIP adapter later. Do not treat arbitrary ZIP contents as trusted input.

Required root entry:

- `manifest.json`

Optional entries:

- `project/project.json`
- `operations/<operation-id>.json`
- `assets/<content-hash>.<extension>`
- `reports/validation.json`

## Manifest

Required fields:

- `format`: exactly `unreal-companion`
- `formatVersion`: semantic version string
- `packageId`: UUID
- `createdAtUtc`: ISO-8601 UTC timestamp
- `source`: project identity and engine version
- `operations`: ordered operation descriptors

Each operation descriptor contains `id`, `kind`, `targetId`, `payloadPath`, and `expectedStateHash`.

## Identity

Actor and asset identifiers are stable UUIDs assigned by the bridge and stored in project-owned metadata. Object paths are locators, not identities: paths may change after rename or move.

Never identify an object solely by display name.

## Operation model v0.1

Initial supported operation:

`actor.transform.set`

Payload fields:

- `location`: three finite numbers
- `rotation`: four finite numbers in quaternion order x,y,z,w
- `scale`: three finite numbers

The operation must include an expected source-state hash. If the current object state does not match, the bridge reports a conflict and does not apply the operation automatically.

## Safety and compatibility

- Unknown manifest fields must be retained by implementations that round-trip them.
- Unknown operation kinds must be reported as unsupported and left unapplied.
- Missing required fields, invalid UUIDs, non-finite numeric values, path traversal and oversized entries must fail validation.
- Never overwrite project assets during validation or preview.
- Apply operations only after explicit user confirmation in the editor.
- A failed batch must report which operations were applied. Rollback must be attempted only when the operation has a verified inverse.
- The package's engine version must be checked against the destination project.

## Versioning

The format version is independent of the Unreal Engine version. A reader must reject unsupported major versions. Minor-version compatibility must be explicit, not assumed.

## First end-to-end milestone

Only Actor transform changes are in scope. Assets, materials, physics, animation and Blueprint payloads are reserved sections and must not be interpreted as implemented functionality.
