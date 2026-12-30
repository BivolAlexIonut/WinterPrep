/** The map: what has been seen, marks and pins. */
#include "ui_in.h"
// ---------------------------------------------------------------- map
/** remember what has been seen: around everyone, and far around every burning varde */
void Ui::explore() {
  bool any = false;
  auto see = [&](double x, double z, double r) {
    for (int j = 0; j < 48; j++)
      for (int i = 0; i < 48; i++)
        if (!seen[j * 48 + i] && dist(i * 16 + 8 - HALF, j * 16 + 8 - HALF, x, z) < r) {
          seen[j * 48 + i] = 1;
          any = true;
        }
  };
  for (const auto& [id, p] : g.players)
    if (p.on)
      see(id == g.me ? g.x : p.x, id == g.me ? g.z : p.z, id == g.me ? 64 * (1 + g.fx(Fx::far)) * (g.count("spyglass") ? 1.7 : 1) : 64);
  for (const auto& [id, s] : g.st->structs)
    if (s->t == "varde" && s->lit) see(s->x, s->z, 170);
  if (any) {
    mapOld = true;
    if (onKeep && R() < .2) onKeep();
  }
}
GLuint Ui::mapPicture() {
  constexpr int N = 384;
  const World& w = *g.world;
  if (base.empty()) {
    base.resize(N * N * 3);
    for (int j = 0; j < N; j++)
      for (int i = 0; i < N; i++) {
        const double X = i * 2 - HALF, Z = j * 2 - HALF, h = w.height(X, Z);
        double r = 222, gg = 207, b = 172;
        if (h < -.05) {
          const bool sea = w.onFjord(X, Z);
          r = sea ? 150 : 168;
          gg = sea ? 172 : 190;
          b = sea ? 176 : 190;
          if (w.open(X, Z)) {
            r = 74;
            gg = 122;
            b = 150;
          }
        } else {
          const double s = w.height(X - 2, Z - 2) - h, q = clamp(.95 - s * .11, .55, 1.04), hi = clamp((h - 9) / 26);
          r = (r + hi * 22) * q;
          gg = (gg + hi * 28) * q;
          b = (b + hi * 52) * q;
          if (w.forest(X, Z) > .4 && (i * 7 + j * 13) % 5 < 2) {
            r *= .82;
            gg *= .88;
            b *= .8;
          }
          if (std::fmod(h, 6) < .35 && h > 5) {
            r *= .86;
            gg *= .84;
            b *= .8;
          }
          if (w.gen == 3) {
            const Soil o = w.soil(X, Z);
            const double wet = o.bog * .5, burn = o.burn * .6;
            r *= 1 - wet * .5 - burn;
            gg *= 1 - wet * .34 - burn;
            b *= 1 - wet * .5 - burn;
            if (o.meadow > .5 && (i + j * 3) % 5 == 0) {
              r = 196;
              gg = 160;
              b = 84;
            }
          }
          if (w.field(w.trailF, X, Z) > .62 && (i + j) % 4 < 3) {
            r = 150;
            gg = 104;
            b = 66;
          }
        }
        uint8_t* o = &base[(j * N + i) * 3];
        o[0] = (uint8_t)std::min(255., r);
        o[1] = (uint8_t)std::min(255., gg);
        o[2] = (uint8_t)std::min(255., b);
      }
  }
  if (!mapTex) mapTex = texture(N, N, GL_RGBA8, GL_RGB, GL_UNSIGNED_BYTE, base.data());
  if (!mapOld) return mapTex;
  mapOld = false;
  std::vector<uint8_t> o(N * N * 3);
  auto sn = [&](int i, int j) { return i < 0 || j < 0 || i > 47 || j > 47 ? 0. : (double)seen[j * 48 + i]; };
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      const double u = (i + .5) / 8 - .5, v = (j + .5) / 8 - .5;
      const int a = ifloor(u), b = ifloor(v);
      const double fx = u - a, fz = v - b,
                   s = smooth(
                           .15, .85,
                           (sn(a, b) * (1 - fx) + sn(a + 1, b) * fx) * (1 - fz) + (sn(a, b + 1) * (1 - fx) + sn(a + 1, b + 1) * fx) * fz) *
                           .87 +
                       .13;
      static const double F[3] = {201, 184, 143};
      for (int q = 0; q < 3; q++) o[(j * N + i) * 3 + q] = (uint8_t)(F[q] + (base[(j * N + i) * 3 + q] - F[q]) * s);
    }
  gl.ActiveTexture(GL_TEXTURE3);
  gl.BindTexture(GL_TEXTURE_2D, mapTex);
  gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
  gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, N, N, GL_RGB, GL_UNSIGNED_BYTE, o.data());
  gl.ActiveTexture(GL_TEXTURE0);
  return mapTex;
}
void Ui::map() {
  const double s = std::min(c.H * .74, c.W - 60);
  bool compass = false;
  for (const Stack& q : g.inv)
    if (q && q.i == "compass") compass = true;
  if (k.window("map", s + 28, c.H - 16, Kit::Middle, valleyName(g.world->seed), nullptr, [&](double x, double y, double w) {
        if (c.dry) return w + 42;
        const Rect m{x, y, w, w};
        c.picture(m, mapPicture());
        c.clip(m);
        const double q = w / (HALF * 2.);
        auto P = [&](double X, double Z) { return Vec2d{x + (X + HALF) * q, y + (Z + HALF) * q}; };
        const double f = w / 1152 * 1.25;
        auto label = [&](const Str& t, double X, double Z, uint32_t col, double dy) {
          const Vec2d p = P(X, Z);
          const double fs = std::max(13., 20 * f);
          for (const auto& o : {std::pair{-1.5, 0.}, {1.5, 0.}, {0., -1.5}, {0., 1.5}, {1.1, 1.1}, {-1.1, 1.1}, {1.1, -1.1}, {-1.1, -1.1}})
            c.center(t, p.x + o.first, p.z + dy + o.second, fs, Col(0xefe3c6, .75), BOLD, fs * 1.2);
          c.center(t, p.x, p.z + dy, fs, Col(col), BOLD, fs * 1.2);
        };
        auto dot = [&](double X, double Z, uint32_t col, double r) {
          const Vec2d p = P(X, Z);
          c.disc(p.x, p.z, r * f + 1, Col(col), Col(0x2a1d12), 1.5);
        };
        auto known = [&](double X, double Z) {
          const int i = ifloor((X + HALF) / 16), j = ifloor((Z + HALF) / 16);
          return i >= 0 && j >= 0 && i < 48 && j < 48 && seen[j * 48 + i];
        };
        for (const auto& [id, t] : g.st->structs)
          if (t->d->kind == Kind::Cell && t->t != "roof") {
            const Vec2d p = P(t->x, t->z);
            c.box({p.x - 1.6, p.z - 1.6, 3.2, 3.2}, Col(0x7a4a26));
          }
        for (const Poi& p : g.world->pois) {
          const bool varde = starts(p.id, "varde");
          if (!p.label ||
              !(known(p.x, p.z) || (varde && (has(g.lore, 3) || has(g.goals, "ailu"))) || (p.id == "lavvu" && has(g.goals, "sleep"))))
            continue;
          bool burns = false;
          if (varde)
            for (const auto& [id, t] : g.st->structs)
              if (t->t == "varde" && t->lit && dist(t->x, t->z, p.x, p.z) < 4) burns = true;
          dot(p.x, p.z, varde ? (burns ? 0xff8a2a : 0x8a7a62) : 0x8c2f28, 7);
          label(p.name, p.x, p.z, 0x3a2a1c, -30 * f - 4);
        }
        for (const auto& [id, t] : g.st->structs) {
          if (t->t == "runestone" && (known(t->x, t->z) || g.pw[Flag::sight]))
            dot(t->x, t->z, has(g.runes, t->rune) ? 0x6db8d8 : 0x8b95a2, 5);
          if (t->t == "backpack") {
            dot(t->x, t->z, 0xd0453a, 6);
            label("Lost pack", t->x, t->z, 0x8c2f28, -30 * f - 4);
          }
        }
        for (const auto& [id, t] : g.mobs)
          if (t.k == "sled" || t.k == "dogsled") dot(t.x, t.z, 0xc98a3a, 4);
        for (const Game::Mark& q : g.marks) {
          auto i = MARK.find(q.k);
          if (i == MARK.end()) continue;
          const Vec2d a = P(q.x, q.z);
          const double rr = std::max(q.r * w / (HALF * 2.), 0.), sz0 = 22 * f + 8;
          if (rr > 4) c.disc(a.x, a.z, rr, Col(i->second.second, .2), Col(i->second.second, .8), 1.5);
          c.disc(a.x, a.z, sz0 * .62, Col(0xfff8e6), Col(i->second.second), 2);
          c.sign(i->second.first, a.x - sz0 / 2, a.z - sz0 / 2, sz0, Col(i->second.second));
          label(q.name, q.x, q.z, i->second.second, sz0 * .7);
        }
        for (const auto& [id, t] : g.st->structs)
          if (t->t == "trailflag" && !t->ever) {
            const Vec2d a = P(t->x, t->z);
            c.sign("flag", a.x - 6 * f - 2, a.z - 18 * f - 4, 18 * f + 6, Col(0xb7332b));
          }
        for (const auto& [id, p] : g.players)
          if (p.on) {
            const bool me = id == g.me;
            const double X = me ? g.x : p.x, Z = me ? g.z : p.z, r = 17 * f + 4;
            const Vec2d a = P(X, Z);
            const double an = PI - (me ? g.r : p.r);
            c.sign("me", a.x - r - 1.5, a.z - r - 1.5, r * 2 + 3, Col(0xfff8e6), an);
            c.sign("me", a.x - r + 1, a.z - r + 1, r * 2 - 2, Col(me ? 0xc23b32 : 0x2f6fa8), an);
            if (!me) label(p.name, X, Z, 0x1f4a70, r);
          }
        for (const Pin& p : pins) {
          const Vec2d a = P(p.x, p.z);
          const double r = 38 * f + 4;
          c.sign("pin", a.x - r / 2 - 1.5, a.z - r - 1.5, r + 3, Col(0x2a1d12));
          c.sign("pin", a.x - r / 2, a.z - r, r, Col(PINS[p.k].second));
          c.disc(a.x, a.z - r * .62, r * .12, Col(0xfff8e6));
        }
        c.unclip();
        if (k.click("mapface", m)) {
          const double X = (k.in.mx - x) / q - HALF, Z = (k.in.my - y) / q - HALF;
          int hit = -1;
          for (size_t i = 0; i < pins.size(); i++)
            if (dist(pins[i].x, pins[i].z, X, Z) < 13) hit = (int)i;
          if (hit >= 0) pins.erase(pins.begin() + hit);
          else if (pins.size() < 12) pins.push_back({m::round(X), m::round(Z), pinK});
          k.sound("ui");
          if (onKeep) onKeep();
        }
        double bx = x + w;
        for (int i = 4; i >= 0; i--) {
          const double bw = c.width(PINS[i].first, 14, BOLD) + 34;
          bx -= bw + 4;
          const Rect r{bx, y + w + 10, bw, 28};
          if (i == pinK) c.box(r, Col(blue), 4, Col(gold), 1);
          c.disc(r.x + 14, r.y + 14, 6, Col(PINS[i].second), Col(0xfff8e6), 2);
          c.text(PINS[i].first, r.x + 25, r.y, 14, Col(snow), BOLD, 28);
          if (k.click("pin" + S(i), r)) {
            pinK = i;
            k.sound("ui");
          }
        }
        c.text(c.fit(compass ? "Click to mark, the compass points there" : "Click the map to mark a place", bx - x - 8, 14), x, y + w + 10,
               14, Col(mute), PLAIN, 28);
        return w + 42;
      }))
    close();
}
