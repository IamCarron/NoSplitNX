#include "identity_fixture.h"
#include "../frontend/launcher.h"
#include <filesystem>

int main(int argc, char** argv)
{
    assert(argc == 2);
    const std::filesystem::path dir(argv[1]);
    assert(!std::filesystem::exists(dir));
    std::filesystem::create_directories(dir);
    for (const auto& build : RomIdentity::BoundlessBuilds)
    {
        IdentityFixture fixture(build);
        const auto rom = dir / (std::string("boundless-") + build.version + ".nds");
        FILE* file = fopen(rom.c_str(), "wb"); assert(file);
        assert(fwrite(fixture.header.data(), 1, fixture.header.size(), file) == fixture.header.size());
        assert(!fseek(file, build.arm9Offset, SEEK_SET));
        assert(fwrite(fixture.arm9.data(), 1, fixture.arm9.size(), file) == fixture.arm9.size());
        assert(!fseek(file, (512u << 20) - 1, SEEK_SET)); assert(fputc(0, file) == 0); fclose(file);
        Launcher::Game game;
        assert(Launcher::ReadGame(rom.string(), dir.string(), game));
        assert(game.known && game.hack && game.identity.build && game.code == "IMWE");
        assert(game.saveName == rom.stem().string() + ".sav");
        assert(game.saveName != "black2.sav");
        file = fopen(rom.c_str(), "r+b"); assert(file);
        assert(!fseek(file, build.arm9Offset + build.crcFrom, SEEK_SET)); assert(fputc(1, file) == 1); fclose(file);
        assert(Launcher::ReadGame(rom.string(), dir.string(), game));
        assert(!game.known && !game.identity.build && game.identity.boundlessCandidate);
    }
    std::filesystem::remove_all(dir);
}
