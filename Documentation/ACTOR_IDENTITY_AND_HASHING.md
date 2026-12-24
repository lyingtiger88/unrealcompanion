# Actor Identity and Transform State Hashing

## Actor identity

The Windows Bridge currently uses an Actor tag in this form:

`UC.ActorId:<lowercase-guid>`

The Bridge helper can create an ID for an Actor that has no ID yet. Existing malformed ID tags are reported and are not silently replaced.

Before export, the Bridge must scan the selected Level scope for duplicate IDs. Duplicate IDs are a hard validation failure because resolving the wrong Actor would corrupt project state.

Actor labels and object paths are not stable identifiers.

## Transform state hash v0.1

The initial Bridge implementation hashes a canonical transform string:

`L:x,y,z|Q:x,y,z,w|S:x,y,z`

Each number is formatted with nine digits after the decimal point. The UTF-8 bytes of the exact string are SHA-1 hashed and encoded as lowercase hexadecimal.

This is a first compatibility contract for the Windows-only proof of concept. Before Android emits these hashes, both platforms must share test vectors and identical floating-point formatting rules. Do not independently reimplement this contract from memory.

## Conflict handling

The Bridge compares the expected hash to the current Actor transform during preview and checks it again immediately before applying. A mismatch blocks the complete batch. It does not silently overwrite the newer destination state.
