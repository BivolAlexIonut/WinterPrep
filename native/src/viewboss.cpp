#include "view.h"
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
static uint32_t hexOf(const Str& h, uint32_t d) { return h.empty() ? d : (uint32_t)strtoul(h.c_str(), nullptr, 16); }
static uint32_t tone(const Str& k) {
  static const std::unordered_map<Str, uint32_t> T{{"fire", 0xff7a20}, {"poison", 0x90e040},  {"frost", 0x90e0ff}, {"icicle", 0x90e0ff},
                                                   {"ice", 0xa8ecff},  {"ink", 0xa060d0},     {"wave", 0x50b8f0},  {"wisp", 0x60e8c8},
                                                   {"root", 0xa0d060}, {"feather", 0xb88aff}, {"note", 0x90e8ff},  {"spit", 0xa0ff50},
                                                   {"dig", 0xffc070},  {"ring", 0xffe0a0},    {"shaft", 0xe0ecff}, {"rock", 0xffb070}};
  auto i = T.find(k);
  return i == T.end() ? 0xff4a38 : i->second;
}

// ---------------------------------------------------------------- news
void View::bossHear(const J& m) {
  const Str& k = m["m"].str();
  const double x = m["x"].num(), z = m["z"].num();
  if (k == "tele") {
    const double t = std::max(.1, m["t"].num()) + .1;
    teles.push_back({m["s"].str(), m["k"].str(), x, z, m["a"].num(), m["r"].num(), m["l"].num(), t, t});
    if (teles.size() > 60) teles.erase(teles.begin());
  } else if (k == "bolt") {
    const Str& i = m["i"].str();
    darts[m["id"].i()] = {A.model("bo_" + i), i, x, z, m["vx"].num(), m["vz"].num(), m["l"].num(), 0};
  } else if (k == "boltx") {
    auto i = darts.find(m["id"].i());
    if (i == darts.end()) return;
    const uint32_t c = tone(i->second.i);
    fx.burst(Fx3::Glow, 9, x, g.st->ground(x, z) + 1, z, {2.2, 1.6, .1, .01, .5, c, 1, 2, 1});
    fx.burst(Fx3::Soft, 4, x, g.st->ground(x, z) + 1, z, {1, .6, .2, .7, .6, 0xe8f0fa, .4, 0, 2});
    darts.erase(i);
  } else if (k == "zone") {
    const double t = m["t"].num();
    spills[m["id"].i()] = {m["k"].str(), x, z, m["r"].num(1), t, t};
  } else if (k == "wave") surges.push_back({x, z, m["r"].num(), m["e"].num(), m["v"].num()});
  else if (k == "breath") {
    const Str& w = m["k"].str();
    const double a = m["a"].num(), r = m["r"].num(), s = m["w"].num(), y = g.st->ground(x, z) + clamp(m["y"].num(), .9, 2.4);
    const uint32_t c = tone(w);
    for (int i = 0; i < 46; i++) {
      const double q = a + (R() - .5) * 2 * s * .8, v = r * (1.1 + R() * .9), sx = std::sin(q), cz = std::cos(q);
      Spark p{.5, w == "fire" ? .7 : .1, .3, w == "fire" ? .9 : 1.5, .62, i % 3 ? c : 0xffffffu, w == "fire" ? .8 : .5, 0, .4};
      p.dx = sx * v;
      p.dz = cz * v;
      fx.emit(w == "fire" ? Fx3::Glow : i % 2 ? Fx3::Soft : Fx3::Glow, x + sx * .8, y, z + cz * .8, p);
    }
    blooms.push_back({x + std::sin(a) * r * .5, y, z + std::cos(a) * r * .5, 0, .4, r * 1.6, c});
  } else if (k == "pose") moves[m["id"].i()] = {m["an"].str(), 0, std::max(.15, m["t"].num())};
  else if (k == "boss" && !m["on"]) {
    teles.clear();
    if (m["won"]) {
      slowT = .9;
      shake = std::max(shake, .8);
    }
  }
}
void View::bossFx(const J& m) {
  const Str& k = m["k"].str();
  const double x = m["x"].num(), z = m["z"].num(), d = dist(x, z, g.x, g.z);
  if (d > 80) return;
  const double y = g.st->ground(x, z);
  const BossDef* b = D.bosses.get(m["b"].isStr() ? m["b"].str() : m["k2"].str());
  const uint32_t c = b ? hexOf(b->glow, 0xffd8a0) : 0xffe0b0;
  using L = Fx3::Layer;
  const L S = Fx3::Soft, C = Fx3::Chip, G = Fx3::Glow;
  (void)L::Soft;
  if (k == "rite") {
    rite = {true, x, z, 0, m["t"].num(6.5), m["b"].str(), m["id"].i()};
  } else if (k == "arrive") {
    rite.on = false;
    shake = std::max(shake, clamp(1.3 - d / 40));
    blooms.push_back({x, y + 1.6, z, 0, 1.2, 26, c});
    surges.push_back({x, z, .5, 9, 14});
    fx.burst(G, 90, x, y + .4, z, {6, 9, .22, .02, 1.5, c, 1, 4, 1});
    fx.burst(S, 40, x, y + .2, z, {6, 2, .5, 2.4, 1.4, 0xeaf1fb, .6, 0, 2.4});
    phys.push({x, y + .2, z}, 6, {0, 5, 0});
  } else if (k == "vanish") {
    if (const int id = m["id"].i())
      if (auto i = mobs.find(id); i != mobs.end()) i->second->pos = {x, y, z};
    fx.burst(S, 26, x, y + 1, z, {2, 1.6, .3, 1.4, .9, 0xdfe8f4, .7, 0, 1.6});
    fx.burst(G, 22, x, y + 1, z, {2.2, 2.4, .1, .01, .8, c, 1, 1, 1});
  } else if (k == "stagger") {
    shake = std::max(shake, .25);
    fx.burst(G, 26, x, y + 1.8, z, {3, 2.6, .12, .01, .8, 0xffe070, 1, 3, .8});
  } else if (k == "phase") {
    shake = std::max(shake, .7);
    blooms.push_back({x, y + 1.5, z, 0, .9, 22, 0xff5038});
    surges.push_back({x, z, .5, 7, 15});
    fx.burst(G, 70, x, y + 1, z, {6, 5, .18, .02, 1.1, 0xff6048, 1, 3, 1});
  } else if (k == "fallen") {
    shake = std::max(shake, 1.);
    blooms.push_back({x, y + 1.6, z, 0, 2.2, 34, c});
    for (int i = 0; i < 160; i++) fx.emit(G, x, y + 1, z, {7 * R(), 8 * R(), .2, .02, 2.4, i % 3 ? c : 0xffffffu, 1, 2.4, .9});
    surges.push_back({x, z, .5, 14, 12});
  } else if (k == "crit") {
    fx.burst(G, 16, x, y + 1, z, {4, 3, .12, .01, .5, 0xffd24a, 1, 4, 1});
    shake = std::max(shake, .2);
    if (!numbers.empty()) numbers.back().big = true;
    critT = time;
  } else if (k == "hit") {
    if (d < 20 && m["n"].num() > 0)
      numbers.push_back(
          {x + (R() - .5) * .5, (m["y"].num() > 0 ? m["y"].num() : y) + 1.5, z + (R() - .5) * .5, 0, m["n"].i(), time - critT < .06});
    if (numbers.size() > 24) numbers.erase(numbers.begin());
    if (auto i = chains.find(m["id"].i()); i != chains.end()) i->second.flash = 1;
  } else if (k == "searing") {
    fx.burst(G, 3, x, y + .8, z, {.7, 1.8, .16, .03, .7, 0xff9a30, 1, 0, .6});
  } else if (k == "land") {
    const Str& i = m["i"].str();
    const double r = m["r"].num(1.4);
    const uint32_t t = tone(i);
    shake = std::max(shake, clamp(.5 - d / 30));
    if (in(i, {"root", "bone", "icicle"}))
      spikes.push_back({A.model(i == "icicle" ? "bo_bone" : "bo_" + i), x, z, 0, r * (i == "root" ? .75 : 1.0)});
    if (in(i, {"icicle", "ice", "fire", "wave", "ink", "wisp"})) fx.burst(G, 14, x, y + .3, z, {3, 3.4, .13, .01, .6, t, 1, 7, 1});
    fx.burst(S, 10, x, y + .15, z, {2.4 * r, 1.2, .3, 1.2, .8, i == "fire" ? 0x5a4a44u : 0xe6eef8u, .6, 0, 2.4});
    if (in(i, {"rock", "icicle", "bone", "root"}))
      for (int q = 0; q < 8; q++)
        fx.emit(C, x, y + .3, z, {3, 4, .14, .08, .8, i == "icicle" ? 0xc8ecffu : i == "root" ? 0x6e5440u : 0x8a929cu, 1, 11});
  } else if (k == "dig") {
    fx.burst(S, 34, x, y + .2, z, {2.6, 4, .3, 1.3, 1.1, 0xeef4fc, .8, 5, 1});
    fx.burst(C, 18, x, y + .2, z, {2.6, 5, .15, .1, 1, 0xdfe8f2, 1, 11});
    shake = std::max(shake, clamp(.5 - d / 26));
  } else if (k == "mole") {
    fx.burst(S, 7, x, y + .1, z, {1, 1.8, .25, .8, .8, 0xeef4fc, .8, 4, 1});
    fx.burst(C, 4, x, y + .1, z, {1.2, 2.4, .12, .08, .7, 0xdfe8f2, 1, 10});
    shake = std::max(shake, clamp(.18 - d / 60));
  } else if (k == "charm") {
    for (int i = 0; i < 10; i++) {
      const double a = R() * 6.283, q = 6 + R() * 8;
      Spark p{.2, .3, .1, .02, 1, c, 1, 0, .3};
      p.dx = -std::sin(a) * q * .8;
      p.dz = -std::cos(a) * q * .8;
      fx.emit(G, x + std::sin(a) * q, y + .6 + R(), z + std::cos(a) * q, p);
    }
  } else if (k == "forged") {
    if (m["p"].str() == g.me) {
      bench.heat = 1;
      bench.blow = 1;
      bench.k = 0;
    }
    fx.burst(G, 34, x + std::sin(g.r) * .7, y + .9, z + std::cos(g.r) * .7, {3, 3, .06, .01, .7, 0xffc060, 1, 7});
    shake = std::max(shake, .12);
  }
}

