// GPL-3.0. DS map assets decoded from the owner's cartridge, as NdsArt.kt does.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "companion.h"
struct DsMapArt {
  std::vector<uint32_t> background,base;
  std::vector<std::vector<uint32_t>> blocks,heads;
  std::vector<uint32_t> cursor;
  std::vector<uint8_t> tiles,screen;
  std::vector<std::vector<uint32_t>> skins;
  int width=0,height=0,skin=-1,unlock=-1;
  uint64_t arrivals=0;
};
struct DsBoundlessTables {
  std::vector<std::string> species, moves, items, places;
  std::vector<std::array<int,2>> speciesTypes;
  std::vector<int> moveType, movePower;
  std::vector<uint8_t> movePp;
  std::vector<uint8_t> iconPalettes; // indexed by species id (0..1085)
  std::vector<uint16_t> nationalDex; // indexed by species id (0..1085)
};
DsBoundlessTables ds_boundless_tables(const uint8_t* rom, size_t romLen,
                                      uint32_t arm9Offset = 0, uint32_t arm9Size = 0,
                                      uint32_t newSpeciesOff = 0);

DsMapArt ds_map_art(const uint8_t* rom, size_t romLen, DsGame game = DsGame::Platinum, bool boundless = false);
inline DsMapArt ds_map_art(const std::vector<uint8_t>& rom, DsGame game = DsGame::Platinum) {
  return ds_map_art(rom.data(), rom.size(), game, false);
}
void ds_map_update(DsMapArt&,const DsCompanion&);
int ds_map_section(int x,int y);
const char* ds_map_name(int section);

// First 32x32 frame per national species; zero pixels are transparent.
std::vector<std::vector<uint32_t>> ds_party_icons(const uint8_t* rom, size_t romLen, DsGame game = DsGame::Platinum,
                                                  bool boundless = false, const uint8_t* boundlessPalettes = nullptr,
                                                  size_t boundlessPalCount = 0);
inline std::vector<std::vector<uint32_t>> ds_party_icons(const std::vector<uint8_t>& rom, DsGame game = DsGame::Platinum) {
  return ds_party_icons(rom.data(), rom.size(), game, false, nullptr, 0);
}

// Dex metadata and the compressed archives. Decode art and moves only for the open entry.
struct DsDexDetails {
  std::array<uint8_t,6> stats{}; // cartridge order: HP, ATK, DEF, SPE, SPA, SPD
  uint32_t heightDm=0,weightHg=0;
  int growth=-1;
  std::string category,description;
  std::array<uint8_t,13> machineBits{};
  bool hasMachines=false;
};
struct DsDexMove { int level,move; };
struct DsDexMachine { bool hm; int number,move; };
struct DsDexPage {
  std::vector<uint32_t> sprite;
  std::vector<DsDexMove> moves;
  std::vector<DsDexMachine> machines;
  int side=0;
};
struct DsDexEvolution { int from,to,method,param; };
struct DsDexArt {
  std::vector<DsDexDetails> details;
  std::vector<int> regional; // species by displayed regional number (Gen 5 starts at zero)
  std::vector<uint8_t> pictures,learnsets;
  std::vector<DsDexEvolution> evolutions;
  bool boundless=false;
};
DsDexArt ds_dex_art(const uint8_t* rom, size_t romLen, DsGame game, bool boundless = false);
inline DsDexArt ds_dex_art(const std::vector<uint8_t>& rom, DsGame game) {
  return ds_dex_art(rom.data(), rom.size(), game, false);
}
DsDexPage ds_dex_page(const DsDexArt&,DsGame,int species);
std::vector<DsDexMove> ds_level_moves(const DsDexArt&,DsGame,int species);
std::vector<DsDexEvolution> ds_dex_evolutions(const DsDexArt&,int species);

std::vector<std::vector<uint32_t>> ds_hud_item_icons(const uint8_t* rom, size_t romLen, DsGame game);
inline std::vector<std::vector<uint32_t>> ds_hud_item_icons(const std::vector<uint8_t>& rom, DsGame game) {
  return ds_hud_item_icons(rom.data(), rom.size(), game);
}
// Each move's base PP from the cart's move table (empty when it doesn't check out): the battle strip's max PP.
std::vector<uint8_t> ds_move_base_pp(const uint8_t* rom, size_t romLen, DsGame game);
inline std::vector<uint8_t> ds_move_base_pp(const std::vector<uint8_t>& rom, DsGame game) {
  return ds_move_base_pp(rom.data(), rom.size(), game);
}
