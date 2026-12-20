# Changelog


## Unreleased


## v1.3.2 — Boundless Black 2 Companion, Translations & Switch Fixes

Fixes and improvements for Nintendo Switch:

- **Boundless Black 2 Companion & 512 MB DS cart assets (`pokedaisy/ds/`, `common/rom_identity.h`, `frontend/main.cpp`)**: enabled PokeDaisy's Companion, Field HUD, Quick Menu (`L3`) and Modern Battle Strip on verified Boundless Black 2 builds (`v1.0`..`v1.1.0`), added Fairy (`18`) type badge/colour support, added a zero-copy ROM view in `map_art.{h,cpp}` so all 512 MB Gen 5 sequels (Black 2, White 2, Boundless Black 2) load icons, Pokédex metadata and move base PP cleanly, decoded Boundless species `710..1085` and ARM9 `newSpecies` palettes, and added a `Black2ButtonsReady` fallback for the classic Gen 5 battle strip.
- **PokeDaisy UI & DS Companion translations (`pokedaisy/core/`, `pokedaisy/ui/`, `pokedaisy/ds/`)**: wrapped remaining unwrapped strings across Settings, HUD, Party, Bag, Dex, Map and Battle views in `pd_tr(...)`, added UTF-8 Latin-1 decoding for Gen 5 text banks, and populated missing Spanish (`es`) entries in `pd_tr_gen.c` (plus French/German/Italian/Portuguese for newly added statuses, types, natures and UI labels).
- **Switch fastmem lockout, flicker & audio smoothness (`frontend/main.cpp`, `frontend/switch_interpolation.h`, `frontend/audiostretch.h`)**: cleared `fastmem-starting` at frame 45 instead of 300 so quick exits do not lock out JIT fast memory; tightened `SwitchInterpolation` thresholds to reduce pause/resume oscillation; bridged widescreen `heldWorld` frames (`wideFrames >= 2`, `frame - heldFrame <= 4`) to prevent brief side-margin flashes; and added a `2400..4800`-sample deadband in `AudioQueueSlowdown` so normal jitter no longer triggers music time-stretching.


## v1.3.1 — PokeDaisy Fixes, Platinum & Full Boundless Compatibility

Maintenance & upstream **PokeDaisy (`v1.7.1-beta.5`)** sync for Nintendo Switch:

- **Boundless Black 2 full build table (`common/rom_identity.h`)**: added ARM9 fingerprints for `v1.0.8`, `v1.0.9 Overworld Encounters`, `v1.0.9 Definitive Edition` (`crcFrom = 0x4000`) and `v1.0.10` alongside `v1.0`, `v1.0.9` and `v1.1.0`.
- **Switch atomic `rename()` wrapper (`frontend/switch_rename.c`, `-Wl,--wrap=rename`)**: transparently rotates existing target files through `<to>.old` on libnx `fsdev` so PokeDaisy settings, ROM art cache, flight areas, patches and config updates never get stuck on their first save.
- **DS Platinum revisions & field core (`pokedaisy/ds/`)**: updated `pk_nds_field.{h,cpp}` and `pk_nds_ports_gen.h`, and registered `CPUE` rev `0` and rev `10` SHA-1 digests in `companion.cpp` so all English Platinum dumps get live Companion and field detection.
- **GBA/GBC `WIDE` fixes, Free Flight water & Auto-Run (`gba/frontend/`)**: synced `pk_wide`, `pk_wide_gb`, `pk_flight`, `pk_call`, and `pd_flight_gen.h` (FireRed rev 0/1 & Emerald water-tile Free Flight, smoother `pk_call` decay, battle/window hiding), added `ownAutoRun` detection + dive/water/dialog suppression in `GbaCompanion`, and added indirect-`bl` (`viaCall`) Epsilon Emerald music detection in `ff_music_gba.h`.
- **Switch-only repo & CI cleanup (`.github/`)**: updated Issue templates for Nintendo Switch paths and systems, removed legacy sponsorship config, and enabled C++ Boundless identity tests in `CI Tests`.


## v1.3.0 — Poké-Modern Switch Overhaul, 60 FPS Launcher, Companion & Boundless Black 2

The biggest update in **NoSplitNX** history: a ground-up Switch-first transformation introducing a 60 fps **Poké-Modern** interface, full **GB/GBC/GBA/DS** integration with **PokeDaisy**, major Switch performance & compositor fixes, and native **Boundless Black 2** support.

### Poké-Modern Switch UI, 60 FPS Launcher & Switch Lite Zoom
- **60 FPS cached Switch Launcher**: eliminated `/ 255` integer divisions in `Canvas::BlendPixel`, added fast span blending and `std::sqrt` span math, cached static backdrop, chrome, hero showcase banner (with live 9-band ROM audio visualiser) and up to 48 carousel cards, and staged framebuffer ARGB→RGBA conversion through L1 cache for burst copies.
- **Switch Lite & handheld readability zoom**: enlarged launcher cards, hero titles/pills, tabs, Settings rows/descriptions, footer hints and status modals for effortless reading on smaller 5.5" Switch Lite screens.
- **Floating Side-Drawer Pause Menu (`+`) & original branding**: translucent left-hand drawer that keeps your live 16:9 game visible with vector icons, animated switches, volume sliders, 7 colour themes, custom wallpapers and the original 16:9 fused-screen NoSplitNX mark across DS, GBA and GB/C.

### Standalone PokeDaisy Companion, Field HUD, Quick Menu (`L3`) & GB/GBC
- **GB / GBC Widescreen (`pk_wide_gb`) & Rewind**: added `.gb`/`.gbc` support (Red, Blue, Yellow, Gold, Silver, Crystal Legacy, Crystal Clear, Polished Crystal, etc.) with real widescreen rendering, dedicated `GB/C` tab, covers and ring-buffered **Rewind** (`SELECT + ZL`).
- **Live Companion, 16:9 Field HUD & Battle Strip**: integrated Pokédex, Party, Bag and World Map across GB, GBC, GBA and 28 regional Gen 4/5 DS builds with a Poké-Modern dark crimson palette, minimalist Field HUD, localized **Battle Strip** (set as default `Modern` style) and automatic gating when ROM hacks lack valid region maps.
- **Focused Quick Menu (`L3`) & 7-Language sync**: streamlined `L3` to owned key items and field actions (`Repel`, `Bike`, `Free Flight`, `Field HUD`, `Companion`), added a localized `"REPEL WORE OFF"` overworld toast, and synced 7 interface languages (`EN, ES, FR, DE, IT, JA, KO`) across Launcher, DS, GBA and Companion.

### Boundless Black 2, GBA Fast Forward & Switch Core Improvements
- **Pokémon Boundless Black 2 (`v1.0`, `v1.0.9` & `v1.1.0` EN/ES)**: native ARM9 signature recognition for original `IMWE` and adjusted `IREO` ROMs with isolated growable 1 MB flash saves and protected retail Companion gating.
- **GBA Fast Forward & Switch audio**: eliminated GBA catch-up spirals on Switch via a `13.5 ms` frame budget and skipped hidden-frame overhead; added **Fast Forward Music** (`Steady` vs `Sped Up`) and **Music Through Jingles** across DS and GBA/GBC.
- **Switch 2D compositor, stability & `/switch/nosplitnx/` layout**: fixed `DrawCrisp` 2D texture uploads on Switch GLES2, `GPU2D_Soft` line caching, adaptive 3D interpolation backoff, Switch background thread lifecycle, automated migration into clean `/switch/nosplitnx/` folders (`roms`, `saves`, `states`, `backups`, `cheats`, `icons`, `config`, `logs`), 1-level subfolders, `.zip` ROM auto-unpacking, and OTA **Stable / Beta** update channels.

### Layouts, QoL Modifiers & Gameplay Upgrades
- **Screen Layout & Battle Layout**: switch dynamically between **Merged**, **Hybrid**, **Side**, **Stacked**, **Top Only** and **Bottom Only** layouts (including automatic per-battle layout switching), persistent DS **Overworld Zoom** (`1.1×–1.5×`, `2×`) and Gen 5 **Battle Zoom**.
- **QoL, Slot 2 & Memory Link**: added **GBA Slot 2** (Pal Park / dual-slot encounters), **Memory Link** for Black 2 / White 2, **SELECT + L/R** state shortcuts, **Undo Last Load**, **Retry Last Battle**, **Undo Turn**, **Game Clock** shifts, GBA **Day/Night** & **Following Pokémon**, and OFF-by-default gameplay modifiers (**No HMs / HMs Without Teaching**, **Exp All / Exp Share**, **Perfect IVs**, **No EVs**, **Level Cap**, **Shiny Odds**, **Reusable TMs**, **Instant Text**, **Run Indoors**).
- **Widescreen patches & hack detection**: added widescreen support for *Emerald Imperium 1.3.1*, *Monomyth 1.0–1.2*, *Epsilon Emerald*, *R.O.W.E. v2.1.9.1* and GBA `.xdelta` hack sizing fixes, alongside HG/SS smooth widescreen transitions and `HG-Engine` Mega Evolution support.

