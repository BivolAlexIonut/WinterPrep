/** The close look into a sauna, steam and hot stones; weapons that fly out and come home; lightning between beasts. */
#include "view.h"
static V3 local(const Struct& s, double u, double y, double f) {
  const double c = std::cos(s.r), n = std::sin(s.r);
  return {s.x + u * c + f * n, s.y + y, s.z - u * n + f * c};
}
V3 View::stones(const Struct& s) const {
  const auto& a = s.d->steam.at;
  return local(s, a[0], a[1], a[2]);
}
/** sat down in one, or got up again: the front and the roof go, the camera comes near */
void View::enterSauna(int id) {
  const int was = bath.id;
  bath.on = id > 0;
  if (id) bath.id = id;
  for (int k : {was, id})
    if (k)
      if (const Struct* s = g.st->get(k)) structure(*s);
  if (id && q.clutter) litter();
}
void View::vapour(const V3& p, double n, double spread) {
  for (int i = 0; i < n; i++) {
    const double a = R() * 6.283, v = spread * std::sqrt(R());
    fx.emit(Fx3::Soft, p.x + std::sin(a) * .16, p.y + R() * .1, p.z + std::cos(a) * .16,
            {.35 + v, 1.7, .14, .95, 2.6, 0xf6f9fc, .34, 0, 1.6});
  }
}
/** what the arms do: a ladle from the bucket to the stones, or the whisk over the shoulders */
void View::bathDo(const Str& what) {
  if (what == "ladle") bath.ladle = .001;
  else if (what == "whisk") bath.whisk = .001;
  if (Actor* a = actors.count(g.me) ? actors[g.me].get() : nullptr)
    a->strike(what == "whisk" ? "hammer" : "feed", what == "whisk" ? .44 : .7);
}
void View::saunas(double dt) {
  bath.in = lrp(bath.in, bath.on ? 1 : 0, 1 - std::exp(-dt * 4));
  const Struct* mine = bath.id ? g.st->get(bath.id) : nullptr;
  if (mine) {
    const Struct& s = *mine;
    const SeatDef& q = s.d->seat;
    bath.at = q.low ? V3(g.x, g.fy + .75, g.z) : local(s, 0, q.h + .42, -.12);
    const double steam = g.bath.id == s.id ? g.bath.steam : 0, hot = g.bath.id == s.id ? g.bath.stones : 0;
    if (bath.on) {
      const V3 st = stones(s);
      if (steam > .02 && R() < dt * 34 * steam) {
        const double w = s.d->box[0] - .3, d = s.d->box[1] - .3;
        const V3 p =
            q.low ? st + V3((R() - .5) * 1.6, R() * .8, (R() - .5) * 1.6) : local(s, (R() * 2 - 1) * w, .35 + R() * 1.2, (R() * 2 - 1) * d);
        fx.emit(Fx3::Soft, p.x, p.y, p.z, {.12, .22, .35, .95, 2.8, 0xf2f6fa, .12 + .10 * steam, 0, .8});
      }
      if (hot > .45 && R() < dt * 9 * hot)
        fx.emit(Fx3::Glow, st.x + (R() - .5) * .3, st.y + .05, st.z + (R() - .5) * .3, {.08, .5, .02, .005, .8, 0xff9a40, .9, 0, .5});
      lamps.push_back({st.x, st.y + .25, st.z, 0xff7a30, 3.5 * hot * bath.in, 3.2, .12});
      const V3 lf = q.low ? V3(g.x, g.fy + 1.6, g.z) : local(s, -.5, 1.65, .55);
      lamps.push_back({lf.x, lf.y, lf.z, 0xffd0a0, (night > .15 ? 5. : 2.6) * bath.in, 4.5, .03});
      if (bath.ladle > 0) {
        bath.ladle += dt / .72;
        const double k = std::min(1., bath.ladle);
        const V3 a(g.x + std::sin(g.r) * .3, g.fy + q.h + .55, g.z + std::cos(g.r) * .3), b = st + V3(0, .34, 0);
        const V3 p = mix(a, b, smooth(0, .55, k)) + V3(0, std::sin(std::min(1., k / .55) * PI) * .22, 0);
        const double tip = smooth(.5, .7, k) * 1.7, yaw_ = std::atan2(b.x - a.x, b.z - a.z);
        if (k < .95) pools.once(A.model("sa_ladle"), M4::trs(p, mul(axis({0, 1, 0}, yaw_), axis({1, 0, 0}, -1.05 + tip)), V3(1.05)));
        if (k > .52 && k < .8 && R() < dt * 90) fx.emit(Fx3::Chip, p.x, p.y - .04, p.z, {.25, .1, .03, .015, .35, 0xbfe0f4, .9, 6});
        if (bath.ladle >= 1) bath.ladle = 0;
      }
      if (bath.whisk > 0) {
        bath.whisk += dt / .46;
        const double k = std::min(1., bath.whisk), sw = std::sin(k * PI);
        Actor* me = actors.count(g.me) ? actors[g.me].get() : nullptr;
        const V3 h = me ? me->at("handR") : V3(g.x, g.fy + 1, g.z);
        pools.once(A.model("i_birchwhisk"), M4::trs(h, mul(axis({0, 1, 0}, g.r + .4), axis({1, 0, 0}, -.6 - 1.9 * sw)), V3(.95)));
        if (k > .4 && k < .7 && R() < dt * 60)
          fx.emit(Fx3::Chip, h.x + (R() - .5) * .3, h.y + .15, h.z + (R() - .5) * .3,
                  {.7, .5, .035, .03, .9, R() < .5 ? 0x6b9a48u : 0x8fb85au, 1, 2.2});
        if (bath.whisk >= 1) bath.whisk = 0;
      }
      // breath of the room: everything a little soft with heat
    }
    if (!bath.on && bath.in < .02) bath.id = 0;
  } else if (bath.id) {
    bath.on = false;
    if (bath.in < .02) bath.id = 0;
  }
}
// ---------------------------------------------------------------- out and home
void View::hurled(const J& m) {
  const Str& k = m["k"].str();
  const double x = m["x"].num(), z = m["z"].num();
  const int id = m["id"].i();
  if (k == "hurl") {
    Flying f;
    f.by = m["p"].str();
    f.i = m["i"].str();
    const PView* p = nullptr;
    if (auto q = g.players.find(f.by); q != g.players.end()) p = &q->second;
    const bool me = f.by == g.me;
    f.s = me && g.h < (int)g.inv.size() && g.inv[g.h].i == f.i ? g.inv[g.h] : p && p->held == f.i ? untag(p->heldU) : Stack{f.i, 1};
    f.a = m["a"].num();
    f.D = m["d"].num();
    f.h0 = m["h"].num();
    f.h1 = m["h1"].num();
    f.p = V3(x + std::sin(f.a) * .5, f.h0, z + std::cos(f.a) * .5);
    flying[id] = f;
    if (me) g.gone = time;
    return;
  }
  if (k == "homeward") {
    auto i = flying.find(id);
    if (i == flying.end()) return;
    i->second.home = true;
    i->second.p = mix(i->second.p, V3(x, m["h"].num(), z), .7);
    return;
  }
  if (k == "caught") {
    auto i = flying.find(id);
    if (m["p"].str() == g.me) {
      g.gone = 0;
      shake = std::max(shake, .05);
    }
    if (Actor* a = actors.count(m["p"].str()) ? actors[m["p"].str()].get() : nullptr) {
      a->strike("feed", .24);
      const V3 h = a->at("handR");
      fx.burst(Fx3::Glow, 9, h.x, h.y, h.z, {.8, .7, .05, .01, .35, 0xffe0a0, 1, 1});
    }
    if (i != flying.end()) flying.erase(i);
    return;
  }
  if (k == "spark") {
    const J& l = m["l"];
    if (l.size() < 1) return;
    auto at = [&](const J& q) { return V3(q.at(0).num(), g.st->ground(q.at(0).num(), q.at(1).num()) + 1, q.at(1).num()); };
    const V3 a = at(l.at(0));
    arcs.push_back({a + V3(R() - .5, 7, R() - .5), a, 0, .32, (int)(R() * 1e6)});
    for (size_t i = 1; i < l.size(); i++) arcs.push_back({a, at(l.at(i)), 0, .3, (int)(R() * 1e6)});
    fx.burst(Fx3::Glow, 40, a.x, a.y, a.z, {3.4, 2.6, .07, .01, .5, 0xaee4ff, 1, 5, 1});
    fx.burst(Fx3::Soft, 7, a.x, a.y - .6, a.z, {1.4, .5, .3, 1.1, .9, 0xeaf4ff, .5, 0, 2});
    shake = std::max(shake, dist(a.x, a.z, g.x, g.z) < 20 ? .3 : 0);
    return;
  }
  if (k == "steam") {
    const Struct* s = g.st->get(id);
    const V3 p = s ? stones(*s) : V3(x, m["y"].num() + .9, z);
    vapour(p, 10 + 90 * m["n"].num(), 1.1);
    return;
  }
  if (k == "bliss") {
    const V3 p(x, g.st->ground(x, z) + 1, z);
    const bool me = m["p"].str() == g.me;
    (void)me;
    for (int i = 0; i < 40; i++) {
      const double a = i * .157;
      fx.emit(Fx3::Glow, p.x + std::sin(a) * .5, p.y - .7 + R() * .5, p.z + std::cos(a) * .5,
              {.25, 1.5, .06, .01, 1.3, i % 3 ? 0xffb060u : 0xffe6b0u, 1, 0, .6});
    }
    vapour(p, 14, .6);
    return;
  }
}
void View::flights(double dt) {
  for (auto i = flying.begin(); i != flying.end();) {
    Flying& f = i->second;
    f.t += dt;
    V3 to(g.x, g.fy + 1.25, g.z);
    if (f.by != g.me)
      if (auto q = g.players.find(f.by); q != g.players.end())
        to = V3(q->second.x, (q->second.known ? q->second.v[V_Y] : g.st->ground(q->second.x, q->second.z)) + 1.25, q->second.z);
    if (f.t > 6.5) {
      i = flying.erase(i);
      continue;
    }
    const V3 was = f.p;
    const V3 side(std::cos(f.a), 0, -std::sin(f.a));
    if (!f.home) {
      const double k0 = clamp(f.d / std::max(.5, f.D));
      f.d = std::min(f.D, f.d + 21 * dt);
      const double k = clamp(f.d / std::max(.5, f.D));
      f.p += V3(std::sin(f.a), 0, std::cos(f.a)) * (float)(21 * dt * (k < 1 ? 1 : .15));
      f.p.y = (float)std::max(lrp(f.h0, f.h1, k), g.st->ground(f.p.x, f.p.z) + .5);
      f.p += side * (float)((std::sin(k * PI) - std::sin(k0 * PI)) * .05 * f.D);
    } else {
      const V3 d = to - f.p;
      const double l = len(d);
      if (l > .3) f.p += d * (float)(std::min(1., 25 * dt / l));
    }
    const ItemDef& d = ITEM(f.i);
    const int mo = A.model(d.icon);
    f.spin += dt * (classOf(f.i) == "maul" ? 21 : 26);
    const double way = std::atan2(f.p.x - was.x, f.p.z - was.z);
    f.way += wrapPi(way - f.way) * std::min(1., dt * 14);
    if (mo >= 0) {
      const Model& M = A.models[mo];
      const V3 mid(0, (M.lo.y + M.hi.y) * .5f + .12f, 0);
      const Qt q = mul(axis({0, 1, 0}, f.way - PI / 2), axis({0, 0, 1}, -f.spin));
      showGear(pools, f.s, M4::trs(f.p, q, V3(1.12)) * M4::move(V3(0) - mid), .06);
    }
    f.trail.insert(f.trail.begin(), f.p);
    if (f.trail.size() > 9) f.trail.pop_back();
    const bool storm = d.storm > 0, raven = f.i == "ravenaxe";
    const V3 c = storm ? hexc(0x9fdcff) : raven ? hexc(0xbfe8ff) : hexc(0xffffff);
    for (size_t k = 0; k + 1 < f.trail.size(); k++)
      r.under.line(f.trail[k], f.trail[k + 1], (storm ? .11 : .07) * (1 - k / 9.), c, (storm ? .42 : .22) * (1 - k / 9.), eye);
    if (storm) {
      lamps.push_back({f.p.x, f.p.y, f.p.z, 0x8fd4ff, 9, 8, .35});
      if (R() < dt * 90) fx.emit(Fx3::Glow, f.p.x, f.p.y, f.p.z, {1.2, .6, .05, .01, .35, 0xaee4ff, 1, 1});
    } else if (R() < dt * 30) fx.emit(Fx3::Glow, f.p.x, f.p.y, f.p.z, {.3, .2, .03, .005, .3, raven ? 0x9fdcffu : 0xfff0d0u, .7, 1});
    if ((f.hum -= dt) < 0) {
      f.hum = .17;
      if (onWork) onWork("hum", f.p.x, f.p.z);
    }
    ++i;
  }
  for (size_t i = 0; i < arcs.size();) {
    Arc3& a = arcs[i];
    a.t += dt;
    if (a.t > a.T) {
      arcs.erase(arcs.begin() + (long)i);
      continue;
    }
    const double al = (1 - a.t / a.T) * (std::fmod(a.t * 34, 1) < .7 ? 1 : .35);
    Rng q((uint32_t)a.seed + (uint32_t)(a.t * 26));
    const double L = len(a.b - a.a);
    const int N = std::max(4, (int)(L * 2.6));
    V3 was = a.a;
    for (int k = 1; k <= N; k++) {
      V3 p = mix(a.a, a.b, k / (double)N);
      if (k < N) p += V3(q() - .5, q() - .5, q() - .5) * (float)std::min(.9, L * .16);
      r.under.line(was, p, .13, hexc(0x5ab4ff), .28 * al, eye);
      r.under.line(was, p, .035, hexc(0xf4fbff), .95 * al, eye);
      was = p;
    }
    lamps.push_back({a.b.x, a.b.y + .5, a.b.z, 0x9fdcff, 26 * al, 14, 0});
    i++;
  }
}
