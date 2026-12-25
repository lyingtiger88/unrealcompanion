#include "ucp/UCPFile.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <limits>
#include <utility>

#include <sodium.h>
#include <zstd.h>

namespace ucp {
namespace {
constexpr std::array<std::uint8_t, 8> Magic{{'U','C','P','K','G',0x0D,0x0A,0x1A}};
constexpr std::uint32_t FormatVersion = 1;
constexpr std::uint32_t KdfOps = 3;
constexpr std::uint64_t KdfMem = 64ULL * 1024 * 1024;
constexpr std::size_t HeaderSize = 8 + 4 + 4 + 8 + crypto_pwhash_SALTBYTES;
constexpr std::size_t NonceSize = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;
constexpr std::size_t KeySize = crypto_aead_xchacha20poly1305_ietf_KEYBYTES;
constexpr std::uint32_t RecordMagic = 0x31524355U; // UCR1, encrypted with the record
constexpr std::uint32_t FooterMagic = 0x31464355U; // UCF1, encrypted authenticated footer
constexpr std::size_t FooterPlainSize = 4 + 4 + crypto_generichash_BYTES;
constexpr std::size_t RecordMetaSize = 4 + 16 + 4 + 1 + 8;

bool Fail(Error& e, ErrorCode code, const char* message) {
    e.code = code; e.message = message; return false;
}
void Put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (unsigned i=0;i<4;++i) b.push_back(static_cast<std::uint8_t>(v >> (i*8)));
}
void Put64(std::vector<std::uint8_t>& b, std::uint64_t v) {
    for (unsigned i=0;i<8;++i) b.push_back(static_cast<std::uint8_t>(v >> (i*8)));
}
bool Get32(const std::uint8_t* p, std::size_t n, std::size_t& o, std::uint32_t& v) {
    if (o > n || n-o < 4) return false;
    v=0; for(unsigned i=0;i<4;++i) v |= static_cast<std::uint32_t>(p[o++]) << (i*8);
    return true;
}
bool Get64(const std::uint8_t* p, std::size_t n, std::size_t& o, std::uint64_t& v) {
    if (o > n || n-o < 8) return false;
    v=0; for(unsigned i=0;i<8;++i) v |= static_cast<std::uint64_t>(p[o++]) << (i*8);
    return true;
}
bool InitCrypto(Error& e) {
    if (sodium_init() < 0) return Fail(e, ErrorCode::CryptoInitializationFailed, "libsodium initialization failed");
    return true;
}
bool Derive(const std::string& pass, const std::uint8_t* salt, std::uint8_t* key, Error& e) {
    if (pass.empty() || pass.size() > 4096) return Fail(e, ErrorCode::InvalidArgument, "Passphrase must contain 1..4096 bytes.");
    if (crypto_pwhash(key, KeySize, pass.data(), static_cast<unsigned long long>(pass.size()),
        salt, KdfOps, static_cast<std::size_t>(KdfMem), crypto_pwhash_ALG_ARGON2ID13) != 0)
        return Fail(e, ErrorCode::CryptoInitializationFailed, "Argon2id key derivation failed (memory may be insufficient).");
    return true;
}
bool ReadExact(std::ifstream& f, void* p, std::size_t n) {
    f.read(static_cast<char*>(p), static_cast<std::streamsize>(n));
    return f.good() || (f.eof() && static_cast<std::size_t>(f.gcount()) == n);
}
bool WriteExact(std::ofstream& f, const void* p, std::size_t n) {
    f.write(static_cast<const char*>(p), static_cast<std::streamsize>(n));
    return f.good();
}
}

struct Writer::Impl {
    std::ofstream file;
    std::filesystem::path targetPath;
    std::filesystem::path temporaryPath;
    std::array<std::uint8_t, KeySize> key{};
    Limits limits;
    std::uint32_t count{};
    std::uint64_t bytesWritten{HeaderSize};
    std::vector<std::vector<std::uint8_t>> recordIds;
    crypto_generichash_state hashState{};
    bool hashInitialized{};
    bool finalized{};
    ~Impl() {
        sodium_memzero(key.data(), key.size());
        if (!finalized && !temporaryPath.empty()) {
            std::error_code ignored;
            std::filesystem::remove(temporaryPath, ignored);
        }
    }
};
struct Reader::Impl {
    std::ifstream file;
    std::array<std::uint8_t, KeySize> key{};
    Limits limits;
    struct Entry { RecordInfo info; std::uint64_t offset{}; std::uint64_t cipherSize{}; };
    std::vector<Entry> entries;
    std::vector<RecordInfo> publicRecords;
    ~Impl() { sodium_memzero(key.data(), key.size()); }
};

