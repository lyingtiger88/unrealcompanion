#include "ucp/UCPFile.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <iterator>
#include <iostream>
#include <vector>

int main() {
    using namespace ucp;
    const auto path=std::filesystem::temp_directory_path()/"ucp-core-test.umproj";
    Error error;
    std::unique_ptr<Writer> writer;
    assert(Writer::Create(path,"test-passphrase",writer,error));
    std::vector<std::uint8_t> id(16,0x42);
    std::vector<std::uint8_t> payload(4096);
    for(std::size_t i=0;i<payload.size();++i) payload[i]=static_cast<std::uint8_t>(i%251);
    assert(writer->AddRecord(id,7,payload,true,error));
    assert(!writer->AddRecord(id,8,payload,false,error));
    assert(writer->Finalize(error));
    writer.reset();

    std::unique_ptr<Writer> overwriteAttempt;
    assert(!Writer::Create(path,"another-passphrase",overwriteAttempt,error));
    std::unique_ptr<Reader> reader;
    assert(Reader::Open(path,"test-passphrase",reader,error));
    assert(reader->Records().size()==1);
    assert(reader->Records()[0].type==7);
    std::vector<std::uint8_t> decoded;
    assert(reader->ReadRecord(0,decoded,error));
    assert(decoded==payload);
    reader.reset();

    // Record identifiers and type metadata must not appear in plaintext on disk.
    {
        std::ifstream raw(path,std::ios::binary);
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(raw)),{});
        assert(std::search(bytes.begin(),bytes.end(),id.begin(),id.end())==bytes.end());
    }

    const auto framingPath=std::filesystem::temp_directory_path()/"ucp-framing-test.umproj";
    std::filesystem::copy_file(path,framingPath,std::filesystem::copy_options::overwrite_existing);
    assert(Reader::Open(framingPath,"test-passphrase",reader,error));
    {
        std::fstream f(framingPath,std::ios::binary|std::ios::in|std::ios::out);
        f.seekp(40); // first record length prefix immediately follows the 40-byte header
        char changed=0x01; f.write(&changed,1);
    }
    assert(!reader->ReadRecord(0,decoded,error));
    reader.reset();
    std::filesystem::remove(framingPath);

    // Removing a complete record while preserving the encrypted footer must be detected.
    const auto truncatedPath=std::filesystem::temp_directory_path()/"ucp-truncated-test.umproj";
    {
        std::ifstream raw(path,std::ios::binary);
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(raw)),{});
        std::uint64_t firstCipherSize=0;
        for(unsigned i=0;i<8;++i) firstCipherSize |= static_cast<std::uint64_t>(bytes[40+i]) << (i*8);
        const std::size_t firstFrameSize=8+24+static_cast<std::size_t>(firstCipherSize);
        std::vector<std::uint8_t> shortened(bytes.begin(),bytes.begin()+40);
        shortened.insert(shortened.end(),bytes.begin()+static_cast<std::ptrdiff_t>(40+firstFrameSize),bytes.end());
        std::ofstream out(truncatedPath,std::ios::binary|std::ios::trunc);
        out.write(reinterpret_cast<const char*>(shortened.data()),static_cast<std::streamsize>(shortened.size()));
    }
    assert(!Reader::Open(truncatedPath,"test-passphrase",reader,error));
    std::filesystem::remove(truncatedPath);

    assert(!Reader::Open(path,"wrong-passphrase",reader,error));
    {
        std::fstream f(path,std::ios::binary|std::ios::in|std::ios::out);
        f.seekp(-9,std::ios::end);
        char byte=0x7f; f.write(&byte,1);
    }
    assert(!Reader::Open(path,"test-passphrase",reader,error));
    std::filesystem::remove(path);
    std::cout << "UCP core roundtrip, wrong-key and tamper tests passed\n";
    return 0;
}
