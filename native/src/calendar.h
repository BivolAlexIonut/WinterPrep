/** Sun, season, weather and temperature. Pure functions of (seed, time), so host and players agree without traffic. */
#pragma once
#include "util.h"
/** seconds in a day as most people play it; a winter may be set to run faster or slower */ constexpr double DAY = 1440, START_T = .36,
                                                                                                             SUN_DAY = 14.5, SEASON = 19;
constexpr int JUL = 7;
constexpr int TROLL_NIGHTS[3] = {5, 8, 11};
inline int dayOf(double t) { return ifloor(t) + 1; }
inline double hourOf(double t) { return (t - std::floor(t)) * 24; }
inline double noonAlt(double t) { return 1.5 + 8.5 * m::cos(2 * PI * t / SEASON); }
inline double sunAlt(double t) { return noonAlt(t) - 21 * (1 - m::cos((hourOf(t) - 12) / 24 * 2 * PI)); }
inline double dayLight(double t) { return smooth(-13, 3.5, sunAlt(t)); }
inline bool isNight(double t) { return sunAlt(t) < -11; }
inline bool isPolarNight(double t) { return noonAlt(t) < 0; }
enum class Sky : signed char { None = -1, Clear, Cloudy, Snow, Blizzard, Fog };
const char* skyName(Sky k);
Sky skyFrom(const std::string& s);
struct Weather {
  Sky kind = Sky::Clear;
  double snow = 0, wind = 0, cloud = 0, fog = 0, aurora = 0, windDir = 0;
};
Sky kindAt(int seed, int seg);
Weather weatherAt(int seed, double t, Sky force = Sky::None);
/** 0..1: a mild wind from the sea. It comes after the storms, and what has fallen sinks and runs away */
double thawAt(int seed, double t);
/** hours until the next blizzard, or -1 when none is due within a day */
double stormIn(int seed, double t);
double airTemp(int seed, double t, const Weather& w, int vardes = 0);
