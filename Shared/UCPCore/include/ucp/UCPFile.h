#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace ucp {

enum class ErrorCode {
    None, InvalidArgument, Io, InvalidHeader, UnsupportedVersion,
    AuthenticationFailed, CorruptRecord, LimitExceeded, CompressionFailed,
    CryptoInitializationFailed
};

struct Error {
    ErrorCode code{ErrorCode::None};
    std::string message;
    explicit operator bool() const noexcept { return code != ErrorCode::None; }
};

struct Limits {
    std::uint64_t maxPackageBytes{8ULL * 1024 * 1024 * 1024};
    std::uint64_t maxEncryptedRecordBytes{1024ULL * 1024 * 1024};
    std::uint64_t maxPlainRecordBytes{512ULL * 1024 * 1024};
    std::uint32_t maxRecords{100000};
};

struct RecordInfo {
    std::uint32_t index{};
    std::vector<std::uint8_t> id; // 16-byte opaque record identifier
    std::uint32_t type{};
    std::uint64_t plainSize{};
    bool compressed{};
};

class Writer {
public:
    Writer();
    ~Writer();
    Writer(Writer&&) noexcept;
    Writer& operator=(Writer&&) noexcept;
    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;

    static bool Create(const std::filesystem::path& path,
                       const std::string& passphrase,
                       std::unique_ptr<Writer>& out,
                       Error& error,
                       const Limits& limits = {});

    bool AddRecord(const std::vector<std::uint8_t>& id,
                   std::uint32_t type,
                   const std::vector<std::uint8_t>& data,
                   bool compress,
                   Error& error);

    bool Finalize(Error& error);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class Reader {
public:
    Reader();
    ~Reader();
    Reader(Reader&&) noexcept;
    Reader& operator=(Reader&&) noexcept;
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;

    static bool Open(const std::filesystem::path& path,
                     const std::string& passphrase,
                     std::unique_ptr<Reader>& out,
                     Error& error,
                     const Limits& limits = {});

    const std::vector<RecordInfo>& Records() const noexcept;
    bool ReadRecord(std::uint32_t index,
                    std::vector<std::uint8_t>& out,
                    Error& error) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

const char* Version() noexcept;

} // namespace ucp
