#include "identity_fixture.h"
#include <limits>

int main(int argc, char** argv)
{
    using namespace RomIdentity;
    assert(Crc32(reinterpret_cast<const uint8_t*>("123456789"), 9) == 0xCBF43926);
    assert(!Identify(static_cast<const uint8_t*>(nullptr), 0).build);
    for (const auto& build : BoundlessBuilds)
    {
        IdentityFixture f(build);
        for (const char* code : {"IMWE", "IREO"})
        {
            memcpy(f.header.data() + 12, code, 4);
            const auto id = f.Identify();
            assert(id.build == &build && id.originalCode == code && id.familyCode == "IREO");
            assert(id.saveBytes == 0x100000 && id.boundlessCandidate);
            f.arm9[build.crcFrom] ^= 1;
            assert(!f.Identify().build && f.Identify().boundlessCandidate);
            f.arm9[build.crcFrom] ^= 1;
        }
        assert(!f.Identify(256u << 20).build);
        f.header[0x1E] = 1;
        assert(!f.Identify().build);
        f.header[0x1E] = 0;
        assert(!RomIdentity::Identify(512u << 20, [&](size_t at, void* dst, size_t n) {
            if (at != 0 || n != 0x30) return false;
            memcpy(dst, f.header.data(), 0x30);
            return true;
        }).build);
        IdentityFixture::Put(f.header.data() + 0x20, std::numeric_limits<uint32_t>::max());
        assert(!f.Identify().build);
        IdentityFixture::Put(f.header.data() + 0x20, build.arm9Offset);
        memcpy(f.header.data() + 12, "OTHER", 4);
        assert(!f.Identify().boundlessCandidate);
        memcpy(f.header.data() + 12, "IMWE", 4);
        memcpy(f.header.data(), "OTHER TITLE", 11);
        assert(!f.Identify().boundlessCandidate);
    }
    // Retail Black 2 has a low ARM9 offset and must keep its existing identity.
    uint8_t retail[0x30]{};
    memcpy(retail, "POKEMON B2", 10); memcpy(retail + 12, "IREO", 4);
    IdentityFixture::Put(retail + 0x20, 0x4000);
    assert(!Identify(retail, sizeof retail).boundlessCandidate);
    for (int i = 1; i < argc; ++i)
    {
        FILE* file = fopen(argv[i], "rb"); assert(file);
        assert(!fseek(file, 0, SEEK_END));
        const long size = ftell(file); assert(size > 0);
        assert(!fseek(file, 19, SEEK_SET));
        const auto id = Identify(file, static_cast<size_t>(size));
        assert(ftell(file) == 19); fclose(file);
        assert(id.build && id.familyCode == "IREO" && id.saveBytes == 0x100000);
        printf("Boundless %s (%s): PASS\n", id.build->version, id.originalCode.c_str());
    }
}