Writer::Writer() = default;
Writer::~Writer() = default;
Writer::Writer(Writer&&) noexcept = default;
Writer& Writer::operator=(Writer&&) noexcept = default;
Reader::Reader() = default;
Reader::~Reader() = default;
Reader::Reader(Reader&&) noexcept = default;
Reader& Reader::operator=(Reader&&) noexcept = default;

bool Writer::Create(const std::filesystem::path& path, const std::string& pass,
                    std::unique_ptr<Writer>& out, Error& error, const Limits& limits) {
    error = {}; out.reset();
    if (!InitCrypto(error)) return false;
    auto p = std::make_unique<Impl>(); p->limits = limits;
    std::error_code fsError;
    if (std::filesystem::exists(path, fsError))
        return Fail(error, ErrorCode::InvalidArgument, "Refusing to overwrite an existing package.");
    if (fsError) return Fail(error, ErrorCode::Io, "Unable to inspect destination path.");
    p->targetPath = path;
    std::array<std::uint8_t, 8> tempToken{};
    randombytes_buf(tempToken.data(), tempToken.size());
    std::string suffix;
    static constexpr char Hex[] = "0123456789abcdef";
    for (const auto byte : tempToken) { suffix.push_back(Hex[byte >> 4]); suffix.push_back(Hex[byte & 0x0f]); }
    p->temporaryPath = path;
    p->temporaryPath += ".ucp-tmp-" + suffix;
    p->file.open(p->temporaryPath, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!p->file) return Fail(error, ErrorCode::Io, "Unable to create temporary package file.");
    std::array<std::uint8_t, crypto_pwhash_SALTBYTES> salt{};
    randombytes_buf(salt.data(), salt.size());
    if (!Derive(pass, salt.data(), p->key.data(), error)) return false;
    if (crypto_generichash_init(&p->hashState, nullptr, 0, crypto_generichash_BYTES) != 0)
        return Fail(error, ErrorCode::CryptoInitializationFailed, "Unable to initialize package integrity hash.");
    p->hashInitialized = true;
    std::vector<std::uint8_t> h;
    h.insert(h.end(), Magic.begin(), Magic.end()); Put32(h, FormatVersion); Put32(h, KdfOps); Put64(h, KdfMem);
    h.insert(h.end(), salt.begin(), salt.end());
    if (h.size() != HeaderSize || !WriteExact(p->file, h.data(), h.size()))
        return Fail(error, ErrorCode::Io, "Unable to write UCP header.");
    out.reset(new Writer()); out->impl_ = std::move(p); return true;
}

