#pragma once
#include "jsmath.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>
/** the valley is 768 m square, sampled every metre */
constexpr int HALF = 384, SPAN = HALF * 2, GRID = SPAN + 1;
inline double clamp(double v, double a = 0, double b = 1) { return v < a ? a : v > b ? b : v; }
inline double lrp(double a, double b, double t) { return a + (b - a) * t; }
inline double smooth(double a, double b, double v) {
  const double t = clamp((v - a) / (b - a));
  return t * t * (3 - 2 * t);
}
inline double dist(double ax, double az, double bx, double bz) { return m::hypot(ax - bx, az - bz); }
inline double wrapPi(double a) {
  a = std::fmod(a + PI, 2 * PI);
  return a < 0 ? a + PI : a - PI;
}
inline double turn(double a, double b, double mx) { return a + clamp(wrapPi(b - a), -mx, mx); }
inline double r2(double v) { return m::round(v * 100) / 100; }
inline double r3(double v) { return m::round(v * 1000) / 1000; }
inline double r1(double v) { return m::round(v * 10) / 10; }
inline int ifloor(double v) { return (int)std::floor(v); }
inline int iceil(double v) { return (int)std::ceil(v); }

struct Rng {
  uint32_t a;
  explicit Rng(uint32_t seed = 0) : a(seed) {}
  double operator()() {
    a += 0x6D2B79F5u;
    uint32_t t = (a ^ (a >> 15)) * (1u | a);
    t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t;
    return (t ^ (t >> 14)) / 4294967296.0;
  }
};
inline double hash3(int x, int y, int s) {
  uint32_t h = (uint32_t)x * 374761393u ^ (uint32_t)y * 668265263u ^ (uint32_t)s * 1274126177u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  return h / 4294967296.0;
}
inline double noise(double x, double y, int s) {
  const double fx = std::floor(x), fy = std::floor(y), xf = x - fx, yf = y - fy, u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
  const int xi = (int)fx, yi = (int)fy;
  return lrp(lrp(hash3(xi, yi, s), hash3(xi + 1, yi, s), u), lrp(hash3(xi, yi + 1, s), hash3(xi + 1, yi + 1, s), u), v) * 2 - 1;
}
inline double fbm(double x, double y, int s, int o = 4) {
  double a = .5, f = 1, r = 0;
  for (int i = 0; i < o; i++) {
    r += a * noise(x * f, y * f, s + i * 17);
    a *= .5;
    f *= 2.03;
  }
  return r;
}
struct Vec2d {
  double x = 0, z = 0;
};
struct Seg {
  double d, t;
};
/** distance from p to segment ab, and how far along it */
inline Seg segDist(double px, double pz, double ax, double az, double bx, double bz) {
  const double dx = bx - ax, dz = bz - az, l = dx * dx + dz * dz, t = clamp(((px - ax) * dx + (pz - az) * dz) / (l ? l : 1));
  return {m::hypot(px - ax - dx * t, pz - az - dz * t), t};
}
inline bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
inline std::string lower(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c += 32;
  return s;
}
/** numbers as people write them: no trailing zeros */
std::string num(double v, int decimals = 2);
std::string fmt(const char* f, ...);
template <class T, class V> bool has(const std::vector<T>& l, const V& v) {
  for (const auto& q : l)
    if (q == v) return true;
  return false;
}