### Contributors & Special Thanks
- **@Zannael** (`Zannael`): initial Pokémon Boundless Black 2 compatibility (`v1.0` & `v1.0.9`), growable 1 MB flash save persistence for ROM hacks, Switch compositor overlay fixes (`DrawCrisp` / empty overlay texture dimensions) and adaptive 3D interpolation backoff on Switch.
- **@mamesj** ([mamesj/fulldex](https://github.com/mamesj/fulldex)) & **Tripp Lyons** (`PR #320` HG/SS widescreen transitions): multi-game Switch foundation, layouts, regional tables, GBA Gameplay options and QoL shortcuts.
- **@lidor30** ([PokeDaisy](https://github.com/lidor30/pokedaisy) by Lidor Itzhari, `GPL-3.0`): dynamic GBA/GBC `WIDE` widescreen rebuild, Rewind, Field HUD, Quick Menu, Boundless Black 2 v1.1.0 build signatures and the live Companion across GB, GBC, GBA and DS.


## v1.3.0-beta.10 — Boundless Black 2 v1.1.0 & 60 FPS Switch Launcher

- **Boundless Black 2 v1.1.0 (EN & ES) support**: registered the v1.1.0 ARM9 signature (`CRC32 0x33D61749`, offset `0x1D176000`) in `common/rom_identity.h` so both English and Spanish v1.1.0 builds launch cleanly with isolated 1 MB flash saves.
- **60 FPS Switch Launcher & Settings optimization**: eliminated per-pixel `/ 255` integer divisions and inner scanline loops in `Canvas`, cached the static launcher backdrop, chrome, hero showcase card and carousel card sprites across frames, and staged framebuffer ARGB→RGBA conversion through L1 cache for burst copies.


## v1.3.0-beta.9 — Switch Linker Fix, Dark Companion Palette & Credits Update

- **Switch GBA Slot 2 linker fix (`Host::GbaSaveDirty`)**: implemented `Host::GbaSaveDirty` in `frontend/main.cpp` so Nintendo Switch (`ssrecomp.elf`) links cleanly and flushes GBA Slot 2 saves when modified by DS games.
- **Dark crimson/charcoal Companion default & localized Repel wear-off reminder**: matched PokeDaisy Companion's default palette (`darkMode`, `CHERRY` crimson/charcoal) to NoSplitNX's UI across DS and GBA, and added a localized `"REPEL WORE OFF"` overworld toast on both DS and GBA/GBC when active Repel expires.
- **Updated README credits & cleaned residual mentions**: credited **Zannael** (Boundless Black 2 & Switch stability) and **Tripp Lyons** (`PR #320` HG/SS transitions), updated the FullDex link to `mamesj/fulldex`, and removed residual `Walkthrough Guide` references.


## v1.3.0-beta.8 — FullDex 1.9.2 Sync, Switch Folder Layout, QoL & Visual/Audio Upgrades

- **Clean Switch folder hierarchy & ZIP ROM scanning**: organise Switch runtime files neatly inside `/switch/nosplitnx/` (`roms`, `saves`, `states`, `backups`, `cheats`, `icons`, `config` and `logs`) with automatic migration of legacy saves, states, backups, cheats, icons and settings at launch; scan 1-level subfolders inside `roms/` and unpack `.nds`/`.gba`/`.gb`/`.gbc` ROMs from `.zip` archives once.
- **Screen Layout, Large Screen & Battle Layout on Switch**: use merged, split or stacked layouts or automatically switch layouts during battles while keeping widescreen everywhere else, plus persistent DS overworld zoom (`1.1x–1.5x, 2x`) and Gen 5 **Battle Zoom**.
- **Fast Forward Music, Audio & Switch stability**: add **Fast Forward Music** (`Steady` vs `Sped Up`), **Music Through Jingles**, **Game Clock** shifts, **Speed Up Waits**, `ThreadRelease` background thread safety on Switch, dynamic 3D interpolation backoff under sustained slowdown, and updated updater version checks.
- **DS/GBA QoL, Memory Link, Slot 2 & ROM hacks**: add **GBA Slot 2** (Pal Park / dual-slot encounters), **Memory Link** for Black 2 / White 2, **SELECT + L / R** state shortcuts, **Undo Last Load**, **Retry Last Battle**, **Undo Turn**, and OFF-by-default gameplay modifiers (**HMs Without Teaching / No HMs**, **Exp All / Exp Share**, **Perfect IVs**, **No EVs**, **Level Cap**).
- **Boundless Black 2, Gen 4/5 & GBA visual/save fixes**: recognise Boundless Black 2 v1.0 / v1.0.9 cleanly with isolated 1 MB flash saves and growable ROM-hack flash saves, fix Pokéstar Studios / Gen 5 / Boundless intro visuals and crisp overlay invalidation (`gpucompose.h`), add Monomyth 1.0 widescreen support, and complete 7-language UI translations.

## v1.3.0-beta.7 — Switch-First Cleanup, Standalone Companion & GBA Fast Forward

- **Switch-first codebase & removal of non-Switch platforms**: deleted legacy Android, Windows, AppImage and virtual touch overlay headers (`android.h`, `touch.h`, `touchlayout.h`), leaving a lean codebase focused on Nintendo Switch and POSIX CI verification.
- **Removed Walkthrough Guide, Portable PC & Flash**: deleted the Walkthrough Guide (`GUIDE` tab and 18k+ lines of static guide tables), remote Portable PC box access and field Flash helpers across DS, GBA and GB/GBC.
- **Standalone Field HUD, Quick Menu (`L3`) & ROM-hack map gating**: streamlined the Field HUD into a clean minimalist bar (`Party + Minimap + Owned Item`), limited `L3` Quick Menu to owned in-bag items (`Repel`, `Bike`), `3D Flight / Land`, `Field HUD` and `Companion`, and automatically hid the Map tab and empty minimap box on ROM hacks without valid region map art or player coordinates.
- **Complete 7-language translations & DS Battle Strip badges**: synced the launcher language directly into GBA and PokeDaisy (`EN, FR, DE, IT, ES, BR, PT`), translated all Quick Menu actions and field toasts, and localized DS Battle Strip type badges (`AGUA`, `FUEGO`, `PLANTA`, `ELÉCTR`, `HADA`, etc.) with complete glyph coverage.
- **GBA Fast Forward performance on Nintendo Switch**: eliminated the `run * speed` catch-up spiral, added a `13.5 ms` frame budget per presented frame, and skipped audio resampling (when `ff_mute=1`), `frame240` copies, rewind snapshots and PokeDaisy RAM reads on hidden fast-forward frames.


## v1.3.0-beta.6 — Modern Pause Drawer, Launcher Redesign & Original Branding

- **Floating Pause Menu (`+`) side drawer**: redesigned the in-game pause menu on standard screens as a translucent left-hand drawer that keeps the live game visible beside a smooth horizontal fade, complete with vector icons per option, real ON/OFF switches, a tactile volume slider bar, 60 fps animated selection highlights, and an integrated footer for notes and button hints.
- **Graphite charcoal & crimson-red Launcher overhaul**: introduced a neutral graphite-charcoal and crimson-red palette across both menus and the launcher, a unified single-row top bar on widescreen displays, a cleaner showcase hero card that features cover art when available, full-bleed cover cards with bottom title gradients, and separated **DS**, **GBA**, and **GB/C** tabs.
- **Original branding & neutral platform labels**: replaced third-party console icons, Poké Ball motifs and full brand strings across the top emblem, geometric background rings, guide icon, cart labels and category tabs with an original minimalist 16:9 fused-screen NoSplitNX mark and concise technical platform labels (`DS`, `GBA`, `GB/C`).


## v1.3.0-beta.5 — Codebase Cleanup & Simplified DS Battle Styles

- **Simplified DS Battle Buttons (`Settings → Graphics`)**: removed legacy **Corner**, **Panel**, legacy **Rounded** and **Sun and Moon** button variants, leaving two clear options — **Modern** (live PokeDaisy Battle Strip, default) and **Strip / Standard** (authentic DS touch-screen plates).
- **Removed unused Companion & libretro modules**: dropped dead **Save Editor**, **PC Boxes**, **Nuzlocke Tracker**, **States**, **Randomizer matcher**, GBA **Battle Touch Controls**, redundant `pd_ui_settings` menus and unused GBA co-op / cheat / TM helpers, keeping **Walkthrough Guide**, **RetroAchievements**, **ROM Music**, **HOME Forwarders**, **Free Flight 3D** and the **Updater** intact.
- **Removed unused mobile virtual touchpad code**: dropped Android/iOS phone-only touchpad overlays (`touchpad.h`, `SSR_PHONE` / `GBAW_PHONE` conditionals) while keeping desktop and Nintendo Switch touch behaviour unchanged.


## v1.3.0-beta.4 — Clean UI, Settings & Quick Menu Unification

- **Removed the duplicate `⚙` Settings tab from Companion (`ZL`) on DS, GBA & GB/GBC**: `ZL` now contains purely gameplay companion tools (**Party**, **Bag**, **Map**, **Guide**, **Pokédex**, and live **Battle Info / Suggestions**), while every display, HUD, audio, gameplay and control setting lives in one place inside NoSplitNX's `+` Pause Menu.
- **Unified Pause Menu (`+`) structure across DS, GBA & GB/GBC**: added a matching **Gameplay** page (`+ → Settings → Gameplay`) on DS for **Wild Encounters**, **Auto-Run** and **Other Version Pokémon**, keeping **Field HUD** in **Settings → Graphics** across every console.
- **Focused Quick Menu (`L3`) on Pokémon field actions only**: removed redundant **Save State**, **Load State** and **Fast Forward** tiles from the `L3` radial wheel (already in `+` and controller hotkeys), keeping only **Repel**, **Portable PC**, **Fly / Free Flight**, **Bike**, **Flash**, **Wild Encounters**, **Field HUD** and **Companion**.
- **Eliminated dual GBA wild-encounter patching**: wired the `L3` **Wild Encounters** toggle directly to NoSplitNX's `wild_encounters` setting (`0% / 100%`) so Quick Menu and **Settings → Gameplay** stay in sync without conflicting RAM patches.
- **Native naming polish**: renamed the `POKEDAISY` battle buttons style to **Modern** (`CORNER / STRIP / PANEL / STANDARD / SUN AND MOON / MODERN`, backwards-compatible with existing config files).


## v1.3.0-beta.3 — Switch 2D Compositor Fix, Widescreen DS Battle Strip, Regional DS Companion & Menu Cleanup

- **Switch 2D menu & sprite visual fixes (`gpucompose.h`, `GPU2D_Soft.cpp`)**: fixed `DrawCrisp` sub-rectangle texture uploads on Nintendo Switch's `opengles2` SDL renderer by uploading full-width `el.sw` textures while keeping the fast 64-bit word scan (fixing horizontal wrapping in the Pokédex, vertical stretching on the Trainer Card, diagonal cutouts in the Bag, and overworld bridge streaks), cleared skipped transparent pixels to `0` so background colours never bleed under `Sharp` filtering, and fixed `LineCache`'s `emptyObj == objEmptyNow` check in `DrawScanline` so bobbing/moving party and menu sprites never serve stale empty scanlines.
- **Unified widescreen & localized PokeDaisy DS Battle Strip**: synced `bw1.battleButtons` with `cfg.battleButtons` (`POKEDAISY = 5`) and hid NoSplitNX's underlying Gen 4/Gen 5 bottom-screen strip and top-screen prompt band whenever PokeDaisy's Battle Strip is active (eliminating overlapping double battle strips), widened PokeDaisy's DS Battle Strip to span the full 16:9 bottom edge at 1:1 square stage proportions, localized the battle prompt (`"¿Qué debería hacer X?"`) and action plates (`LUCHA / MOCHILA / POKéMON / HUIR`), and restored Gen 5's native translucent dialogue bar for standalone battle narration frames.
- **Regional DS Companion save support (`WAITING FOR SAVE DATA` fix)**: wired all 28 regional Gen 4 / Gen 5 builds from `pk_nds_ports_gen.h` (including Spanish `IRBS`, `IRAS`, `IRES`, `IRDS`, `IPKS`, `IPGS`, `CPUS` plus French, German, Italian, Japanese, Korean and European builds) into `ds_select_port_by_code` and `ds_read_companion`, so non-US DS ROMs read their exact `saveControl`/`saveDataPtr` and `gameSystem`/`fieldSystemPtr` RAM addresses in the PokeDaisy Companion.
- **Nintendo Switch PokeDaisy settings save fix (`Could not save settings` fix)**: stubbed `fsync` to `0` and unlinked the destination file before `rename` on Nintendo Switch (`__SWITCH__`) in `pd_fs.h` and `pd_settings.c`, and fixed the doubled `/pokedaisy-ds/pokedaisy-ds` settings directory path in `PdDs::Bridge::Load`.
- **Pause Menu (`+`) and Companion (`⚙`) menu deduplication**: removed duplicate/dead libretro display, layout and button-binding rows from the DS and GBA/GB Companion's `⚙` Settings tab, removed the redundant `QUICK MENU` entry from the `+` Pause Menu root (`L3` opens it directly in-game), moved **Field HUD** under **Settings → Graphics**, and moved **Auto-Run** and **Rewind** under **Settings → Gameplay** (or **Settings** on DS).


## v1.3.0-beta.2 — FullDex 1.7 GBA Gameplay, Day/Night, Following Pokémon & DS Fixes

- **GBA Gameplay options (`Settings → Gameplay`)**: ported FullDex 1.7's ROM-independent GBA Gameplay toggles — **Instant Text**, **Reusable TMs**, **Run Indoors**, **Wild Encounters** (`Normal / 75% / 50% / 25% / Off`), **Shiny Odds** (up to `1 in 128`), and separate **Battle**, **Text**, **Bike** and **Surf** speeds without fast forward.
- **GBA Day and Night & Following Pokémon (`Settings → Graphics`)**: added clock-driven outdoor dawn/day/dusk/night tinting (`pk_tint_set` + `pk_field_map_type`) and **Following Pokémon** (`HgssFollow::Source`, reading walking sprites on demand from your own HeartGold or SoulSilver ROM in `roms/` and rendering via `pk_wide.c` + PokeDaisy's party reader).
- **New GBA widescreen patches & ROM hack fixes**: added official widescreen patches for **Pokémon Emerald Imperium 1.3.1** and **Pokémon Monomyth 1.2** (plus updated neighbour-map borders for Monomyth 1.1 & 1.2), and ported FullDex's `.xdelta` GBA-size detection (`IsGbaSizedVcdiff`) so nameless GBA `.xdelta` patches no longer appear duplicated as DS hacks.
- **DS HeartGold/SoulSilver screens, fast-forward mute & updater robustness**: kept both screens side by side for HG/SS **Move Relearner / Move Tutors** (`OVY_68`), **Safari Zone Area Customizer** (`OVY_108`) and **Mom's Savings** (`OVY_29`), silenced brief fast-forward direction taps when **Fast Forward Sound** is off (`ffTapSlow`), and added cross-drive copy+remove fallback (`MoveAcross`) to `Updater::SwapIn`.
- **Switch build linker fix**: replaced the leftover libretro `pd_lr_read_memory` call in `pd_flight_area.c` with direct `mCore::busRead8` reads so `ssrecomp.elf` links cleanly on Nintendo Switch.


## v1.3.0-beta.1 — PokeDaisy Companion, GB/GBC Widescreen, Rewind & Beta Channel

- **Game Boy & Game Boy Color support with real widescreen (`pk_wide_gb`) and Rewind**: enabled mGBA's GB/GBC core inside the built-in player, added `.gb`/`.gbc` scanning across `roms/`, `roms/gb/` and `roms/gbc/` with a dedicated **GB/GBC** launcher tab, cartridge art and Libretro box-art downloads, integrated PokeDaisy's true widescreen GB/GBC renderer (supporting Red, Blue, Yellow, Gold, Silver, Crystal, Crystal Legacy, Crystal Clear, Polished Crystal and more), updated GBA dynamic widescreen (`pk_wide`) with `PK_WIDE_FAMILY_EX32` (Epsilon Emerald) and R.O.W.E. v2.1.9.1 support, and added ring-buffered **Rewind** (`SELECT + ZL` or via the pause menu).
- **PokeDaisy Companion, Field HUD, Quick Menu & QoL for GB, GBC and GBA**: integrated PokeDaisy's full in-game UI — Field HUD (enabled by default), live Companion (Pokédex, Party, Bag, World Map, Walkthrough Guide and Battle Info/Suggestions with interactive touch battle controls via `pd_binput`), radial Quick Menu (Portable PC, Fly, Free Flight / Land with customisable vehicles, Repel, Bike, Flash, Wild Encounters toggle, Auto-Run, Fast Forward and Save/Load State), touch and controller navigation (`L3` for Quick Menu, `ZL` for Companion, plus Pause Menu entries), and automatic UI language sync.
- **PokeDaisy Companion, 16:9 Field HUD, Battle Strip & Quick Menu for Nintendo DS**: integrated PokeDaisy's full Gen 4 and Gen 5 in-game UI directly over melonDS's MainRAM for Platinum, Diamond, Pearl, HeartGold, SoulSilver, Black, White, Black 2 and White 2 — full-width 16:9 Field HUD with live minimap, cartridge Poké Ball/item icons and game palettes, PokeDaisy's **Battle Strip** as the default **Battle Buttons** style (with classic styles still available under **Settings → Graphics**), Quick Menu (`L3`), live Companion (`ZL`), Wild Encounters toggle and Auto-Run, keeping NoSplitNX's Launcher, Pause Menu (`+`), deko3D widescreen and 60 fps interpolation intact.
- **Beta update channel (`Update Channel: Stable / Beta`)**: added an **Update Channel** option under **Settings → Help** (`update_channel=stable|beta` in `settings.cfg`, defaulting to `Stable`); beta pre-releases ship as isolated `nosplitnx-switch-beta.zip` packages so older stable installs (`v1.2.6` and earlier) never receive betas by mistake, while consoles set to `Beta` automatically update across pre-releases and seamlessly back onto the next stable release.
- **Translations & attribution**: added 7-language UI translations for GB/GBC, Companion, Quick Menu, Field HUD, Auto-Run, Rewind, Wild Encounters and Update Channel, and bundled `NOTICE-PokeDaisy.txt` (`GPL-3.0`, based on PokeDaisy by Lidor Itzhari) into Switch release archives.


## v1.2.6 — Switch Performance Fix, Language Polish & Gen 5 Battle UI

- **Switch performance regression fix (DS compositor & SD logging)**: rewrote crisp 2D text compositing (`DrawCrisp`) to hash and upload only 2D background pixels in their tight bounding rectangle, skip empty masked overworld frames before texture upload and FBO scaling, gate the SoulSilver single-screen 4 MB RAM probe to SoulSilver ROMs, and avoid per-vblank SD-card log spam (`_IOFBF` buffering and gated `[60fps]` / `[widegpu]` profiling).
- **Launcher language consistency & Spanish translation polish**: synced `list_lang` cleanly across launcher, DS and GBA settings (removing stale legacy `language=` keys), refreshed group previews live when switching languages, improved Spanish/European title and sentence casing (keeping connecting words and filenames/URLs natural), updated the Switch background path to `/switch/nosplitnx/`, and added missing translations for cover downloads, cheat counts, Switch startup messages and GBA ROM hack toasts while unifying Spanish terminology.
- **Trimmed Switch `.nro` & dead code cleanup**: disabled the unused desktop OpenGL 3.3 3D renderer (`SSR_GPU3D`) and deko3D bring-up probe (`SSR_DEKO_PROBE`) by default on Switch (which renders 3D natively via deko3D), and removed dead Switch clock-boost code (`SetFastForwardBoost`, `cpuBoost`) and obsolete launcher stubs.
- **Pokémon Black & White battle buttons & classic white Gen 5 dialogue box**: replaced Black & White's raw Poké Ball lens and mismatched slanted octagon crops in the battle strip with clean, uniformly proportioned rounded buttons (crimson FIGHT! with keyed crisp lettering plus gold/blue/green accented BAG, RUN and POKÉMON plates with live press brightness), and rendered Gen 5 battle message boxes (prompts, attack/status messages and Yes/No choices) as a classic double-framed white Pokémon dialogue box with dark ink and soft drop shadow instead of the translucent dark bar.


## v1.2.5 — GBA Dynamic Widescreen, Auto Save State & DS Fixes

- **GBA dynamic widescreen, Zoom & Look-Around (PokeDaisy WIDE)**: integrated PokeDaisy's `WIDE` dynamic overworld/battle/menu rebuild and smooth camera into the built-in GBA player (`PK_WIDE_NO_GUARD`), giving dozens of decomp/expansion GBA ROM hacks without static patches — including *Pokémon SoulGold v1.2.1*, *Heart & Soul*, *Lazarus*, *Seaglass*, *Odyssey*, *Gaia* and *Recharged Yellow* — dynamic 1x widescreen across 16:9 and 16:10 views alongside right-stick-click **Zoom and Look Around** and **Auto Zoom In**.
- **GBA ROM hack identity & touch pause swipe**: ensured FireRed-engine hacks only use Radical Red / Unbound / Monomyth branding when their SHA-1 or filename matches, added vertical touch-drag scrolling without accidental taps on the GBA pause menu, and switched `gba.wideExtra` cleanly by aspect/game.
- **Atomic save states & Auto Save State**: save states in both DS (`StateSlots::Save`) and GBA (`GbaStateFile::Save`) now write through `.pending` and preserve `.previous` backups on failure; added **Auto Save State** (1-minute interval, background, exit) and **Resume on Start** keyed per ROM identity (using fast sampled DS ROM CRCs on Switch) while keeping in-game saves untouched.
- **DS fixes & controls**: kept 2D message boxes and menus crisp at uneven scales (`#183`), locked fast-forward to even multipliers in 30 fps 3D scenes to avoid frame judder (`#178`), kept full-size unlisted DS dumps treated as their own game rather than hacks (`ds-v5`), added a remappable **Reset Game** shortcut (`CONTROLS`), kept physical R3 zoom working even when **Swap Screens** is remapped (`#206`), and returned short translated status results from Switch **HOME Menu Icons** (`#170`).
- **Unified GBA pause menu**: GBA games now render their pause menu, volume slider, button badges, FPS pill and toasts with the exact same native-resolution frosted glass UI, fonts and active colour theme as DS games (grouping **Graphics**, **Sound**, **Controls** and **RetroAchievements** cleanly under **Settings**), with updated 7-language translations for all GBA options.
- **NoSplitNX launcher emblem**: replaced the stacked two-screen DS logo across the launcher header bar, Settings header bar and Pause Menu title bar with the unified single-widescreen Joy-Con + Poké Ball NoSplitNX emblem.


## v1.2.4 — New App Icon & README

- **New app icon and README**: a new NoSplitNX icon in the Homebrew Menu (two DS screens becoming one widescreen picture between Joy-Con colours), and a README rewritten around what NoSplitNX is today.


## v1.2.3 — HG/SS Battles, GBA Fixes, Achievements Banner & Online Covers

- **HeartGold & SoulSilver battles (Mega Evolution & Yes/No prompts)**: recognised HG-Engine's Mega Evolution button in white-background indoor/Gym battles (and during press flash), and laid out battle Yes/No questions (including *"Will you switch your Pokémon?"*) as clean rounded buttons in the bottom band beside the message box without covering battle HUD elements.
- **GBA *Generation 3 Evolved v1.0.22*, widescreen hook tolerance & localised Slate pause menu**: added the official `gen3evolved` widescreen patch, allowed binary GBA ROM hacks with untouched free space and ≥85% matching entry prologues (`>= 20` calls) with valid Thumb jump hooks to use sibling widescreen patches safely, synced the launcher's selected UI language into embedded GBA menus (`language` + `ApplyUiLanguage`), and styled the embedded GBA pause overlay with rounded slate cards matching the launcher.
- **RetroAchievements unlock celebration banner**: added a slide-up glass achievement card with trophy badge, title, points and rarity (plus a **Game Mastered** banner when completing a set), configurable between **Modern** and **Classic** under **RetroAchievements -> Unlock Banner**.
- **Online cover downloader (`Download Covers`)**: added an online box-art fetcher in Switch **Game List** settings using keyless Libretro Thumbnails for standard DS/GBA games and optional **SteamGridDB API v2** (`sgdb_api_key.txt` / `sgdb_api_key=`) for ROM hack covers, saving PNG/JPG artwork directly into `icons/`.


## v1.2.2 — Gen 5 Authentic Battle Strip & GBA ROM Hack Fixes

- **Gen 5 authentic battle strip with Poké Ball party bars and full actions**: restored trainer Poké Ball rows under both HP boxes, hexagonal move and target buttons without the background Poké Ball, side-by-side **Shift**, rotation and **Back** buttons, double/triple partner icons on **Fight**, animated cursor brackets and edge-to-edge prompt resizing inside the default **Strip** battle menu for Pokémon Black, White, Black 2 and White 2.
- **GBA & DS ROM hack fixes (widescreen, pause menu, artwork, HOME Menu forwarders & launcher music)**:
  - Allowed GBA ROM hacks with custom header codes or relocated free space to automatically use any compatible widescreen patch whose hooks and free region are intact, while preserving each hack's own title.
  - Defaulted **Start Button** in embedded/Switch GBA games to **Pause Menu** (synced with launcher settings) so `+` opens the pause and game-list menu consistently (`+` and `-` together press GBA Start).
  - Fixed custom artwork lookup for `.ips`/`.ups`/`.bps`/`.xdelta` hacks across `icons/` and ROM folders, and prevented hacks from overwriting their custom icon or DS banner icon with vanilla box art.
  - Included DS and GBA ROM hacks when installing Nintendo Switch **HOME Menu Icons** with unique `--game` launch arguments, generating crisp cartridge-tile fallback icons for GBA ROMs without custom covers.
  - Fixed GBA launcher music previews mixing tracks or dropping channels across large `>512 KB` ROM jumps by keeping full ROM offsets available, isolating unused track state, and validating MP2K track jumps and voices.


## v1.2.1 — Authentic Co-Sized Gen 5 Battle Buttons

- **Authentic Gen 5 battle buttons with mutual tray co-sizing**: restored authentic DS game command and move plates (`BattleStripClassic` in Black/White and `Gen5Strip::Black2Authentic` in Black 2/White 2) as the default **Strip** battle button style, mutually co-sized edge-to-edge with the left battle prompt (`AdaptGen5BattlePrompt`) while preserving transition layer checks and fade-to-Party/Bag continuity (keeping the optional flat **Standard** and **Sun and Moon** styles available under **Battle Buttons**).


## v1.2.0 — GBA Player & GBA ROM Hack Support

- **GBA & GBA ROM hack support on Nintendo Switch**: built the patched mGBA widescreen player (`gba/`) into `nosplitnx.nro` alongside `.ips`, `.ups`, `.bps` and `.xdelta` patcher support (`frontend/romhacks.h`); allowed any valid GBA ROM or ROM hack regardless of internal header title or game code with isolated per-hack saves; added widescreen patches for French, German, Spanish, Italian and Japanese Emerald/FireRed/LeafGreen as well as Radical Red, Unbound, Emerald Legacy, Inclement Emerald and Monomyth; and added `PatchCantTry` compatibility checks so hacks that move game functions or reuse free space safely fall back to 3:2 / 4:3 without freezing.


## v1.1.0 — Overworld Zoom, Sun & Moon Battle Buttons & Visual Polish

- **Overworld Zoom & Look Around (DS)**: added configurable camera zoom steps (`1x`, `1.5x`, `2x` on Right Stick click or `C`) and smooth camera panning (Right Stick or `I`/`J`/`K`/`L`), with **Zoom and Look Around** and **Auto Zoom In** toggles in **Settings -> Graphics** so dialogues, menus and battles automatically bring the view back close.
- **Battle button styles & Gen 5 battle polish**: added rounded Gen 5 command/move strips and the **Sun and Moon** battle button style (with localised button labels) across both Gen 4 and Gen 5 under **Battle Buttons**, kept battle HP boxes anchored across move-choice and Bag/Party fades, added HG-Engine Mega Evolution button support, and preserved edge-to-edge prompt/button co-sizing on **Corner**, **Panel** and **Classic** styles.
- **Sharp scaling, HG/SS, Sinnoh Underground & minigames**: added crisp uneven-scale sharp bilinear filtering when **Smooth Scaling** is off to eliminate 720p Switch handheld pixel shimmer, widened Sinnoh Underground exploration with an inset radar map, fixed HeartGold and SoulSilver straight overworld dialogue windows, centred `FIGHT`, Running Shoes and the X menu heading, added Trainer Card badges in widescreen, kept catching `YES`/`NO` buttons beside caught Pokémon, fixed trainer Poké Ball stretching, cleaned Black 2 / White 2 title-menu edges, and adapted Poffin cooking, Contest dressing up and Pokémon Musical dressing up scenes.
- **Input, fast forward & stability**: kept fast forward uninterrupted while walking in DS overworlds, prevented menu-closing buttons from passing through to the game, added clear corrupt-state, unreadable-save and RetroAchievements device-clock checks (`CHECK THE CLOCK`), and enlarged Gen 5 overworld depth-chunk headroom when zoom is active.


## v1.0.0 — Switch Horizon Performance, Edge-to-Edge Battle Tray & Clean Map Transitions

- **Horizon OS / Nintendo Switch performance optimisations**: split the corner FPS/fast-forward pill into a small cached HUD texture and cached pause menus, toasts and cursors by content signature so unchanged frames skip CPU glass/shadow rasterisation and `3.7 MB` GPU uploads; removed a duplicate full-screen render clear, reused scanline redraw buffers, replaced per-pixel square roots in the touch cursor, skipped redundant `49,152`-pixel signature scans on animating widescreen frames, specialised opaque layer masking in the GPU compositor, and stepped adaptive Deko3D resolution cleanly across integer 16:9 tiers (`720p`/`576p`/`540p`/`432p`/`360p`) under compositor or CPU pressure.
- **Gen 5 battle tray mutual resizing**: co-sized the bottom battle prompt box and right-hand command/move/target buttons so they meet edge-to-edge across the tray with a consistent gutter, seamlessly extending the prompt background column without stretching glyphs.
- **Map & screen transition fixes**: tightened Pokemon Black's bottom-arrow strip detection with 2D layer-flag and full-width uniformity checks so bright 3D overworld terrain/water never punches a bottom cutout, cleared held app/menu state on fade-to-black transitions, and stripped stale synthetic cards and borders when a single screen blanks out first.
- **Release automation**: publish non-hyphenated release tags such as `v1.0.0` as stable GitHub releases.


## v1.0.0-beta.11 — Switch ROM Music, Gen 5 Battle Bar & Menu Polish

- **Game list music on Switch**: fixed silent launcher previews and flat visualiser bars by using native Switch audio output before emulation starts, raising DS sound-archive limits (>512 wave entries, larger tables and nested calls), adding raw ROM scanning when file tables miss, and automatically skipping silent control tracks.
- **Gen 5 battle command bar & menu transitions**: moved the bottom battle prompt into a left-aligned framed box across a full-width dark tray (matching HeartGold so translated prompts sit clear of the battle buttons), cleared lingering Bag stripes and empty card borders during fade-to-black transitions, and ensured the save screen cleanly hides the cut-off top-screen arrow strip on Spanish Black.
- **Overlay and pause menus**: wrapped long translated footer hints cleanly inside the menu frame (fixing overflow in **Controls**), added footer navigation hints to **Search** and **Database Info**, and kept outer vertical margins on tall cheat lists so overlays no longer touch the top and bottom screen edges.


## v1.0.0-beta.10 — ROM Audio Quality, Softer UI Palette, Streamlined Pause Menu & Clean Updates

- **Game list soundtrack quality**: fixed GBA MP2K gate-time decoding, fixed-frequency PCM samples, 4-bit CGB wave RAM playback, hardware square/ADSR curves and MEMACC commands, fixed DS SDAT open-track reallocation glitches, noise pitching, sustain-127 envelopes and loop drift, added live volume/panning updates and a stereo DC blocker, and increased Switch audio queue headroom so previews play smoothly without crackles or dropouts.
- **Softer, unified launcher and menu palette**: balanced theme accents and game tints so they blend naturally instead of clashing across tiles, softened DS/GBA cartridge cards to share one cohesive dark-glass surface, replaced stacked selection rings with a single refined focus border, and matched pause-menu and settings highlights cleanly to the active theme colour.
- **Streamlined pause menu**: simplified the top-level pause menu and organised video/display and sound options cleanly into **Settings -> Graphics** and **Settings -> Sound** (alongside **Controls**, **Save backups** and **RetroAchievements**).
- **Clean updates**: removed leftover `update/`, `update/previous/`, `update/installed.txt` and `last-game.txt` files after updating (keeping update and last-game state inside `settings.cfg` and cleaning up older leftovers on startup).


## v1.0.0-beta.9 — ROM Soundtrack Preview, Launcher Redesign & Switch Performance

- **Game list soundtrack preview & live visualiser**: hovering over a DS (`.nds`) or GBA (`.gba`) Pokémon ROM in the launcher now synthesises and previews background music directly from the selected ROM at runtime (respecting the **Volume** setting, with no built-in copyrighted audio) and drives the 9-band sound bars in the showcase banner live from the music.
- **Nintendo Switch performance optimisations**: reduced per-frame overhead on Switch at stock console clocks by eliminating per-tick hardware divides in sound mixing, skipping redundant sprite/object caches on sprite-free 2D scanlines, deduplicating unchanged Deko3D state binds in widescreen 3D draws, replacing `/ 255` pixel divides and single-byte flag hashing in the GPU compositor, and sleeping cleanly on frame handover instead of 500 us timed polling.
- **Game list, settings and updater**: fixed vertical gradients fading to black/transparent, added per-game accent colours across the background mesh, showcase banner, active tab, selection halo and cartridges, removed the redundant `Widescreen` pill from the launcher top bar, fixed cartridge badge/save-dot overlap and UTF-8 title truncation, added top-header **Settings** and **Back** pill shortcuts, replaced `< Value >` arrows in Settings with action buttons, toggle switches and a choice selector popup for multi-option settings, added Switch touchscreen tap, swipe-to-scroll carousel and settings scrolling without accidental taps, and added a crisp frosted-glass modal overlay (with single-layer dimming) so updates and Home Menu icon installation stay clearly in front.
- **Languages**: fixed accented characters (`àèìòùâêîôûäëïöüçßŒœ`), prevented lowercase `i`/`j` dot collisions under accents, fixed clipped `m` and `W` letter spacing, fixed the pause-menu cheats counter (`1 active` / `N active`), switched overlay hints/notes to natural sentence casing, and completed/refined translations across Spanish, Italian, French, German, Japanese and Korean.
- **Nintendo Switch fast forward (experimental)**: added an **Experimental** fast-forward option in **Settings -> Graphics** (off by default; never alters console clocks) that temporarily switches widescreen 3D to standard DS resolution while fast forwarding so speed stays steady outdoors without surging.


## v1.0.0-beta.8 — Switch fast forward turned off

- **Nintendo Switch**: fast forward is turned off (it did not hold 2x there). The program no longer changes the console's processor or memory clocks at any time, and the fast-forward options are gone from the Switch's pause menu.


## v1.0.0-beta.7 — Switch Fast-Forward Fixes & 3DS Tab Removed

- **Launcher**: removed the 3DS tab and the "Pokémon Omega Ruby – coming soon" tile; the list now has ALL, DS and GBA.
- **Nintendo Switch Fast-Forward Stability, Sharpness & 2x+ Speed**:
  - Fixed 3D widescreen flickering and graphical glitches during fast-forward caused by clearing `RawCurrent` before deferred `WideOnFlush` ran in `VCount215` (latches skipped flushes cleanly into `WidePendingRaw`).
  - Removed the `192p` Switch fast-forward resolution cap so **Lower detail on fast-forward** stays crisp at `360p`.
  - Restored automatic Switch CPU (`1785 MHz`) and memory (`1600 MHz`) boost strictly while fast-forwarding using transient single-session `clkrst` calls (avoiding persistent `pcv` handles and leaving GPU clocks untouched) and widened the adaptive Switch fast-forward batch selector to `2..6` frames for consistent `>= 2x` speedups.


## v1.0.0-beta.6 — Switch Fast-Forward Performance & Complete Menu Localisations

- **Nintendo Switch Fast-Forward Overhaul**:
  - **Adaptive batch pacing (`2x–5x` within 20–60 FPS)**: replaced the fixed `speed = 6` Switch fast-forward batch size (which pushed batches past 3 VSync refreshes down to ~15–20 FPS) with an adaptive batch selector calibrated from live shown/hidden frame timings so batches finish within `<= 3` 60 Hz refreshes.
  - **Eliminated duplicate GPU drawing & skipped redundant 3D work**: fast-forward now draws the widescreen GPU frame at most once per batch instead of twice, publishes the final hidden frame buffer via a lightweight publish-only path, defers `WideOnFlush` across skipped fast-forward VBlanks until the drawn frame, and skips 60 FPS frame interpolation while fast-forwarding.
  - **Lower world detail & synced audio in fast-forward**: capped Switch fast-forward widescreen height to `192` lines when **Lower detail on fast-forward** is enabled, and paced fast-forward audio pulls (`ffAudio.Pull`) using real elapsed batch time so multi-refresh batches stay gap-free.

- **Complete UI Localisations (Launcher, Settings & Pause Menu)**:
  - **Switch launcher & dock localisation**: localised the `All` tab, `No games found` notice, bottom bar fallback hints and status/update banners (`Checking...`, `Downloading...`, `Up to date`, `New version...`), unified `Random`, `Open`/`Change` dock labels in `SettingsPage::Draw`, and `: Coming soon` game labels across all supported languages.
  - **Spanish & multi-language fixes**: normalised `Tabs` (`Pestañas`) in Spanish and added missing translations across all six non-English language tables (`es`, `it`, `fr`, `de`, `ja`, `ko`) for `Random`, `On / Off`, the `NoSplitNX` update banner, and the `Audio, video and system options` pause-menu hint.


## v1.0.0-beta.5 — Upstream Improvements, Fast-Forward Refinement & Console UI Polish

- **Upstream Port & Emulation Refinements**:
  - **Fast-forward audio & input refinements**: ported upstream fast-forward audio queue pacing (preserving normal pitch and bounded lag across speed changes) along with clean press-edge handling and inactive guards.
  - **Widescreen edges, Gen 5 layout & Touch-only mini-games**: ported upstream wide edge-tiling fixes (preserving banners without repeating arrows/borders), single-screen Gen 5 layout refinements, auto-enabled touch cursor for touch-only mini-games (Ruins of Alph puzzle, Trainer Card signature), and right-stick touch cursor support.
  - **CI & Switch build coverage**: updated unit tests for fast-forward audio/button edge behaviour and wide edge tiling (`test_fast_forward_audio`, `test_fast_forward_button`, `test_wide_edges`).

- **Console UI & Readability Polish (Switch Lite 720p)**:
  - **Pixel-measured settings layout & sentence case**: replaced fixed-character estimate wrapping in `SettingsPage::Draw` with pixel-width wrapping (`WrapModern`), compact per-line heights (`descLineH` and clean `gapH` spacing between cards), natural sentence-case descriptions (`ToNiceSentence` preserving acronyms like `DS`, `GBA`, `3DS`, `GPU`, `FPS`, `3D`), rounded value pills, and a header item counter pill (`1 / N`).
  - **In-game pause menu & dock polish**: added rounded value pills to pause menu options (`< Off >`), rendered footer hints with `DrawButtonBadge` pills (`A Select`, `B Back`), and aligned launcher/settings dock badge heights cleanly (`ButtonBadgeWidth`).
  - **Updated documentation**: refreshed `README.md` with English Switch Lite 720p UI screenshots (`docs/screenshots/switch-*.png`), fast-forward `ZR` toggle documentation, and touch-cursor notes.


## v1.0.0-beta.4 — Switch Lite Handheld Scale, True 3x–6x Fast-Forward & Audio Polish

- **True 3x–6x Fast-Forward Overhaul on Nintendo Switch**:
  - **Raised fast-forward batch speed to 6x**: updated Switch fast-forward speed to `speed = 6`, allowing the hardware to emulate batches within 30 Hz VSync budgets for a genuine 3.0x to 4.0x+ speedup in outdoor overworld and battles instead of the previous 1.1x lock.
  - **Complete 3D geometry skip on hidden frames**: in `melonDS/src/GPU3D.cpp`, bypassed `std::stable_sort` on up to 2048 polygons, skipped `WideOnFlush` list helper thread sync, and bypassed `BuildInterpolatedFrame` on all hidden frames (`rc_frame_hidden && !capturing`), dropping hidden frame emulation cost down to ~2.5 ms.
  - **Eliminated direction debounce in battles and overworld**: removed the 250ms direction throttle during walking, battles, and exploration, restricting brief 120ms debounce strictly to vertical cursor lists (Bag, X-menu, Party) so fast-forward never drops to 1x while navigating.
  - **Audio fast-forward crackle and stutter elimination**: eliminated WSOLA time-stretching overhead and distortion on fast-forward audio batches, streaming downsampled audio cleanly without audio queue starvation, and removed abrupt `SDL_ClearQueuedAudio` calls to prevent popping on ZR press/release.

- **Switch Lite Handheld UI Scaling (5.5" 720p Native Typography)**:
  - **In-game pause menu scale-up**: enlarged item font size to `33px` (`itemFontH = 11 * scale`), row spacing to `51px` (`lineH = 17 * scale`), menu card width to `960px` (`boxW = 320 * scale`, occupying 75% of the screen width), header title font to `39px`, note font to `21px`, and hint font to `24px` for effortless legibility on the compact 5.5" Switch Lite screen.
  - **Launcher elements scale-up**: enlarged cartridge icons to `160x160` (`iconScale = 5`), cartridge width to `196px`, cartridge card titles to `27px`, category tabs to `45px` height with `18px` font, top showcase title to `33px`, and bottom dock buttons to `42px` with `17-18px` font.
  - **Settings page scale-up**: scaled option titles to `27px`, descriptions to `20px`, line height to `48px`, panel width to `1080px` (~84% screen width), and bottom dock buttons to `42px`.

- **Controller Toast & Spanish Localization Polish**:
  - **Suppressed redundant controller toast**: disabled `"MANDO CONECTADO"` / `"CONTROLLER CONNECTED"` toast on Nintendo Switch boot and handheld operation where integrated controls are permanently attached.
  - **Localized pause menu footer**: wired `UiLang::Tr("SELECT")`, `UiLang::Tr("BACK")`, `UiLang::Tr("CHANGE")`, `UiLang::Tr("OPEN")`, and `UiLang::Tr("ON / OFF")` directly into pause menu hints so they cleanly display `"A: Elegir   B: Volver"` in Spanish across all controller types.
  - **Spanish translation additions**: added proper translations for `"SELECT"` -> `"ELEGIR"`, `"WIDESCREEN"` -> `"PANORÁMICA"`, `"WIDESCREEN 3D"` -> `"3D PANORÁMICO"`, and `"CITRA CORE"` -> `"NÚCLEO CITRA"`.


## v1.0.0-beta.3 — Switch Lite Handheld UI Scaling & Fast-Forward True Speed Optimisation

- **Switch Lite Handheld UI Scaling & Legibility Overhaul (5.5" 720p Display)**:
  - **In-game pause menu scale-up**: enlarged item font size from `21px` to `27px` (`itemFontH = 9 * scale`), row spacing from `36px` to `45px` (`lineH = 15 * scale`), menu card width from `600px` to `780px` (`boxW = 260 * scale`, occupying ~61% of the screen), header title font from `24px` to `33px`, hint font to `21px`, and note font to `18px`, making text effortless to read on handheld Switch Lite screens.
  - **Settings menu full-resolution scaling**: eliminated the `ts = (s * 2 + 1) / 3` downsampling factor (`ts` is now full scale `s = 3`), scaling option titles to `24px`, values/descriptions to `18px`, line height to `42px`, and panel width to `1020px` (occupying ~80% of the display).
  - **Launcher UI elements scale-up**: increased category tabs height to `39px` with `16px` font, top showcase title to `27px`, cartridge card titles to `21-24px`, and bottom dock buttons to `36px` height with `16px` font.

- **Fast-Forward True Speed Optimisation (2.5x–4.0x Speedup)**:
  - **Overworld D-pad unthrottling**: bypassed the 250ms direction change throttle (`speed = 1`) when walking in the overworld (`inField`), ensuring holding ZR while moving with the D-pad maintains full fast-forward speed instead of dropping to 1.0x real-time speed.
  - **Raised fast-forward speed clamp on Switch**: updated the hardware target speed clamp from `std::clamp((int)(20.0 / ffFrameMs), 2, 3)` to `std::clamp((int)(33.3 / ffFrameMs), 2, 4)` (defaulting to 3x).
  - **Redundant 3D GPU draw elimination during fast-forward**:
    - Added `rc_wide_publish_only` flag in `melonDS/src/GPU.cpp` and `main.cpp`, allowing `GPU3D_Wide.cpp` on the last frame of a multi-frame batch (`i == emuSpeed - 1`) to publish the widescreen front buffer without starting another unneeded GPU draw.
    - Skipped `WideOnFlush` in `GPU3D::VBlank` on skipped frames, eliminating wasted `ListHelper` thread synchronization overhead.
    - Skipped redundant 256x192 DS 3D GPU passes in `WideGpuDSRenderer::RenderFrame` when intermediate frames are hidden, textures have not changed, and no screen capture is active.

- **Fast-Forward stability & crash resolution on Nintendo Switch**:
  - **Fixed crash on fast-forward release**: pre-allocated all `deko3D` render targets and slot buffers to full 720p capacity at startup in `Init`, eliminated dynamic `FreeTargets()` destruction of `DkMemBlock` on background worker threads, and restricted pitch-linear rendering strictly to `1280x720` (all reduced/adaptive resolutions render safely through `FinalImage` block-linear copy).
  - **Debounced resolution transitions**: added `wasFast` transition tracking in `main.cpp` `autoDetail` so releasing fast-forward resets frame statistics instead of falsely degrading resolution.
  - **Pipeline buffer race condition fix**: executed `nj.KeepLater()` before `emuThread.Kick()` when `emuSpeed > 1` in `ahead` mode, preventing the emulation thread on Core 0 from overwriting framebuffers mid-copy during multi-frame batches.
  - **Eliminated 3D line drain stall**: added `NeedsScanlineDrain()` (`false` for `WideGpuDSRenderer`), allowing Core 2 to emulate hidden fast-forward frames at full speed without stalling on line 0 waiting for the GPU.

- **Outdoor overworld performance & audio stutter fixes**:
  - **Identical 3D frame skip**: integrated `RenderFrameIdentical` check into `WideGpuDSRenderer::RenderFrame`, skipping redundant 3D scene rebuilds and GPU submit/fetch passes on duplicate 30 FPS overworld frames.
  - **Fast-forward low-resolution GPU rendering (`360p`)**: enabled `ffLowRes` during fast-forward for hardware rendering, cutting fragment shading and SDL texture upload overhead by 75% in heavy outdoor areas.
  - **Adaptive audio stretching in fast-forward**: kept `AudioQueueSlowdown` active when `speed > 1`, preventing SDL audio queue underruns and crackling music when outdoor frame times vary.

- **Nintendo 3DS / DSi / Wii U Plaza UI Redesign & Switch Layout Fixes**:
  - **Dynamic screen scaling**: carousel cards dynamically scale up to fill the 1280x720 screen without vast empty spaces (cards expand to `348x324` px when 1–3 games are installed).
  - **Physical molded cartridge cards**: 32x32 ROM icons (including Pokémon Black/White's native checkerboard icon) are framed inside authentic printed sticker frames with white/silver borders, colored console top bands (`NINTENDO DS`, `GAME BOY`, `NINTENDO 3DS`), molded plastic shells, and gold PCB contact teeth.
  - **Nintendo 3DS / DSi Upper Showcase Screen**: added stereo speaker grilles, 3D floating cartridge showcase, metadata badges, animated sound wave equalizer bars, and responsive `A: Jugar` prompt.
  - **Wii U / 3DS Plaza ambiance**: animated 3D translucent floating plaza cubes and glowing cyan 3DS corner selection brackets around focused cards.
  - **Header widget overlap fix**: removed legacy `[Y] AJUSTES` button in `switch_platform.cpp` that overlapped the top-right clock and battery widget.
  - **In-game pause menu polish**: restored `"NoSplitNX"` dual-screen header emblem and localized footer actions (`"A: Elegir   B: Volver"`).


## v1.0.0-beta.1 — Clean Baseline: Switch Fast-Forward Fix, Indoor Void, Weather Caching & Tico-Style Launcher

- **Fast-forward stability and 3D pipeline synchronisation on Nintendo Switch**:
  - Fixed a race condition in `ListHelper::Start` (`GPU3D_Wide.cpp`) where `Cur` and `Prev` polygon list pointers were updated outside the worker mutex while Core 1/2 was reading them.
  - Fixed texture corruption and crashes during fast-forward scene transitions when the 2048×2048 `WideGpuAtlas` filled up and reset (`at.Reset` now resynchronises `UploadedY`/`UploadedX` in `WideGpuDeko` and OpenGL backends).
  - Preserved the 1-frame 3D pipeline contract across fast-forward batches (`rc_wide_render_skip` on intermediate frames `i < emuSpeed - 2`), preventing `SoftRenderer` semaphore deadlocks and keeping `WideLinesNow` steady on `deko3D` hardware rendering so fast-forward never triggers mid-frame GPU render target reallocations.
  - Pre-allocated `WideGpuDeko::Target` slot memory to at least 720p capacity so zero-copy `melonDS::Wide.Front` buffers are never destroyed while read by the main thread.
  - Integrated `AudioFastForward` batch compression so sound effects stay in sync with fast-forward without accumulating audio lag.

- **Switch rendering fixes (weather uploads, indoor void, battle cursor) & multicore tuning**:
  - **Weather uploads**: unified left/right weather particle textures into a single `WeatherTex[0]` and added 64-bit FNV-1a signature caching (`weatherSig`, `edgeSig`, `narrowSig`, `fillSig`) in `GpuCompositor`, skipping redundant `SDL_UpdateTexture` uploads when 30 FPS weather sprites or 2D edge bars have not changed between 60 FPS display frames.
  - **Indoor void**: expanded `MergedFillWideHoles` room-end detection across the full widescreen canvas width and restored `isIndoorScene()` using `sc.narrow = true; sc.softBars = true;` while keeping `sc.wide` active, preventing stretched wall stripes and black void in indoor rooms without expiring `Wide.Owner` after 300 frames.
  - **Battle cursor**: immediately hides the right-stick touch crosshair (`cursorShownUntil = 0`) when pressing D-pad or face buttons during battle, and disables the SDL mouse cursor on Switch.
  - **Switch CPU & GPU scheduling**: balanced `ListHelper` onto Core 2 and `WideGpuSend` onto Core 1 during VBlank, limited SDL joystick polling to player 1 on Switch, and offloaded pause-menu backdrop dimming to `SDL_RenderFillRect` on the GPU.

- **Redesigned Tico / Horizon OS Launcher, Settings & Pause Menu (`NoSplitNX`)**:
  - **Glass Hero Showcase Banner**: full-width frosted glass header displaying the selected game title, colour-coded console badge (`Nintendo DS`, `Game Boy Advance`, `Nintendo 3DS`), serial code (`NTR-` / `AGB-`), save status pill (`Save Found` / `New Game`), and library counter (`1 / N`).
  - **Framed Emblem Game Cards**: redesigned carousel cards with recessed glass emblem wells, radial console glow, top-right save LED indicator, and frosted card footers showing each game's short title and serial code.
  - **Proportional antialiased typography & aligned controls**: rendered with supersampled antialiased font metrics, vertically centred clock/battery widget, and tactile controller button docks.
  - **Touch drag & swipe protection**: integrated `MenuDrag` so touch scrolling in the launcher or settings never accidentally triggers an option on finger release.


- **Nintendo Switch UI redesign & self-updater fix**: modern Horizon-inspired launcher, settings cards, and in-game pause menu with rounded cards, vertical gradients, soft shadows, status pills, non-overlapping header clock/mode badges, and colour-coded FPS/toast pills. Fixed the Nintendo Switch self-updater (`CHECK FOR UPDATES`) to support HTTPS on Horizon OS, pre-release beta tags, `SHA256SUMS.txt` verification, and clean `romfs` unmounting when replacing `nosplitnx.nro`.

- **Switch performance and dual-screen optimisation**: skip phantom 3D world rendering and multi-megabyte CPU frame copies while in 2D menus or dual-screen scenes (Bag, Party, Summary, Pokédex, spread layouts), clamp wide rendering to 720p maximum in handheld mode, and enable adaptive detail scaling by default on Switch.

- **ROM hack compatibility and save isolation**: ROM hacks with custom internal IDs or modified region codes (such as Blaze Black, Volt White, Renegade Platinum, or custom difficulty hacks) are supported with 3-letter prefix fallbacks and companion `.code` override files. Hack titles are preserved in the launcher and saves are automatically isolated to `<rom_stem>.sav`, preventing hack ROMs from clashing with or overwriting vanilla game saves.

- **Launcher save detection**: auto-detect existing saves matching the ROM's filename, base game title or fallback name when opening a game.

- **Nintendo Switch: GitHub Actions workflow** to build release packages, Homebrew Menu icon, and building without requiring a SoulSilver ROM.

- **Black 2 and White 2: battle questions keep their buttons** until you answer ("Will you
  switch your Pokémon?", "Use next Pokémon?"), in every language. The question stays full size
  with the battle, and both answers sit at the end of the message bar (Black and White too).
  (Thanks to ahrhamza, PR #35, and IamCarron, PR #70, for the other languages' addresses.)

- **Black, White, Black 2 and White 2: the Bag shows both screens side by side** once an
  item is chosen, as on the DS, so its messages are never covered and a TM's type, power,
  accuracy and PP are all visible. (Thanks to ahrhamza, PR #35.)

- **Fast forward: a quick tap moves a menu cursor once** (#73). The games repeat a held
  direction after a few frames, so at 4x a tap moved it two or three places. A direction's
  first quarter second now runs at normal speed; held longer, fast forward carries on.

- **Spanish Black, Black 2 and White 2 fully supported**, like Spanish White: any copy of the
  game works, not only the exact dump the beta profiles were made from. (Thanks to IamCarron, PR #71.)

- Diamond and Pearl in more languages (experimental, like English Diamond/Pearl): Diamond in German
  and Italian, Pearl in French, Spanish, German and Korean. Each has its own save (pearl-fr.sav,
  diamond-de.sav, ...). Japanese Diamond and Pearl are not supported yet.

- Cheats for the GBA games: CHEATS in their pause menu, 15 built in for Emerald, FireRed, LeafGreen and Ultra Violet (walk through walls, max money, Rare Candies, Master Balls, shiny encounters, always catch, infinite HP and PP, double EXP and more), all off until turned on; achievements pause while any is on, as for the DS games (`frontend/gba_cheats.h`).

- Cheats built in for every DS game: 15 popular codes (walk through walls, max money, Rare Candies, Master Balls, shiny encounters, always catch, infinite HP and PP, double EXP and more) in a POPULAR CHEATS folder under CHEATS, for US, European, Spanish, German, French and Italian versions. All are off until turned on. From DeadSkullzJr's database via libretro-database (`tools/cheats/make_builtin_cheats.py`).

- Windows: allow repeated saves of a custom touch layout while preserving the previous layout if replacement fails.

- Add French, German, Japanese and Korean to the launcher and Fulldex menus, with automatic language detection, embedded fonts and translated controller/touch labels. Embedded GBA menus follow the selected language.

- Complete Italian translations for newer menu pages, translate Spanish/Italian option values inside their arrows, and fit pause menus to narrow displays. Update regional ROM guidance. Adapted from AlessioGiacobbe’s PR #9.

- Fix Platinum introduction controls so A can advance the dialogue shown before the Poke Ball touch prompt.

- Expand the regional beta to 42 supplied ROM versions across French, German, Italian, Spanish, Japanese and Korean. Japanese casino screens use the generic two-screen fallback. Korean Platinum has passed startup and menu checks; broader battle and single-screen testing continues.

- Add locally tested regional beta profiles with exact-version checks; unsupported dumps are rejected before loading a save.

- iPhone and iPad: wait for the active app scene before opening the game list, and keep rendering aligned when the available display changes.

- iPhone and iPad: adopt the modern app lifecycle to fix launch failures on iOS 27, and size the game window to the available display when folding, unfolding or resizing.

- Android launcher defaults to landscape with rotation locked, follows device orientation with auto-rotate enabled, and uses larger settings text in both orientations with wrapped values.

- Android DS/GBA FPS counters sit inward from screen edges to avoid rounded corners and camera cutouts.

- Combine French/Spanish regional profiles and Italian HeartGold, with separate save names for each language. The interface has one AUTO/English/Spanish/Italian language setting; translated pause menus expand to fit their labels. Integrated from PRs #41, #18 and #9.

- Android touch controls can be moved and resized in a paused layout editor, with save, cancel and reset. Layouts are stored separately for DS/GBA and each screen orientation.

- **LANGUAGE in the settings (DISPLAY): English or Spanish** for the game list, the settings page and the pause menu; Spanish's accented letters drawn in the menus' font.
- Android: build both native libraries for 16 KB page-size compatibility, restore launcher textures after graphics-surface resets, fall back to software drawing if the graphics driver fails, and record early native loading in startup.log.

- Mac: DESKTOP SHORTCUTS creates a game app on the desktop and in Applications, with its own picture. Adapted from HSolis95's PR #1; the existing Fulldex app and save folders are retained.

- Fix the iPhone and iPad launcher build so the hotfix can be packaged for iOS.

- Keep the established Windows renderer and frame clock by default. The recovered Direct3D 11 display-pacing path measured about 53 FPS on a 240 Hz display where the earlier path sustained about 60 FPS; it remains available with SSR_DISPLAY_PACING=1 for further testing.

- Cheat search covers names, folders and descriptions, with keyboard, touch and controller entry. Open a cheat for its full scrollable details and an explicit enabled switch; left/right still toggles it from the list. DATABASE INFO explains what was loaded.
- DS SAVE BACKUPS in the pause menu lists dated backups. Restoring requires confirmation, keeps the previous save, and restarts the game. Loading a quick state now explains how a later in-game save can replace newer progress.
- Updates compare the binary build ID in SHA256SUMS.txt, removing the 12-hour blind spot. Packages write matching build metadata, and the update popup identifies the current and available builds.

- Use the ARM64 Linux download when updating an ARM64 build, and remove obsolete Switch updater thread cleanup.

- Restore the later Windows/Linux display-pacing fix (#17), GBA RetroAchievements (#6) and ARM64 Linux packaging (#19) from their separate working copy.
- Check for updates when the launcher opens, offer INSTALL or LATER, verify downloads against SHA256SUMS.txt and retain the previous program. Mac and iOS offer the download page.

- Restore the familiar centred game grid, pixel font and picture selection frame while the new launcher design is unfinished.

- **A move with a gap in its name can be chosen with the D-pad** (SoulSilver and the other
  DS games): Rock Polish and the like were skipped because the space between the words sat on
  the one pixel the menu checked. Touch was already fine (#38).
- **Switch: HOME Menu titles spell Pokémon** with the accent, as the other Pokémon games on
  the Switch do. Choose HOME MENU ICONS again to update an icon that is already there (#8).
- **The in-game clock catches up after the phone sleeps** (Android, iOS): SoulSilver's
  Pokégear stayed hours behind overnight with the app still open; force-closing was the only
  fix. Waking the app now sets the DS clock from the phone again, as a launch already does (#36).
- **LOAD STATE no longer replaces your in-game save** with the older one inside the save state:
  loading a state from hours ago, then quitting, could put the game back there (#33). It still
  takes you back to where the state was made.
- **Backups of your saves:** the last 8 versions of each, in a `backups` folder beside your
  saves, made as a game starts and every half hour of play.
- **The sparkles on the water no longer strobe** (Black and White, with 60 FPS on): every other
  frame showed them as broken crescents; they now twinkle as the game draws them (#7).
- **No more white lines across the widescreen view in the snow** (HeartGold and SoulSilver, Mt.
  Silver): a snowflake at the edge of the DS screen was drawn out to the edge of the view (#10).
  The snow now falls in the sides of the wide view as well, as it does in Platinum and Black,
  and rain and sand do the same.
- **No dark dot on the Fight button** (Platinum, SoulSilver and HeartGold): one pixel that was not the button's flat colour was stretched across it, and showed just left of the icon.
- **Moves that cross the battle stay in one piece** (Platinum, SoulSilver and HeartGold): Flamethrower and the other moves that run from one Pokémon to the other are lengthened evenly, so the stream still reaches and is not cut across the middle.
- **GBA games on a Mac, iPhone and iPad.** Emerald, FireRed, LeafGreen and Ultra Violet show in the game list with the DS games. Put the ROMs in the same `roms` folder. On an iPhone or iPad, a ROM opened from the Files app is taken in as well, and the on-screen buttons are there while you play (#25).
- **Cheats are listed in their folders.** A cheat database no longer puts every code in one long list with the folder's name cut off the front, which made the rows unreadable. CHEATS opens the folders; a folder shows how many of its codes are on. ON NOW lists the ones that are on. The list is wider, so a code's own name fits (#32).
- **Save state and load state can be given their own key or button.** In KEYS AND BUTTONS, on the game list and in the pause menu, next to fast forward and swapping the screens. On the keyboard they start as F5 and F8. On a controller they start unset, until you choose a button.
- **Fast forward no longer rushes the music.** While it is held the game still runs ahead; the music keeps its normal speed, and lines up with the game again when you let go. A battle's music starts when the battle does, still at normal speed.
- Switch Android gameplay explicitly to landscape for DS and GBA, restoring portrait on return to the launcher.
- **iPhone and iPad: the game list is upright, and a game turns the screen sideways.** The same on a phone or a tablet. The list was sideways on both, so an iPad never used the taller layout.

- Report cartridge save failures on screen, log successful save writes, and flush Linux save data and directory changes to storage. Steam Deck rollback investigation remains open.
- Keep the SoulSilver overworld through a door or Dark Cave fade instead of sticking on the X menu / touch screen (#5).
- Show black at once when a Switch ROM starts, instead of the uninitialised white swapchain (#20).
- **Dark caves no longer go completely black** (HeartGold and SoulSilver, Dark Cave before you
  have Flash) with the world drawn by the graphics chip (PC, Switch): the circle of light around
  you shows again. The white flash of a cave's entrance fills the whole widescreen view instead of
  showing black bars at the sides for a second.
- **A move's power, accuracy and description show on the summary's moves page** (HeartGold and
  SoulSilver): choosing a move adds them beside the stats and the list. On a wide view the four
  panels shrink into one row; on a narrow view they sit in two rows (#11).
- **HeartGold and SoulSilver: the Pokédex's cover no longer shows twice** while it slides open or
  shut (#12). In the wide view the closed cover fills the screen, its buttons bar runs edge to
  edge, and it slides across the whole screen from the right edge to the left as it opens.
  On a touch screen, swipe the closed cover to the left to open it, and swipe the list to the
  right to close it.
- **Platinum: the Pokédex list sits beside SEARCH, SWITCH and CHECK**, without the Poké Ball that
  a click was turning. B QUIT sits in the header above those buttons. On a controller the face
  buttons that press them are named on each button, as that pad prints them (Xbox, PlayStation
  or Nintendo), and only while a controller is in use. On a phone they stay hidden until a pad
  is used, so the on-screen buttons are not covered.
- **Black, White, Black 2 and White 2: the Pokédex opens on its red Poké Ball cover.** In the
  wide view the ball is scaled so the red that met the DS's left and right edges meets the
  edges of the screen, instead of a small grey screen and the ball stacked or side by side.
- **Android: the on-screen SELECT and START are at the top, beside MENU**, so they no longer
  cover the game's buttons along the bottom of the screen.
- **Windows: a game started from the game list takes the keyboard and controller at once**; until
  its window was clicked, they did nothing.

- Android launcher opens in portrait, with bounded rendering resolution and remembered console tab.
- Check ROM banner and artwork bounds, skip repeated ROM paths and reduce background scanning.
- Back up existing saves before launching and report missing ROMs or unwritable save folders.
- Write launcher settings through a temporary file and fail Android builds on Java errors.
- Check official GitHub releases from Settings > Help and offer the Android APK download.


- **Pokémon Diamond and Pearl (experimental):** in the game list, with Platinum's one-screen
  layouts: their functions found from Platinum's (`tools/port_family.py`), in English and
  Diamond in Spanish. Not yet played through.
- **Spanish versions:** Pokémon White (Edición Blanca), Platinum (Platino), SoulSilver (Plata
  SoulSilver) and HeartGold (Oro HeartGold) in Spanish play with the one-screen view, as the
  English ones do. Another language's tables can be made the same way, from that language's
  ROM and the English one (`tools/port_version.py`).
- French revision 0 ROMs of Black, White, Black 2, White 2, SoulSilver, HeartGold
  and Platinum, with separate French saves and regional widescreen map profiles.
- Platinum: controller answers work with the French introduction's OUI/NON buttons.

- **A new address: github.com/mamesj/pokemon-fulldex** (the old pokemon-ds-widescreen address
  still leads there). The bug report link, the PC download's `README.txt` and the Linux
  AppImage's updates use it.
- **The README:** a new trailer (the new name, the GBA games, RetroAchievements, cheats and the
  game list's look), and pictures of the GBA games: Emerald's Rayquaza, Pacifidlog and
  Sootopolis, FireRed's Mewtwo and Snorlax, LeafGreen's Articuno and Lavender Town.
- **The GBA games take the DS games' settings:** SMOOTH SCALING, FPS COUNTER, VOLUME and BUTTONS
  are copied to them each time one starts, so they look and sound the same. With SMOOTH SCALING
  off, the GBA's own SCALING stays SHARP (fills the screen) or WHOLE PIXELS (the crispest, with a
  border; its WIDESCREEN 18:9 fills the width of a 720p screen with it).
- **RetroAchievements: an ACHIEVEMENTS list** in the pause menu (RETROACHIEVEMENTS > ACHIEVEMENTS,
  once a game's set is loaded): every achievement with its points or DONE, unlocked ones first;
  the chosen one's description, points and progress so far under the box. A on one opens its
  details: the whole title and description, points, when you unlocked it (or progress so far) and
  the share of players who have it.
- **RetroAchievements from the game list too** (PC, Android, Mac, iPhone and iPad): SETTINGS >
  RETROACHIEVEMENTS turns it on and LOGS IN (or out) before you start a game; the games use the
  same account. The pause menu's RETROACHIEVEMENTS is still there.
- **The game list's own look: GAME LIST on its settings page.** COLOUR changes its lines, the frame
  round the chosen game and the tabs (red, blue, green, purple, gold, pink or teal), and the pause
  menu's colours in the games too (BLUE is the pause menu as it was). BACKGROUND:
  YOUR PICTURE shows a picture of yours behind the games, darkened so the names stay readable: name
  it `background.jpg` or `background.png` and put it beside your `saves` folder (on the Switch, in
  `/switch/pokemon-ds-wide/` with the saves). Best at 1920 x 1080; any size fills the screen.
- **The game list's title reads POKÉMON FULLDEX**, with its É.
- **A new name: Pokémon Fulldex**, now that it plays GBA games as well as DS ones. The app, the
  Switch's Homebrew Menu, the phone icons and the PC's window all show it; on Windows the program
  is `Pokemon Fulldex.exe` (DESKTOP SHORTCUTS: CREATE again for shortcuts to it). Nothing moves:
  the ROMs, saves, settings and the downloads' file names are where and what they were.
- **SOUND, with VOLUME**, a page of its own in the pause menu and on the game list's settings
  page: a slider from OFF, then 10% to 100% (left and right change it, or tap the bar on a
  phone).
- **RetroAchievements on every platform:** RETROACHIEVEMENTS in the pause menu (Windows, Linux,
  Mac, Android, iPhone and iPad, Switch). Turn it on, LOG IN with your RetroAchievements account,
  and unlocks pop up as you play. Casual mode: save states, fast forward and cheats still work
  (achievements are paused while a cheat or OTHER VERSION POKEMON is on).
- **The game list opens on ALL, with a heading for each console (DS, GBA, 3DS)**, and tabs along
  the top to show one console's games: L and R on the Switch, Q and E (or a controller's shoulder
  buttons) on a PC, or a tap on the tab on a phone. The 3DS tab has Pokémon Omega Ruby, COMING SOON.
  On a phone the list scrolls with a finger (on a PC, with the mouse held down too).
- **GBA games: Pokémon Emerald, FireRed, LeafGreen and Ultra Violet** in the same list, in
  widescreen at 60 fps (Pokémon GBA Widescreen, built in). Put the ROMs in the same `roms` folder
  (FireRed and LeafGreen version 1.0 or 1.1; Ultra Violet's `.gba`, or its `.ips` with a FireRed
  1.0 ROM beside it); their saves go with the others (`emerald.sav` ...). A `GBA` folder inside
  `roms` works too, with the saves in its own `saves` folder (as Pokémon GBA Widescreen keeps them
  on a phone, so a game carries on). Other GBA games play
  too, without widescreen. QUIT GAME in a GBA game's pause menu comes back to the list.
- **Android: a fast forward button on the touch controls.** Hold the >> button beside R at the top
  of the screen (up to 4x). R itself stays the DS's R button; with a controller, fast forward is
  still its right trigger.
- **Windows: the taskbar shows the program's own icon.** A desktop shortcut to one game that was
  pinned (Platinum's, say) took over every window of the program, the game list's included, with
  that game's picture; the program and each game's shortcut now have their own place on the
  taskbar (SETTINGS, SHORTCUTS, DESKTOP SHORTCUTS: CREATE again updates ones made before).
- **No version exclusives (OTHER VERSION POKEMON in the pause menu): SoulSilver, HeartGold,
  Black, White, Black 2 and White 2.** Where the two versions' wild Pokémon differ, each encounter
  can be either version's, as often as each other, at that place's own rates and levels (Gothita
  or Solosis, Cottonee or Petilil, Vullaby or Rufflet, Phanpy or Teddiursa...). Legendary Pokémon
  stay with their own version. Off to start; RetroAchievements are paused while it is on.
- **SoulSilver, HeartGold and Platinum: the European English copies** are listed as working: their
  code is the US versions' (only a picture and the version number differ), and they play the
  same, with the one-screen layouts and the widescreen world.
- **Black 2: the sky from Aspertia City's lookout** reaches both edges of the wide view: the haze
  over the sky and mountains no longer stops short on the right (a darker block in the top right
  corner, and the mountains beyond it in other colours), and the sky's left panel no longer leaves
  a paler wedge in the top left corner.
- **Black 2: no flicker at the edges as the camera rises at Aspertia City's lookout.** The sky,
  hills and mountains were continued to the wide view's edges in some frames and not others while
  the view tilted up. A wedge of grass that flashed over the cliff at the top right, for a frame,
  is gone too: the far hillside was stretched past where it really ends. Below the lookout, the
  fence round the planter by the street no longer runs on across the street as a long rail, and
  the paving beside it has no jagged step. Walking up the stairs, the cliff on the right no longer
  flickers as a stretched slab and the tree beside it no longer smears sideways: near things
  seen from above are no longer taken for the distance.
- **Black, White, Black 2 and White 2: no flicker at the sides of the wide view as you walk.** On
  the stairs up to Aspertia City's lookout the ground, a tree and the wall on the right flickered:
  near things were stretched out to the view's edge in some frames and not others. Only the
  distance (sky, clouds, haze, mountains) is now continued to the edges, and what continues it
  changes only once it has held for a few frames. From the lookout, the mountains on the left no
  longer stretch as you walk from side to side (their picture repeats on instead), and the white
  mountain on the right no longer stops in a slanted cut with the sky beyond it.
- **Switch: the game list's settings no longer seem to freeze.** Y opened the settings page, but
  the game list was drawn over it, so the buttons went to a page you could not see. The list also
  has a SETTINGS button at the top right, as on a PC or a phone: tap it in handheld mode, or press
  up from the tabs and then A; < BACK at the top left of the settings goes back.
- **Game list: the tabs with the D-pad or arrow keys.** Up from the top row of games chooses the
  tabs (ALL, DS, GBA, 3DS); left and right then change the tab, down goes back into its games, and
  up again chooses SETTINGS. L and R (Q and E on a keyboard) still change the tab from anywhere.
- **Widescreen: things no longer vanish while still on screen.** Black 2's rocks and lamp posts at
  the bottom of the stairs up to Aspertia City's lookout disappeared a few pixels before they had
  scrolled out of the picture, and appeared late; the game now draws what is near the picture's
  edges too (all the games, with the wide view on).
- **New: iPhone and iPad.** A sideloaded app (`pokemon-ds-wide-ios.ipa`, iOS 14 or newer): the
  same game list and games as on Android, with the ROMs, saves and settings in the Files app
  (On My iPhone > Pokemon DS Widescreen).
- **HeartGold in Italian** (Pokémon Versione Oro HeartGold) plays with all its one-screen layouts,
  as the US copy does; its save is `heartgold-it.sav`.
- **KEYS AND BUTTONS in the game list too:** its settings page (CONTROLS) changes the keys and
  buttons before you play, as the pause menu does; on the Switch as well (any controller it
  takes, sys-con and MissionControl ones included), and its list follows the buttons changed.
- **Cheats: CHEATS in the pause menu.** Action Replay codes, run by melonDS's own engine, from a
  `cheats` folder: the R4 / DeSmuME database (`usrcheat.dat`), a text file of your own codes named
  after the game's code (`IPKE.txt` for HeartGold, ...) or a melonDS `.mch` file. Each turns on and
  off as you play, and stays as you left it. Long lists scroll, and the chosen cheat's note from
  the database (and its whole name, when the menu has to shorten it) shows under the menu.
- **SoulSilver and HeartGold: the Running Shoes button beside the X menu.** The game greys it out
  while its menu is open, and the single-screen view only shows the touch screen then; now the
  button stands next to the menu, ON or OFF, and Y (or a touch on it) turns running on or off.
- **SoulSilver and HeartGold: the title screen on both screens**, the logo beside the legendary
  bird, as the other games show theirs; the opening movie shows its two screens one above the
  other (the moon and the sea were on the hidden one).
- **README: a trailer at the top**, every game on every platform.
- **The pause menu and the settings page in groups:** the pause menu is RESUME, SAVE STATE, LOAD
  STATE, FAST FORWARD, then DISPLAY, GRAPHICS and CONTROLS (each a page of its own), RESET GAME and
  QUIT; the game list's settings page opens on DISPLAY, GRAPHICS, CONTROLS, SHORTCUTS and HELP.
- **Game list: SETTINGS can be chosen with the D-pad** (up from the top row, then A), as well as
  with its button; on the settings page, up from the top reaches BACK.
- **Button prompts name your controller's buttons**: PlayStation's symbols (cross, circle, square,
  triangle), Nintendo's and Xbox's, and the buttons you gave in KEYS AND BUTTONS.
- **Remappable controls: CONTROLS > KEYS AND BUTTONS in the pause menu.** Every DS button, the pause menu, fast
  forward and swapping the screens can be given another key on the keyboard and another button
  on a controller (triggers too). Choose one and press the key or button for it; giving it one
  that something else had swaps the two, and RESET ALL puts everything back. On the PC, Mac and
  Android game list, A, B, Y and the directions follow the ones you change.
- **Mac: Pokemon DS Widescreen.app** for Apple silicon and Intel Macs (macOS 11 or newer), built on
  GitHub's Macs (`tools/mac/build_all.sh`, `.github/workflows/mac.yml`). Its ROMs, saves and
  settings go in `~/Library/Application Support/Pokemon DS Widescreen`; the world is drawn by the
  processor (a Mac's OpenGL stops at 4.1), at 720P to start; a MacBook Air M1 holds 60 FPS at
  1080P. Not notarised: the first time, Open Anyway in System Settings > Privacy & Security.
- **Linux: an AppImage** (`pokemon-ds-wide-pc-linux-x86_64.AppImage`), the program as one file, for
  Gear Lever and other AppImage managers, which also update it from the release. Its ROMs, saves
  and settings go in `~/.local/share/pokemon-ds-wide` (O in the game list opens its roms folder);
  its desktop shortcuts start the AppImage.
- **Switch: HOME MENU ICONS could fail with THIS BUILD HAS NO FORWARDER** when the game list had no
  game that needed the program's built-in tables (only SoulSilver and HeartGold, or games with their
  own funcs.txt). Fixed.
- **LOWER DETAIL WHEN BUSY (LOWER RES WHEN BUSY on a PC or phone) is off to start**, on every
  platform, also for players who had it on from before; turn it on in the settings if you want it.
- **Android: the first public release** (`pokemon-ds-wide-android.apk`), all seven games in one
  app, with on-screen controls and controller support. README: an Android section.
- **START opens the pause menu** (+ on the Switch, a controller's START on a PC or phone). The
  games hardly use the DS's START; START BUTTON in the settings puts it back (then + and − together,
  or START and SELECT, open the menu as before).
- **Android: a proper app icon** that fills the launcher's circle, instead of a square picture
  inside a white circle.
- **README: Use your own save**, near the top: where each platform keeps the saves, each game's
  save name, and which save files work.
- **One download per platform:** the all-in-one for the Switch and the PC download, each with all
  seven games. The one-game Switch downloads are no longer published; their folders keep working
  from the all-in-one's list.
- **Switch: the touch screen works** in handheld mode. Taps did not reach the game, so
  questions answered only by touch (Platinum's first YES / NO with Professor Rowan) could not be
  answered. Docked (or handheld), the right stick moves a cursor and ZL touches; pressing the
  right stick in shows the other screen.
- **Platinum: the introduction on one screen.** Professor Rowan's screen fills the view; for his
  two questions that take a touch, the YES / NO buttons or the Poke Ball stand at the right edge
  (touchable). A and B answer them too (A for YES, B for NO, A presses the Poke Ball's button),
  which the game itself only takes as a touch.
- **Switch: HOME MENU ICONS** in the all-in-one's settings (Y in the list): an icon on the HOME
  Menu for each game, with its box art, that starts the game straight away. Made on the console
  (no PC or keys file); like any forwarder they need sigpatches. The list shows box art for every
  game too.
- **PC: desktop shortcuts for each game**: DESKTOP SHORTCUTS on the game list's settings page
  makes them, with the box art as their icons; each starts its game without the list
  (`--game IREO` on a command line does the same).
- **PC: FAST FORWARD LOW RES**, a new setting, off to start: your 3D resolution now stays while
  you fast forward; turn it on for more FPS in fast forward (the world at 360P while it is held).
- **PC: box art in the game list**, built into the program, as on the Switch (your own pictures in
  `icons/` still take its place).
- **Android: one app for all seven games** with the game list,
  built by `tools/android/build_all.sh`. The first time, tap the screen, allow access to files
  and pick the folder with your ROMs (saves go in a `saves` folder inside it). On touch screens
  the game list, its settings page and the pause menu take taps (drag to scroll the settings), and
  the on-screen D-pad has a dark edge so that it shows on light scenery.
- **Settings in the game list**: press Y (on a PC also H or F1) to set the pause menu's options
  before you play, each with what it does written under it.
- **Switch: a shorter pause menu.** WORLD ON GPU and STICK TOUCH CURSOR are gone from it: the
  world is always drawn by the graphics chip (if it ever fails to keep going, the processor
  draws it for that start only), and the Switch has its touch screen.
- **PC: the Linux download brings its own SDL2**, so nothing needs installing first, and it
  runs on the Steam Deck (SteamOS): see the Steam Deck steps in the README.
- **PC: a first start in borderless fullscreen at 1080P with 60 FPS on** (F11 or the settings
  for a window; LOWER RES WHEN BUSY brings the 3D resolution down on a PC that cannot keep up).
- **PC: the Windows program is now `Pokemon DS Launcher.exe`**, with its own icon, and the
  menu's FULLSCREEN is called BORDERLESS FULLSCREEN (which is what it always was) and WORLD DETAIL
  is 3D RESOLUTION, shown as 720P, 1080P, 1440P (2K) or 2160P (4K). The game list
  can show your own pictures of the games: see `icons/` in the PC README.
- **Fast forward is on the right trigger in every game** (ZR on the Switch, RT on a PC
  controller): hold it for up to 4x speed. It was the left trigger. With STICK TOUCH CURSOR on (PC),
  the left trigger now presses the touch screen instead of the right.
- **Fast forward goes faster and looks smoother.** Of the frames it runs at once only the last
  is shown, so the others are no longer drawn (their 2D and widescreen world); the 60 FPS
  in-between frames pause and the widescreen world is drawn at 360 lines while it is held (back
  to your WORLD DETAIL as soon as you let go); and where the console cannot run 4 frames at once
  any faster than 3 (the Switch), it runs 3 and shows more of them.
- **Switch: fixed a crash when LOWER DETAIL WHEN BUSY brought the world down to 423 lines**
  (in heavy scenes, and nearly always while fast forwarding): at that size the world is now
  drawn the way it is at the other sizes the detail goes through.
- **Switch: smoother in heavy scenes.** The game now runs one frame ahead of what is on screen
  and shows each frame at an even time, so a frame that takes a little too long no longer
  makes its picture late when the frames around it are quick. At a 1581 MHz CPU clock, frames
  shown unevenly (over 17.5 ms after the last): White 2's Aspertia City from 39% to 17%, a
  Black 2 battle from 29% to 19%, Platinum's Snowpoint City from 30% to 10%, a HeartGold route from 19% to 2%. The cost is one
  more frame (17 ms) between pressing a button and seeing it, which in these turn-based games
  is hard to notice.
- **Switch: fewer late frames in towns and battles.** Preparing the 3D pictures for the
  graphics chip, sending them and collecting them now happens on the Switch's spare cores
  instead of between the game's own work, about 1 ms less a frame. Measured from save states,
  frames running late: White 2's Aspertia City from 4.5% to 0.9%, Black 2's Castelia City from
  1.6% to 0.1%, a Black 2 battle from 6% to 2.5%, Platinum's Snowpoint City from 4.8% to 1.7%.
  The picture is the same as before.
- **Switch: a game picked from the game list runs as smoothly as one started on its own.** The
  list left the Switch's graphics slower for the game played after it (HeartGold took 12 ms a
  frame to put its picture together instead of 4, and one frame in ten ran late). The program
  now starts itself again for the game you pick (a second of black screen, as QUIT already
  has), and the game runs at full speed.
- **Switch: smoother in towns, 60 FPS where it dropped to the mid-50s** (White 2's Aspertia City,
  Black 2's Castelia City). Where a game draws its 3D every other frame, each new 3D frame
  meant building the wide view's polygon lists and the 60 FPS in-between frames, about 8 ms of
  emulation every second frame. That work now runs on a spare core of the Switch, and the
  in-between frame's matching of polygons is worked out once instead of twice. Measured from
  save states: Aspertia from 56 to 60 FPS (frames running late from half to 4%), Castelia
  walking from 35% to under 2% late. The picture is the same as before.
- **Switch: fixed a rare freeze a few seconds into a game** (black screen, only holding POWER
  got out of it). The game asked the console for its clock speeds and temperatures for its log,
  and with sys-clk installed that could crash the console's power service. A player's log now
  goes without them.
- **Switch: smoother battles while you choose a command** (SoulSilver, HeartGold, Platinum):
  the buttons beside the battle are only sent to the graphics chip when they change, instead of
  every frame; and the chosen button has its white outline on the Switch too.
- **SoulSilver, HeartGold and Platinum battles:** the message box beside the buttons ends
  cleanly again on the Switch (its closing edge was drawn the wrong way round, a dark line
  beside the text); the party's Poke Balls sit in two straight rows with room between them,
  without the grey ring around each.
- **A new look for the game list** (Switch and PC): black with white text and red details, and
  four games across when there are more than six, so all seven fit on one screen.
- **PC all-games download (new, Windows and Linux):** unpack it, put your ROMs in its roms
  folder and pick a game from the list (keyboard, controller or mouse); QUIT in the menu goes
  back to the list. Saves go in its saves folder, one per game.
- **PC: the world on the graphics card, up to 4K.** WORLD ON GPU (on by default in the PC
  download) draws the widescreen world with the graphics card instead of the processor, and
  WORLD DETAIL now goes up to 2160 lines (4K).
- **Platinum battles:** "Use next Pokemon?" after a faint shows its two buttons (Use next
  Pokemon and Flee) instead of a cut-off red bar.
- **Black, White, Black 2 and White 2 (playtest notes):** no more trees drawn as thin slivers at
  the edge of the wide view (Castelia City's plaza); calm side bars instead of streaks while
  a door's zoom, a key item's cut-in or Fly covers the world; Black and White's start menu
  with no saved game shows its list properly; the X menu no longer opens as a grid of black
  boxes; going back from the Bag to the X menu goes straight to the wide view.
- **SoulSilver and HeartGold menus:** the Bag shows the chosen item's description above the
  items; no black box where the X menu was while it closes into the save or a menu; the
  Pokemon summary no longer flashes empty frames while it fades; a fade to white (choosing
  your starter, whiting out) fills the whole view instead of a white square with black bars.
- **SoulSilver and HeartGold: smoother while a battle waits for your command.** The battle
  buttons were drawn from hundreds of small pieces, each sent to the Switch's graphics chip
  every frame; each button is now a few pieces.
- **No more stretched trees at the edges of the wide view:** a tree, house or flower bed that
  ended just short of the screen's edge was sometimes stretched out to it (SoulSilver and
  HeartGold by New Bark Town, Black 2). It now stays its own size, and SoulSilver, HeartGold and
  Platinum no longer have anything continued to the edges at all (only the Black games' skies
  and lookouts need it).
- **No more dotted black lines in the wide world (WORLD ON GPU):** pixels the graphics chip left
  out where two polygons meet (along the ground's seams in SoulSilver and HeartGold) are filled
  from beside them.
- **Switch: the log of the game you just played is kept.** QUIT back to the game list used to
  replace `game.log` with the list's few lines; the previous one is now kept as
  `game-previous.log`.
- **Battle buttons are easier to read:** the chosen command or move has a thick white
  outline and the others are shaded, so you can always see what A will press (the red outline
  was lost around the red FIGHT button).
- **One program for all six games (Switch):** the all-games download
  (`pokemon-ds-wide-all-switch.zip`) is now a single program that shows a grid of your games when it starts, each with the icon from its ROM (or
  your own picture in `icons/`, or the HOME Menu icon of a one-game program beside it), and
  **QUIT** in the pause menu goes back to it. It also lists the games in the other
  `/switch/` folders (the one-game downloads), each played with the save in its folder, so
  nothing needs moving. The download comes with an empty `roms` folder for your ROMs. The one-game downloads stay as they are.
- **Black and White battles: catching and levelling up.** A thrown Poke Ball is shown whole
  as it lands and shakes (it was cut in two, its other half at the view's right edge: it lands
  where the player's HP box is, whose place was still being moved while the box was put away),
  and the level-up window with the new stats moves with the player's box as one piece instead
  of being cut through (Black 2 already did this; Black's own box places overrode it).
- **Black and White: the wide view's edges in towns and on routes** (trees popping in and
  stretching at the sides, as in Nuvema Town) load the wider map as Black 2 and White 2 do:
  the map's pieces are loaded further out, with the extra memory of the DSi mode
  (`bw2map.h` now knows Black's and White's addresses). Save states made before this need
  `SSR_B2_MAP=0`.
- **Black and White's bag with an empty pocket** is shown as the bag screen alone, without an
  empty card beside it ("It's empty." with nothing to describe).
- **WIDE MAP LOADING (pause menu, Black, White, Black 2, White 2):** ON (the default) loads
  more of the map around the player so the wide view's sides are not empty; OFF leaves the
  game's own map loading alone, if it ever causes trouble. The game sets its memory up for it
  as it starts, so a change takes effect on the next start (the menu says "NEXT START" until
  then). Kept in the settings as `wide_map`.
- **Pause menu:** no game name at the top (it said "POKEMON SOULSILVER" in every game).
- **Trainer battles' start (Black 2, White 2, Black, White): the bars of Poke Balls** that slide
  in for each side's party are shown whole: the HP boxes' places stay put while they are up,
  instead of the bars being cut where the boxes' pieces are moved to the view's edges.
- **Start menus redone for the wide screen.** Black 2, White 2, Black and White: the list and
  the saved game's cards side by side across the whole view on the menu's dark grey, the
  buttons and cards without the Poke Ball picture behind them (it showed cut up and blended
  into them), the lower card closed off cleanly, and the whole list always shown with the
  highlight moving down it (Black's list scrolled the card away). SoulSilver and HeartGold:
  the touch screen's menu at full height with its blue carried to the edges instead of black
  bars. The screens are drawn again from the game's backgrounds for this
  (`belowscreen.h`, `Scene::redrawSkip`, `Scene::redrawUnscroll`).
- **The opening movie of Black and White (and Black 2 and White 2) has plain black bars** beside
  it instead of streaks of its edge colours.
- **Black and White's Pokédex list:** the SEEN / OBTAINED counts above the list, large,
  instead of both screens as a thin column.
- **SoulSilver and HeartGold: SAVE** shows its screen whole from the start (for a second or
  two it was cut to the start menu's panel at the right edge).
- **Switch: new names, without "ssrecomp".** The games' folders and programs are now
  `/switch/pokemon-<game>-wide/pokemon-<game>-wide.nro` (black2, white2, black, white,
  soulsilver, heartgold) and the downloads `pokemon-…-wide-switch.zip`. The settings file beside
  the game is `settings.cfg` (an old `ssrecomp.cfg` there is renamed to it), and the program's
  messages say "Pokemon DS widescreen" and mention starting it from a forwarder.
- **Pokémon White (English, US/Europe).** The same program and layouts as Black: White is the
  same game with its code a few bytes apart, so its function table is Black's at White's
  addresses (`tools/bw1/white_shifts.txt`, found by `tools/bw1/match_white.py`;
  `tools/bw1/funcmap.py --white` makes the table). On the Switch it gets `white.sav`, and the
  messages for a missing or unknown game list it.
- **Black: double, triple and rotation battles laid out for the wide view.** The foes' HP boxes
  stay down the left edge of the view and yours down the right edge, where Black draws them
  (they were cut by the single battle's places), and the battle buttons sit in the message
  box's band so they don't cover your boxes. Choosing a move's target shows the target buttons
  there too (it showed none). Black's table now also knows the target menu, the level-up
  window and the evolution scene by Black 2's names. Headless tests: `--state-at` counts from
  the loaded state under `--relative`, like the other frame options.
- **SoulSilver and HeartGold (English, US) as a download, on the fast JIT.** The program holds
  none of the games' code: its tables have addresses only, and the overlay code the game
  watch compares is read from your ROM when the game starts. HeartGold is told apart by its
  game code; its few moved functions come from `tools/soulsilver/heartgold-us.json`. All of
  SoulSilver's layouts work without the recompiled code, about 1.7 times as fast. The new
  game's first menu is skipped again (also in HeartGold). Battles' widened picture is made
  beside the next frame's emulation. A bot for long test runs: `tools/soulsilver/bot/`.
  On the Switch, HeartGold gets `heartgold.sav` and the JIT like SoulSilver, and the message
  for a game the program doesn't know lists both.
- **The bars beside an evolution or a battle take the screen's outermost colour that isn't
  black** (from its last four columns), so a scene that leaves a black column at the screen's
  edge (SoulSilver's evolution) no longer gets a black bar on that side.
- **3D drawing commands are no longer lost (Black 2, White 2 and the other games on the fast
  JIT).** When the console's 3D command queue was full, a burst of commands from the fast JIT
  could overflow the small overflow store melonDS keeps, and from then on every command read
  its neighbour's numbers. Fixed: White 2's overworld not drawn after a trainer battle (so
  White 2 now has the wider map too), triple and double battles' backgrounds going black for
  a few seconds after a Pokémon faints, and the summary screen's Pokémon sometimes missing.
  Save states made before keep working and fall back in step at once.
- **Black 2 and White 2: double, triple and rotation battles' HP boxes against the edges of the
  wide view,** the foes' in the upper left and yours in the lower right, as in single battles
  (they kept the DS's places in the middle). The boxes stay put while the screen goes black
  into an evolution, instead of the next scene showing through where they were.
- **Switch: a shorter pause menu.** The game always shows the one wide screen, so SCREEN LAYOUT
  and LARGE SCREEN are gone (an older saved layout is ignored). CPU BOOST is gone: the system
  kept taking its boost mode away and the game dropped frames; sys-clk sets the clocks
  instead (see README). EMULATION is gone: FAST JIT always, still falling back by itself for
  one start if a start with it fails, and the interpreter while L is held. BUTTONS, which
  had nothing to choose on the Switch, is gone too.
- **Pokemon White 2 (US/Europe, English):** plays like Black 2, with the same layouts, wide
  view and battle screens (its function table comes from the pokebw2 decompilation's White 2
  symbols), and the wider map.
- **Switch, Black, Black 2 and White 2 start at WORLD DETAIL 720 with 60 FPS on** (with WORLD
  ON GPU, about 16 ms a frame), instead of 288 lines and 60 FPS off, which suited the world
  drawn by the processor. Settings you have already changed are kept.
- **Switch, Black 2 and White 2 without building:** the program can carry the function tables
  for Black 2, White 2 and Black itself and read the few bytes it needs from your ROM when
  the game starts, so one ready-made `.nro` plays any English copy of those games
  (`tools/switch/build_game.sh bw`). A ROM it doesn't know (another language) gets a message
  saying which versions it plays.
- **Switch: one command per game.** `tools/switch/build_game.sh soulsilver|black2|black
  your-rom.nds` does every step once the tools are installed: the function tables, the
  build (with devkitPro's Docker image when devkitPro is not installed) and a folder laid out
  like the SD card (see README, "Nintendo Switch").
- **SoulSilver on the Switch's JIT:** built without the recompiled code
  (`tools/soulsilver/tables_only.py`), it runs on melonDS's JIT, about 1.7 times as fast on
  the Switch, and builds in minutes; its layouts learn which functions and overlays run from
  the emulator instead. In a wide battle the bottom band shows the message box on its left
  and the touch screen's buttons on its right.

- **Nintendo Switch (experimental):** a homebrew `.nro` for consoles with custom
  firmware, built on the PC from your ROM with `tools/switch/build.sh` (see README,
  "Nintendo Switch"). The pause menu's FULLSCREEN is CPU BOOST there, the
  widescreen world starts at 1.5 times the DS's sharpness (WORLD DETAIL 288) and
  60 FPS starts off. The buttons follow the Switch's own labels (A is the right
  button). Quitting saves and closes cleanly (each step is written to `game.log`).
  CPU BOOST now sets the speeds itself, as sys-clk does, instead of asking for the
  system's boost mode (which the system took away for 10-20 seconds every minute or
  so): processor 1785 MHz, memory 1600 MHz (its docked speed), checked five times a
  second, and put back to normal when it is turned off or the game ends.
  Games without recompiled code (the experimental Black 2 build) run on melonDS's
  JIT on the Switch (EMULATION in the pause menu; hold L while starting for the
  interpreter, which is also used by itself after a start where the JIT failed).

- **WORLD ON GPU (Switch, pause menu):** the widescreen world drawn by the Switch's
  graphics chip through deko3D, its own graphics API, instead of the processor, into the
  same picture. On the Skyarrow Bridge at WORLD DETAIL 720 a frame went from about 34 ms
  (30 fps) to about 16 ms (60 fps). On by default; if the game does not get 600 frames
  into it, it is off at the next start. With it, the DS's own 3D picture is drawn by the graphics chip
  too (`ds3d_gpu=0` keeps that on the processor), and the texture memory is only sent to
  the graphics chip when it has changed. On a PC the same
  drawing runs through OpenGL in headless tests (`--wide-gpu`), to compare with the
  processor's picture: they differ only along the edges of polygons.
  LOWER DETAIL WHEN BUSY works with it too: where the graphics chip spends more than 11 ms
  of each frame on the world (a battle at 720 lines), the world is drawn with fewer lines
  until it fits, and back up when there is room.
  Where the game draws its world every other frame (Black 2's cities) and the graphics
  chip has not finished a picture in time, the last one stays on show for a frame instead
  of the game waiting for it; and the graphics chip shades fewer hidden pixels.
  The graphics chip now keeps its pictures compressed and draws the world straight into
  the frame it shows, and each DS texture is decoded once (when the game changes it)
  rather than again for every pixel (that decoding was over half of its drawing time).
- SoulSilver: a new game's first menu, which is on the touch screen alone ("Please touch any
  topic you'd like to know more about"), is answered NO INFO NEEDED by itself as it comes up;
  pressing A had chosen the controls explanation again and again.
- Black 2 battles: the level-up window (the list of stats) moves with your HP box instead of
  being cut through by it; in double, triple and rotation battles the buttons sit in the
  message box's band (as BATTLE BUTTONS' PANEL), below all your HP boxes instead of over the
  lowest one, and choosing a move's target, which was not shown at all, is.
- Black 2: with the widescreen world on, the game loads more of its map beside you (3 of its
  32-tile chunks across instead of 2), so the wide view no longer comes to the end of the
  land where the DS's own screen could not see (beside the cliff at Aspertia's lookout). The
  DS has no room for that in its 4 MB, so Black 2 now gets 8 MB, as the DS's development units
  have, with the game's memory moved into the upper half (as it is given more on a DSi). Save
  states made before keep the game's own map until the game is next started.
- Black 2: where a sky or a distant layer of the view (Castelia zoomed out; the sky,
  mountains, haze and far trees from a lookout) ends a little short of the wide view's edge
  with nothing beside it, it is continued to the edge, its picture carried on, instead of
  leaving a strip of flat colour. The start menu's grey
  circle no longer runs on below the screen as a straight band.

- Switch: quitting no longer hangs when closing the sound never returns (seen at
  "[exit] audio"): after three seconds the program ends without it.
- Black 2: the world no longer flashes up for a frame between CONTINUE and the season's
  screen (the widescreen world is left out while the game shows no 3D). The start menu is
  drawn with sharp pixels and fills the height of a wide view: its list and the saved
  game's card go on below the screens, drawn from what the game has ready there, so the
  last entry is no longer cut in half.
- **Pokemon Black (experimental):** the same program runs Black (US/Europe) like Black 2, from
  a function table made from the aletheia decompilation (`tools/bw1/`), with Black's own
  layouts where its screens differ (`frontend/bw1.h`): the start menu (the saved game's card
  beside the whole list, drawn on below the screen), the X menu, single battles' HP boxes, the
  Badge Case, the Pokedex registration after a catch and the save screen (as Black 2's).
- Black 2: in a single battle on the wide view the HP boxes are back where the game has them,
  the opponent's in the upper left and yours in the lower right (just above the battle's
  buttons), each against the edge of the view, instead of both along the top.
- **BATTLE BUTTONS (pause menu, Black and Black 2):** how a battle's touch-screen buttons are
  shown beside the wide view: CORNER (the panel in the lower right corner, as before; Black 2's
  default), PANEL (the touch screen's panel as tall as the message box) or, in Black, STRIP
  (its default: the buttons large in the message box's band, the one the cursor is on framed).
- Black 2: saving from the X menu has a layout of its own. The question, YES / NO and the
  messages that follow are in a message box along the bottom of the overworld, and the
  saved game's card (with the progress of the save) is a panel in the upper right corner.
  Before, all of that was on the hidden touch screen, and while the save was being
  written both screens popped up side by side for a second or two.
- **Test runs on the Switch:** a `test.txt` in the game's folder lists runs (a snapshot to
  start from, how many frames, which frames to take pictures of, an input script, settings
  for the run only). Each start of the game does the next run, writes the pictures (BMP), a
  line of timings per frame (`timing.csv`) and its `game.log` to `test-results/<run>/`, and
  quits; it then starts again by itself for the next one. The save and the settings are left
  alone. When all are done, `test.txt` becomes `test-done.txt`. On the PC the same options
  exist: `--relative`, `--timing <file.csv>`, `--set key=value`, `--keep-settings`. See
  `frontend/testrun.h` for the format.

- **3D ON GPU** (pause menu, Linux; "3D ON GPU (TEST)" on the Switch): the 3D scene, the
  widescreen world included, is drawn by the graphics chip through OpenGL instead of the
  processor, on the thread that shows the frames. Off by default. If it was on and the game did
  not get 600 frames into it (it hung a Switch once), it is off at the next start.
- When the game runs slower than a DS (a slow device), the sound is stretched to fill the
  time, at its own pitch, instead of breaking up into crackles. At full speed it plays
  exactly as before.
- Fixed: a zoomed or rotated background could drift and smear into streaks when parts
  of it stayed the same from one frame to the next.
- The setup program for macOS can now check for updates and update itself from
  the setup window and with `--update`, matching Linux and Windows.
- A single-screen build of the decompilation (the one-screen game) is recognised when it
  starts and shown as the screen the game itself has chosen, with no merging or
  widescreen changes. The choice is not saved in the settings.

## v0.4.2 — Faster widescreen

**Downloads:** the same setup programs as before; update from the setup window
and run the setup again to rebuild the game (your save is kept). Android
players: press **Build for Android** again and install the new app over the old
one.

- **The widescreen 3D picture takes about half the processor time it did.** It is
  drawn several pixels at a time (SIMD: AVX2 or SSE on PCs, NEON on phones), and
  its working memory now stays in the processor's cache. On PCs it also uses fewer
  threads (about one per core), which leaves more room for the game itself. The
  picture is the same, apart from the odd pixel along the edge of a polygon.
- The widescreen battle view looks for the stats window in one pass instead of four.

## v0.4.1 — Android controllers and update notice

**Downloads:** the same setup programs as before; update from the setup window
and run the setup again to rebuild the game (your save is kept). Android
players: press **Build for Android** again and install the new app over the old
one.

- **Android: controllers such as the Backbone One work.** SDL's own USB drivers
  took over some pads (the Backbone One, PlayStation pads) from Android's
  input, and lost them when they could not open them themselves. All controllers
  now come through Android, which knows them.
- **Android: the app says when there is a new version.** At start it asks
  GitHub for the newest release; when that is newer, a message at the top of the
  screen says to build the app again on the PC (the app holds your own game, so
  it cannot download itself). It is the only thing the app uses the internet for.
- **Lower world detail for slower devices.** WORLD DETAIL in the pause menu now
  also offers 384, 288 and 192 (the DS's own sharpness) as well as 540 to 1440;
  fewer lines draw faster. Left and right go down and up through the choices.
- **FPS counter.** FPS COUNTER in the pause menu shows the frames shown per
  second in the top right corner.

## v0.4.0 — Faster again, cleaner menus

**Downloads:** the setup programs for Linux (x86_64 and arm64), Windows and now
macOS (Apple Silicon and Intel; the Mac app is unsigned, so open it with
right-click → Open the first time). Use the setup window's update button or
download the new one, then run the setup again to rebuild the game (your save
is kept).

- **The bag shows just the bag.** The item description box from the other
  screen is no longer drawn below it.
- **A tidier Pokémon summary.** The Pokémon's name, item and markings sit in
  their own column and the information from both screens is shown side by side, each
  in a rounded card with its contents centred, and no borders cut off.
- **Menus stay on one layout.** Opening the bag, party, Pokégear and the other
  menus from the start menu no longer shows the top screen and then both screens
  before the menu's own view, and closing them no longer falls back to the plain
  bottom screen while they fade out. The view now follows each menu from the
  moment the game starts loading it until it has closed (the game's start and
  end functions of each menu are watched as well as its main one).
- **Faster again: about 30% in the overworld and 20% in battles** (measured
  headless on a 6-core desktop; slower machines such as the Steam Deck and
  phones gain the most). The bottom screen and anything that does not move are
  no longer redrawn every frame, the CPUs switch less often, waits for the game
  card and the touch screen are skipped, and more instructions are recompiled.
  Nothing else changes: in testing, pictures, sound and memory came out the
  same, apart from a one-line difference in a few frames of battle transitions.
- `run.sh` writes `game.log` next to it, as the setup window's Play button does.
- The log lists every controller SDL sees (name, USB IDs, whether its layout is
  known), the SDL version, and the Steam and container settings that can hide a
  controller, for reports like #8.

## v0.3.0 — Faster, updates, logs

**Downloads:** the same three setup programs; use these instead of the earlier
ones and run the setup again to rebuild the game (your save is kept). From this
version on, the setup window can update itself.

### Faster

- **The recompiled game code is about 6–9% faster than melonDS's interpreter**
  (before it was about 16% slower). The common instructions are now plain C++
  instead of calls into the interpreter, and memory accesses and jumps take a
  shorter path. Every instruction was checked against the interpreter
  (`--lockstep`) over 16,000 frames of booting, walking and battling.

### Fixed

- **White strips beside the screen as a battle opens.** The widescreen view showed
  the half of the opening's background, and the 3D pieces, that the game keeps off
  the screen; a row the screen shows in one colour is now that colour beside it.
- **The trainer's legs over the black bar** as he slides out after throwing the
  Poké Ball: beside the screen he is now behind the message box, as on the screen.
- **Fades at the start and end of a battle** reached the sides of the view a frame
  before the screen, so the picture faded unevenly. The sides now use the palettes
  and brightness the screen was drawn with.
- **The stats after a level up** were cut in two, the top half moved to the right
  with the wild Pokémon's side. Windows like it now stay where the game puts them.

### Added

- **Logs for bug reports.** Started from the setup window, the game's messages now
  go to `game.log` (new each time) and a build's output to `build.log`; **Open logs
  folder** opens the folder with both. On Android `log.txt` moved to
  `Android/data/io.github.clickingmaster.ssrecomp/files`, where a file manager or a
  PC can reach it. The renderer in use is now always in the log.

- **Updates from the setup window.** At start it checks for a newer release (shown
  next to the version number); **Update** downloads the setup program for your
  system, checks it against the release's `SHA256SUMS.txt`, puts it in place of
  the old one and restarts. Then press **Build** once to update the game; the
  save and settings are kept. (This version still has to be downloaded by hand.)
- **Issue forms** on GitHub ask for the version, system and log.

- **Portable mode** (#10): with a file `portable.txt` next to the setup program,
  everything is kept in a folder `ssrecomp-data` beside it instead of
  `%LOCALAPPDATA%` (Windows) or `~/.local/share` (Linux). The ROM's location is
  remembered relative to that folder, so it still works on another PC or drive
  letter.

## v0.2.6 — Controller fixes (prerelease)

**Downloads:** the same three setup programs; use these instead of the earlier
ones and run the setup again to rebuild the game.

### Fixed

- **Controllers not working** (#8). Only the first controller found was used;
  on Windows that is often a virtual or idle device (from Steam, DS4Windows,
  vJoy, a racing wheel...), and then nothing pressed on any controller worked.
  Every connected controller now works at once.
- **Generic USB pads** that SDL does not know the layout of were ignored. They
  are now read with the usual layout: the first buttons as A, B, X, Y, then L,
  R, Select, Start, with the D-pad and the left stick. A device whose stick
  rests at one end (some keyboards and mice report themselves as joysticks) has
  its stick ignored, so the player does not walk on their own.
- The controller now also works while the game window is not focused, as when
  it was started from the setup window.

### Tested

- On Linux with a real Xbox Series controller and virtual ones (an Xbox 360
  pad, a generic USB pad, one with a stuck stick). Compiled for Windows, not yet
  tried with a controller there.

## v0.2.5 — Widescreen battles

**Downloads:** the same three setup programs; use these instead of the earlier
ones and run the setup again to rebuild the game (and the APK, on Android).

### New

- **Battles fill the wide screen** instead of having stretched sides. The
  battle scene is drawn wider than the DS screen: the background and the
  platforms continue past its edges, the HP boxes move out to the sides of the
  view, and the wild Pokémon slides over to the right as your own Pokémon is on
  the left. The trainer throwing the Poké Ball walks all the way off screen.
- Move effects stay with the Pokémon they belong to, and the message box is
  left where it is.

### Fixed

- **The battle strip vanished for a moment** between choosing FIGHT and the
  moves appearing, showing the message box under it.

### Known limitations

- Tried on 16:9 only; wider phone screens (20:9) are untested in battles.
- A move effect crossing the gap between the two Pokémon can look stretched
  there for a moment.

## v0.2.4 — Colour fixes

### Fixed

- **Washed-out colours on Windows** (#5): the game asked SDL for its OpenGL ES
  renderer, which on Windows (seen with AMD graphics) can convert every pixel
  as if it were linear light, so the whole picture looked pale. Windows now uses
  SDL's default, Direct3D.
- **The game was always at night.** The DS clock started at midnight on
  1 January 2000 on every launch, so the overworld always had night lighting.
  It now follows the computer's clock, as on a real DS, including after loading
  a quick save.

## v0.2.3 — Android (experimental)

**Downloads:** the same three setup programs; use these instead of the earlier
ones. There is no APK to download: the Android version contains the game's code,
so it is built from your own ROM on your PC, like the PC version.

### New

- **Build for Android** in the setup program (`--android` without a window).
  It downloads Google's Android NDK and SDL2 (once, checked against their
  published checksums), compiles the game for 64-bit ARM Android 7.0+, and makes
  a signed APK to copy to the phone or handheld and install. No Java or Android
  Studio is needed: the APK is packed and signed by `tools/android/apk.py`.
- **On Android:** full screen in landscape; on-screen buttons (D-pad, A/B/X/Y,
  L/R, Start, Select, Menu), hidden while a controller is being used and back at
  a touch; fingers on the picture touch the game's touch screen, several at
  once; Back opens the pause menu; the save is written when the app goes to the
  background; messages and frame timings go to `log.txt` in the app's storage.
- **Tested in Google's Android emulator** (Android 14): installs, updates over
  itself, loads a save, plays with the on-screen buttons and touch, pause menu.
  **Not yet tried on a real phone or handheld**: reports welcome, with
  `log.txt` if something is wrong.

## v0.2.2 — Windows fixes

**Downloads:** the same three setup programs as before; use these instead of the
earlier ones. Already built? Start the new setup program and press **Build**
once: only the changed files are recompiled and your save is kept.

### Fixed

- **Windows: progress was not saved** (#2). Only the first save ever reached
  `soulsilver.sav`; later ones were left in `soulsilver.sav.tmp`, because
  Windows does not let a file be renamed over an existing one. Saves now replace
  the file. If you lost progress this way, see the note below.
- **Windows: the build stopped with "junk at end of line"** in `rc_images.S`
  (#3). The generated assembly ended with a Linux-only line.
- **Windows: "Could not find a package configuration file provided by SDL2"**
  (#3). The setup program now uses MSYS2's CMake ahead of any other copy on the
  PATH, tells CMake where MSYS2's libraries are, and says when SDL2, libpng or
  zlib are missing.
- **Screen jumping around while saving** (#1). During "Saving a lot of
  data…" the layout fell back to the X menu's (the save card beside the
  overworld) and the picture flipped between widescreen and 4:3, because the
  game hardly runs anything else while it writes. The save screen now stays as
  it is until the save is written.
- **Clearer install instructions** in the setup program (#4): it says to open a
  terminal, has a button to copy the commands, and on SteamOS (Steam Deck)
  gives the container steps, as there programs cannot be installed directly.

### Getting back lost progress on Windows (#2)

Close the game, open `%LOCALAPPDATA%\ssrecomp`, rename `soulsilver.sav` to
`soulsilver.sav.old`, then rename `soulsilver.sav.tmp` to `soulsilver.sav`. The
`.tmp` file holds your latest save.

### Tested

- The whole game cross-compiled for Windows with MinGW and run under Wine:
  identical to the Linux build frame for frame, and saving in the game replaces
  the save file. Still not tried on a real Windows PC.

## v0.2.1 — 64-bit ARM Linux

**Downloads:** `ssrecomp-setup-linux-x86_64`,
`ssrecomp-setup-linux-aarch64.AppImage` (64-bit ARM Linux: Raspberry Pi 4/5
with a 64-bit OS, other arm64 boards and laptops) and
`ssrecomp-setup-windows-x86_64.exe` are setup programs, not the game: start
one, choose your own Pokémon SoulSilver (US) ROM, press Build, then Play. Use
these instead of the v0.2.0 ones.

### New

- **Setup program for 64-bit ARM Linux**, as an AppImage
  (`tools/make_appimage.sh`). The game compiles for arm64; cross-compiled and
  run under emulation it is identical to the x86 build frame for frame. Not yet
  tried on real ARM hardware.

### Fixed

- **The game would not compile on ARM, and would crash on older x86 CPUs**: the
  widescreen renderer was always built with AVX2 instructions. They are now
  used only on x86 CPUs that have them; nothing changes on those.
- The recompiler failed when its output folder was on another drive.

### Known limitations

- Windows and ARM builds not yet tried on real hardware (Windows under Wine,
  ARM under emulation).
- See v0.2.0 and v0.1.0 for the rest.

## v0.2.0 — build from your own ROM

**Downloads:** `ssrecomp-setup-linux-x86_64` and
`ssrecomp-setup-windows-x86_64.exe` are setup programs, not the game: start
one, choose your own Pokémon SoulSilver (US) ROM, press Build, then Play. A
compiler and a few libraries are needed; the program says which and how to get
them. A ready-built game cannot be offered, as it would contain the game's code.

### New

- **Setup programs for Linux and Windows**: one file each, made from this
  release's source (`tools/package_setup.py`). They carry the project's source
  and build the game in a folder of their own.
- **Setup window** (`ssrecomp_setup.py`): pick your ROM, press Build, press
  Play. It checks the ROM is the right game, says what is missing to compile
  and how to install it, picks the number of compile jobs from your memory, and
  shows the progress. `python3 ssrecomp_setup.py --rom <file>` does the same
  without a window.
- **No decompilation needed to play.** The code is recompiled straight from
  your ROM (`tools/ndsrom.py` reads and decompresses it); what the
  decompilation used to add comes from `layouts/soulsilver-us.json`, which holds
  addresses and checksums only. The result is identical to building from the
  decompilation. `setup.sh` remains for working on the game's source.
- **Windows (untested):** the code compiles with MinGW, and the setup window
  supports MSYS2 and copies the needed DLLs next to the game. Not yet tried on
  a Windows machine.

### Known limitations

- Tested on Linux only (Ubuntu 24.04 in a container on Bazzite).
- Only Pokémon SoulSilver (US).
- See v0.1.0 for the rest.

## v0.1.0 — first preview

The first public version. Playable from the start of a new game through the
early routes, towns and gyms; the rest of the game has not been played through
with it yet.

**No ready-made download.** A built program would contain the game's code, so
releases are source only: run `./setup.sh` with your own copy of Pokémon
SoulSilver (US) as described in the README.

### What's in it

- **Static recompilation** of the game's ARM9 code from pret/pokeheartgold's
  build output, running on the melonDS core. Checked against melonDS's
  interpreter instruction by instruction (`--lockstep`).
- **One screen, no switching.** Each situation has its own layout that takes the
  useful parts of both DS screens: the overworld with dialogue, the X menu beside
  the overworld, the bag, party, Pokédex, Pokégear, PC, shops, the intro and the
  starter choice.
- **Widescreen overworld:** the 3D world is drawn across the whole 16:9 view at
  a higher resolution (540–1440 lines, "WORLD DETAIL" in the pause menu); trees
  and buildings at the sides are drawn instead of popping in.
- **Battles across the whole screen**, with the touch-screen buttons as a strip
  along the bottom: FIGHT / BAG / POKéMON / RUN and the four moves, chosen with
  left and right, A to pick, B to go back.
- **60 fps:** in-between frames for the 3D scene, which the game updates 30
  times a second.
- **Controller first:** everything is reachable with buttons; a pause menu (Guide
  button or Esc) holds the settings, save states and fast forward.
- **Runs well:** about 9 ms of a 16.7 ms frame at 2560×1440 on a 6-core desktop
  CPU; the picture is composed on the graphics card.
- **`setup.sh`** installs what is missing, builds the game with the
  decompilation, checks it against the retail ROM's SHA-1 and compiles
  everything in one step.

### Known limitations

- Linux only so far (tested on Ubuntu 24.04 in a container on Bazzite).
  Windows, macOS and Android builds do not exist yet.
- Only Pokémon SoulSilver (US). HeartGold and other regions are not supported.
- Later parts of the game, and some screens (radio, contests, the Pokéathlon,
  wireless features), have not been checked and may show a generic two-screen
  layout.
- The widescreen picture has no edge-marking outlines; battles, menus and the
  intro stay 4:3 apart from the battle sides.
- The recompiled code is not yet faster than melonDS's own interpreter; making
  it so is future work.