bool Writer::AddRecord(const std::vector<std::uint8_t>& id, std::uint32_t type,
                       const std::vector<std::uint8_t>& data, bool compress, Error& error) {
    error = {};
    if (!impl_ || impl_->finalized) return Fail(error, ErrorCode::InvalidArgument, "Writer is not open.");
    if (id.size()!=16 || data.empty()) return Fail(error, ErrorCode::InvalidArgument, "Record ID must be 16 bytes and data must not be empty.");
    if (std::find(impl_->recordIds.begin(), impl_->recordIds.end(), id) != impl_->recordIds.end())
        return Fail(error, ErrorCode::InvalidArgument, "Duplicate record identifier.");
    if (impl_->count >= impl_->limits.maxRecords || data.size() > impl_->limits.maxPlainRecordBytes)
        return Fail(error, ErrorCode::LimitExceeded, "Record count or plaintext size limit exceeded.");
    std::vector<std::uint8_t> body;
    bool actuallyCompressed = false;
    if (compress) {
        const auto bound = ZSTD_compressBound(data.size());
        std::vector<std::uint8_t> packed(bound);
        const auto result = ZSTD_compress(packed.data(), packed.size(), data.data(), data.size(), 3);
        if (ZSTD_isError(result)) return Fail(error, ErrorCode::CompressionFailed, "Zstandard compression failed.");
        packed.resize(result);
        if (packed.size() < data.size()) { body = std::move(packed); actuallyCompressed = true; }
        else body = data;
    } else body = data;
    std::vector<std::uint8_t> plain;
    plain.reserve(RecordMetaSize + body.size());
    Put32(plain, RecordMagic); plain.insert(plain.end(), id.begin(), id.end()); Put32(plain, type);
    plain.push_back(actuallyCompressed ? 1 : 0); Put64(plain, data.size());
    plain.insert(plain.end(), body.begin(), body.end());
    std::array<std::uint8_t, NonceSize> nonce{}; randombytes_buf(nonce.data(), nonce.size());
    std::vector<std::uint8_t> cipher(plain.size() + crypto_aead_xchacha20poly1305_ietf_ABYTES);
    unsigned long long cipherLen=0;
    if (crypto_aead_xchacha20poly1305_ietf_encrypt(cipher.data(), &cipherLen, plain.data(), plain.size(),
        nullptr, 0, nullptr, nonce.data(), impl_->key.data()) != 0)
        return Fail(error, ErrorCode::AuthenticationFailed, "Record encryption failed.");
    cipher.resize(static_cast<std::size_t>(cipherLen));
    if (cipher.size() > impl_->limits.maxEncryptedRecordBytes) return Fail(error, ErrorCode::LimitExceeded, "Encrypted record exceeds configured limit.");
    const std::uint64_t frameBytes = 8ULL + NonceSize + static_cast<std::uint64_t>(cipher.size());
    if (impl_->bytesWritten > impl_->limits.maxPackageBytes || frameBytes + 8ULL > impl_->limits.maxPackageBytes - impl_->bytesWritten)
        return Fail(error, ErrorCode::LimitExceeded, "Package size limit would be exceeded.");
    std::vector<std::uint8_t> prefix; Put64(prefix, cipher.size());
    if (!WriteExact(impl_->file, prefix.data(), prefix.size()) ||
        !WriteExact(impl_->file, nonce.data(), nonce.size()) ||
        !WriteExact(impl_->file, cipher.data(), cipher.size()))
        return Fail(error, ErrorCode::Io, "Failed while writing encrypted record.");
    crypto_generichash_update(&impl_->hashState, prefix.data(), prefix.size());
    crypto_generichash_update(&impl_->hashState, nonce.data(), nonce.size());
    crypto_generichash_update(&impl_->hashState, cipher.data(), cipher.size());
    impl_->bytesWritten += frameBytes;
    impl_->recordIds.push_back(id);
    ++impl_->count;
    return true;
}

bool Writer::Finalize(Error& error) {
    error = {};
    if (!impl_ || impl_->finalized) return Fail(error, ErrorCode::InvalidArgument, "Writer is not open or is already finalized.");
    std::array<std::uint8_t, crypto_generichash_BYTES> digest{};
    if (crypto_generichash_final(&impl_->hashState, digest.data(), digest.size()) != 0)
        return Fail(error, ErrorCode::CryptoInitializationFailed, "Unable to finalize package integrity hash.");
    std::vector<std::uint8_t> footerPlain;
    Put32(footerPlain, FooterMagic);
    Put32(footerPlain, impl_->count);
    footerPlain.insert(footerPlain.end(), digest.begin(), digest.end());
    std::array<std::uint8_t, NonceSize> footerNonce{};
    randombytes_buf(footerNonce.data(), footerNonce.size());
    std::vector<std::uint8_t> footerCipher(footerPlain.size() + crypto_aead_xchacha20poly1305_ietf_ABYTES);
    unsigned long long footerCipherLen = 0;
    if (crypto_aead_xchacha20poly1305_ietf_encrypt(footerCipher.data(), &footerCipherLen,
        footerPlain.data(), footerPlain.size(), nullptr, 0, nullptr, footerNonce.data(), impl_->key.data()) != 0)
        return Fail(error, ErrorCode::AuthenticationFailed, "Unable to encrypt package integrity footer.");
    footerCipher.resize(static_cast<std::size_t>(footerCipherLen));
    const std::uint64_t footerFrameBytes = 8ULL + NonceSize + static_cast<std::uint64_t>(footerCipher.size());
    if (impl_->bytesWritten > impl_->limits.maxPackageBytes ||
        footerFrameBytes + 8ULL > impl_->limits.maxPackageBytes - impl_->bytesWritten)
        return Fail(error, ErrorCode::LimitExceeded, "Package limit does not leave room for integrity footer.");
    std::vector<std::uint8_t> footerLength; Put64(footerLength, footerCipher.size());
    if (!WriteExact(impl_->file, footerLength.data(), footerLength.size()) ||
        !WriteExact(impl_->file, footerNonce.data(), footerNonce.size()) ||
        !WriteExact(impl_->file, footerCipher.data(), footerCipher.size()))
        return Fail(error, ErrorCode::Io, "Failed to write encrypted integrity footer.");
    const std::uint8_t end[8]{};
    if (!WriteExact(impl_->file, end, sizeof(end))) return Fail(error, ErrorCode::Io, "Failed to write package terminator.");
    impl_->file.flush();
    if (!impl_->file.good()) return Fail(error, ErrorCode::Io, "Failed to flush package.");
    impl_->file.close();
    std::error_code renameError;
    std::filesystem::rename(impl_->temporaryPath, impl_->targetPath, renameError);
    if (renameError) return Fail(error, ErrorCode::Io, "Unable to atomically publish completed package; the temporary file will be discarded.");
    impl_->finalized=true;
    return true;
}

