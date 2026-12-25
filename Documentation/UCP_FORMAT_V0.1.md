# UCP Binary Package Format v0.1

Status: implementation baseline; not yet security-audited or UE-integrated.

## Goals

- One opaque binary `.umproj` file. It is not ZIP, TAR, 7z, or a renamed archive.
- No plaintext manifest, filenames, asset paths, operation types, or project metadata.
- Authenticated encryption for every record.
- Bounded record sizes and bounded decompression.
- A shared portable C++ core for Windows and Android.

## Cryptographic profile

- Record encryption: XChaCha20-Poly1305 (libsodium).
- Passphrase KDF: Argon2id13 via libsodium, 3 operations and 64 MiB memory in v0.1.
- A fresh random salt is generated for every package.
- A fresh random 192-bit nonce is generated for every record.
- No nonce or key reuse is permitted.
- Compression: Zstandard level 3, applied before encryption and only retained when smaller.
- Authentication failure rejects the package/record. There is no unauthenticated fallback.

The passphrase is never stored. The derived key is held only in process memory and wiped on destruction. Production UI must avoid logging it and should use platform secure input. A future key-envelope design is required for password rotation and recovery keys; v0.1 does not claim password recovery.

## Wire layout

All integer fields are little-endian.

### Header (fixed 40 bytes)

| Field | Bytes | Meaning |
|---|---:|---|
| Magic | 8 | `UCPKG\r\n\x1A` |
| Format version | 4 | 1 |
| Argon2id ops limit | 4 | 3 |
| Argon2id memory limit | 8 | 64 MiB |
| Salt | 16 | Random per package |

The header contains no project name, file list, or manifest.

### Record framing

Each record is framed as:

1. Ciphertext length: unsigned 64-bit little-endian.
2. Random XChaCha20 nonce: 24 bytes.
3. Ciphertext plus 16-byte Poly1305 tag.

The encrypted plaintext contains a record signature, opaque 16-byte record ID, 32-bit type, compression flag, original plaintext size, and data bytes. Record IDs, types, compression flags, and plaintext sizes are encrypted.

The final framed ciphertext is a reserved authenticated footer. It contains the record count and a BLAKE2b-256 digest over every preceding record frame (length, nonce and ciphertext). The footer itself is encrypted and authenticated with XChaCha20-Poly1305. A zero ciphertext length terminates the package. The reader rejects missing footers, count/hash mismatches, records after the footer and trailing bytes. This detects record removal, reordering and truncation at record boundaries.

The reader rejects missing terminators, trailing bytes, malformed records, duplicate/oversized framing, failed authentication, invalid compression flags, and decompressed sizes beyond configured limits.

## Current limitations

- v0.1 writes a new package sequentially and supports random-access reads after indexing records.
- It does not yet support append/update-in-place, encrypted index/footer, crash-safe journal recovery, or incremental rewrite. Those require a later versioned extension.
- The current reader scans and authenticates all records and the final integrity footer during open. The encrypted footer detects record removal, reordering and truncation at record boundaries before exposing record metadata.
- Record framing leaks approximate encrypted record lengths and record count. Padding is a future privacy option.
- Passphrase recovery and password rotation are not implemented.
- The library is not yet integrated with Unreal Bridge or Android.
- This format has not undergone independent cryptographic review.

## Security boundary

A custom extension and binary encoding do not provide security by themselves. Confidentiality and integrity come from the standard authenticated-encryption primitive and correct key/nonce handling. This format prevents ordinary archive tools from listing or extracting content, but cannot prevent reverse engineering of a client that has legitimate decryption capability.
