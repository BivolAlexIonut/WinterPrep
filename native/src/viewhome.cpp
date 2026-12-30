/** What moves about the house while nobody touches it: sails, a wheel in the river, hens, smoke from the kiln, and the
 *  dog sled with everything that hangs on it. */
#include "view.h"
/** pieces that show what a bed, a rack or a log has in it. Rebuilt whenever the thing itself is told again */
void View::stocked(const Struct& s, std::vector<int>& l, const Look3& base) {
  const BuildDef& d = *s.d;
  const double a = yawOf(s), c = std::cos(a), n = std::sin(a);
  auto put = [&](const char* m, double u, double y, double f, double r, double k = 1) {
    Look3 o = base;
    o.snow = 0;
    o.p1 = o.p2 = 0;
    l.push_back(pools.add(m, s.x + u * c + f * n, s.y + y, s.z - u * n + f * c, a + r, k, o));
  };
  if (d.beds_ && !s.text.empty()) {
    const Str m = "crop_" + s.text + "_" + std::to_string(s.res >= 1 ? 2 : s.res > .45 ? 1 : 0);
    const double g = s.res >= 1 ? 1.05 : s.res > .45 ? .8 + (s.res - .45) * .5 : .75 + s.res * .6;
    if (s.t == "greenhouse") {
      for (int i = 0; i < 3; i++)
        for (int k : {-1, 1}) put(m.c_str(), k * .66, .25, .62 - .7 * i, i * PI, g * 1.02);
    } else if (s.t == "planter") put(m.c_str(), 0, .39, 0, 0, g * .86);
    else put(m.c_str(), 0, .24, 0, 0, g);
  }
  if (s.t == "feeder") {
    int k = 0;
    for (const Stack& q : s.inv)
      if (q) k += std::max(1, q.n / 6);
    for (int i = 0; i < std::min(5, k); i++) {
      const double t = i * .2;
      put("feeder_log", .02 * (i % 2), .63 + t * .72, .24 - t * .54, 0, 1);
    }
  }
  if (s.t == "mushlog" && s.n > 0) put("mush_on", 0, 0, 0, 0, 1);
  if (s.t == "compost" && s.n > 0) put("i_compost", .1, .78, .1, .5, 1.2);
  if (s.t == "sawmill")
    for (int i = 0; i < std::min(6, (s.n + 4) / 5); i++) put("i_plank", 1.0, .08 + .07 * i, .95, i * .12, 1.1);
  if (s.t == "kiln" && s.n > 0) put("i_coal", 1.05, .05, .7, .4, 1.3);
}
void View::homely(const Struct& s, double dt) {
  const double a = yawOf(s), c = std::cos(a), n = std::sin(a);
  auto at = [&](double u, double y, double f) { return V3((float)(s.x + u * c + f * n), (float)(s.y + y), (float)(s.z - u * n + f * c)); };
  auto turnZ = [&](const char* m, V3 p, double q, double k) {
    pools.once(A.model(m), M4::trs(p, mul(axis({0, 1, 0}, a), axis({0, 0, 1}, q)), V3((float)k)));
  };
  if (s.t == "windmill") {
    double& q = spins[s.id];
    q += dt * (.12 + 2.6 * g.w.wind) * std::max(1, std::min(4, g.speed));
    turnZ("mill_sails", at(0, 2.8, 1.02), q, 1);
    return;
  }
  if (s.t == "sawmill") {
    double& q = spins[s.id];
    const V3 w = at(-.9, .6, -1.2);
    const bool wet = g.world->open(w.x, w.z) || g.world->open(at(-.9, 0, -2.4).x, at(-.9, 0, -2.4).z);
    if (wet) {
      q += dt * 1.5;
      if (R() < dt * 9) fx.emit(Fx3::Soft, w.x + (R() - .5) * .8, s.y + .1, w.z + (R() - .5) * .8, {.5, 1.1, .1, .35, .6, 0xe6f2fa, .6, 3});
      if (s.wood > 0 && R() < dt * 12) {
        const V3 b = at(.22, .85, 0);
        fx.emit(Fx3::Chip, b.x, b.y, b.z, {.5, .5, .03, .02, .8, 0xd9b27c, 1, 4});
      }
    }
    turnZ("saw_wheel", w, -q, 1);
    return;
  }
  if (s.t == "henhouse" && s.wood >= 1) {
    const bool night = isNight(g.t) || g.w.kind == Sky::Blizzard;
    for (int i = 0; i < std::min(4, (int)s.wood); i++) {
      const double T = time * .16 + i * 1.7 + s.id, k = std::floor(T), u = T - k, e = smooth(0, .35, u);
      auto spot = [&](double z) {
        const double q = hash3((int)z, i, s.id) * 5.2 - 2.6, r = 1.2 + hash3((int)z, i + 9, s.id) * 1.3;
        return at(std::sin(q * .55) * r, 0, 1.0 + std::cos(q * .55) * r * .6);
      };
      const V3 p0 = spot(k), p1 = spot(k + 1), p = night ? at(-.2 + .16 * i, .43, .05) : p0 + (p1 - p0) * (float)e;
      const V3 dd = p1 - p0;
      const double yaw = night ? a + i : std::atan2(dd.x, dd.z) + (u > .4 ? std::sin(time * .7 + i) * .8 : 0),
                   peck = !night && u > .4 && std::fmod(time * .9 + i * .37, 2.4) < 1.2 ? std::fabs(std::sin(time * 6 + i)) * .55 : 0;
      const double y = night ? p.y
                             : std::max(g.st->ground(p.x, p.z), g.world->height(p.x, p.z)) +
                                   (g.st->floorAt(p.x, p.z) ? 0 : std::min(.3, g.st->drift(p.x, p.z) * .7)) +
                                   (u < .35 ? std::fabs(std::sin(time * 14)) * .025 : 0);
      pools.once(A.model("hen"), M4::trs({p.x, (float)y, p.z}, yxz(peck, yaw, 0), V3(1)));
    }
    return;
  }
  if (s.t == "goatshed" && s.wood >= 1) {
    for (int i = 0; i < std::min(2, (int)s.wood); i++) {
      const V3 p = at(-.42 + .75 * i, .05, .12 - .2 * i);
      pools.once(
          A.model("goatkid"),
          M4::trs(p, yxz(std::max(0., std::sin(time * .6 + i * 2)) * .12, a + .5 - i * 1.1 + std::sin(time * .23 + i) * .3, 0), V3(1.12f)));
    }
    return;
  }
  if (s.t == "kiln" && s.wood > 0) {
    if (R() < dt * 7)
      fx.emit(Fx3::Soft, s.x + (R() - .5) * .3, s.y + 1.2, s.z + (R() - .5) * .3, {.2, .9, .35, 2.2, 4, 0xb8bcc4, .34, 0, .5});
    for (double q : {PI, .9, -.9})
      if (R() < dt * 1.5) {
        const V3 p = at(std::sin(q) * 1.1, .2, -std::cos(q) * 1.1);
        fx.emit(Fx3::Soft, p.x, p.y, p.z, {.2, .5, .15, .7, 2, 0xc8ccd4, .3, 0, .5});
      }
    lamps.push_back({s.x, s.y + 1.3, s.z, 0xff7a30, 4, 5, .2});
    return;
  }
  if (s.t == "weathervane") {
    double& q = spins[s.id];
    const double to = g.w.windDir - PI / 2;
    q += wrapPi(to + std::sin(time * 1.3 + s.id) * .25 * (.2 + g.w.wind) - q) * std::min(1., dt * (.4 + 3 * g.w.wind));
    pools.once(A.model("vane_flag"), M4::trs({s.x, s.y, s.z}, axis({0, 1, 0}, q), V3(1)));
    return;
  }
  if (s.t == "smeltpit" || s.t == "pitkiln") {
    const double top = s.t == "smeltpit" ? .95 : .55;
    if (R() < dt * 5)
      fx.emit(Fx3::Soft, s.x + (R() - .5) * .15, s.y + top, s.z + (R() - .5) * .15,
              {.15, .9, .18, 1.3, 3, s.t == "smeltpit" ? 0xa9bfaeu : 0xb8bcc4u, .3, 0, .5});
    if (R() < dt * 4)
      fx.emit(Fx3::Glow, s.x + (R() - .5) * .2, s.y + top, s.z + (R() - .5) * .2, {.4, 1.6, .03, .02, 1.2, 0xffa050, 1, 0, .5});
    return;
  }
  if ((s.t == "cauldron" || s.t == "soappot") && (s.wood > 0 || s.n > 0) && R() < dt * 3) {
    const V3 p = at(0, s.t == "cauldron" ? .72 : .4, 0);
    fx.emit(Fx3::Soft, p.x, p.y, p.z, {.1, .5, .08, .5, 1.6, 0xeef4fa, .32, 0, .5});
  }
  if (s.t == "boiler" && s.n > 0 && R() < dt * 2.2) {
    const V3 p = at(0, 1.2, 0);
    fx.emit(Fx3::Soft, p.x, p.y, p.z, {.08, .5, .06, .35, 1.4, 0xeef4fa, .3, 0, .5});
  }
}
/** how far above the ground something on runners rides: on the snow it has not broken, not in the trench somebody trod before it */
double View::afloatOn(int id, double x, double z, double r, double dt) {
  double& e = steps["fl" + std::to_string(id)];
  double top = 0;
  if (!g.st->floorAt(x, z) && !g.st->onIce(x, z)) {
    const double sx = std::sin(r), cx = std::cos(r);
    for (double u : {-.8, -.3, .3, .8})
      for (double v : {-.38, 0., .38}) top = std::max(top, g.st->drift(x + sx * u + cx * v, z + cx * u - sx * v));
    top = std::max(0., top - .06);
  }
  e = std::fabs(e - top) > 1.5 ? top : lrp(e, top, 1 - std::exp(-dt * 7));
  return e;
}
void View::sledParts(int id, const MView& m, double x, double y, double z, double r, const Look3& o, double dt) {
  auto& l = sledUp[id];
  if (l.size() != m.up.size() || !std::equal(l.begin(), l.end(), m.up.begin(), [](const auto& a, const Str& b) { return a.first == b; })) {
    for (const auto& [u, h] : l) pools.del(h);
    l.clear();
    for (const Str& u : m.up)
      if (const Upg* U = D.upg.get(u)) l.push_back({u, pools.add(U->model + (m.k == "dogsled" ? "_dog" : ""), x, y, z, r, 1, o)});
  }
  for (const auto& [u, h] : l) {
    pools.put(h, x, y, z, r, 1, o);
    if (u != "sledlamp") continue;
    const bool dogs = m.k == "dogsled";
    const double f = dogs ? 1.44 : 1.24, s = dogs ? 0 : .3, k = night > .15 ? 1 : .35;
    const V3 v(x + std::sin(r) * f + std::cos(r) * s, y + (dogs ? 1.0 : .94), z + std::cos(r) * f - std::sin(r) * s);
    lamps.push_back({v.x, v.y + .5, v.z, 0xffbf70, 4.4 * k, 14, .05});
    (void)dt;
  }
}
/** runners, load, the line to the dogs and the dogs' own lines */
void View::sledge(int id, const MView& m, double dt) {
  const double y = g.st->ground(m.x, m.z), dr = afloatOn(id, m.x, m.z, m.r, dt);
  const PView* p = nullptr;
  if (auto i = g.players.find(m.a); i != g.players.end()) p = &i->second;
  double x = m.x, z = m.z, r = m.r;
  const bool mine = !m.a.empty() && m.a == g.me;
  if (p) {
    const double px = mine ? g.x : p->x, pz = mine ? g.z : p->z, pr = mine ? g.r : p->r;
    r = pr;
    x = px + std::sin(pr) * 1.32;
    z = pz + std::cos(pr) * 1.32;
  }
  double& tilt = steps["dst" + std::to_string(id)];
  tilt =
      lrp(tilt,
          std::atan2(
              g.st->ground(x - std::sin(r) * 1.1, z - std::cos(r) * 1.1) - g.st->ground(x + std::sin(r) * 1.1, z + std::cos(r) * 1.1), 2.2),
          1 - std::exp(-dt * 10));
  double& yy = steps["dsy" + std::to_string(id)];
  const double to = g.st->ground(x, z) + dr;
  if (std::fabs(yy - to) > 2) yy = to;
  yy = lrp(yy, to, 1 - std::exp(-dt * 14));
  (void)y;
  Look3 o;
  o.snow = p ? .1 : .4;
  o.rx = tilt;
  int& h = sled[id];
  if (!h) {
    h = pools.add("dogsled", x, yy, z, r);
    sled[-id] = pools.add("dogsled_load", 0, -50, 0);
  }
  pools.put(h, x, yy, z, r, 1, o);
  bool full = false;
  if (auto c = g.conts.find("e" + std::to_string(id)); c != g.conts.end())
    for (const Stack& s : c->second)
      if (s) full = true;
  pools.put(sled[-id], x, full && !::has(m.up, "sledcover") ? yy : -50, z, r, 1, o);
  sledParts(id, m, x, yy, z, r, o, dt);
  const Str pk = "m" + std::to_string(id);
  double &px = steps[pk + "x"], &pz = steps[pk + "z"];
  const double mv = px ? std::hypot(x - px, z - pz) : 0;
  if (mv > .004) {
    foot(pk, x, z, r, mv, "sled", false, g.st->ground(x, z));
    if (mv < 3 && mv / std::max(dt, 1e-3) > 4)
      for (int s : {-1, 1})
        if (R() < dt * 30)
          fx.emit(Fx3::Soft, x + std::cos(r) * .3 * s - std::sin(r) * .8, yy + .05, z - std::sin(r) * .3 * s - std::cos(r) * .8,
                  {.7, .8, .12, .5, .6, 0xf2f7fd, .55, 2});
  }
  px = x;
  pz = z;
  if (!p) return;
  const V3 nose((float)(x + std::sin(r) * 1.35), (float)(yy + .36), (float)(z + std::cos(r) * 1.35));
  V3 far = nose;
  std::vector<V3> necks;
  for (const auto& [i, d] : g.mobs)
    if (d.k == "dog" && d.own == m.a) {
      auto q = mobs.find(i);
      if (q == mobs.end() || !q->second || dist(d.x, d.z, x, z) > 7 || d.hitch != id) continue;
      const double ahead = (d.x - x) * std::sin(r) + (d.z - z) * std::cos(r);
      if (ahead < 1) continue;
      necks.push_back(V3((float)(d.x + std::sin(d.r) * .12), (float)(q->second->pos.y + .5), (float)(d.z + std::cos(d.r) * .12)));
    }
  for (const V3& q : necks) {
    const double l = (q.x - x) * std::sin(r) + (q.z - z) * std::cos(r);
    const V3 t((float)(x + std::sin(r) * l), (float)(yy + .42), (float)(z + std::cos(r) * l));
    if ((t.x - far.x) * std::sin(r) + (t.z - far.z) * std::cos(r) > 0) far = t;
    const V3 back = t - V3((float)(std::sin(r) * .9), 0, (float)(std::cos(r) * .9));
    r_line(back, q);
  }
  if (!necks.empty()) r_line(nose, far);
  if (mine || dist(x, z, g.x, g.z) < 40)
    if (auto o2 = actors.find(m.a); o2 != actors.end())
      for (int s : {-1, 1})
        r_line(V3((float)(x + std::cos(r) * .2 * s - std::sin(r) * 1.15), (float)(yy + 1.0),
                  (float)(z - std::sin(r) * .2 * s - std::cos(r) * 1.15)),
               o2->second->at(s > 0 ? "handL" : "handR"));
}
void View::r_line(V3 a, V3 b) { r.under.line(a, b, .028, hexc(0x8a4a32), 1, eye); }
// ---------------------------------------------------------------- foundations
/** the stone walls beneath one square of floor, told piece by piece */
void View::under(double fx_, double fz, double fy, const std::function<void(const char*, double, double, double, double)>& put) const {
  const WorldState& st = *g.st;
  const World& w = *g.world;
  constexpr double H = .3;
  static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
  const int cx = cellOf(fx_), cz = cellOf(fz);
  for (int e = 0; e < 4; e++) {
    auto i = st.floors.find(ck(cx + DX[e], cz + DZ[e]));
    const Struct* n = i == st.floors.end() ? nullptr : i->second;
    double low = 1e9;
    if (n) {
      if (n->y > fy - .06) continue;
      low = n->y + FLOOR_TOP;
    } else
      for (int q = -2; q <= 2; q++)
        for (double out : {.98, 1.2}) low = std::min(low, w.height(fx_ + DX[e] * out + DZ[e] * q * .5, fz + DZ[e] * out + DX[e] * q * .5));
    const double gap = fy + .02 - low;
    if (gap < .05) continue;
    const int rows = std::min(15, iceil((gap + (n ? 0 : .12)) / H));
    const double yaw = DZ[e] > 0 ? 0 : DZ[e] < 0 ? PI : DX[e] > 0 ? PI / 2 : -PI / 2;
    for (int k = 0; k < rows; k++)
      put((k + e) % 2 ? "found_row2" : "found_row", fx_ + DX[e] * .92, fy + .02 - (k + 1) * H, fz + DZ[e] * .92, yaw);
  }
}
/** courses of stone from the underside of a floor down into the ground, steps before a door, stones under what stands on a slope */
void View::footing(const Struct& s, std::vector<int>& l, const Look3& base) {
  WorldState& st = *g.st;
  const World& w = *g.world;
  const BuildDef& d = *s.d;
  if (s.l || s.ever) return;
  Look3 o = base;
  o.snow = 0;
  o.p1 = o.p2 = 0;
  o.fade = false;
  auto put = [&](const char* m, double x, double y, double z, double r, double k = 1) { l.push_back(pools.add(m, x, y, z, r, k, o)); };
  if (d.kind == Kind::Cell && s.t != "roof")
    return under(s.x, s.z, s.y, [&](const char* m, double x, double y, double z, double r) { put(m, x, y, z, r); });
  if (s.t == "wall_door" || s.t == "wall_arch" || s.t == "steps") {
    for (const Stoop& q : st.stoops())
      if (q.id == s.id) {
        const double yaw = std::atan2(q.nx, q.nz);
        for (int i = 0; i < q.n; i++) {
          const double u = (i + .5) * RUN, x = q.x + q.nx * u, z = q.z + q.nz * u, y = q.top - (i + 1) * q.lift;
          put("stoop_tread", x, y, z, yaw);
          const double low = std::min({w.height(x, z), w.height(x + q.nz * .6, z - q.nx * .6), w.height(x - q.nz * .6, z + q.nx * .6)});
          const int rows = std::min(16, iceil((y - low + .1) / .3));
          for (int k = 0; k < rows; k++) put("stoop_fill", x, y - (k + 1) * .3, z, yaw + ((k + i) % 2 ? PI : 0));
        }
        if (q.n >= 5)
          for (int sd : {-1, 1})
            for (int i = 1; i < q.n; i += 3) {
              const double u = (i + .5) * RUN;
              put("stoop_post", q.x + q.nx * u + q.nz * .7 * sd, q.top - (i + 1) * q.lift + .18, q.z + q.nz * u - q.nx * .7 * sd, yaw);
            }
      }
    return;
  }
  if (d.kind == Kind::Free && d.hasBox && std::min(d.box[0], d.box[1]) > .28 && !st.floorAt(s.x, s.z) && d.cat != "Camp" && !d.hidden) {
    const double c = std::cos(s.r), n = std::sin(s.r);
    const int a = std::max(1, (int)std::round(d.box[0] * 2 / .5)), b = std::max(1, (int)std::round(d.box[1] * 2 / .5));
    for (int i = 0; i <= a; i++)
      for (int j = 0; j <= b; j++) {
        if (i && j && i < a && j < b) continue;
        const double u = -d.box[0] + d.box[0] * 2 * i / a, v = -d.box[1] + d.box[1] * 2 * j / b, x = s.x + u * c + v * n,
                     z = s.z - u * n + v * c, gap = s.y - w.height(x, z);
        if (gap < .07) continue;
        for (int k = 0; k < std::min(6, iceil((gap + .05) / .26)); k++) put("found_pile", x, s.y - (k + 1) * .26, z, i * 1.7 + j * 2.3 + k);
      }
  }
}
/** a floor gained or lost a neighbour: the walls beneath it and the steps before its doors are laid anew */
void View::reface(double x, double z, int but) {
  std::vector<int> l;
  g.st->structsNear(x, z, 2.4, [&](const Struct& s) {
    if (s.id != but && !s.l && ((s.d->kind == Kind::Cell && s.t != "roof") || s.t == "wall_door" || s.t == "wall_arch" || s.t == "steps"))
      l.push_back(s.id);
  });
  for (int id : l)
    if (const Struct* s = g.st->get(id); s && sv.count(id)) structure(*s);
}
// ---------------------------------------------------------------- a page of the book
GLuint View::show(const Str& key, const Stack& gear, const Str& part, double dt, double turn, double tilt, const Str& act, int px) {
  Stage& S = stage;
  const Str id = key.substr(2);
  const char kind = key[0];
  if (!S.p) S.p = std::make_unique<Pools>();
  if (S.key != key) {
    S.key = key;
    S.a.reset();
    if (S.id) S.p->del(S.id);
    S.id = 0;
    S.t = 0;
    S.mid = V3(0);
    S.rad = 0;
    if (kind == 'm') {
      const MobDef& d = MOB(id);
      const Str npc = id == "gjenganger" ? "npc_draug" : "";
      const Str rg = !npc.empty() ? Str("human") : d.rig.empty() ? id : d.rig;
      if (A.hasRig(rg)) {
        S.a = std::make_unique<Actor>(rg, npc);
        if (!d.tint.empty()) S.a->tint = hexc(d.tint) * (id == "ghostwolf" ? 5.f : 1.25f);
        S.a->scale = d.size;
        S.a->layers = 9;
        S.a->update(0);
        V3 lo(1e9f, 1e9f, 1e9f), hi = lo * -1.f;
        const M4 W = S.a->world();
        for (const M4& n : S.a->node) {
          const M4 q = W * n;
          const V3 v(q.m[12], q.m[13], q.m[14]);
          lo = {std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z)};
          hi = {std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z)};
        }
        lo.y = std::min(lo.y, 0.f);
        S.mid = (lo + hi) * .5f;
        S.rad = len(hi - lo) * .5 * 1.16 + .03;
        S.mid.y += (float)(S.rad * .17);
      }
    } else {
      const Str m = kind == 'i' ? ITEM(id).icon : BUILD(id).icon.empty() ? id : BUILD(id).icon;
      const int n = A.model(m);
      if (n >= 0) {
        const Model& M = A.models[n];
        S.mid = (M.lo + M.hi) * .5f;
        S.rad = len(M.hi - M.lo) * .5;
        if (kind == 'b') {
          Look3 o;
          o.snow = 0;
          S.id = S.p->add(m, 0, 0, 0, 0, 1, o);
        }
      }
    }
  }
  if (S.rad <= 0) return 0;
  if (kind == 'i') {
    const Model& M = A.models[A.model(ITEM(id).icon)];
    const V3 z = M.hi - M.lo;
    if (z.y < std::max(z.x, z.z) * .34) tilt = std::min(1.35, tilt + .6);
  }
  S.t += dt;
  S.p->clearOnce();
  std::vector<Actor*> l;
  V3 mid = S.mid;
  if (kind == 'i') {
    const Model& M = A.models[A.model(ITEM(id).icon)];
    const V3 z = M.hi - M.lo;
    const Qt q = z.y > std::max(z.x, z.z) * 2.6 ? axis({0, 0, 1}, -.62) : Qt{};
    showGear(*S.p, gear, M4::trs(V3(0), q, V3(1)) * M4::trs(mid * -1.f, {}, V3(1)), 0, 0, part, .5 + .5 * std::sin(S.t * 5), false);
    mid = V3(0);
  }
  if (S.a) {
    Actor& a = *S.a;
    const double v = act == "walk" || act == "run" || act == "trot"
                         ? std::max(.3, A.gait(a.kind, act.c_str()) > 0 ? A.gait(a.kind, act.c_str())
                                        : act == "walk"                 ? MOB(id).walk
                                                                        : MOB(id).run) *
                               a.scale
                         : 0;
    a.pace(v * dt, dt);
    a.moved(0, v, dt);
    a.play(act.empty() ? Str("idle") : act, .25, 1, (act == "attack" || act == "roar" || act == "howl") && std::fmod(S.t, 2.6) < dt);
    a.lookAt(std::sin(S.t * .7) * .25, 0);
    a.update(dt);
    a.submit(*S.p);
    a.layers = 9;
    l.push_back(&a);
  }
  FrameData f;
  const double fov = .46, D_ = S.rad / std::sin(fov / 2) * 1.02;
  const V3 back(std::sin(turn) * std::cos(tilt), std::sin(tilt), std::cos(turn) * std::cos(tilt));
  const V3 eye = mid + back * (float)D_;
  const M4 V = M4::look(eye, mid);
  f.vp = M4::persp(fov, 1, std::max(.02, D_ - S.rad * 1.6), D_ + S.rad * 1.6) * V;
  f.shadow = M4();
  for (float& q : f.shadow.m) q = 0;
  f.shadow.m[12] = 10;
  f.shadow.m[15] = 1;
  const V3 right(V.m[0], V.m[4], V.m[8]), up(V.m[1], V.m[5], V.m[9]);
  f.eye = V4(eye, S.t);
  f.fwd = V4(back * -1.f, 0);
  f.right = V4(right, 0);
  f.up = V4(up, 0);
  f.focus = V4(V3(0), 0);
  f.sunDir = V4(norm(right * -.55f + up * .8f + back * .62f), 0);
  f.sunLight = V4(V3(1, .95, .86) * 2.5f, 0);
  f.sky = V4(V3(.78, .86, 1) * 1.7f, 0);
  f.gnd = V4(V3(.95, .82, .66) * 1.25f, 0);
  f.fog = V4(V3(0), 0);
  f.wind = {0, 1, 0, 1.3};
  f.misc = {.9, .5, 0, 0};
  f.more = V4(0, .02, 0, 0);
  f.mist = V4(0, -99, 0, 0);
  for (int i = 0; i < LAMPS; i++) {
    f.lampAt[i] = {};
    f.lampCol[i] = {};
  }
  auto lamp = [&](int i, V3 at, V3 c, double k) {
    const double d = std::max(.85, (double)len(at - mid));
    f.lampAt[i] = V4(at, d * 6);
    f.lampCol[i] = V4(c * (float)(k * std::pow(d, 1.7)), 0);
  };
  if (q.lights > 1) {
    lamp(0, mid + (right * 1.5f - back * 1.3f + up * 1.1f) * (float)S.rad, V3(1, .72, .42), 3.2);
    lamp(1, mid + (right * -1.6f - back * 1.2f + up * .2f) * (float)S.rad, V3(.5, .72, 1), 2.0);
  }
  return r.stand(*S.p, l, f, px);
}
