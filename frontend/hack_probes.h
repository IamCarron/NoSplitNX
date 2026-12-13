// Where a ROM hack rebuilt from the decompilation keeps the functions FullDex watches.
// Such a hack keeps most of HeartGold's code but moves it (and changes some of it), so the
// probes placed at HeartGold's addresses never run there and the one-screen layouts, the wide
// overworld and the rest go unrecognised. Each address was found by matching the function's
// code in the hack against SoulSilver's (bindings to other functions and constants left out);
// a function the hack changed is not listed, and its probe is left off.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace HackProbes
{
struct Probe
{
    const char* section; // the SoulSilver section and address the probe is placed at otherwise
    uint32_t ssAddr;
    int overlay;         // the hack's own overlay number, -1 for the main program
    uint32_t addr;       // where the hack has that function (Thumb)
};
struct Hack
{
    const char* code;  // the ROM header's game code
    uint32_t arm9Size; // the ROM header's ARM9 size, which tells this build of the hack
    const char* title;
    const Probe* probes;
    unsigned count;
};

// Origin HeartGold 4.0.3 (Discord: supersora22): the watched functions (tools/focus_symbols.txt) and
// the applications' main, start and end functions (gen/apps_table.cpp). Not found, changed by the hack
// (their probes are left off): Battle, Battle.exit, Battle.init, BattleInput_CheckTouch,
// GearConfigure.exit, GearPhone.exit, GearRadio.exit, GeonetGlobe, NintendoWifiConnect, OptionsMenu,
// PartyMenu, PhotoAlbum, PokeathlonMedals, PokeathlonMedals.exit, Pokedex.init, PokemonSummary,
// SafariDecoration, Task_StartMenu, Task_StartMenu_WaitApp, TitleScreen, TitleScreen.exit,
// TitleScreen.init, UnownReport, VoltorbFlip, WirelessTradeSelectMon, sub_0203D264, sub_0203D2EC.
inline const Probe kOriginHeartGold403[] = {
    {"main", 0x020186A4u, -1, 0x02017E48u}, // TouchscreenListMenu_HandleInput
    {"main", 0x0203D288u, -1, 0x0203C900u}, // sub_0203D288
    {"main", 0x0203D2CCu, -1, 0x0203C944u}, // sub_0203D2CC
    {"main", 0x0203D304u, -1, 0x0203C97Cu}, // sub_0203D304
    {"touch_save_app", 0x0225D984u, 31, 0x02261BE4u}, // TouchSaveApp_HandleSaveConfirmation
    {"OVY_27", 0x0225C434u, 28, 0x0225EC74u}, // ov27_0225C434
    {"OVY_31", 0x0225D7A0u, 32, 0x02261A10u}, // ov31_0225D7A0
    {"main", 0x02025204u, -1, 0x02025814u}, // TouchscreenHitbox_FindRectAtTouchHeld
    {"main", 0x02025224u, -1, 0x02025834u}, // TouchscreenHitbox_FindRectAtTouchNew
    {"main", 0x0202529Cu, -1, 0x020258ACu}, // TouchscreenHitbox_FindHitboxAtTouchNew
    {"main", 0x02025244u, -1, 0x02025854u}, // TouchscreenHitbox_FindHitboxAtTouchHeld
    {"main", 0x020252F4u, -1, 0x02025904u}, // TouchscreenHitbox_TouchHeldIsIn
    {"main", 0x02025320u, -1, 0x02025930u}, // TouchscreenHitbox_TouchNewIsIn
    {"field", 0x021E5BE4u, 1, 0x021E4C50u}, // FieldMap_Main
    {"main", 0x02075D08u, -1, 0x020743C0u}, // EvolutionScene_Task
    {"main", 0x02027C18u, -1, 0x02028090u}, // HandleWriteSaveAsync_NormalData
    {"main", 0x02028968u, -1, 0x02028DE8u}, // HandleWriteSaveAsync_PCBoxes
    {"OVY_41", 0x0224BACCu, 42, 0x02247D40u}, // AccessoryPortrait
    {"OVY_41", 0x0224BA10u, 42, 0x02247C84u}, // AccessoryPortrait.init
    {"OVY_41", 0x0224BBA4u, 42, 0x02247E18u}, // AccessoryPortrait.exit
    {"OVY_110", 0x021E5974u, 101, 0x021E49F4u}, // AlphPuzzle
    {"OVY_110", 0x021E5900u, 101, 0x021E4980u}, // AlphPuzzle.init
    {"OVY_110", 0x021E59F4u, 101, 0x021E4A74u}, // AlphPuzzle.exit
    {"OVY_58", 0x02237924u, 54, 0x02200844u}, // ApricornBox
    {"OVY_58", 0x022378E4u, 54, 0x02200804u}, // ApricornBox.init
    {"OVY_58", 0x0223799Cu, 54, 0x022008BCu}, // ApricornBox.exit
    {"OVY_15", 0x021F9608u, 17, 0x021F8968u}, // Bag
    {"OVY_15", 0x021F9380u, 17, 0x021F86E0u}, // Bag.init
    {"OVY_15", 0x021F982Cu, 17, 0x021F8B8Cu}, // Bag.exit
    {"OVY_84", 0x0223DEB8u, 81, 0x02239E58u}, // BattleArcadeGameBoard
    {"OVY_84", 0x0223DD60u, 81, 0x02239D00u}, // BattleArcadeGameBoard.init
    {"OVY_84", 0x0223DFF0u, 81, 0x02239F90u}, // BattleArcadeGameBoard.exit
    {"OVY_16", 0x022019B8u, 18, 0x02200CD8u}, // BerryPots
    {"OVY_16", 0x0220196Cu, 18, 0x02200C8Cu}, // BerryPots.init
    {"OVY_16", 0x02201A04u, 18, 0x02200D24u}, // BerryPots.exit
    {"OVY_111", 0x021E59B8u, 102, 0x021E4A38u}, // BugContestSwapMon
    {"OVY_111", 0x021E5900u, 102, 0x021E4980u}, // BugContestSwapMon.init
    {"OVY_111", 0x021E5960u, 102, 0x021E49E0u}, // BugContestSwapMon.exit
    {"certificates_app", 0x021E59ECu, 75, 0x021E4A6Cu}, // Certificates
    {"certificates_app", 0x021E5900u, 75, 0x021E4980u}, // Certificates.init
    {"certificates_app", 0x021E5B24u, 75, 0x021E4BA4u}, // Certificates.exit
    {"main", 0x020921E4u, -1, 0x02091880u}, // CheckSave
    {"main", 0x020921A4u, -1, 0x02091840u}, // CheckSave.init
    {"main", 0x02092288u, -1, 0x02091924u}, // CheckSave.exit
    {"OVY_61", 0x021E5A38u, 57, 0x021E4AB8u}, // ChooseStarter
    {"OVY_61", 0x021E5900u, 57, 0x021E4980u}, // ChooseStarter.init
    {"OVY_61", 0x021E5F74u, 57, 0x021E4FF4u}, // ChooseStarter.exit
    {"main", 0x0203DEBCu, -1, 0x0203D54Cu}, // ContinueFieldsys
    {"main", 0x0203DE74u, -1, 0x0203D504u}, // ContinueFieldsys.init
    {"credits", 0x021E5B60u, 73, 0x021E4BE0u}, // Credits
    {"credits", 0x021E5900u, 73, 0x021E4980u}, // Credits.init
    {"credits", 0x021E5AA0u, 73, 0x021E4B20u}, // Credits.exit
    {"main", 0x02091D18u, -1, 0x020913B4u}, // DeleteSave
    {"main", 0x02091CDCu, -1, 0x02091378u}, // DeleteSave.init
    {"main", 0x02091E34u, -1, 0x020914D0u}, // DeleteSave.exit
    {"OVY_102", 0x021E77B8u, 93, 0x021E6838u}, // EasyChat
    {"OVY_102", 0x021E7740u, 93, 0x021E67C0u}, // EasyChat.init
    {"OVY_102", 0x021E7868u, 93, 0x021E68E8u}, // EasyChat.exit
    {"main", 0x02096608u, -1, 0x02095C20u}, // Frontier
    {"main", 0x020965A4u, -1, 0x02095BBCu}, // Frontier.init
    {"main", 0x0209673Cu, -1, 0x02095D54u}, // Frontier.exit
    {"pokegear_app", 0x021EE924u, 92, 0x021ED988u}, // GearConfigure
    {"pokegear_app", 0x021EE8E8u, 92, 0x021ED94Cu}, // GearConfigure.init
    {"pokegear_app", 0x021E779Cu, 92, 0x021E681Cu}, // GearMap
    {"pokegear_app", 0x021E7740u, 92, 0x021E67C0u}, // GearMap.init
    {"pokegear_app", 0x021E7834u, 92, 0x021E68B4u}, // GearMap.exit
    {"pokegear_app", 0x021EF890u, 92, 0x021EE8ECu}, // GearPhone
    {"pokegear_app", 0x021EF848u, 92, 0x021EE8A4u}, // GearPhone.init
    {"pokegear_app", 0x021F44BCu, 92, 0x021F3464u}, // GearRadio
    {"pokegear_app", 0x021F4480u, 92, 0x021F3428u}, // GearRadio.init
    {"OVY_69", 0x021E5900u, 66, 0x021E4980u}, // GeonetGlobe.init
    {"OVY_69", 0x021E6080u, 66, 0x021E50A0u}, // GeonetGlobe.exit
    {"OVY_64", 0x021E5A18u, 61, 0x021E4A98u}, // HallOfFameShowcase
    {"OVY_64", 0x021E5900u, 61, 0x021E4980u}, // HallOfFameShowcase.init
    {"OVY_64", 0x021E59C8u, 61, 0x021E4A48u}, // HallOfFameShowcase.exit
    {"OVY_95", 0x021E6E88u, 86, 0x021E5F08u}, // HatchEgg
    {"OVY_95", 0x021E6D70u, 86, 0x021E5DF0u}, // HatchEgg.init
    {"OVY_95", 0x021E6F0Cu, 86, 0x021E5F8Cu}, // HatchEgg.exit
    {"intro_title", 0x021E6C08u, 56, 0x021E5D0Cu}, // IntroMovie
    {"intro_title", 0x021E6B68u, 56, 0x021E5C6Cu}, // IntroMovie.init
    {"intro_title", 0x021E6CFCu, 56, 0x021E5E00u}, // IntroMovie.exit
    {"main", 0x02097BACu, -1, 0x020970F4u}, // LegendaryCinematic
    {"main", 0x02097B78u, -1, 0x020970C0u}, // LegendaryCinematic.init
    {"main", 0x02097BD0u, -1, 0x02097118u}, // LegendaryCinematic.exit
    {"OVY_74", 0x022289D4u, 71, 0x02224C58u}, // MainMenu
    {"OVY_74", 0x02228920u, 71, 0x02224BA4u}, // MainMenu.init
    {"OVY_74", 0x02228C60u, 71, 0x02224EE4u}, // MainMenu.exit
    {"OVY_74", 0x02229294u, 71, 0x02225518u}, // MainMenu_SelectOption_ConnectToRanger
    {"OVY_74", 0x02229200u, 71, 0x02225484u}, // MainMenu_SelectOption_ConnectToRanger.init
    {"OVY_74", 0x02229450u, 71, 0x022256D4u}, // MainMenu_SelectOption_ConnectToRanger.exit
    {"OVY_74", 0x022332F8u, 71, 0x0222F68Cu}, // MainMenu_SelectOption_MigrateFromAgb
    {"OVY_74", 0x02233234u, 71, 0x0222F5C8u}, // MainMenu_SelectOption_MigrateFromAgb.init
    {"OVY_74", 0x022338D8u, 71, 0x0222FC6Cu}, // MainMenu_SelectOption_MigrateFromAgb.exit
    {"OVY_74", 0x0222C2ECu, 71, 0x022286A0u}, // MainMenu_SelectOption_MysteryGift
    {"OVY_74", 0x0222AE6Cu, 71, 0x02227228u}, // MainMenu_SelectOption_MysteryGift.init
    {"OVY_74", 0x0222CD94u, 71, 0x02229148u}, // MainMenu_SelectOption_MysteryGift.exit
    {"OVY_62", 0x021E5A1Cu, 59, 0x021E4A9Cu}, // MicTest
    {"OVY_62", 0x021E5900u, 59, 0x021E4980u}, // MicTest.init
    {"OVY_62", 0x021E59C0u, 59, 0x021E4A40u}, // MicTest.exit
    {"main", 0x02082B20u, -1, 0x020817F0u}, // NamingScreen
    {"main", 0x02082908u, -1, 0x020815A8u}, // NamingScreen.init
    {"main", 0x02082EE8u, -1, 0x02081BB4u}, // NamingScreen.exit
    {"main", 0x0203DEA4u, -1, 0x0203D534u}, // NewGameFieldsys.init
    {"OVY_72", 0x02237E20u, 69, 0x02200D40u}, // NintendoWifiConnect.init
    {"OVY_72", 0x02238070u, 69, 0x02200F90u}, // NintendoWifiConnect.exit
    {"OVY_53", 0x021E5994u, 49, 0x021E4A20u}, // OakSpeech
    {"OVY_53", 0x021E5900u, 49, 0x021E4980u}, // OakSpeech.init
    {"OVY_53", 0x021E5B48u, 49, 0x021E4BD4u}, // OakSpeech.exit
    {"options_app", 0x021E5900u, 50, 0x021E4980u}, // OptionsMenu.init
    {"options_app", 0x021E5A10u, 50, 0x021E4A68u}, // OptionsMenu.exit
    {"OVY_14", 0x021E596Cu, 16, 0x021E49ECu}, // PCBox
    {"OVY_14", 0x021E5900u, 16, 0x021E4980u}, // PCBox.init
    {"OVY_14", 0x021E5988u, 16, 0x021E4A08u}, // PCBox.exit
    {"OVY_43", 0x02229FB4u, 44, 0x02226014u}, // PalPad
    {"OVY_43", 0x02229EE0u, 44, 0x02225F40u}, // PalPad.init
    {"OVY_43", 0x0222A0ACu, 44, 0x0222610Cu}, // PalPad.exit
    {"main", 0x02078E30u, -1, 0x02076E9Cu}, // PartyMenu.init
    {"main", 0x020795E0u, -1, 0x02077654u}, // PartyMenu.exit
    {"OVY_109", 0x021E5900u, 100, 0x021E4980u}, // PhotoAlbum.init
    {"OVY_109", 0x021E59F0u, 100, 0x021E4A70u}, // PhotoAlbum.exit
    {"OVY_96", 0x021E5A40u, 87, 0x021E4AC0u}, // PokeathlonCourse
    {"OVY_96", 0x021E5900u, 87, 0x021E4980u}, // PokeathlonCourse.init
    {"OVY_96", 0x021E5B88u, 87, 0x021E4C08u}, // PokeathlonCourse.exit
    {"OVY_99", 0x021E5A38u, 90, 0x021E4AB8u}, // PokeathlonCourseRecord
    {"OVY_99", 0x021E5900u, 90, 0x021E4980u}, // PokeathlonCourseRecord.init
    {"OVY_99", 0x021E5A04u, 90, 0x021E4A84u}, // PokeathlonCourseRecord.exit
    {"OVY_99", 0x021E83F4u, 90, 0x021E7448u}, // PokeathlonEventRecord
    {"OVY_99", 0x021E8304u, 90, 0x021E7358u}, // PokeathlonEventRecord.init
    {"OVY_99", 0x021E83ACu, 90, 0x021E7400u}, // PokeathlonEventRecord.exit
    {"OVY_99", 0x021E7818u, 90, 0x021E6868u}, // PokeathlonMedals.init
    {"OVY_99", 0x021E6888u, 90, 0x021E5908u}, // PokeathlonUnkApp
    {"OVY_99", 0x021E677Cu, 90, 0x021E57FCu}, // PokeathlonUnkApp.init
    {"OVY_99", 0x021E6840u, 90, 0x021E58C0u}, // PokeathlonUnkApp.exit
    {"OVY_18", 0x021E5B60u, 5, 0x021E4BB8u}, // Pokedex
    {"OVY_18", 0x021E5B7Cu, 5, 0x021E4BD4u}, // Pokedex.exit
    {"pokegear", 0x021E6520u, 91, 0x021E55A0u}, // Pokegear
    {"pokegear", 0x021E642Cu, 91, 0x021E54ACu}, // Pokegear.init
    {"pokegear", 0x021E65BCu, 91, 0x021E563Cu}, // Pokegear.exit
    {"main", 0x02088298u, -1, 0x02087324u}, // PokemonSummary.init
    {"main", 0x0208856Cu, -1, 0x02087634u}, // PokemonSummary.exit
    {"OVY_63", 0x0221BF88u, 60, 0x021E4F08u}, // RegisterHallOfFame
    {"OVY_63", 0x0221BE20u, 60, 0x021E4DA0u}, // RegisterHallOfFame.init
    {"OVY_63", 0x0221BF28u, 60, 0x021E4EA8u}, // RegisterHallOfFame.exit
    {"OVY_108", 0x021E5978u, 99, 0x021E49F8u}, // SafariAreaCustomizer
    {"OVY_108", 0x021E5900u, 99, 0x021E4980u}, // SafariAreaCustomizer.init
    {"OVY_108", 0x021E5948u, 99, 0x021E49C8u}, // SafariAreaCustomizer.exit
    {"OVY_108", 0x021E8850u, 99, 0x021E78C4u}, // SafariDecoration.init
    {"OVY_108", 0x021E88C4u, 99, 0x021E7938u}, // SafariDecoration.exit
    {"OVY_87", 0x021E59B4u, 84, 0x021E4A34u}, // ScratchOffCards
    {"OVY_87", 0x021E5900u, 84, 0x021E4980u}, // ScratchOffCards.init
    {"OVY_87", 0x021E5AC0u, 84, 0x021E4B40u}, // ScratchOffCards.exit
    {"pokegear_app", 0x021ED8B4u, 92, 0x021EC918u}, // TownMap
    {"pokegear_app", 0x021ED7F8u, 92, 0x021EC85Cu}, // TownMap.init
    {"pokegear_app", 0x021ED924u, 92, 0x021EC988u}, // TownMap.exit
    {"OVY_71", 0x02246BB8u, 68, 0x0220FD78u}, // TradeSequence
    {"OVY_71", 0x02246960u, 68, 0x0220FB20u}, // TradeSequence.init
    {"OVY_71", 0x02246B58u, 68, 0x0220FD18u}, // TradeSequence.exit
    {"trainer_card", 0x021E595Cu, 46, 0x021E49DCu}, // TrainerCard
    {"trainer_card", 0x021E5924u, 46, 0x021E49A4u}, // TrainerCard.init
    {"trainer_card", 0x021E59A8u, 46, 0x021E4A28u}, // TrainerCard.exit
    {"trainer_card_signature", 0x021E8248u, 48, 0x021E71C0u}, // TrainerCardSignature
    {"trainer_card_signature", 0x021E80C0u, 38, 0x021E4980u}, // TrainerCardSignature.init
    {"trainer_card_signature", 0x021E82ACu, 48, 0x021E7224u}, // TrainerCardSignature.exit
    {"OVY_113", 0x021E5900u, 104, 0x021E4980u}, // UnownReport.init
    {"OVY_113", 0x021E59C8u, 104, 0x021E4A48u}, // UnownReport.exit
    {"voltorb_flip", 0x021E82A8u, 102, 0x021E4980u}, // VoltorbFlip.init
    {"voltorb_flip", 0x021E8308u, 102, 0x021E49E0u}, // VoltorbFlip.exit
    {"OVY_65", 0x0221BE20u, 62, 0x021E4DA0u}, // WirelessTradeSelectMon.init
    {"OVY_65", 0x0221CD74u, 62, 0x021E5CF8u}, // WirelessTradeSelectMon.exit
};

inline const Hack kHacks[] = {
    {"IPKJ", 0x001138C4u, "Origin HeartGold 4.0.3", kOriginHeartGold403, sizeof kOriginHeartGold403 / sizeof kOriginHeartGold403[0]},
};

// The hack this ROM is, from its header, or null.
inline const Hack* Find(const char* romPath)
{
    FILE* f = fopen(romPath, "rb");
    if (!f) return nullptr;
    unsigned char h[0x30] = {};
    const bool ok = fread(h, 1, sizeof h, f) == sizeof h;
    fclose(f);
    if (!ok) return nullptr;
    uint32_t arm9Size;
    memcpy(&arm9Size, h + 0x2C, 4);
    for (const Hack& hack : kHacks)
        if (!memcmp(h + 0x0C, hack.code, 4) && arm9Size == hack.arm9Size) return &hack;
    return nullptr;
}
}
