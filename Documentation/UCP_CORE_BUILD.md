# UCP Core Build and Test

UCP Core is a standalone C++17 library and does not depend on Unreal Engine.

## Dependencies

- libsodium (XChaCha20-Poly1305 and Argon2id)
- Zstandard (compression)

### Ubuntu

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libsodium-dev libzstd-dev
cmake -S Shared/UCPCore -B build/ucp -DUCP_BUILD_TESTS=ON
cmake --build build/ucp --config Release
ctest --test-dir build/ucp --output-on-failure
```

### Windows

Install CMake, Visual Studio C++ build tools, libsodium and zstd (vcpkg is suitable), then configure CMake with the dependency include/library paths if they are not discoverable automatically.

```powershell
cmake -S Shared/UCPCore -B build/ucp -DUCP_BUILD_TESTS=ON
cmake --build build/ucp --config Release
ctest --test-dir build/ucp -C Release --output-on-failure
```

## Test coverage in v0.1

- Package creation and finalization
- Encrypted record round-trip
- Wrong-passphrase rejection
- Tampered package rejection

Additional required tests before production use: malformed headers, truncation at every framing boundary, oversized length fields, decompression bombs, duplicate record IDs, empty/large payloads, interrupted writes, fuzzing, and cross-platform golden vectors.