// ---------------------------------------------------------------- drawing on the snow
void View::rune(const Str& k, V3 at, double h, double turn0, V3 col, double al, double w) {
  auto i = D.strokes.find(k);
  if (i == D.strokes.end() || al <= 0) return;
  const double c = std::cos(turn0), s = std::sin(turn0);
  auto P = [&](double u, double v) {
    const double X = u * h * .92, Y = (.5 - v) * h, x = at.x + X * c + Y * s, z = at.z - X * s + Y * c;
    return V3(x, g.st->ground(x, z) + .07, z);
  };
  for (const auto& l : i->second)
    for (size_t q = 0; q + 3 < l.size(); q += 2) {
      const V3 a = P(l[q], l[q + 1]), b = P(l[q + 2], l[q + 3]);
      const V3 d = norm(b - a), n(d.z * w * h * .5, 0, -d.x * w * h * .5), e = d * (float)(w * h * .4);
      r.flat.quad(a - n - e, b - n + e, b + n + e, a + n - e, col, al);
    }
}
/** a warning, filling up until it happens */
void View::patch(const Tele& t, double k, V3 col) {
  auto Y = [&](double x, double z) { return g.st->ground(x, z) + .09; };
  auto quad = [&](double x0, double z0, double x1, double z1, double x2, double z2, double x3, double z3, double al) {
    r.flat.quad({x0, Y(x0, z0), z0}, {x1, Y(x1, z1), z1}, {x2, Y(x2, z2), z2}, {x3, Y(x3, z3), z3}, col, al);
  };
  const double pulse = .5 + .5 * std::sin(time * 16), base = .13 + .07 * pulse, fill = .3 + .2 * k, edge = .75 + .25 * pulse,
               late = k > .82 ? .35 : 0;
  if (t.s == "circle") {
    constexpr int N = 30;
    const double R0 = t.r;
    for (int i = 0; i < N; i++) {
      const double a = i * 2 * PI / N, b = (i + 1) * 2 * PI / N, sa = std::sin(a), ca = std::cos(a), sb = std::sin(b), cb = std::cos(b);
      auto band = [&](double r0, double r1, double al) {
        quad(t.x + sa * r0, t.z + ca * r0, t.x + sb * r0, t.z + cb * r0, t.x + sb * r1, t.z + cb * r1, t.x + sa * r1, t.z + ca * r1, al);
      };
      band(0, R0 * .5, base);
      band(R0 * .5, R0, base);
      band(0, R0 * k * .5, fill * .7 + late);
      band(R0 * k * .5, R0 * k, fill + late);
      band(R0 - .09, R0, edge);
      if (t.r > 1.2 && i % 5 == 0) band(R0 * 1.02, R0 * 1.12, edge * .6);
    }
  } else if (t.s == "cone") {
    constexpr int N = 14;
    for (int i = 0; i < N; i++) {
      const double a = t.a + (i * 2. / N - 1) * t.l * .62, b = t.a + ((i + 1) * 2. / N - 1) * t.l * .62, sa = std::sin(a), ca = std::cos(a),
                   sb = std::sin(b), cb = std::cos(b);
      auto band = [&](double r0, double r1, double al) {
        quad(t.x + sa * r0, t.z + ca * r0, t.x + sb * r0, t.z + cb * r0, t.x + sb * r1, t.z + cb * r1, t.x + sa * r1, t.z + ca * r1, al);
      };
      band(.3, t.r * .5, base);
      band(t.r * .5, t.r, base);
      band(.3, .3 + (t.r - .3) * k, fill + late);
      band(t.r - .09, t.r, edge);
    }
  } else {
    const double s = std::sin(t.a), c = std::cos(t.a), w = t.r;
    const int N = std::max(4, (int)(t.l / 1.2));
    auto at = [&](double u, double v, double& x, double& z) {
      x = t.x + s * u + c * v;
      z = t.z + c * u - s * v;
    };
    for (int i = 0; i < N; i++) {
      const double u0 = t.l * i / N, u1 = t.l * (i + 1) / N;
      auto strip = [&](double v0, double v1, double al) {
        double a, b, e, f, h, j, p, q;
        at(u0, v0, a, b);
        at(u1, v0, e, f);
        at(u1, v1, h, j);
        at(u0, v1, p, q);
        quad(a, b, e, f, h, j, p, q, al);
      };
      strip(-w, w, base);
      if (u0 < t.l * k) strip(-w, w, fill * .8 + late);
      strip(-w, -w + .08, edge);
      strip(w - .08, w, edge);
      const double m0 = std::fmod(time * 1.6, 1);
      if (std::fmod(i / 3. + 1 - m0, 1) < .3) strip(-w * .5, w * .5, .22);
    }
  }
}
void View::bossTick(double dt) {
  using L = Fx3::Layer;
  const L S = Fx3::Soft, G = Fx3::Glow;
  critT = std::min(critT, time);
  slowT = std::max(0., slowT - dt);
  for (size_t i = 0; i < teles.size();) {
    Tele& t = teles[i];
    t.t -= dt;
    if (t.t <= -.05) {
      teles.erase(teles.begin() + i);
      continue;
    }
    const double k = clamp(1 - t.t / t.T);
    if (dist(t.x, t.z, g.x, g.z) < 48) {
      patch(t, k, hexc(tone(t.k))); // what is falling can be seen falling
      if (t.s == "circle" && in(t.k, {"rock", "icicle", "fire", "feather", "shaft", "wave", "ink"}) && t.t < .5) {
        const Str n = t.k == "wave" ? "ink" : t.k;
        const int mo = A.model("bo_" + n);
        const double y = g.st->ground(t.x, t.z) + t.t * 30, sc = t.r * (n == "icicle" ? 1.1 : n == "rock" ? 2 : n == "fire" ? 2.4 : 1.4);
        const bool pt = n == "shaft" || n == "feather";
        pools.once(mo, M4::trs({t.x + t.t * 2, y, t.z}, pt ? axis({1, 0, 0}, PI / 2) : yxz(t.t * 6, t.t * 4, 0), V3(pt ? 1.5 : sc)),
                   V4(0, 0, 0, 0));
        if (n == "fire" || n == "icicle") fx.emit(G, t.x + t.t * 2, y + .4, t.z, {.5, 2, .3, .05, .5, tone(n), .8, 0, .5});
      }
    }
    i++;
  }
  for (auto i = darts.begin(); i != darts.end();) {
    Dart& d = i->second;
    d.t += dt;
    if ((d.l -= dt) < -.4) {
      i = darts.erase(i);
      continue;
    }
    d.x += d.vx * dt;
    d.z += d.vz * dt;
    const double y = g.st->ground(d.x, d.z) + 1.05 + (d.i == "wisp" || d.i == "note" ? std::sin(d.t * 5 + i->first) * .15 : 0),
                 a = std::atan2(d.vx, d.vz);
    const bool rolls = in(d.i, {"fire", "rock", "spit", "ink", "wisp"});
    pools.once(d.model,
               M4::trs({d.x, y, d.z},
                       d.i == "note" ? yxz(0, yaw, 0)
                       : rolls       ? mul(axis({0, 1, 0}, a), axis({1, 0, 0}, d.t * 9))
                                     : axis({0, 1, 0}, a),
                       V3(d.i == "rock" ? 1.1 : 1.25)),
               V4(0, 0, 0, 0));
    const uint32_t c = tone(d.i);
    if (!in(d.i, {"rock", "thorn", "ink"})) {
      if (R() < dt * 34) fx.emit(G, d.x, y, d.z, {.3, .3, .12, .02, .45, c, .9, 0, .6});
      if (lamps.size() < 40) lamps.push_back({d.x, y, d.z, c, 2.4, 5, 0});
    }
    ++i;
  }
  for (auto i = spills.begin(); i != spills.end();) {
    Pool3& q = i->second;
    if ((q.t -= dt) < 0) {
      i = spills.erase(i);
      continue;
    }
    const double k = std::min({1., (q.T - q.t) * 4, q.t * 1.5});
    if (dist(q.x, q.z, g.x, g.z) < 45) {
      Tele t{"circle", q.k, q.x, q.z, 0, q.r * k, 0, 1, 1};
      if (q.k == "fire") {
        for (int j = 0; j < 4; j++)
          flame(q.x + std::sin(j * 1.9 + i->first) * q.r * .5 * (j > 0), g.st->ground(q.x, q.z) + .14,
                q.z + std::cos(j * 1.9 + i->first) * q.r * .5 * (j > 0), .55 * k, dt);
        lamps.push_back({q.x, g.st->ground(q.x, q.z) + 1, q.z, 0xff9a3a, 8 * k, 9, .3});
      } else {
        const V3 c = hexc(q.k == "ink" ? 0x1a1030 : 0x5aa020);
        constexpr int N = 22;
        for (int j = 0; j < N; j++) {
          const double a = j * 2 * PI / N, b = (j + 1) * 2 * PI / N, ra = t.r * (1 + .1 * std::sin(a * 3 + i->first)),
                       rb = t.r * (1 + .1 * std::sin(b * 3 + i->first));
          auto P = [&](double u, double w) {
            const double X = q.x + std::sin(u) * w, Z = q.z + std::cos(u) * w;
            return V3(X, g.st->ground(X, Z) + .06, Z);
          };
          r.flat.tri(P(0, 0), P(a, ra), P(b, rb), c, q.k == "ink" ? .72 : .5);
        }
        if (R() < dt * 9)
          fx.emit(q.k == "ink" ? S : G, q.x + (R() - .5) * q.r * 1.4, g.st->ground(q.x, q.z) + .1, q.z + (R() - .5) * q.r * 1.4,
                  {.1, .8, .12, .3, .9, tone(q.k), .6, 0, .6});
      }
    }
    ++i;
  }
  for (size_t i = 0; i < surges.size();) {
    Surge& w = surges[i];
    w.r += w.v * dt;
    if (w.r > w.e) {
      surges.erase(surges.begin() + i);
      continue;
    }
    const double al = .9 * clamp((w.e - w.r) / 2.5);
    constexpr int N = 56;
    for (int j = 0; j < N; j++) {
      const double a = j * 2 * PI / N, b = (j + 1) * 2 * PI / N;
      auto P = [&](double u, double v, double h) {
        const double X = w.x + std::sin(u) * v, Z = w.z + std::cos(u) * v;
        return V3(X, g.st->ground(X, Z) + h, Z);
      };
      r.flat.quad(P(a, w.r - .9, .06), P(b, w.r - .9, .06), P(b, w.r, .5), P(a, w.r, .5), hexc(0xffffff), al * .55);
      r.flat.quad(P(a, w.r, .5), P(b, w.r, .5), P(b, w.r + .22, .06), P(a, w.r + .22, .06), hexc(0xcfe6ff), al * .8);
      if (R() < dt * 5)
        fx.emit(S, w.x + std::sin(a) * w.r, g.st->ground(w.x, w.z) + .3, w.z + std::cos(a) * w.r, {.6, 1.8, .2, .8, .6, 0xf2f7fd, .7, 4});
    }
    i++;
  }
  for (size_t i = 0; i < spikes.size();) {
    Spike& q = spikes[i];
    q.t += dt;
    if (q.t > 1) {
      spikes.erase(spikes.begin() + i);
      continue;
    }
    const double k = q.t < .1 ? q.t / .1 : q.t > .65 ? 1 - (q.t - .65) / .35 : 1 + .1 * std::exp(-(q.t - .1) * 9) * std::sin(q.t * 40);
    pools.once(q.model, M4::trs({q.x, g.st->ground(q.x, q.z) - (1 - k) * 1.2 * q.s, q.z}, axis({0, 1, 0}, q.x * 9), V3(q.s)),
               V4(0, 0, 0, 0));
    i++;
  }
  for (size_t i = 0; i < blooms.size();) {
    Bloom& b = blooms[i];
    b.t += dt;
    if (b.t > b.T) {
      blooms.erase(blooms.begin() + i);
      continue;
    }
    const double k = 1 - b.t / b.T;
    lamps.push_back({b.x, b.y + 1, b.z, b.c, 42 * k * k, b.r, 0});
    i++;
  }
  for (size_t i = 0; i < numbers.size();) {
    if ((numbers[i].t += dt) > (numbers[i].big ? 1.3 : .95)) numbers.erase(numbers.begin() + i);
    else i++;
  }
  if (rite.on) { // candles, a ring of signs lighting one after another, then a pillar of light
    Rite3& q = rite;
    q.t += dt;
    const double k = clamp(q.t / q.T), y = g.st->ground(q.x, q.z);
    const BossDef* b = D.bosses.get(q.b);
    const uint32_t hc = b ? hexOf(b->glow, 0xffd8a0) : 0xffd8a0;
    const V3 c = hexc(hc);
    static const char* const ORDER[24] = {"fehu",    "uruz",    "thurisaz", "ansuz",  "raidho", "kenaz",   "gebo",  "wunjo",
                                          "hagalaz", "nauthiz", "isaz",     "jera",   "eihwaz", "perthro", "algiz", "sowilo",
                                          "tiwaz",   "berkano", "ehwaz",    "mannaz", "laguz",  "ingwaz",  "dagaz", "othala"};
    const double R0 = 2.7, sp = time * .1 * (1 + k * 6);
    for (int i = 0; i < 24; i++) {
      const double on = clamp(k * 30 - i), a = i * 2 * PI / 24 + sp;
      if (on > 0)
        rune(ORDER[i], {q.x + std::sin(a) * R0, y, q.z + std::cos(a) * R0}, .56 + .2 * (1 - on), a, c,
             on * (.7 + .3 * std::sin(time * 7 + i)));
    }
    for (double rr : {2.25, 3.15})
      for (int i = 0; i < 60; i++) {
        if (i > 60 * k * 1.3) break;
        const double a = i * 2 * PI / 60 - sp, e = a + 2 * PI / 60;
        auto P = [&](double u, double v) {
          const double X = q.x + std::sin(u) * v, Z = q.z + std::cos(u) * v;
          return V3(X, g.st->ground(X, Z) + .07, Z);
        };
        r.flat.quad(P(a, rr), P(e, rr), P(e, rr + .05), P(a, rr + .05), c, .8);
      }
    if (b && !b->rune.empty()) rune(b->rune, {q.x, y, q.z}, 1.5 + k * 2.2, yaw, c, clamp(k * 2 - 1) * .8, .07);
    for (double a : {.8, 2.35, 3.95, 5.5}) flame(q.x + std::sin(a) * .47, y + .56, q.z + std::cos(a) * .47, .16 + .16 * k, dt);
    lamps.push_back({q.x, y + 1.5 + k * 2, q.z, hc, 6 + 40 * k * k, 10 + 14 * k, .12});
    for (int i = 0; i < 3 + 9 * k; i++)
      if (R() < dt * 60) {
        const double a = R() * 6.283, d = R0 * (.4 + R());
        Spark p{.2, 1.5 + 5 * k, .09, .01, 1.2, i % 3 ? hc : 0xffffff, 1, -1, .3};
        p.dx = std::cos(a) * 2.5 * k;
        p.dz = -std::sin(a) * 2.5 * k;
        fx.emit(G, q.x + std::sin(a) * d, y + .1, q.z + std::cos(a) * d, p);
      }
    if (k > .55) {
      const double w = (k - .55) / .45;
      for (int i = 0; i < 12; i++)
        fx.emit(G, q.x + (R() - .5) * .5, y + .5 + R() * 12 * w, q.z + (R() - .5) * .5, {.2, 6, .35 * w, .05, .3, hc, .6, 0, .2});
      shake = std::max(shake, w * .3);
    }
    r.post.vig = std::max(r.post.vig, k * .6);
    if (q.t > q.T + 1.2) q.on = false;
  }
  for (auto i = moves.begin(); i != moves.end();)
    if ((i->second.t += dt) > i->second.T + 2.5) i = moves.erase(i);
    else ++i;
}

