/** Flat drawing for the interface: boxes, text, icons. Everything on screen goes out in one draw call.
 *  Positions are in interface units; `scale` turns them into pixels. */
#pragma once
#include <set>
#include "assets.h"
#include <memory>
struct Rect {
  double x = 0, y = 0, w = 0, h = 0;
  bool has(double px, double py) const { return px >= x && py >= y && px < x + w && py < y + h; }
  Rect in(double d) const { return {x + d, y + d, w - 2 * d, h - 2 * d}; }
};
struct Col {
  uint8_t r = 0, g = 0, b = 0, a = 0;
  Col() {}
  Col(uint32_t h, double al = 1) : r(h >> 16 & 255), g(h >> 8 & 255), b(h & 255), a((uint8_t)(al * 255 + .5)) {}
  Col fade(double k) const {
    Col c = *this;
    c.a = (uint8_t)(c.a * k);
    return c;
  }
};
enum Font { PLAIN, BOLD, HEAVY, TITLE };
namespace pal {
constexpr uint32_t night = 0x0c1626, panel = 0x15253d, line = 0x33496b, snow = 0xeef4fb, mute = 0xa9bbd3, red = 0xc23b32, ember = 0xff9a48,
                   gold = 0xf0c069, ice = 0x8fd0f0, ok = 0x9fd8a0, bad = 0xff9d8e, soft = 0xc5d3e6, blue = 0x2a4166, dark = 0x0f1d33;
}
class Canvas {
  public:
  double W = 0, H = 0, scale = 1;
  bool dry = false; /** everything drawn is multiplied by this */
  /** pictures that were asked for and are not there; the played tests fail on them */ std::set<Str> lost;
  double alpha = 1;
  bool init(Str& why);
  void begin(double pw, double ph, double scale);
  void flush(GLuint fbo, int pw, int ph);
  void box(Rect r, Col c, double rad = 0, Col line = {}, double lw = 0) { box(r, c, c, rad, line, lw); }
  void box(Rect r, Col top, Col bottom, double rad, Col line = {}, double lw = 0, bool across = false); /** a straight stroke */
  void line(double x0, double y0, double x1, double y1, double w, Col c);
  void shadow(Rect r, double rad, double blur, Col c);
  void disc(double x, double y, double r, Col c, Col line = {}, double lw = 0) { box({x - r, y - r, r * 2, r * 2}, c, r, line, lw); }
  /** part of a circle, clockwise from the top */
  void ring(double x, double y, double r, double thick, double part, Col c, Col rest);
  void icon(const Str& name, double x, double y, double s, double al = 1, double grey = 0);
  void sign(const Str& name, double x, double y, double s, Col c, double rot = 0);
  void knit(double x, double y, double w, double h = 14);
  void pattern(Rect r, int k, Col a, Col b);
  void planks(Rect r, double rad);
  void frost(double k); /** a picture is about to be deleted */
  void unhang(GLuint tex) {
    if (image == tex) image = 0;
  }
  void picture(Rect r, GLuint tex, std::array<double, 4> uv = {0, 0, 1, 1}) {
    image = tex;
    put(r, 4, {}, {}, {}, 0, 0, 0, uv);
  }
  /** a picture with nothing behind it; `ink` turns it into a silhouette of one colour */ void photo(Rect r, GLuint tex, double ink = 0,
                                                                                                     Col c = {}) {
    image = tex;
    put(r, 4, Col(0xffffff), c, {}, 1, ink, 0, {0, 1, 1, 0});
  }
  /** text on one line; y is the top of a line `lh` high */
  double text(const Str& s, double x, double y, double size, Col c, Font f = PLAIN, double lh = 0, bool glow = false);
  double width(const Str& s, double size, Font f = PLAIN);
  void center(const Str& s, double cx, double y, double size, Col c, Font f = PLAIN, double lh = 0, bool glow = false) {
    text(s, cx - width(s, size, f) / 2, y, size, c, f, lh, glow);
  }
  void right(const Str& s, double rx, double y, double size, Col c, Font f = PLAIN, double lh = 0, bool glow = false) {
    text(s, rx - width(s, size, f), y, size, c, f, lh, glow);
  }
  std::vector<Str> wrap(const Str& s, double w, double size, Font f = PLAIN); /** wrapped text; returns its height */
  double para(const Str& s, double x, double y, double w, double size, Col c, Font f = PLAIN, double lh = 0);
  double paraH(const Str& s, double w, double size, Font f = PLAIN, double lh = 0) {
    return wrap(s, w, size, f).size() * (lh ? lh : size * 1.35);
  }
  Str fit(const Str& s, double w, double size, Font f = PLAIN);
  /** draw what follows larger or smaller about a point, and shifted. Nests */ void push(double cx, double cy, double k, double dx = 0,
                                                                                         double dy = 0);
  void pop();
  size_t mark() const { return q.size(); } /** shapes drawn since a mark, to be shown once more while they fade */
  struct Echo;
  std::shared_ptr<Echo> keep(size_t from) const;
  void replay(const Echo& e, double cx, double cy, double k, double dy, double al);
  void clip(Rect r);
  void unclip();
  Rect clipped() const { return clips.empty() ? Rect{0, 0, W, H} : clips.back(); }

  private:
  struct Q {
    float r[4], uv[4], clip[4], par[4];
    Col a, b, c;
    float turn;
  };
  struct Glyph {
    float u0, v0, u1, v1;
    int w, h, ox, oy;
    float adv;
  };
  struct Face {
    std::vector<uint8_t> data;
    std::vector<uint8_t> info;
    double asc = .9, desc = -.3;
  };
  void put(Rect r, int kind, Col a, Col b, Col c, double p0, double p1, double turn, std::array<double, 4> uv);
  const Glyph& glyph(Font f, int px, uint32_t cp, int sub);
  double advance(Font f, double size, uint32_t cp);
  std::vector<Q> q;
  std::vector<Rect> clips, clipsW;
  struct Warp {
    double k = 1, x = 0, y = 0;
  };
  std::vector<Warp> warps;
  Warp wp;
  Face faces[4];
  std::unordered_map<uint64_t, Glyph> cache;
  GLuint atlas = 0, signs = 0, image = 0, vao = 0, vbo = 0;
  int sx = 0, sy = 0, rowH = 0, signN = 1;
  std::unordered_map<Str, int> signAt;
  Program p;
};
struct Canvas::Echo {
  std::vector<Q> q;
};
/** reads one letter of UTF-8 and moves on */
uint32_t nextChar(const Str& s, size_t& i);
