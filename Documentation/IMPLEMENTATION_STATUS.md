# Implementation Status

Last updated: 2026-12-25

## Implemented in repository

- Unreal Editor Bridge scaffold and first Actor transform workflow
- Stable Actor ID tags and preview-before-apply transform operation
- Initial manifest reader and validator for the legacy directory-backed proof of concept
- Standalone C++17 UCP Core library under `Shared/UCPCore`
- Binary UCP v0.1 package header with per-package random salt
- Argon2id passphrase-derived key using libsodium
- Per-record XChaCha20-Poly1305 authenticated encryption with fresh random nonces
- Zstandard compression before encryption, retained only when it reduces size
- Encrypted record metadata: opaque ID, record type, compression flag and original size
- Reader-side authentication scan, encrypted BLAKE2b-256 completeness footer, record framing checks, record-size limits and duplicate-ID rejection
- Bounded decompression and random-access record reads after package indexing
- Basic round-trip, wrong-passphrase, metadata confidentiality, overwrite protection, framing tamper and record-truncation tests
- CMake build and GitHub Actions Linux + Windows/MSVC CI workflow for UCP Core

## UCP v0.1 implementation boundary

The package is a single binary file and is not a ZIP-compatible archive. Ordinary archive tools cannot list or extract its encrypted records.

The standalone core currently supports sequential package creation, record encryption, package finalization, authenticated scanning and random-access reads. It is not yet integrated with Unreal Bridge or Android.

## Not implemented yet

- UE 5.8 plugin integration and replacement of the legacy JSON directory workflow
- Android NDK build and Android app integration
- Incremental append/update and encrypted index/footer
- Crash-safe journal, atomic replacement and recovery after interrupted writes
- Password rotation and recovery-key envelope
- Padding to hide approximate record sizes
- Project/asset manifest schema migration into encrypted records
- Comprehensive fuzzing, cross-platform golden vectors and independent security audit
- UE 5.8 compile and Editor automation test

## Verification status

The source, CMake project, tests and Linux CI workflow have been committed. A GitHub Actions run must complete successfully before the core is considered build-verified. No Unreal Engine 5.8 build has been performed. Do not treat this implementation as production security software until the listed hardening and review work is complete.

## Build locally

See [UCP Core Build](UCP_CORE_BUILD.md) and [UCP Format v0.1](UCP_FORMAT_V0.1.md).