bool Reader::Open(const std::filesystem::path& path, const std::string& pass,
                  std::unique_ptr<Reader>& out, Error& error, const Limits& limits) {
    error = {}; out.reset();
    if (!InitCrypto(error)) return false;
    auto p = std::make_unique<Impl>(); p->limits=limits;
    p->file.open(path, std::ios::binary | std::ios::in);
    if (!p->file) return Fail(error, ErrorCode::Io, "Unable to open package.");
    p->file.seekg(0, std::ios::end); const auto end=p->file.tellg();
    if (end < static_cast<std::streamoff>(HeaderSize+8) || static_cast<std::uint64_t>(end)>limits.maxPackageBytes)
        return Fail(error, ErrorCode::LimitExceeded, "Package size is invalid or exceeds configured limit.");
    p->file.seekg(0);
    std::array<std::uint8_t, HeaderSize> h{};
    if (!ReadExact(p->file,h.data(),h.size()) || !std::equal(Magic.begin(),Magic.end(),h.begin()))
        return Fail(error, ErrorCode::InvalidHeader, "UCP magic/header is invalid.");
    std::size_t off=8; std::uint32_t version=0,ops=0; std::uint64_t mem=0;
    if (!Get32(h.data(),h.size(),off,version)||!Get32(h.data(),h.size(),off,ops)||!Get64(h.data(),h.size(),off,mem))
        return Fail(error, ErrorCode::InvalidHeader, "UCP header is truncated.");
    if(version!=FormatVersion) return Fail(error, ErrorCode::UnsupportedVersion, "Unsupported UCP format version.");
    if(ops!=KdfOps || mem!=KdfMem) return Fail(error, ErrorCode::UnsupportedVersion, "Unsupported KDF parameters.");
    if(!Derive(pass,h.data()+off,p->key.data(),error)) return false;
    crypto_generichash_state packageHash{};
    if (crypto_generichash_init(&packageHash, nullptr, 0, crypto_generichash_BYTES) != 0)
        return Fail(error, ErrorCode::CryptoInitializationFailed, "Unable to initialize package integrity verification.");
    bool footerSeen = false;
    const auto fileEnd=static_cast<std::uint64_t>(end);
    while(true) {
        std::uint8_t lenBytes[8]{};
        if(!ReadExact(p->file,lenBytes,sizeof(lenBytes))) return Fail(error, ErrorCode::CorruptRecord, "Missing package terminator.");
        std::size_t lo=0; std::uint64_t cipherSize=0;
        if(!Get64(lenBytes,sizeof(lenBytes),lo,cipherSize)) return Fail(error, ErrorCode::CorruptRecord, "Invalid record length.");
        if(cipherSize==0) {
            if(!footerSeen) return Fail(error, ErrorCode::CorruptRecord, "Authenticated package footer is missing.");
            if(static_cast<std::uint64_t>(p->file.tellg())!=fileEnd) return Fail(error, ErrorCode::CorruptRecord, "Trailing bytes after package terminator.");
            break;
        }
        if(footerSeen) return Fail(error, ErrorCode::CorruptRecord, "Data appears after the authenticated package footer.");
        if(p->entries.size()>=limits.maxRecords || cipherSize>limits.maxEncryptedRecordBytes || cipherSize< RecordMetaSize+crypto_aead_xchacha20poly1305_ietf_ABYTES)
            return Fail(error, ErrorCode::LimitExceeded, "Record count or encrypted record size is invalid.");
        std::array<std::uint8_t,NonceSize> nonce{};
        if(!ReadExact(p->file,nonce.data(),nonce.size())) return Fail(error, ErrorCode::CorruptRecord, "Truncated record nonce.");
        const auto cipherOffset=static_cast<std::uint64_t>(p->file.tellg());
        if(cipherOffset>fileEnd || cipherSize>fileEnd-cipherOffset) return Fail(error, ErrorCode::CorruptRecord, "Record extends beyond file boundary.");
        std::vector<std::uint8_t> cipher(static_cast<std::size_t>(cipherSize));
        if(!ReadExact(p->file,cipher.data(),cipher.size())) return Fail(error, ErrorCode::CorruptRecord, "Truncated encrypted record.");
        std::vector<std::uint8_t> plain(cipher.size());
        unsigned long long plainLen=0;
        if(crypto_aead_xchacha20poly1305_ietf_decrypt(plain.data(),&plainLen,nullptr,cipher.data(),cipher.size(),
            nullptr,0,nonce.data(),p->key.data())!=0)
            return Fail(error, ErrorCode::AuthenticationFailed, "Record authentication failed (wrong passphrase or modified file).");
        plain.resize(static_cast<std::size_t>(plainLen));
        if (plain.size() >= 4) {
            std::size_t markerOffset = 0; std::uint32_t marker = 0;
            if (!Get32(plain.data(), plain.size(), markerOffset, marker))
                return Fail(error, ErrorCode::CorruptRecord, "Encrypted record marker is invalid.");
            if (marker == FooterMagic) {
                if (plain.size() != FooterPlainSize)
                    return Fail(error, ErrorCode::CorruptRecord, "Authenticated footer has an invalid size.");
                std::uint32_t recordedCount = 0;
                if (!Get32(plain.data(), plain.size(), markerOffset, recordedCount) || recordedCount != p->entries.size())
                    return Fail(error, ErrorCode::CorruptRecord, "Authenticated footer record count mismatch.");
                std::array<std::uint8_t, crypto_generichash_BYTES> actualDigest{};
                if (crypto_generichash_final(&packageHash, actualDigest.data(), actualDigest.size()) != 0 ||
                    sodium_memcmp(actualDigest.data(), plain.data() + markerOffset, actualDigest.size()) != 0)
                    return Fail(error, ErrorCode::AuthenticationFailed, "Package integrity footer verification failed.");
                footerSeen = true;
                continue;
            }
        }
        if(plain.size()<RecordMetaSize) return Fail(error, ErrorCode::CorruptRecord, "Decrypted record metadata is truncated.");
        crypto_generichash_update(&packageHash, lenBytes, sizeof(lenBytes));
        crypto_generichash_update(&packageHash, nonce.data(), nonce.size());
        crypto_generichash_update(&packageHash, cipher.data(), cipher.size());
        std::size_t po=0; std::uint32_t recordMagic=0,type=0; std::uint64_t plainSize=0;
        if(!Get32(plain.data(),plain.size(),po,recordMagic)||recordMagic!=RecordMagic)
            return Fail(error, ErrorCode::CorruptRecord, "Record signature is invalid.");
        Impl::Entry entry; entry.info.index=static_cast<std::uint32_t>(p->entries.size());
        entry.info.id.assign(plain.begin()+static_cast<std::ptrdiff_t>(po),plain.begin()+static_cast<std::ptrdiff_t>(po+16)); po+=16;
        std::uint8_t compressed=0;
        if(!Get32(plain.data(),plain.size(),po,type)||po>=plain.size()) return Fail(error, ErrorCode::CorruptRecord, "Record metadata is invalid.");
        compressed=plain[po++]; if(compressed>1 || !Get64(plain.data(),plain.size(),po,plainSize))
            return Fail(error, ErrorCode::CorruptRecord, "Record flags or size are invalid.");
        if(plainSize==0 || plainSize>limits.maxPlainRecordBytes) return Fail(error, ErrorCode::LimitExceeded, "Plaintext record size exceeds configured limit.");
        entry.info.type=type; entry.info.plainSize=plainSize; entry.info.compressed=compressed==1;
        entry.offset=cipherOffset-NonceSize-8; entry.cipherSize=cipherSize;
        for (const auto& existing : p->entries) {
            if (existing.info.id == entry.info.id)
                return Fail(error, ErrorCode::CorruptRecord, "Duplicate record identifier.");
        }
        p->publicRecords.push_back(entry.info);
        p->entries.push_back(std::move(entry));
    }
    out.reset(new Reader()); out->impl_=std::move(p); return true;
}