// ---------------------------------------------------------------- how they stand and strike
void View::bossPose(Actor& a, int id, const MView& m, const BossDef* b, double dt) {
  const bool man = a.kind == "human";
  const Str hold = b && !b->hold.empty() ? b->hold : m.k == "drowned" ? "cutlass" : m.k == "haugling" ? "ironaxe" : "";
  if (man) {
    a.hold(m.k == "skadi" && m.a != "act" ? "moonbow" : hold);
    const Str& t = hold.empty() ? hold : ITEM(hold).tool;
    a.carry(hold.empty() ? "" : t == "maul" || (t == "axe" && ITEM(hold).sweep) ? "h_two" : t == "bow" ? "h_bow" : "h_tool", false);
  }
  static const std::set<Str> BLOW{"chop", "mine", "stab", "hammer", "slash", "slash2", "sweep", "thrust", "thrust2", "throw", "hurl"};
  auto M = moves.find(id);
  if (m.a == "act" && M != moves.end()) {
    Move& v = M->second;
    if (v.t <= dt * 1.01 + 1e-6 || v.T > 0) {
      const bool fresh = strikes["b" + std::to_string(id)].t != v.T + v.t * 0 + (double)(size_t)std::hash<Str>{}(v.an) * 0 || v.t <= dt;
      if (fresh && v.t <= dt + .001) {
        if (man && BLOW.count(v.an)) {
          a.play("idle", .1);
          a.strike(v.an, clamp(v.T / .41, .4, 3));
        } else if (man && v.an == "bow") {
        } else if (man) a.play(v.an, .15, 1, true);
        else {
          const Str c = a.rig.clip(v.an) >= 0 ? v.an : Str("attack");
          const double hit = a.kind == "troll" ? .62 : a.rig.node("chest") >= 0 && c == "attack" ? .74 : .6;
          a.play(c, .08, c == "attack" ? a.dur(c) * hit / v.T : 1, true);
        }
      }
    }
    if (man && v.an == "bow") {
      if (v.t < v.T) a.drawTo(clamp(v.t / v.T * 1.1));
      else a.drawTo(-1);
      a.play("idle", .15);
    }
  } else {
    if (man) a.drawTo(-1);
    if (man && BLOW.count(m.a)) {
      if (!a.striking() && a.cur != m.a) { a.strike(m.a, 1.3); }
      a.play("idle", .15);
    } else if (m.a == "stagger") {
      a.play(man ? "kneel" : a.rig.clip("sniff") >= 0 ? "sniff" : "idle", .15);
      if (R() < dt * 7) {
        const double q = time * 5;
        const V3 h = a.at("head");
        fx.emit(Fx3::Glow, h.x + std::sin(q) * .5, h.y + .5 * a.scale, h.z + std::cos(q) * .5, {.1, .1, .12, .05, .6, 0xffe070, 1, 0, 1});
      }
    } else if (m.a == "roar" && a.rig.clip("roar") < 0)
      a.play(a.rig.clip("howl") >= 0 ? "howl" : a.rig.clip("attack") >= 0 ? "look" : "idle", .15);
    else if (m.a != "act") a.play(m.a, .2, 1);
  }
  if (!b || !a.visible) return;
  for (const BossDef::Trim& t : b->trim) {
    M4 at = a.skin(t.node.c_str());
    if (t.x || t.y || t.z || t.s != 1) at = at * M4::trs({t.x, t.y, t.z}, yxz(t.rx, t.ry, t.rz), V3(t.s));
    pools.once(A.model(t.model), at, V4(0, 0, a.flash * .4, m.d->r >= 2 ? 1 : 0));
  }
  a.see = m.d->r >= 2;
  a.lift = 1 + 1.5 * night; // moonlight enough to see what one fights
  if (!b->glow.empty() && dist(m.x, m.z, g.x, g.z) < 45) {
    const uint32_t c = hexOf(b->glow, 0xffffff);
    const V3 h = a.at(a.rig.node("head") >= 0 ? "head" : "body");
    const bool fire = m.k == "eldgrim";
    lamps.push_back({h.x, h.y + .4, h.z, c, (fire ? 26 : 5) * std::max(1., a.scale * .6), fire ? 20. : 8., fire ? .25 : .04});
    if (R() < dt * (fire ? 40 : 7) * std::max(1., a.scale * .5)) {
      const double q = R() * 6.283, w = m.d->r * (.5 + R());
      fx.emit(fire || R() < .6 ? Fx3::Glow : Fx3::Soft, m.x + std::sin(q) * w, a.pos.y + R() * 1.8 * a.scale, m.z + std::cos(q) * w,
              {.2, fire ? 2. : .7, fire ? .25 : .08, .02, 1.1, c, .9, 0, .5});
    }
  }
  if (m.k == "eldgrim" || m.k == "hrimgrim")
    if (!a.held.empty()) {
      const V3 t = a.tip(.8);
      fx.emit(Fx3::Glow, t.x, t.y, t.z, {.4, m.k == "eldgrim" ? 1.6 : .2, .3, .04, .5, hexOf(b->glow, 0xffffff), .7, 0, .5});
    }
}
/** the serpent and the kraken have no skeleton: a row of pieces that follow one another */
bool View::pieces(int id, const MView& m, double dt) {
  if (legged(id, m, dt)) return true;
  const BossDef* worm = D.bosses.get(m.k);
  if (worm && worm->body != "lindorm") worm = nullptr;
  if (!worm && m.k != "kraken" && m.k != "krakenarm") return false;
  Chain& c = chains[id];
  c.t += dt;
  c.flash = std::max(0., c.flash - dt * 5);
  const double y = g.st->ground(m.x, m.z);
  const V4 fl(0, 0, c.flash * .7, 0);
  const Str an = m.a;
  auto put = [&](const char* n, V3 at, V3 dir, V3 up, double s, double sl = 1) {
    dir = norm(dir);
    V3 x = norm(cross(up, dir));
    up = cross(dir, x);
    M4 q;
    q.m[0] = x.x;
    q.m[1] = x.y;
    q.m[2] = x.z;
    q.m[4] = up.x;
    q.m[5] = up.y;
    q.m[6] = up.z;
    q.m[8] = dir.x;
    q.m[9] = dir.y;
    q.m[10] = dir.z;
    q.m[12] = at.x;
    q.m[13] = at.y;
    q.m[14] = at.z;
    pools.once(A.model(n), q * M4::trs({}, {}, {s, s, s * sl}), fl);
  };
  if (worm) {
    const double K = worm->scale;
    const bool nid = m.k == "nidhogg", mid = m.k == "midgardsorm";
    const Str pre = nid ? "nid" : mid ? "mid" : "lindorm";
    const uint32_t gl_ = nid ? 0xc8ff50 : mid ? 0x60e0ff : 0xa0ff70;
    constexpr int N = 12;
    const double SEG = .92 * K;
    const V3 head(m.x, y + .62 * K + m.alt, m.z);
    if (!c.set) {
      c.set = true;
      c.p.assign(N, head);
    }
    double lunge = 0;
    if (auto M = moves.find(id); M != moves.end() && m.a == "act" && M->second.an == "attack") {
      const double k = M->second.t / M->second.T;
      lunge = k < 1 ? -.5 * k : 1.3 * std::max(0., 1 - (k - 1) * 3);
    }
    if (len(c.p[0] - head) > 6 * K)
      for (V3& q : c.p) q = head;
    const V3 f(std::sin(m.r), 0, std::cos(m.r));
    const double sp = dt > 1e-4 ? len(head - c.p[0]) / dt : 0;
    c.w.resize(1);
    c.w[0] = lrp(c.w[0], clamp(sp / 5), dt * 5);
    c.p[0] = head;
    for (int i = 1; i < N; i++) {
      V3 d = c.p[i] - c.p[i - 1];
      const double l = len(d);
      if (l > SEG) c.p[i] = c.p[i - 1] + d * (float)(SEG / l);
      const double gy = g.st->ground(c.p[i].x, c.p[i].z) + .45 * K * (1 - i * .035);
      if (m.alt > -.9 * K && c.p[i].y < gy) c.p[i].y = (float)std::min(gy, c.p[i].y + dt * 5);
      if (c.p[i].y > gy + .1) c.p[i].y = (float)std::max(gy, c.p[i].y - dt * 2.4);
    }
    std::vector<V3> q(N);
    for (int i = 0; i < N; i++) {
      const V3 d = norm(c.p[std::max(0, i - 1)] - c.p[std::min(N - 1, i + 1)] + V3(1e-4, 0, 0)), s(d.z, 0, -d.x);
      const double w = std::sin(i * .95 - time * 7) * .2 * K * c.w[0] + std::sin(i * .6 - time * 1.4) * .08 * K;
      q[i] = c.p[i] + s * (float)w + V3(0, std::max(0., std::sin(i * 1.1 - time * 5)) * .16 * K * c.w[0], 0);
    }
    const double rear = m.a == "act" || m.a == "stagger" ? .35 : .55 + .1 * std::sin(time * 2);
    for (int i = 0; i < 3; i++) q[i].y += (float)(K * (rear + (lunge < 0 ? -lunge * .8 : 0)) * (1 - i * .33));
    q[0] += f * (float)(lunge * K);
    for (int i = 1; i < N - 1; i++)
      if (q[i].y > g.world->height(q[i].x, q[i].z) - .7 * K)
        put((pre + "_seg").c_str(), q[i], q[i - 1] - q[i + 1], {0, 1, 0}, (1.22 - i * .062) * K);
    if (m.alt > -2.5) {
      put((pre + "_head").c_str(), q[0] + f * (float)(.35 * K),
          f + V3(0,
                 lunge > .2         ? -.25
                 : m.a == "stagger" ? -.5
                                    : -.05 + .08 * std::sin(time * 2.2),
                 0),
          {0, 1, 0}, 1.18 * K);
    }
    put((pre + "_tail").c_str(), q[N - 1], q[N - 2] - q[N - 1], {0, 1, 0}, .72 * K);
    if (nid && m.alt > -1.5) {
      const double act = m.a == "act" ? 1 : .35, beat = std::sin(time * (m.a == "act" ? 7.5 : 2.6));
      const V3 at = q[2] + V3(0, (float)(.35 * K), 0), sd(f.z, 0, -f.x);
      for (int s : {-1, 1}) {
        const double up = .55 + .5 * act * beat + (m.a == "stagger" ? -.6 : 0);
        const V3 out = norm(sd * (float)(s * std::cos(up)) + V3(0, (float)std::sin(up), 0) - f * .25f);
        V3 fwd = norm(f + out * .1f);
        V3 yv = norm(cross(fwd, out));
        fwd = cross(out, yv);
        M4 M;
        M.m[0] = out.x;
        M.m[1] = out.y;
        M.m[2] = out.z;
        M.m[4] = yv.x * s;
        M.m[5] = yv.y * s;
        M.m[6] = yv.z * s;
        M.m[8] = fwd.x;
        M.m[9] = fwd.y;
        M.m[10] = fwd.z;
        M.m[12] = at.x;
        M.m[13] = at.y;
        M.m[14] = at.z;
        pools.once(A.model(s > 0 ? "nid_wingr" : "nid_wingl"), M * M4::trs({}, {}, V3((float)K)), fl);
      }
    }
    if (m.a == "die") {}
    if (R() < dt * 6 && m.alt > -.5) fx.emit(Fx3::Glow, q[0].x + f.x, q[0].y, q[0].z + f.z, {.3, .5, .1, .3, .8, gl_, .7, 0, .6});
    lamps.push_back({q[0].x + f.x, q[0].y + .6, q[0].z + f.z, gl_, 5 * K, 7 * K, .05});
    if (m.a == "stagger" && R() < dt * 9)
      fx.emit(Fx3::Glow, q[0].x + (R() - .5), q[0].y + 1, q[0].z + (R() - .5), {.1, .1, .12, .05, .6, 0xffe070, 1});
    if (c.w[0] > .4 && R() < dt * 14) fx.emit(Fx3::Soft, q[N / 2].x, y + .1, q[N / 2].z, {.8, .7, .25, .8, .7, 0xf2f7fd, .6, 2});
    return true;
  }
  if (m.k == "kraken") {
    const double up = m.a == "die" ? -.6 : 0;
    c.k = lrp(c.k, m.alt + up, dt * 9);
    if (c.k > -3.7) {
      double lean = 0;
      if (auto M = moves.find(id); M != moves.end() && m.a == "act") {
        const double k = M->second.t / M->second.T;
        lean = k < 1 ? -.18 * k : .3 * std::max(0., 1 - (k - 1) * 2);
      }
      const double b = std::sin(time * 1.6) * .06, s = 1 + (m.a == "stagger" ? .05 * std::sin(time * 18) : .015 * std::sin(time * 3));
      pools.once(A.model("kraken_head"), M4::trs({m.x, y + c.k + b - .2, m.z}, yxz(lean, m.r, std::sin(time * 1.1) * .04), {s, 1 / s, s}),
                 fl);
      lamps.push_back({m.x + std::sin(m.r) * 1.4, y + 2 + c.k, m.z + std::cos(m.r) * 1.4, 0xffd070, 9, 10, .05});
      if (R() < dt * 9) fx.emit(Fx3::Soft, m.x + (R() - .5) * 3.4, y + .2, m.z + (R() - .5) * 3.4, {.4, 1, .25, .9, 1, 0xdfeaf6, .5, 1});
    }
    return true;
  }
  // one arm: bends are pulled toward the pose it is in
  constexpr int N = 9;
  if (!c.set) {
    c.set = true;
    c.bend.assign(N, 0);
    c.w.assign(N, 0);
    c.k = 0;
    c.r = m.r;
  }
  if (an != c.an) {
    c.an = an;
    c.t = 0;
  }
  const bool dies = an == "die";
  c.k = clamp(c.k + dt * (dies ? -.8 : 1.3));
  c.r += wrapPi(m.r - c.r) * (1 - std::exp(-dt * 8));
  for (int i = 0; i < N; i++) {
    const double u = i / (N - 1.), ph = id * 1.7;
    double to;
    if (an == "slam") to = i < 2 ? .78 : -.02 - .03 * std::sin(i);
    else if (an == "wind") to = i < 3 ? -.18 : -.34;
    else if (dies) to = .5 * std::sin(i + c.t * 9);
    else to = .1 * std::sin(time * 1.6 + ph + i * .7) + (i > 4 ? .36 * u : .02) + (an == "rise" ? .2 * std::sin(time * 12 + i) : 0);
    const double k = an == "slam" ? 240 : 60;
    c.w[i] += ((to - c.bend[i]) * k - c.w[i] * (an == "slam" ? 22 : 11)) * std::min(dt, .03);
    c.bend[i] += c.w[i] * std::min(dt, .03);
  }
  double th = 0;
  V3 p(m.x, y - .3 - (1 - c.k) * 6, m.z);
  const V3 f(std::sin(c.r), 0, std::cos(c.r)), side(f.z, 0, -f.x);
  for (int i = 0; i < N; i++) {
    th += c.bend[i];
    const double sway = an == "idle" ? .12 * std::sin(time * 1.3 + i * .5 + id) : 0;
    const V3 d = norm(f * (float)std::sin(th) + V3(0, std::cos(th), 0) + side * (float)sway);
    const double s = 1.12 * (1 - i * .088), l = .88;
    const V3 mid = p + d * (float)(l * .5);
    if (mid.y > g.world->height(mid.x, mid.z) - .6) {
      V3 dn = f * (float)std::cos(th) - V3(0, std::sin(th), 0);
      const V3 x = norm(cross(d, dn));
      dn = cross(x, d);
      M4 q;
      q.m[0] = x.x;
      q.m[1] = x.y;
      q.m[2] = x.z;
      q.m[4] = d.x;
      q.m[5] = d.y;
      q.m[6] = d.z;
      q.m[8] = dn.x;
      q.m[9] = dn.y;
      q.m[10] = dn.z;
      q.m[12] = mid.x;
      q.m[13] = mid.y;
      q.m[14] = mid.z;
      pools.once(A.model("kraken_seg"), q * M4::trs({}, {}, {s, l * 1.05, s}), fl);
    }
    p = p + d * (float)l;
    const double gy = g.st->ground(p.x, p.z) + .3;
    if (p.y < gy && i > 1) p.y = (float)gy;
  }
  return true;
}

