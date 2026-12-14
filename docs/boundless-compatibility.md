# Boundless Black 2 compatibility contribution

This initial contribution covers cartridge/save compatibility, the intro
compositor correction and adaptive Switch interpolation. It recognises
v1.0, v1.0.8, v1.0.9, v1.0.9 Overworld Encounters, v1.0.9 Definitive Edition,
v1.0.10 and v1.1.0 (EN/ES), with original IMWE or already corrected IREO headers. Title,
revision, ROM length, stored ARM9 range and CRC must match. Recognition never
rewrites the ROM. The launcher retains the original code and gives the hack
its own save name while selecting Black 2's existing function tables.

The cartridge starts with 1 MiB flash. Existing larger power-of-two flash
saves are preserved; IR flash cartridges can grow when the game addresses
memory beyond their original capacity. Unknown Boundless candidates are
rejected before save loading/restoration and by the core cartridge parser.

Boundless's Companion, HUD, Modern battle strip and associated RAM helpers
are intentionally unavailable: the current retail readers cannot safely read
the hack. Existing single-screen layouts and controller battle controls stay
in use. Other games keep their Companion support. The extended C++ readers,
ROM resource lifetime changes, RAM scene fallback, external version profiles
and newer GPU-thread changes are not part of this contribution.

Build fingerprints follow PokeDaisy's BoundlessBlack2.kt, commit
`d006d66a6758c8f3c93ad2d96d377df0cba12842` (GPL-3.0).
Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy.
Only fingerprints and source code are included, never game bytes or resources.

## Checks

The host regression checks build alongside the normal frontend, with the
ROM-free Black 2 stub sources instead of generated game code:

```sh
cmake -S . -B build -G Ninja -DSSR_GENERATED_DIR="$PWD/tools/bw2/stubgen" \
  -DSSR_JIT=ON -DSSR_BOUNDLESS_TESTS=ON
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

The six checks cover positive synthetic build signatures, malformed and
unknown signatures, retail non-aliasing, launcher save isolation, actual
cartridge SPI writes across 512 KiB, preservation of an existing 1 MiB save,
adaptive interpolation pause/retry/reset behaviour, Companion exclusion with
retail support retained, and the empty-overlay texture transition. The
compositor check reproduces the failure with the unchanged upstream header.
Synthetic launcher fixtures are sparse files created and removed in the build
directory; no cartridge bytes are used. Assertions remain enabled in Release.

The identity test also accepts local ROM paths, without copying them:

```sh
build/tests/rom_identity_test /path/to/your-boundless.nds
```

Local checks use the original v1.0/v1.0.9 cartridges and an existing IREO
v1.0.9 copy. Headless boot checks allocate 1 MiB flash. A v1.0.9 snapshot
created with that same build is used for an in-game save and cold-boot check;
all writable saves are copies in an ignored build directory. A malformed
candidate leaves a sentinel save unchanged. The real SDL GPU compositor is
also exercised through the v1.0.9 intro, alongside its ROM-free regression
check. Both all-games and direct-launch Switch builds use deko3D and JIT.

No recompiler, runtime or CPU instruction implementation is changed, so
regeneration and lockstep are not required. Cartridge changes are included
in `melonDS-ssrecomp.patch`. The historical recompiler README remains absent.

## Limits

The user reports very smooth battles on the fuller development build, small
field drops and heavier cutscene slowdowns, sometimes below 30 displayed FPS.
Interpolation can add visual slowdown. These observations are not a benchmark
of this reduced branch or evidence of a performance improvement. The reduced
Switch build still needs its own on-console battle/controller check.

The 60 FPS option enables intermediate 3D images; disabling it does not cap
display output at 30 Hz. The counter measures presentations, including repeated
images, rather than distinct animation frames or a separate emulation-speed
measurement. Adaptive interpolation does not guarantee full speed. The known
brief intro shrink remains. Full campaign coverage is not claimed.