const std::vector<RecordInfo>& Reader::Records() const noexcept {
    static const std::vector<RecordInfo> empty;
    return impl_ ? impl_->publicRecords : empty;
}

bool Reader::ReadRecord(std::uint32_t index,std::vector<std::uint8_t>& out,Error& error) const {
    error={}; out.clear();
    if(!impl_ || index>=impl_->entries.size()) return Fail(error,ErrorCode::InvalidArgument,"Record index is out of range.");
    const auto& entry=impl_->entries[index];
    auto& f=const_cast<std::ifstream&>(impl_->file);
    f.clear(); f.seekg(static_cast<std::streamoff>(entry.offset));
    std::uint8_t lenBytes[8]{}; std::array<std::uint8_t,NonceSize> nonce{};
    if(!ReadExact(f,lenBytes,sizeof(lenBytes))||!ReadExact(f,nonce.data(),nonce.size()))
        return Fail(error,ErrorCode::Io,"Unable to seek to record.");
    std::size_t lengthOffset=0; std::uint64_t framedLength=0;
    if(!Get64(lenBytes,sizeof(lenBytes),lengthOffset,framedLength) || framedLength!=entry.cipherSize)
        return Fail(error,ErrorCode::CorruptRecord,"Record framing changed after package open.");
    std::vector<std::uint8_t> cipher(static_cast<std::size_t>(entry.cipherSize));
    if(!ReadExact(f,cipher.data(),cipher.size())) return Fail(error,ErrorCode::Io,"Unable to read encrypted record.");
    std::vector<std::uint8_t> plain(cipher.size()); unsigned long long plainLen=0;
    if(crypto_aead_xchacha20poly1305_ietf_decrypt(plain.data(),&plainLen,nullptr,cipher.data(),cipher.size(),nullptr,0,nonce.data(),impl_->key.data())!=0)
        return Fail(error,ErrorCode::AuthenticationFailed,"Record authentication failed.");
    plain.resize(static_cast<std::size_t>(plainLen));
    if(plain.size()<RecordMetaSize) return Fail(error,ErrorCode::CorruptRecord,"Record metadata is truncated.");
    std::size_t metaOffset=0; std::uint32_t signature=0, type=0; std::uint64_t originalSize=0;
    if(!Get32(plain.data(),plain.size(),metaOffset,signature) || signature!=RecordMagic)
        return Fail(error,ErrorCode::CorruptRecord,"Record signature mismatch.");
    const std::vector<std::uint8_t> recordId(plain.begin()+static_cast<std::ptrdiff_t>(metaOffset),plain.begin()+static_cast<std::ptrdiff_t>(metaOffset+16));
    metaOffset+=16;
    if(!Get32(plain.data(),plain.size(),metaOffset,type) || metaOffset>=plain.size())
        return Fail(error,ErrorCode::CorruptRecord,"Record metadata is invalid.");
    const auto compressionFlag=plain[metaOffset++];
    if(!Get64(plain.data(),plain.size(),metaOffset,originalSize) ||
       recordId!=entry.info.id || type!=entry.info.type ||
       (compressionFlag==1)!=entry.info.compressed || originalSize!=entry.info.plainSize)
        return Fail(error,ErrorCode::CorruptRecord,"Record index does not match authenticated record metadata.");
    const auto payloadOffset=RecordMetaSize;
    if(entry.info.compressed) {
        out.resize(static_cast<std::size_t>(entry.info.plainSize));
        const auto result=ZSTD_decompress(out.data(),out.size(),plain.data()+payloadOffset,plain.size()-payloadOffset);
        if(ZSTD_isError(result)||result!=out.size()) { out.clear(); return Fail(error,ErrorCode::CompressionFailed,"Decompression failed or output size mismatch."); }
    } else {
        if(plain.size()-payloadOffset!=entry.info.plainSize) return Fail(error,ErrorCode::CorruptRecord,"Plaintext size mismatch.");
        out.assign(plain.begin()+static_cast<std::ptrdiff_t>(payloadOffset),plain.end());
    }
    return true;
}

const char* Version() noexcept { return "0.1.0"; }
} // namespace ucp
