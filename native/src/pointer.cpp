#include "pointer.h"
#include "util.h"
#include <cmath>
static constexpr int CELL = 96;
/** where each one points, in parts of its cell: see tools/rig/cursors.py */
static const double HOT[5][2] = {{.035, .035}, {.395, .045}, {.5, .36}, {.5, .5}, {.5, .5}};
static const char* const ICONS[] = {"i_stoneaxe", "i_pick", "i_sword", "i_hammer", "i_shovel", "i_rod"};
/** colours count by how much of them is there, so nothing dark creeps in at the edges */
struct Soft {
  int w, h;
  std::vector<float> p;
  Soft(int w_, int h_) : w(w_), h(h_), p((size_t)w_ * h_ * 4) {}
  /** lay a piece of a picture over this one, stretched into a box, averaged over what each dot covers */
  void lay(const Image& i, int sx, int sy, int sn, double x, double y, double n, const float* tint = nullptr) {
    for (int v = std::max(0, (int)y); v < std::min<double>(h, y + n); v++)
      for (int u = std::max(0, (int)x); u < std::min<double>(w, x + n); u++) {
        float a[4] = {};
        constexpr int S = 4;
        for (int j = 0; j < S; j++)
          for (int k = 0; k < S; k++) {
            const double q = ((u + (k + .5) / S - x) / n) * sn - .5, r = ((v + (j + .5) / S - y) / n) * sn - .5;
            const int q0 = (int)std::floor(q), r0 = (int)std::floor(r);
            for (int e = 0; e < 4; e++) {
              const int qx = q0 + (e & 1), ry = r0 + (e >> 1);
              if (qx < 0 || ry < 0 || qx >= sn || ry >= sn) continue;
              const float f = (float)((e & 1 ? q - q0 : 1 - q + q0) * (e >> 1 ? r - r0 : 1 - r + r0)) / (S * S);
              const uint8_t* c = &i.px[((size_t)(sy + ry) * i.w + sx + qx) * 4];
              const float t = c[3] / 255.f * f;
              for (int o = 0; o < 3; o++) a[o] += (tint ? tint[o] : c[o] / 255.f) * t;
              a[3] += t;
            }
          }
        float* d = &p[((size_t)v * w + u) * 4];
        for (int o = 0; o < 4; o++) d[o] = a[o] + d[o] * (1 - a[3]);
      }
  }
};
bool Pointer::ready() {
  if (tried) return !sheet.px.empty();
  tried = true;
  sheet = A.picture("cursors", 4);
  if (sheet.h != CELL || sheet.w != CELL * 5) sheet = {};
  const Image all = A.picture("icons", 4); // only the few that are shown are kept
  const int n = (int)std::size(ICONS), z = A.iconCols ? all.w / A.iconCols : 0;
  if (!z || sheet.px.empty()) return !sheet.px.empty();
  icons.w = z * n;
  icons.h = z;
  icons.px.assign((size_t)z * z * n * 4, 0);
  for (int i = 0; i < n; i++)
    if (auto q = A.iconAt.find(ICONS[i]); q != A.iconAt.end())
      for (int y = 0; y < z; y++) {
        const int sx = q->second % A.iconCols * z, sy = q->second / A.iconCols * z + y;
        if (sy < all.h) std::copy_n(&all.px[((size_t)sy * all.w + sx) * 4], z * 4, &icons.px[((size_t)y * icons.w + i * z) * 4]);
      }
  return true;
}
Image Pointer::look(Kind k, const Str& badge, bool down, int px) const {
  Soft s(px, px);
  const double z = down && k != Text ? .87 : 1, hx = HOT[k][0] * px, hy = HOT[k][1] * px; // it gives a little under the finger
  s.lay(sheet, k * CELL, 0, CELL, hx * (1 - z), hy * (1 - z), px * z);
  for (int i = 0; i < (int)std::size(ICONS); i++)
    if (badge == ICONS[i] && icons.h) {
      const double n = px * .56, x = px - n - 1, y = px - n - 1, e = std::max(1., px / 40.);
      static const float dark[3] = {.05f, .07f, .12f};
      for (int d = 0; d < 8; d++) s.lay(icons, i * icons.h, 0, icons.h, x + std::cos(d * .785) * e, y + std::sin(d * .785) * e, n, dark);
      s.lay(icons, i * icons.h, 0, icons.h, x, y, n);
    }
  Image o;
  o.w = o.h = px;
  o.px.resize((size_t)px * px * 4);
  for (size_t i = 0; i < o.px.size(); i += 4) {
    const float a = s.p[i + 3];
    for (int c = 0; c < 3; c++) o.px[i + c] = (uint8_t)std::lround(clamp(a > .002f ? s.p[i + c] / a : 0) * 255);
    o.px[i + 3] = (uint8_t)std::lround(clamp(a) * 255);
  }
  return o;
}
void Pointer::set(Kind k, const Str& badge, bool down, int px) {
  px = px ? std::min(CELL, std::max(24, px)) : 0;
  const Str key = px ? std::to_string(k) + badge + (down ? "!" : "/") + std::to_string(px) : Str();
  if (key == is) return;
  is = key;
  if (!px || !ready()) {
    SDL_SetCursor(SDL_GetDefaultCursor());
    return;
  }
  SDL_Cursor*& c = made[key];
  if (!c) {
    Image o = look(k, badge, down, px);
    if (SDL_Surface* f = SDL_CreateSurfaceFrom(px, px, SDL_PIXELFORMAT_RGBA32, o.px.data(), px * 4)) {
      c = SDL_CreateColorCursor(f, (int)(HOT[k][0] * px), (int)(HOT[k][1] * px));
      SDL_DestroySurface(f);
    }
  }
  SDL_SetCursor(c ? c : SDL_GetDefaultCursor());
}
Pointer::~Pointer() {
  SDL_SetCursor(SDL_GetDefaultCursor());
  for (auto& [k, c] : made)
    if (c) SDL_DestroyCursor(c);
}
