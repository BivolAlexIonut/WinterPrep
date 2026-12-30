/** Small float vectors and matrices for drawing. Column-major, right-handed, like OpenGL expects. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
struct V2 {
  float x = 0, y = 0;
};
struct V3 {
  float x = 0, y = 0, z = 0;
  V3() {}
  V3(double a, double b, double c) : x((float)a), y((float)b), z((float)c) {}
  explicit V3(double a) : V3(a, a, a) {}
  V3 operator+(V3 o) const { return {x + o.x, y + o.y, z + o.z}; }
  V3 operator-(V3 o) const { return {x - o.x, y - o.y, z - o.z}; }
  V3 operator*(double k) const { return {x * k, y * k, z * k}; }
  V3 operator*(V3 o) const { return {x * o.x, y * o.y, z * o.z}; }
  V3& operator+=(V3 o) { return *this = *this + o; }
};
struct V4 {
  float x = 0, y = 0, z = 0, w = 0;
  V4() {}
  V4(double a, double b, double c, double d) : x((float)a), y((float)b), z((float)c), w((float)d) {}
  V4(V3 v, double d) : x(v.x), y(v.y), z(v.z), w((float)d) {}
  V3 xyz() const { return {x, y, z}; }
};
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) {
  const float l = len(a);
  return l > 0 ? a * (1 / l) : a;
}
inline V3 mix(V3 a, V3 b, double t) { return a + (b - a) * t; }
struct Qt {
  float x = 0, y = 0, z = 0, w = 1;
};
inline Qt mul(Qt a, Qt b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Qt axis(V3 a, double r) {
  const float s = (float)std::sin(r / 2);
  return {a.x * s, a.y * s, a.z * s, (float)std::cos(r / 2)};
}
struct M4 {
  float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  M4 operator*(const M4& b) const {
    M4 o;
    for (int c = 0; c < 4; c++)
      for (int r = 0; r < 4; r++)
        o.m[c * 4 + r] = m[r] * b.m[c * 4] + m[4 + r] * b.m[c * 4 + 1] + m[8 + r] * b.m[c * 4 + 2] + m[12 + r] * b.m[c * 4 + 3];
    return o;
  }
  V3 at(V3 p) const {
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
  }
  V3 dir(V3 p) const {
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z, m[1] * p.x + m[5] * p.y + m[9] * p.z, m[2] * p.x + m[6] * p.y + m[10] * p.z};
  }
  V4 full(V3 p) const {
    return {(double)m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], (double)m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            (double)m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14], (double)m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
  }
  static M4 trs(V3 t, Qt q, V3 s) {
    const float x2 = q.x * 2, y2 = q.y * 2, z2 = q.z * 2, xx = q.x * x2, xy = q.x * y2, xz = q.x * z2, yy = q.y * y2, yz = q.y * z2,
                zz = q.z * z2, wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    M4 o;
    o.m[0] = (1 - yy - zz) * s.x;
    o.m[1] = (xy + wz) * s.x;
    o.m[2] = (xz - wy) * s.x;
    o.m[4] = (xy - wz) * s.y;
    o.m[5] = (1 - xx - zz) * s.y;
    o.m[6] = (yz + wx) * s.y;
    o.m[8] = (xz + wy) * s.z;
    o.m[9] = (yz - wx) * s.z;
    o.m[10] = (1 - xx - yy) * s.z;
    o.m[12] = t.x;
    o.m[13] = t.y;
    o.m[14] = t.z;
    return o;
  }
  static M4 move(V3 t) { return trs(t, {}, V3(1)); }
  static M4 rot(V3 a, double r) { return trs({}, axis(a, r), V3(1)); }
  static M4 persp(double fovy, double aspect, double n, double f) {
    M4 o;
    const double t = 1 / std::tan(fovy / 2);
    std::fill(o.m, o.m + 16, 0.f);
    o.m[0] = (float)(t / aspect);
    o.m[5] = (float)t;
    o.m[10] = (float)((f + n) / (n - f));
    o.m[11] = -1;
    o.m[14] = (float)(2 * f * n / (n - f));
    return o;
  }
  static M4 ortho(double w, double h, double n, double f) {
    M4 o;
    o.m[0] = (float)(1 / w);
    o.m[5] = (float)(1 / h);
    o.m[10] = (float)(-2 / (f - n));
    o.m[14] = (float)(-(f + n) / (f - n));
    return o;
  }
  static M4 look(V3 eye, V3 to, V3 up = {0, 1, 0}) {
    const V3 z = norm(eye - to), x = norm(cross(up, z)), y = cross(z, x);
    M4 o;
    o.m[0] = x.x;
    o.m[4] = x.y;
    o.m[8] = x.z;
    o.m[1] = y.x;
    o.m[5] = y.y;
    o.m[9] = y.z;
    o.m[2] = z.x;
    o.m[6] = z.y;
    o.m[10] = z.z;
    o.m[12] = -dot(x, eye);
    o.m[13] = -dot(y, eye);
    o.m[14] = -dot(z, eye);
    return o;
  }
  M4 inverse() const { // general, by cofactors
    M4 o;
    double a[16], b[16];
    for (int i = 0; i < 16; i++) {
      a[i] = m[i];
      b[i] = i % 5 == 0;
    }
    for (int c = 0; c < 4; c++) {
      int p = c;
      for (int r = c + 1; r < 4; r++)
        if (std::fabs(a[c * 4 + r]) > std::fabs(a[c * 4 + p])) p = r;
      for (int k = 0; k < 4; k++) {
        std::swap(a[k * 4 + c], a[k * 4 + p]);
        std::swap(b[k * 4 + c], b[k * 4 + p]);
      }
      const double d = a[c * 4 + c];
      if (d == 0) return o;
      for (int k = 0; k < 4; k++) {
        a[k * 4 + c] /= d;
        b[k * 4 + c] /= d;
      }
      for (int r = 0; r < 4; r++)
        if (r != c) {
          const double f = a[c * 4 + r];
          for (int k = 0; k < 4; k++) {
            a[k * 4 + r] -= f * a[k * 4 + c];
            b[k * 4 + r] -= f * b[k * 4 + c];
          }
        }
    }
    for (int i = 0; i < 16; i++) o.m[i] = (float)b[i];
    return o;
  }
};
/** yaw, then pitch, then roll: how things stand about in the world */
inline Qt yxz(double x, double y, double z) { return mul(mul(axis({0, 1, 0}, y), axis({1, 0, 0}, x)), axis({0, 0, 1}, z)); }
inline float unsrgb(float c) { return c <= .04045f ? c / 12.92f : std::pow((c + .055f) / 1.055f, 2.4f); }
/** colours are written as on the web and used as light */
inline V3 hexc(uint32_t h) { return {unsrgb((h >> 16 & 255) / 255.f), unsrgb((h >> 8 & 255) / 255.f), unsrgb((h & 255) / 255.f)}; }
inline V3 hexc(const std::string& h) { return hexc((uint32_t)std::strtoul(h.c_str() + (h[0] == '#'), nullptr, 16)); }
/** the turn inside a matrix without scale */
inline Qt fromM(const M4& a) {
  const float* m = a.m;
  const float t = m[0] + m[5] + m[10];
  if (t > 0) {
    const float s = std::sqrt(t + 1) * 2;
    return {(m[6] - m[9]) / s, (m[8] - m[2]) / s, (m[1] - m[4]) / s, s / 4};
  }
  if (m[0] > m[5] && m[0] > m[10]) {
    const float s = std::sqrt(1 + m[0] - m[5] - m[10]) * 2;
    return {s / 4, (m[4] + m[1]) / s, (m[8] + m[2]) / s, (m[6] - m[9]) / s};
  }
  if (m[5] > m[10]) {
    const float s = std::sqrt(1 + m[5] - m[0] - m[10]) * 2;
    return {(m[4] + m[1]) / s, s / 4, (m[9] + m[6]) / s, (m[8] - m[2]) / s};
  }
  const float s = std::sqrt(1 + m[10] - m[0] - m[5]) * 2;
  return {(m[8] + m[2]) / s, (m[9] + m[6]) / s, s / 4, (m[1] - m[4]) / s};
}