// ---------------------------------------------------------------- at the anvil
void View::smith(double dt) {
  Bench& b = bench;
  b.in = lrp(b.in, b.on ? 1 : 0, 1 - std::exp(-dt * 7));
  b.heat = std::max(0., b.heat - dt * .3);
  b.blow = std::max(0., b.blow - dt * 3);
  if (b.in < .01) return;
  if (b.on) {
    const double a = g.r;
    b.at = {g.x + std::sin(a) * .95, g.y, g.z + std::cos(a) * .95};
    b.yaw = a;
  }
  const float k = (float)smooth(0, 1, b.in);
  const V3 at = b.at;
  pools.once(A.model("bench_anvil"), M4::trs(at, axis({0, 1, 0}, yaw + .2), V3(k)), V4(0, 0, 0, 0));
  if (b.s.n) {
    const ItemDef& d = ITEM(b.s.i);
    const int mo = A.model(d.icon);
    if (mo >= 0) {
      const Model& M = A.models[mo];
      const double L = std::max({(double)(M.hi.y - M.lo.y), (double)(M.hi.x - M.lo.x), .3}), s = clamp(.95 / L, .55, 1.5) * k;
      const V3 mid = (M.lo + M.hi) * .5f;
      const bool wear = d.wear >= 0; // it lies across the anvil, lifts and turns a little toward whoever looks at it
      const double lift = .1 + .07 * b.k + (wear ? .1 : 0) + .012 * std::sin(time * 1.7),
                   tilt = wear ? -.5 : -.62 + .06 * std::sin(time * 1.1);
      const Qt q = mul(axis({0, 1, 0}, yaw), mul(axis({1, 0, 0}, tilt), axis({0, 0, 1}, wear ? b.spin * .3 : -PI / 2 + .12 + b.spin)));
      const V3 c = at + V3(0, .78 + lift + (wear ? .16 : .05) - b.blow * .05, 0);
      showGear(pools, b.s, M4::trs(c, q, V3(s)) * M4::move(V3(0) - mid), b.blow * .3, b.heat, b.look, .5 + .5 * std::sin(time * 6));
      if (b.heat > .05) lamps.push_back({c.x, c.y + .4, c.z, 0xff8030, 9 * b.heat, 5, .1});
      if (b.heat > .3 && R() < dt * 30)
        fx.emit(Fx3::Glow, c.x + (R() - .5) * .7, c.y, c.z + (R() - .5) * .3, {.3, 1, .04, .01, .9, 0xffa040, 1, 0, .5});
      for (const Str& u : b.s.u)
        if (D.mods[u].slot == "rune" && R() < dt * 5)
          fx.emit(Fx3::Glow, c.x + (R() - .5) * .5, c.y + .05, c.z + (R() - .5) * .2,
                  {.08, .35, .035, .01, 1.2, hexOf(D.mods[u].glow, 0xffffff), 1, 0, .8});
    }
  }
  const double y = yaw - .9;
  lamps.push_back({at.x + std::sin(y) * 1.5, at.y + 2.3, at.z + std::cos(y) * 1.5, 0xffd9b0, 8 * k, 6, 0});
}
