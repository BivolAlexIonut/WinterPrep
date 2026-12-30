/** What the parts of ui share among themselves. */
#pragma once
#include "ui.h"
#include "notes.h"
using namespace pal;
inline const std::pair<const char*, uint32_t> PINS[5] = {
    {"Mark", 0xc23b32}, {"Wood", 0x7a5a2c}, {"Ore", 0x5b6b80}, {"Food", 0x4d8a4a}, {"Danger", 0xe08a2a}};
inline Str S(int n) { return std::to_string(n); }
inline Str qty(int n, const Str& i) {
  static const std::unordered_map<Str, Str> MANY{
      {"stick", "sticks"},          {"log", "logs"},        {"stone", "stones"},     {"plank", "planks"},
      {"iron", "iron bars"},        {"hide", "hides"},      {"pelt", "thick pelts"}, {"antler", "antlers"},
      {"torch", "torches"},         {"dfish", "stockfish"}, {"cloth", "wool cloth"}, {"rope", "ropes"},
      {"steel", "steel bars"},      {"leather", "leather"}, {"bone", "bones"},       {"glass", "glass panes"},
      {"whitepelt", "white pelts"}, {"arrow", "arrows"}};
  auto m = MANY.find(i);
  return S(n) + " " + (n > 1 && m != MANY.end() ? m->second : lower(ITEM(i).name));
}
inline const std::unordered_map<Str, std::pair<const char*, uint32_t>> MARK{
    {"drift", {"boat", 0x2f6fa8}},  {"star", {"star", 0xb98a1e}},  {"whale", {"whale", 0x4a6a80}}, {"pedlar", {"cart", 0x7a4a26}},
    {"crew", {"person", 0x2f7a46}}, {"tracks", {"paw", 0x6b4a86}}, {"lair", {"skull", 0x9a2a24}}};
