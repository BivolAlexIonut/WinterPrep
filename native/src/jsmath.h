/** The same arithmetic on every machine: a valley grown from a seed on one computer must match, bit for bit,
 *  the one a friend grows from the same seed. Also mirrors a few JavaScript rounding rules. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
extern "C" {
double fd_sin(double);
double fd_cos(double);
double fd_atan2(double, double);
double fd_pow(double, double);
}
constexpr double PI = 3.14159265358979323846;
namespace m {
inline double sin(double v) { return fd_sin(v); }
inline double cos(double v) { return fd_cos(v); }
inline double atan2(double y, double x) { return fd_atan2(y, x); }
inline double pow(double a, double b) { return fd_pow(a, b); }
inline double round(double v) { return std::floor(v + .5); }
inline double sign(double v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
inline double hypot(double a, double b) {
  a = std::fabs(a);
  b = std::fabs(b);
  const double mx = a > b ? a : b;
  if (mx == 0) return 0;
  double sum = 0, comp = 0;
  for (double v : {a / mx, b / mx}) {
    const double s = v * v - comp, p = sum + s;
    comp = (p - sum) - s;
    sum = p;
  }
  return std::sqrt(sum) * mx;
}
}
