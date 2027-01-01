/** One-off effects: chips, splashes, blood, sparks, ghosts of buildings. */
#include "view_in.h"
/** loose things near you are solid; what rolls away is reported to the camp */
void View::tend(double dt) {
  if (!phys.on()) return;
  const bool scan = (scanT -= dt) <= 0;
  if (scan) scanT = .4;
  for (auto& [id, L] : items) {
    auto q2 = g.st->items.find(id);
    if (q2 == g.st->items.end()) continue;
    Ground& i = q2->second;
    if (scan && !L.stuck) {
      const double d = dist(i.x, i.z, g.x, g.z);
      if (!L.body && d < 15) {
        Str m;
        Qt q;
        double s, up;
        lying(i, m, q, s, up);
        L.body = phys.drop(A.model(m), {i.x, (i.high ? i.y : g.st->ground(i.x, i.z)) + up, i.z}, q, s, {}, {},
                           std::max(.3, ITEM(i.i).kg * std::min(3, i.n)), true);
        L.still = true;
        L.up = up;
      } else if (L.body && d > 24) {
        phys.remove(L.body);
        L.body = 0;
      }
    }
    // a small gleam, so that what fell in deep snow is found again
    if (!i.high && R() < dt * .5 && dist(i.x, i.z, g.x, g.z) < 9 && g.st->drift(i.x, i.z) > .2)
      fx.emit(Fx3::Glow, i.x + (R() - .5) * .25, top(i.x, i.z) + .2, i.z + (R() - .5) * .25,
              {.04, .16, .05, .015, .8, 0xffe9b8, .7, 0, .5});
    if (!L.body) continue;
    Thing t;
    if (!phys.get(L.body, t)) {
      L.body = 0;
      continue;
    }
    if (!t.moving && L.still) continue;
    L.still = !t.moving;
    const V3 p(t.at.m[12], t.at.m[13], t.at.m[14]);
    if (p.y < g.world->height(p.x, p.z) - 3) {
      phys.remove(L.body);
      L.body = 0;
      item(id);
      break;
    }
    if (!i.high) { // the land it tumbles on is coarser than the land one sees: it must not end up under the snow on a slope
      const double land = phys.land(p.x, p.z), real = g.st->ground(p.x, p.z), w = 1 - smooth(.5, 1.4, p.y - land);
      if (w > 0 && std::fabs(real - std::max(g.world->surface(p.x, p.z), -9.)) < .05)
        t.at.m[13] = (float)std::max(p.y + (real - land) * w, lrp(p.y, real + L.up * .8, w));
    }
    pools.matrix(L.h, t.at, {.35, 0, 0, 0});
    if (keeps(i) && time - L.told > (t.moving ? .4 : .05) && dist(p.x, p.z, i.x, i.z) > .2) {
      L.told = time;
      g.send(J::obj({{"c", "rest"}, {"i", id}, {"x", r2(p.x)}, {"z", r2(p.z)}, {"y", r2(p.y)}}));
    }
  }
  for (size_t k = 0; k < chips.size();) {
    Chip& c = chips[k];
    c.life -= dt;
    Thing t;
    if (c.life <= 0 || !phys.get(c.body, t)) {
      phys.remove(c.body);
      chips.erase(chips.begin() + k);
      continue;
    }
    const float s = (float)clamp(c.life * 2);
    pools.once(c.model, t.at * M4::trs({}, {}, V3(std::max(.02f, s))));
    k++;
  }
}
bool View::keeps(const Ground& i) const {
  if (!g.link) return false;
  const double d = dist(g.x, g.z, i.x, i.z);
  for (const auto& [id, p] : g.players)
    if (id != g.me && p.on)
      if (const double e = dist(p.x, p.z, i.x, i.z); e < d - .5 || (e < d + .5 && id < g.me)) return false;
  return true;
}
/** what a broken thing was made of flies about for a while */
void View::rubble(double x, double y, double z, const Cost& c, double n, double force) {
  if (dist(x, z, g.x, g.z) > 26 || !phys.on() || chips.size() > 90) return;
  static const std::unordered_map<Str, std::pair<const char*, double>> M{
      {"log", {"log", .62}},    {"plank", {"i_plank", .5}}, {"stick", {"i_stick", .8}}, {"stone", {"i_stone", .62}},
      {"iron", {"i_iron", .5}}, {"cloth", {"i_cloth", .5}}, {"ore", {"i_ore", .5}},     {"coal", {"i_coal", .5}}};
  std::vector<std::pair<const char*, double>> l;
  for (const auto& [i, k] : c)
    if (auto q = M.find(i); q != M.end())
      for (int j = 0; j < std::min(4, k + 1); j++) l.push_back(q->second);
  if (l.empty()) l.push_back({"i_stick", .8});
  for (int i = 0; i < n; i++) {
    const auto& [m, s] = l[i % l.size()];
    const double a = R() * 6.28, r0 = R() * .8;
    const int mo = A.model(m);
    const int b = phys.drop(mo, {x + std::cos(a) * r0, y + .4 + R() * 1.4, z + std::sin(a) * r0}, yxz(R() * 6, R() * 6, 0),
                            s * (.6 + R() * .4), V3(std::cos(a) * force * R(), 1 + R() * force * .7, std::sin(a) * force * R()),
                            V3(R() - .5, R() - .5, R() - .5) * 14.f, 3, false, true);
    if (b) chips.push_back({b, mo, 3.4 + R() * 1.8});
  }
}
// ---------------------------------------------------------------- one-off effects
void View::effect(const J& m) {
  const double x = m["x"].num(), z = m["z"].num(), d = dist(x, z, g.x, g.z);
  if (d > 70) return;
  const double y = m["y"].isNull() ? top(x, z) : m["y"].num(), a = m["a"].num();
  const Str& k = m["k"].str();
  using L = Fx3::Layer;
  const L S = Fx3::Soft, C = Fx3::Chip, G = Fx3::Glow;
  auto jolt = [&](double v) { shake = std::max(shake, v); };
  auto st0 = [&](double u, double v) { return g.st->drift(u, v); };
  if (k == "sow" || k == "water") {
    const bool wet = k == "water";
    for (int i = 0; i < 16; i++)
      fx.emit(wet ? S : C, x + (R() - .5) * 1.1, y + (wet ? .9 : .5), z + (R() - .5) * .7,
              {.5, wet ? .3 : 1.1, wet ? .05f : .05f, .03, .6, wet ? 0xbfe0f4u : 0x4a3726u, .9, 6});
    return;
  }
  if (k == "hen") {
    for (int i = 0; i < 7; i++) fx.emit(S, x + (R() - .5), y + .6, z + 1 + (R() - .5), {.8, 1, .06, .05, 1.3, 0xe0b48c, .9, .9, .6});
    return;
  }
  if (k == "chop" || k == "mine") {
    const bool wood = k == "chop";
    for (int i = 0; i < 9; i++)
      fx.emit(C, x - std::sin(a) * .35, y + .8, z - std::cos(a) * .35,
              {1.8, 2.4, .09, .05, .7, wood ? (i % 2 ? 0xd9b27cu : 0x6e5440u) : 0xaab4c0u, 1, 9, .5});
    if (wood)
      for (int i = 0; i < 14; i++) {
        const double u = (R() - .5) * 2, v = R() * 3, w = (R() - .5) * 2;
        fx.emit(S, x + u, y + 2 + v, z + w, {.3, -.4, .16, .4, 1.2, 0xf2f7fd, .75, 2.4});
      }
    auto h = nodes.find(m["id"].i(-1));
    if (h != nodes.end()) {
      pools.flash(h->second, .25);
      blinks.push_back({h->second, .07});
      if (wood) quakes.push_back({m["id"].i(), a, 0, .034});
    }
    if (d < 4) jolt(.1);
  } else if (k == "snap") {
    fx.burst(C, 14, x, y + .15, z, {2, 2.4, .06, .04, .6, 0xaab4c0, 1, 9});
    fx.burst(S, 10, x, y + .1, z, {1.6, 1, .14, .5, .7, 0xf2f7fd, .7, 2});
    if (d < 9) jolt(.22);
  } else if (k == "streak") streak = {x, y, z, 0};
  else if (k == "thud") fx.burst(C, 4, x, y + .8, z, {1, 1.4, .06, -1, .5, 0x6e5440, 1, 8});
  else if (k == "crash") {
    crash = {x, z, a, time};
    for (Fall& f : falls)
      if (f.hit < 0 && dist(g.world->nodes[f.node].x, g.world->nodes[f.node].z, x, z) < 7) f.hit = f.t;
    phys.push({x, y + .3, z}, 3.2, {std::sin(a) * .6, 1.6, std::cos(a) * .6});
    for (int i = 0; i < 46; i++) {
      const double u = (R() - .5) * 6;
      fx.emit(S, x + std::sin(a) * u, y + .3, z + std::cos(a) * u, {2.4, 1.6, .4, 1.6, 1.5, 0xeaf1fb, .6, 1.2, 2});
    }
    jolt(clamp(1 - d / 26) * .7);
  } else if (k == "hit") {
    fx.burst(C, 7, x, y + .7, z, {2.2, 2, .08, .04, .5, 0xb03a34, 1, 9});
    auto i = mobs.find(m["id"].i());
    if (i != mobs.end()) i->second->flash = 1;
    blows[m["id"].i()] = {a, m["n"].num()};
    if (i != mobs.end()) i->second->jolt(std::sin(a) * 3.4, std::cos(a) * 3.4);
    if (d < 5) jolt(.14);
  } else if (k == "hurt") {
    if (m["p"].str() == g.me) jolt(.5);
    if (auto w = actors.find(m["p"].str()); w != actors.end()) {
      const double q = m["a"].isNull() ? w->second->yaw + PI : a;
      w->second->jolt(std::sin(q) * 5, std::cos(q) * 5);
    }
    fx.burst(C, 6, x, y + 1, z, {1.8, 1.6, .07, -1, .5, 0xc0302a, 1, 8});
  } else if (k == "ignite") fx.burst(G, 26, x, y + .35, z, {1.3, 2.6, .12, .02, .9, 0xffa040, 1, 0, 1});
  else if (k == "fuel") {
    const Str& i = m["i"].str();
    const int mo = i.empty() ? -1 : A.model(ITEM(i).icon);
    auto w = actors.find(m["p"].str());
    if (mo >= 0 && w != actors.end() && tosses.size() < 12) {
      const Struct* s = g.st->get(m["id"].i());
      const double top = s && s->d->as == "torchpost"                                ? 1.6
                         : s && s->d->as == "brazier" || s->d->as == "bronzebrazier" ? .8
                         : s && in(s->t, {"stove", "campstove"})                     ? .5
                                                                                     : .3;
      const V3 h = w->second->at("handR");
      for (int q = 0; q < std::min(4, m["n"].i(1)); q++)
        tosses.push_back({mo, h, V3(x + (R() - .5) * .2, y + top, z + (R() - .5) * .2), -.09 * q, .42, R() * 6, m["id"].i()});
    } else fx.burst(G, 12, x, y + .5, z, {.8, 2.2, .08, .01, 1, 0xffb050, 1, 0, .6});
  } else if (k == "out") fx.burst(S, 12, x, y + .4, z, {.4, 1.1, .3, 1.2, 2.4, 0x8a919c, .45});
  else if (k == "varde") {
    fx.burst(G, 120, x, y + 2, z, {4, 6, .25, .03, 2, 0xff9a3c, 1, 0, .7});
    shake = .4;
  } else if (k == "grown") { // a whole room goes up in a cloud of snow and sawdust
    const int n = std::min(40, m["n"].i(8));
    shake = std::max(shake, .22);
    for (int i = 0; i < n * 5; i++) {
      const double a = R() * 2 * PI, e = std::sqrt(R()) * std::min(7., 1.5 + n * .12);
      fx.emit(i % 3 ? Fx3::Soft : Fx3::Chip, x + std::sin(a) * e, y + R() * 2.4, z + std::cos(a) * e,
              {1.6, i % 3 ? .7 : 2.2, i % 3 ? .5 : .06, i % 3 ? 1.9 : .04, 1.5, i % 3 ? 0xe2e9f2u : 0xc79a62u, i % 3 ? .34 : .9,
               i % 3 ? .5 : 5., 1.6});
    }
  } else if (k == "build") { // a little snow and sawdust along the foot of it, however much is built at once
    if (time - builtT > .25) builtN = 0;
    builtT = time;
    if (builtN++ < 6) {
      fx.burst(S, 5, x, y + .1, z, {1.7, .28, .45, 1.5, .9, 0xdfe7f1, .3, 0, 2.6});
      fx.burst(C, 4, x, y + .5, z, {1.3, 1.5, .05, .03, .6, 0xc79a62, 1, 7});
    }
  } else if (k == "demolish") {
    for (int i = 0; i < 18; i++) fx.emit(C, x, y + 1, z, {3, 2.6, .16, .1, 1, i % 2 ? 0xa87b4fu : 0x6b4a30u, 1, 9});
    fx.burst(S, 12, x, y + .5, z, {2, 1, .4, 1.5, 1.2, 0xdfe6ee, .5});
    const Str& b = m["b"].str();
    rubble(x, y, z, b.empty() ? Cost{{"log", 2}, {"stick", 2}} : BUILD(b).cost, m["f"].num() ? 9 : 5, m["f"].num() ? 5 : 2.2);
    if (m["f"].num()) phys.push({x, y + .5, z}, 3, {0, 3, 0});
  } else if (k == "pick") fx.burst(S, 6, x, y + .3, z, {1, 1, .12, .3, .6, 0xeef4fb, .7, 2});
  else if (k == "ripple") ripple(x, z, 1);
  else if (k == "splash") {
    ripple(x, z, 2);
    for (int i = 0; i < 50; i++) fx.emit(C, x, .1, z, {3.2, 5, .13, .06, 1, i % 2 ? 0x9cc8e0u : 0xe8f4fcu, .9, 11});
    shake = std::max(shake, m["k2"].isNull() ? .3 : .1);
  } else if (k == "crack") {
    fx.burst(C, 10, x, .1, z, {2, .8, .07, -1, .5, 0xdff0fa, 1, 6});
    jolt(.10 + .06 * m["n"].num());
    crack(x, z, m["n"].num());
  } else if (k == "arrow") {
    const Str& i = m["i"].str();
    const int mo = A.model(i == "stone" ? Str("i_stone") : D.items.has(i) ? ITEM(i).icon : Str("i_arrow"));
    if (mo >= 0)
      arrows.push_back({mo, i == "snowball" || i == "stone" ? .45 : 1, x + std::sin(a) * .5, z + std::cos(a) * .5, a, m["v"].num(),
                        m["l"].num(), m["h"].num(y + 1.1), m["vy"].num(), !in(i, {"snowball", "stone", "firepot", "throwaxe"})});
  } else if (k == "arrowend") {
    stick = {x, z, m["a"].num(), time};
    if (!arrows.empty()) arrows.erase(arrows.begin());
    if (!m["w"].num() && !m["f"].num() && !g.world->open(x, z))
      fx.burst(S, 7, x, top(x, z) + .1, z, {.9, 1.1, .09, .35, .6, 0xf4f8fd, .7, 2});
    if (m["w"].num()) fx.burst(C, 5, x, y + .9, z, {1, 1.2, .05, .03, .5, 0xb98b5c, 1, 8});
  } else if (k == "stir") {
    const int q = m["id"].i() * 8 + m["n"].i();
    stirV[q] = std::min(16., stirV[q] + 9);
  } else if (k == "sizzle" || k == "served" || k == "scorch") {
    const V3 p = [&] {
      V3 o(x, y + .6, z);
      g.st->structsNear(x, z, .3, [&](const Struct& s) {
        if (s.d->hasFire) o = dish(s, m["n"].i());
      });
      return o;
    }();
    if (k == "sizzle") fx.burst(S, 6, p.x, p.y, p.z, {.4, 1, .06, .35, .9, 0xffffff, .5});
    else if (k == "scorch") fx.burst(S, 14, p.x, p.y, p.z, {.4, 1.1, .1, .7, 1.8, 0x2c2826, .6});
    else fx.burst(G, m["v"].i() == 2 ? 34 : 8, p.x, p.y + .1, p.z, {.8, 1.8, .05, .01, 1, 0xffd98a, 1, 1, .5});
  } else if (k == "warhorn") {
    surges.push_back({x, z, .5, 26, 22});
    fx.burst(S, 18, x, y + 1.6, z, {2, .5, .1, .5, .9, 0xffffff, .4});
    jolt(.18);
  } else if (k == "shovel") {
    const double h = st0(x, z) + .15, b = a + 1.25;
    for (int i = 0; i < 26; i++) {
      Spark s{.7, 2.6, .10 + R() * .10, .05, .85, i % 3 ? 0xf4f8fdu : 0xdde8f4u, 1, 8.5, .4};
      s.dx = std::sin(b) * (2 + R() * 1.6);
      s.dz = std::cos(b) * (2 + R() * 1.6);
      fx.emit(C, x + (R() - .5) * .7, y + h, z + (R() - .5) * .7, s);
    }
    fx.burst(S, 9, x, y + h, z, {1.1, .9, .22, .8, .9, 0xf4f8fd, .6, 1, 2});
  } else if (k == "shove") {
    fx.burst(S, 26, x, y + .5, z, {1.5, .8, .2, .9, 1.1, 0xf4f8fd, .7, 1.5, 2});
    jolt(.12);
  } else if (k == "plunge") {
    ripple(x, z, 2.4);
    for (int i = 0; i < 70; i++) fx.emit(C, x, .15, z, {3.4, 5.5, .13, .05, 1.1, i % 2 ? 0x9cc8e0u : 0xe8f4fcu, .9, 11});
    for (int i = 0; i < 16; i++) fx.emit(C, x, .2, z, {2.6, 3.6, .24, .2, 1.2, 0xc4e2f0, 1, 10});
    for (int i = 0; i < 3; i++) crack(x + (R() - .5) * .8, z + (R() - .5) * .8, 1);
    jolt(clamp(1 - d / 16) * .42);
  } else if (k == "tug" || k == "climb") {
    fx.burst(C, 8, x, .15, z, {1.3, 1.6, .08, .04, .6, 0xe8f4fc, .85, 9});
    ripple(x, z, 1.2);
  } else if (k == "collapse") {
    fx.burst(S, 16, x, y + .25, z, {1.3, .8, .22, .9, 1, 0xf4f8fd, .7, 1, 2});
  } else if (k == "scratch") fx.burst(C, 6, x, y + .8, z, {1.2, 1, .05, .03, .5, 0xb98b5c, 1, 8});
  else if (k == "blood" && !m["s"].isNull()) {
    const double n = m["n"].num();
    for (int i = 0; i < 3; i++) {
      const double q = R() * 6.283, l = R() * R() * .55;
      tracks.bleed(x + std::sin(q) * l, z + std::cos(q) * l, .05 + R() * .07 + n * .05, 150 + 100 * n);
    }
    fx.emit(C, x, y + .5 + st0(x, z), z, {.4, .2, .06, .04, .6, 0x8c1a18, 1, 8});
  } else if (k == "blood") {
    if (R() < .5) fx.emit(C, x, y + .4, z, {.3, .2, .07, .05, .7, 0x9c2320, 1, 7});
  } else if (k == "flap") {
    for (int i = 0; i < 9; i++) fx.emit(S, x, y + .3, z, {1.4, 1.6, .08, .12, 1.3, 0xf4f6fa, .8, 1.4, 1.4});
  } else if (k == "block") {
    fx.burst(G, 9, x, y + 1, z, {2.4, 1.6, .06, .01, .35, 0xffd890, 1, 0, 1});
    if (d < 2) jolt(.25);
  } else if (k == "grind") fx.burst(G, 26, x, y + .9, z, {2.2, 1.6, .05, .01, .6, 0xffc060, 1, 6});
  else if (k == "paint") {
    const int c = m["c"].i();
    fx.burst(S, 10, x, y + 1.1, z,
             {.9, .7, .12, .4, .8, c > 0 && c < (int)D.paints.size() ? (uint32_t)strtoul(D.paints[c].hex.c_str(), nullptr, 16) : 0xc9a06cu,
              .6, 0, 2});
  } else if (k == "poofsnow") fx.burst(S, 12, x, y + 1, z, {1.6, 1, .12, .4, .7, 0xf4f8fd, .8, 3});
  else if (k == "pet") fx.burst(G, 6, x, y + .9, z, {.4, 1, .07, .02, 1, 0xff9a8a, 1, 0, .5});
  else if (k == "smash") {
    for (int i = 0; i < 40; i++) fx.emit(S, x, y + .2, z, {5, 1.6, .4, 1.8, 1, 0xe6eef8, .7, 0, 3});
    jolt(clamp(1.2 - d / 24));
    phys.push({x, y + .2, z}, 5, {0, 4.5, 0});
  } else if (k == "stomp") {
    fx.burst(S, 6, x, y + .1, z, {1.6, .5, .3, .9, .7, 0xe6eef8, .5});
    jolt(clamp(1 - d / 22) * .28);
  } else if (k == "rumble") shake = .6;
  else if (k == "petrify") fx.burst(S, 50, x, y + 1.5, z, {2.4, 1, .6, 2, 2, 0x9aa3ae, .6});
  else if (in(k, {"poof", "nisse", "gift"}))
    fx.burst(G, 40, x, y + .5, z, {1.6, 1.8, .1, .02, 1.4, k == "gift" ? 0xffd070u : 0xff7060u, 1, 0, 1.4});
  else if (in(k, {"level", "rune", "revive"}))
    fx.burst(G, 34, x, y + .3, z, {1, 2.6, .1, .02, 1.5, k == "rune" ? 0x7fd8ffu : 0xffd98au, 1, 0, .5});
  else if (in(k, {"eat", "sip", "snow"})) fx.burst(S, 5, x, y + 1.5, z, {.3, .7, .1, .35, 1, 0xffffff, .4});
  else if (k == "die") fx.burst(S, 14, x, y + .3, z, {1.4, .7, .3, 1, 1.1, 0xeef3fa, .55});
}
void View::crack(double x, double z, double n) {
  Decal d;
  d.t = 6;
  const double rad = .8 + n * 1.6;
  for (int i = 0; i < 7; i++) {
    double a = i * .9 + R() * .6, px = x, pz = z;
    for (int k = 0; k < 4; k++) {
      const double l = rad * (.2 + R() * .3), qx = px + std::cos(a) * l, qz = pz + std::sin(a) * l;
      d.v.push_back({px, .03, pz});
      d.v.push_back({qx, .03, qz});
      px = qx;
      pz = qz;
      a += (R() - .5) * 1.3;
    }
  }
  decals.push_back(std::move(d));
}
void View::setGhost(const Str& t, const Placed& p) {
  const BuildDef& d = BUILD(t);
  Ghost& G = r.ghost;
  G.on = true;
  G.ok = p.ok;
  G.parts.clear();
  G.bad.clear();
  const M4 at = M4::trs({p.x, p.y + .01, p.z}, axis({0, 1, 0}, d.kind == Kind::Edge || d.kind == Kind::Stair ? p.r * PI / 2 : p.r), V3(1));
  auto add = [&](const Str& n, double dx = 0) {
    for (const Str& m : {n, n + "_f"}) {
      const int i = A.model(m);
      if (i >= 0) G.parts.push_back({i, at * M4::move({dx, 0, 0})});
    }
  };
  add(t == "roof" ? Str("roof_ridge_eave") : t);
  if (t == "wall_door") add("door", -.45);
  if (t == "gate" || t == "fencegate") add(t + "_leaf", -.77);
  if (d.kind == Kind::Cell && t != "roof" && !p.l)
    under(p.x, p.z, p.y, [&](const char* m, double x, double y, double z, double q) {
      if (const int i = A.model(m); i >= 0) G.parts.push_back({i, M4::trs({x, y, z}, axis({0, 1, 0}, q), V3(1))});
    });
}
/** everything a plan would put up, at once; what will not go is red */
void View::setPlan(const Growth& g) {
  Ghost& G = r.ghost;
  G.on = true;
  G.ok = g.ok;
  G.parts.clear();
  G.bad.clear();
  for (const GrowPiece& q : g.add) {
    const Kind k = BUILD(q.t).kind;
    const M4 at =
        M4::trs({q.p.x, q.p.y + .01, q.p.z}, axis({0, 1, 0}, k == Kind::Edge || k == Kind::Stair ? q.p.r * PI / 2 : q.p.r), V3(1));
    const char bad = !g.ok && (!q.p.ok || g.add.size() == 1);
    auto add = [&](const Str& n, double dx = 0) {
      if (const int i = A.model(n); i >= 0) {
        G.parts.push_back({i, at * M4::move({dx, 0, 0})});
        G.bad.push_back(bad);
      }
    };
    if (q.t == "roof" && !g.roof.empty()) continue;
    add(q.t == "roof" ? Str("roof_eave") : q.t);
    if (q.t == "wall_door") add("door", -.45);
  }
  Str sign;
  for (const RoofForm& f : g.roof)
    for (const RoofForm::Tile& t : f.tiles) sign += fmt("%d,%d,%.2f;", t.x, t.z, f.y);
  if (sign != planRoof) { // the roof as it will lie, worked out only when it changes
    planRoof = sign;
    for (const auto& p : planParts) A.free(p.name);
    planParts.clear();
    for (const RoofForm& f : g.roof) {
      std::vector<Wrought> s;
      const V3 o = roofShape(f, *this->g.st, .12, {}, s);
      for (const Wrought& q : s) {
        const Str n = "plan:" + std::to_string(planParts.size());
        if (A.shape(n, q) >= 0) planParts.push_back({n, o, 0, 0});
      }
    }
  }
  for (const auto& p : planParts)
    if (const int i = A.model(p.name); i >= 0) {
      G.parts.push_back({i, M4::trs(p.at + V3(0, .02, 0), Qt(), V3(1))});
      G.bad.push_back(false);
    }
}
/** trees coming down, arrows in the air, marks that fade */
void View::loose(double dt) {
  for (size_t i = 0; i < falls.size();) {
    Fall& f = falls[i];
    f.t += dt;
    const Node& n = g.world->nodes[f.node];
    Thing t;
    if (f.body && phys.get(f.body, t)) { // a real trunk on a real slope
      const double k = f.hit < 0 ? 0 : f.t - f.hit;
      if (f.hit < 0 && f.t < 1.6 && R() < dt * 26) {
        const V3 c = t.at.at({(R() - .5) * 1.6, 1.5 + R() * 3, (R() - .5) * 1.6});
        fx.emit(Fx3::Soft, c.x, c.y, c.z, {.3, -.3, .18, .5, 1.1, 0xf2f7fd, .75, 2.4});
      }
      const float s = (float)(k > .55 ? clamp(1 - (k - .55) * 4, .01, 1) : 1);
      pools.matrix(f.h, t.at * M4::trs({}, {}, {s, k > .55 ? 1 : 1, s}), {f.hit < 0 ? 1. : .45, 0, 0, 0});
      if (k > .5 && !f.a0) {
        f.a0 = true;
        for (int j = 0; j < 60; j++) {
          const V3 c = t.at.at({(R() - .5) * 1.4, 1 + R() * 4 * n.s, (R() - .5) * 1.4});
          fx.emit(Fx3::Chip, c.x, std::max((double)c.y, g.world->height(c.x, c.z) + .1), c.z,
                  {.9, 1.1, .07, .04, 1.4, j % 3 ? 0x35573fu : 0x6e5440u, 1, 6, 1.2});
          if (j % 3 == 0) fx.emit(Fx3::Soft, c.x, c.y, c.z, {.9, .7, .3, 1.1, 1.2, 0xeaf1fb, .5});
        }
      }
      if (k > .8 || f.t > 7) {
        pools.del(f.h);
        phys.remove(f.body);
        falls.erase(falls.begin() + i);
      } else i++;
      continue;
    }
    const double k = clamp(f.t / 1.9), e = k * k * (1.6 - .6 * k), an = std::min(1.5, e * 1.52), s = f.t > 2.3 ? clamp(1 - (f.t - 2.3)) : 1;
    const M4 m = M4::move({n.x, n.y + .2 - std::max(0., f.t - 2.6) * .5, n.z}) * M4::rot({std::cos(f.a), 0, -std::sin(f.a)}, an) *
                 M4::trs({}, axis({0, 1, 0}, n.r), {n.s, n.s * s, n.s});
    pools.matrix(f.h, m, {f.t > 1.9 ? .5 : 1., 0, 0, 0});
    if (f.t > 3.3) {
      pools.del(f.h);
      if (f.body) phys.remove(f.body);
      falls.erase(falls.begin() + i);
    } else i++;
  }
  // a struck tree shivers; doors swing on their hinges
  for (size_t i = 0; i < quakes.size();) {
    Quake& q = quakes[i];
    q.t += dt;
    const Node& n = g.world->nodes[q.node];
    auto h = nodes.find(q.node);
    if (h == nodes.end() || g.st->gone(q.node)) {
      quakes.erase(quakes.begin() + i);
      continue;
    }
    const bool end = q.t > .9;
    const double an = end ? 0 : q.k * std::exp(-q.t * 5) * std::cos(q.t * 24 + .4);
    const bool lit0 = false;
    (void)lit0;
    pools.matrix(
        h->second,
        M4::move({n.x, n.y - .06, n.z}) * M4::rot({std::cos(q.a), 0, -std::sin(q.a)}, an) * M4::trs({}, axis({0, 1, 0}, n.r), V3(n.s)),
        {1, 1, 0, 1});
    if (end) quakes.erase(quakes.begin() + i);
    else i++;
  }
  for (auto& [id, l] : leaves) {
    const Struct* s = g.st->get(id);
    if (!s) continue;
    auto& [now, v] = swingD[id];
    const double to = s->open ? 1.75 : 0;
    if (std::fabs(to - now) < .002 && std::fabs(v) < .01) continue;
    const double h = std::min(dt, .03);
    v += ((to - now) * 90 - v * 11) * h;
    now += v * h;
    if (to == 0 && now < 0) {
      now = 0;
      v *= -.25;
    }
    if (to > 0 && now > 1.95) {
      now = 1.95;
      v *= -.3;
    }
    pools.put(l.h, l.x, l.y, l.z, l.a + now, 1, l.o);
  }
  for (size_t i = 0; i < blinks.size();)
    if ((blinks[i].t -= dt) <= 0) {
      pools.flash(blinks[i].h, 0);
      blinks.erase(blinks.begin() + i);
    } else i++;
  for (size_t i = 0; i < arrows.size();) {
    Shot& a = arrows[i];
    a.l -= dt;
    const V3 was(a.x, a.y, a.z);
    a.x += std::sin(a.a) * a.v * dt;
    a.z += std::cos(a.a) * a.v * dt;
    a.y += a.vy * dt - .5 * FALL * dt * dt;
    a.vy -= FALL * dt;
    if (a.l < -.1 || a.y < g.st->ground(a.x, a.z) - .3) {
      arrows.erase(arrows.begin() + i);
      continue;
    }
    const double tip = std::atan2(a.vy, a.v);
    pools.once(a.model, M4::trs({a.x, a.y, a.z}, mul(axis({0, 1, 0}, a.a), axis({1, 0, 0}, a.arrow ? PI / 2 - tip : time * 14)), V3(a.k)));
    if (a.arrow) {
      const V3 d = norm(V3(std::sin(a.a) * a.v, a.vy, std::cos(a.a) * a.v)), p(a.x, a.y, a.z);
      r.under.line(p - d * .4f, p - d * 1.9f, .02, hexc(0xffffff), .16, eye);
      r.under.line(p - d * .4f, p - d * 1.1f, .03, hexc(0xfff2d8), .22, eye);
    }
    i++;
  }
  for (size_t i = 0; i < pings.size();) {
    Ping& p = pings[i];
    p.t += dt;
    if (p.t > 6) {
      pings.erase(pings.begin() + i);
      continue;
    }
    const double k = std::fmod(p.t, 1), y = top(p.x, p.z) + .15, s = 1 + k * .8;
    for (int j = 0; j < 28; j++) {
      const double a0 = j / 28. * 2 * PI, a1 = (j + 1) / 28. * 2 * PI;
      auto at = [&](double a, double q2) { return V3(p.x + std::cos(a) * q2 * s, y, p.z + std::sin(a) * q2 * s); };
      r.flat.quad(at(a0, .7), at(a1, .7), at(a1, .86), at(a0, .86), hexc(0xffd27a), 1 - k * .8);
    }
    i++;
  }
  for (size_t i = 0; i < decals.size();) {
    Decal& d = decals[i];
    d.t -= dt;
    if (d.t < 0) {
      decals.erase(decals.begin() + i);
      continue;
    }
    for (size_t k = 0; k + 1 < d.v.size(); k += 2) {
      const V3 u = norm(d.v[k + 1] - d.v[k]), s(u.z * .018, 0, -u.x * .018);
      r.flat.quad(d.v[k] - s, d.v[k + 1] - s, d.v[k + 1] + s, d.v[k] + s, hexc(0x16384c), clamp(d.t / 3) * .7);
    }
    i++;
  }
  nature(dt);
  if (g.fish.on)
    if (auto a = actors.find(g.me); a != actors.end()) {
      const bool pull = g.fish.st == "bite" || g.fish.st == "reel";
      const double b = pull ? -.08 + std::sin(time * 22) * .05 : .04 + std::sin(time * 2) * .015;
      const V3 bob(g.fish.x, b, g.fish.z);
      r.under.line(a->second->tip(1.1), bob, .012, hexc(0xe8e4da), 1, eye);
      for (int j = 0; j < 8; j++) {
        const double a0 = j / 4. * PI, a1 = (j + 1) / 4. * PI;
        const V3 c0 = bob + V3(std::cos(a0) * .06, 0, std::sin(a0) * .06), c1 = bob + V3(std::cos(a1) * .06, 0, std::sin(a1) * .06);
        r.under.tri(c0, c1, bob + V3(0, .07, 0), hexc(0xe04030), 1);
        r.under.tri(c0, c1, bob - V3(0, .06, 0), hexc(0xf0ece0), 1);
      }
    }
  if (streak.t < 2.4) {
    streak.t += dt;
    const double q = streak.t / 1.5;
    if (q < 1) {
      const V3 p(streak.x + (1 - q) * 70, streak.y + (1 - q) * 60, streak.z + (1 - q) * 34);
      for (int i = 0; i < 6; i++)
        fx.emit(Fx3::Glow, p.x + R() * 2, p.y + R() * 2, p.z + R() * 2, {.6, .4, .9, .1, 1.3, i % 2 ? 0xbfe6ffu : 0xffffffu, .9, 0, .4});
      lamps.push_back({p.x, p.y, p.z, 0xbfe6ff, 60, 60, .1});
    } else if (streak.t - dt < 1.5) {
      shake = std::max(shake, .5);
      fx.burst(Fx3::Glow, 60, streak.x, streak.y + .5, streak.z, {6, 7, .3, .03, 1.6, 0xbfe6ff, 1, 3, 1});
    }
  }
  if (arc.on) { // the way it will fly, in dots that run along it
    const V3 o(g.x, g.y + 1.3, g.z);
    const double D_ = std::hypot(arc.to.x - o.x, arc.to.z - o.z), T = std::max(.05, D_ / arc.v), vy = (arc.to.y - o.y) / T + .5 * FALL * T;
    auto at = [&](double u) { return V3(lrp(o.x, arc.to.x, u), o.y + vy * T * u - .5 * FALL * T * T * u * u, lrp(o.z, arc.to.z, u)); };
    const int n = (int)clamp(D_ / .8, 4, 34);
    const double run = std::fmod(time * 1.6, 1);
    for (int i = 0; i < n; i++) {
      const double u = (i + run) / n;
      if (u * D_ < 1.1 || u > .97) continue;
      const V3 a = at(u), b = at(u + .22 / D_);
      r.under.line(a, b, .035, hexc(arc.k >= 1 ? 0xffd98a : 0xffffff), (.12 + .4 * arc.k) * std::sin(PI * clamp(u * 1.05)), eye);
    }
  }
}
