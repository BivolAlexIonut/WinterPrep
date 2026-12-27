/** Sounds with a body: throats, blows, hooves, drums. Each is worked out once, in the background, and played from memory. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>
constexpr double FR = 24000;
/** mono, 24 kHz, peak near one; empty when there is no such sound. `take` gives another performance of the same thing */
std::vector<float> foley(const std::string& name, uint32_t take);
/** everything there is, most needed first */
const std::vector<std::string>& foleyNames();
/** which throat a creature has, and how much higher or lower than usual it speaks */
struct Throat { const char* kind; double pitch; }; Throat throatOf(const std::string& creature);
/** what a blow meets: flesh, stone, bone, shell, ice */ const char* hideOf(const std::string& creature);
