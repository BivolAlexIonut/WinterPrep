#include "view.h"
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
static double pickN(const Str& k, std::initializer_list<std::pair<const char*, double>> l, double d) {
  for (const auto& q : l)
    if (k == q.first) return q.second;
  return d;
}
struct Stops {
  std::vector<std::pair<double, V3>> s;
  Stops(std::initializer_list<std::pair<double, uint32_t>> l) {
    for (const auto& q : l) s.push_back({q.first, hexc(q.second)});
  }
  V3 operator()(double v) const {
    if (v <= s[0].first) return s[0].second;
    for (size_t i = 1; i < s.size(); i++)
      if (v <= s[i].first) return mix(s[i - 1].second, s[i].second, (v - s[i - 1].first) / (s[i].first - s[i - 1].first));
    return s.back().second;
  }
};
static const Stops SUNC{{-4, 0xff7a5a}, {0, 0xff9468}, {3, 0xffbf8a}, {8, 0xffe2bd}, {14, 0xfff1dc}},
    SKYC{{-18, 0x1a2b52}, {-11, 0x27407a}, {-6, 0x4f74b8}, {-1, 0x9a9fd0}, {4, 0xa9c3ea}, {10, 0xbcd6f5}},
    GNDC{{-18, 0x141f38}, {-9, 0x2c4168}, {-2, 0x7a7ba0}, {4, 0xb9bfd2}, {10, 0xccd6e6}},
    FOGC{{-18, 0x0d1830}, {-11, 0x1c3059}, {-6, 0x4468a0}, {-1, 0xb098b0}, {3, 0xd9b9ad}, {8, 0xc4d6ea}};
View::View(Game& g, Renderer& r) : g(g), q(r.q), r(r), fx(r.q.flakes, r.q.gpu) {}
void View::init() {
  phys.enter(g.world.get(), g.st.get());
  r.ghost.on = false;
  terrain = std::make_unique<Terrain>(*g.world, *g.st, q.hipoly && Str(q.id) == "ultra" ? .25 : q.ao || q.rich ? .5 : 1);
  for (const Poi& p : g.world->pois)
    if (!p.model.empty()) {
      Look3 o;
      o.fade = true;
      o.snow = p.id == "lavvu" ? .22 : p.id == "spring" ? .4 : 1;
      pools.add(p.model, p.x, p.y + (p.id == "rorbu" ? .3 : p.id == "ship" ? .1 : 0), p.z, p.rot, 1, o);
    }
  for (const auto& [id, s] : g.st->structs) structure(*s);
  for (const auto& [id, i] : g.st->items) item(id);
  g.ears.push_back([this](const J& m) { hear(m); });
  focus = {g.x, g.y, g.z};
  terrain->update(g.x, g.z, true);
  tracks.center(g.x, g.z);
}
void View::resize(int w, int h, double density) {
  W = std::max(1, w);
  H = std::max(1, h);
  dens = density;
  const double k = std::min(1., q.px / std::max(1., density)) * scale;
  r.resize(W, H, k);
  fov = (W < H ? 50 : 36) * PI / 180;
}

// ---------------------------------------------------------------- keeping up with the world
void View::hear(const J& m) {
  const Str& k = m["m"].str();
  if (k == "st") {
    const int id = m["s"]["id"].i();
    if (const Struct* s = g.st->get(id)) {
      structure(*s);
      if (s->d->kind == Kind::Cell || s->d->kind == Kind::Edge) {
        drifts.hurry();
        reface(s->x, s->z, id);
      }
      if (s->d->kind == Kind::Cell && !g.old) {
        terrain->touch(s->x, s->z);
        for (int i = 0; i < 6; i++) fx.emit(Fx3::Soft, s->x, s->y + .2, s->z, {1.4, .5, .3, 1, 1, 0xe8f0fa, .4});
      }
    }
  } else if (k == "sx") {
    unstruct(m["id"].i());
    drifts.hurry();
    if (g.old && (g.old->d->kind == Kind::Cell || g.old->d->kind == Kind::Edge)) reface(g.old->x, g.old->z, 0);
    if (g.old && g.old->d->kind == Kind::Cell) terrain->touch(g.old->x, g.old->z);
  } else if (k == "it") {
    if (!g.oldItem) item(m["g"]["id"].i(), true);
  } else if (k == "ix") forget(m["id"].i());
  else if (k == "im") {
    auto i = items.find(m["id"].i());
    auto q = g.st->items.find(m["id"].i());
    if (i != items.end() && q != g.st->items.end()) {
      Thing t;
      if (!i->second.body) item(q->first);
      else if (g.link && g.link->role == Link::Joined && phys.get(i->second.body, t) &&
               dist(t.at.m[12], t.at.m[14], q->second.x, q->second.z) > .7)
        phys.shift(i->second.body,
                   {q->second.x, (q->second.high ? q->second.y : g.st->ground(q->second.x, q->second.z)) + .25, q->second.z});
    }
  } else if (k == "node") node(m["id"].i());
  else if (k == "fall") {
    const Node& n = g.world->nodes[m["id"].i()];
    if (dist(n.x, n.z, g.x, g.z) < 80) {
      Look3 o;
      o.fade = true;
      Fall f{pools.add(nodeModel(n), n.x, n.y, n.z, n.r, n.s, o), n.id, m["a"].num(), 0};
      if (dist(n.x, n.z, g.x, g.z) < 34) f.body = phys.fell(A.model(nodeModel(n)), {n.x, n.y, n.z}, n.r, n.s, f.a);
      falls.push_back(f);
    }
  } else if (k == "fx") {
    effect(m);
    bossFx(m);
    hurled(m);
  } else if (k == "spoor") {
    Spoor q;
    q.k = m["k"].str();
    q.n = std::max(1, m["n"].i());
    q.t = 0;
    for (const J& p : m["p"].items()) q.p.push_back({p.at(0).num(), p.at(1).num()});
    if (spoors.size() > 9) spoors.erase(spoors.begin());
    spoors.push_back(q);
  } else if (k == "tele" || k == "bolt" || k == "boltx" || k == "zone" || k == "wave" || k == "breath" || k == "pose" || k == "boss")
    bossHear(m);
  else if (k == "ping") pings.push_back({m["x"].num(), m["z"].num(), 0});
}
/** 0 full crown, 1 light crown, 2 light crown too far out to throw a shadow you can see */
int View::far(const Node& n, int was) const {
  const double d = dist(n.x, n.z, g.x, g.z), z = clamp(zoomT / 23, .6, 1.5), a = 15 * z + (was > 0 ? -1.5 : 1.5),
               b = clamp(zoomT * 1.12, 15, 40) * 1.25 + 6 + (was > 1 ? -1.5 : 1.5);
  return d < a ? 0 : d < b ? 1 : 2;
}
int View::lodOf(const Node& n) {
  auto i = lods.find(n.id);
  const int l = far(n, i == lods.end() ? 0 : i->second);
  return lods[n.id] = l;
}
void View::node(int id) {
  const Node& n = g.world->nodes[id];
  const NodeDef& d = *n.d;
  if (auto i = nodes.find(id); i != nodes.end()) {
    pools.del(i->second);
    nodes.erase(i);
  }
  if (!inReach(n)) return;
  const bool gone = g.st->gone(id);
  const Str& k = n.name();
  Str m = nodeModel(n);
  if (gone) {
    if (d.tree) m = "stump";
    else if (k == "lingon" || k == "cloud") m += "_e";
    else return;
    if (g.st->floorAt(n.x, n.z)) return;
  }
  const bool small = !d.block && k != "juniper" && k != "sapling";
  Look3 o;
  o.snow = m == "stump"                                                                                                                ? .3
           : in(k, {"iron", "coal", "copper", "tinstone", "silverlead", "soapstone", "garnetrock", "quartz", "flintrock", "claybank"}) ? .42
           : small ? .55
                   : 1; /* ore shows through: the wind keeps such rock half bare */
  o.sway = gone ? 0 : d.tree ? 1 : in(k, {"reeds", "sapling", "juniper"}) ? 5 : 0;
  o.fade = d.tree && !gone;
  o.floats = small && !gone;
  o.lod = lodOf(n);
  nodes[id] = pools.add(m, n.x, n.y - (d.tree ? .06 : .02), n.z, n.r, n.s, o);
}
/** the ground the camera can see, in camera-aligned metres around the player */
void View::reach() {
  const double z = zoomT, p = pitch, h = std::sin(p) * z + 1, b = std::cos(p) * z, a = fov / 2, th = std::tan(a) * W / H,
               fa = std::min(q.range, h / std::tan(std::max(.12, p - a)) - b);
  vr.f = fa;
  vr.n = h / std::tan(p + a) - b;
  vr.w1 = std::hypot(h, fa + b) * th;
  vr.w0 = std::hypot(h, vr.n + b) * th;
  vr.sx = std::sin(yawT);
  vr.cx = std::cos(yawT);
  vr.lx = sunDir.x * 11;
  vr.lz = sunDir.z * 11;
}
bool View::seen(double x, double z, double m) const {
  const double dx = x - g.x, dz = z - g.z, f = -(dx * vr.sx + dz * vr.cx), e = std::fabs(dx * vr.cx - dz * vr.sx),
               k = clamp((f - vr.n) / (vr.f - vr.n));
  return f > vr.n - m && f < vr.f + m && e < lrp(vr.w0, vr.w1, k) + m;
}
bool View::inReach(const Node& n) const {
  const bool big = n.d->tree;
  return seen(n.x, n.z, big ? 7 : 2.5) || (big && seen(n.x - vr.lx, n.z - vr.lz, 3));
}
void View::refreshNodes() {
  nx = g.x;
  nz = g.z;
  ry = yawT;
  rz = zoomT;
  reach();
  if (q.clutter) litter();
  std::unordered_map<int, char> want;
  std::vector<int> l;
  g.world->near(g.x, g.z, q.range, [&](const Node& n) {
    if (inReach(n)) {
      want[n.id] = 1;
      l.push_back(n.id);
    }
  });
  for (auto i = nodes.begin(); i != nodes.end();)
    if (!want.count(i->first)) {
      pools.del(i->second);
      lods.erase(i->first);
      i = nodes.erase(i);
    } else ++i;
  for (int id : l) {
    auto k = lods.find(id);
    if (!nodes.count(id) || k == lods.end() || k->second != far(g.world->nodes[id], k->second)) node(id);
  }
}
/** how a thing lies on the ground when nothing has touched it */
static void lying(const Ground& i, Str& m, Qt& q, double& s, double& up) {
  const ItemDef& d = ITEM(i.i);
  const bool log = i.i == "log";
  double rx = 0;
  if (!d.tool.empty()) rx = 1.45;
  else if (d.mul) rx = 2.4;
  else if (d.guard) rx = -1.4;
  m = log ? Str("log") : d.icon;
  q = yxz(rx, i.id * 1.7, 0);
  s = log ? 1 : !d.tool.empty() ? .9 : .8;
  up = d.mul && i.i != "snowball" ? .3 : 0;
}
void View::forget(int id) {
  auto h = items.find(id);
  if (h == items.end()) return;
  pools.del(h->second.h);
  if (h->second.body) phys.remove(h->second.body);
  items.erase(h);
}
void View::item(int id, bool fresh) {
  forget(id);
  auto q2 = g.st->items.find(id);
  if (q2 == g.st->items.end()) return;
  const Ground& i = q2->second;
  const double y = i.high ? i.y : g.st->ground(i.x, i.z);
  if (i.high && g.st->level(i.x, i.z, y) > vl) return;
  Str m;
  Qt q;
  double s, up;
  lying(i, m, q, s, up);
  Look3 o;
  o.snow = .35;
  o.floats = !i.high;
  Lying L;
  L.h = pools.add(m, i.x, y + up, i.z, 0, s, o);
  V3 at(i.x, y + up, i.z);
  const Str cl = ITEM(i.i).tool;
  const bool dart = ITEM(i.i).mul && i.i != "snowball";
  if ((dart || cl == "throw" || i.i == "harpoon") && time - stick.t < .4 && dist(i.x, i.z, stick.x, stick.z) < 1.5) {
    L.stuck = true;
    q = mul(axis({0, 1, 0}, stick.a), axis({1, 0, 0}, PI / 2 + .62));
    at.y += dart ? .02 : .1;
  } else if (fresh && dist(i.x, i.z, g.x, g.z) < 26 && phys.on()) {
    V3 v((R() - .5) * 1.6, 2.1 + R(), (R() - .5) * 1.6), sp((R() - .5) * 7, (R() - .5) * 5, (R() - .5) * 7);
    double h = .5;
    if (time - crash.t < .5 && dist(i.x, i.z, crash.x, crash.z) < 9) {
      h = i.i == "log" ? .42 : .9;
      const double sd = R() < .5 ? -1 : 1, k = .5 + R() * 1.1;
      v = V3(std::cos(crash.a) * sd * k, .7 + R() * .6, -std::sin(crash.a) * sd * k);
      if (i.i == "log") {
        q = axis({0, 1, 0}, crash.a + PI / 2 + (R() - .5) * .35);
        sp = V3(std::sin(crash.a), 0, std::cos(crash.a)) * (float)(-sd * k * 5);
      }
    } else if (auto p = g.players.find(i.by); p != g.players.end()) {
      const bool me = i.by == g.me;
      const double px = me ? g.x : p->second.x, pz = me ? g.z : p->second.z, r0 = me ? g.r : p->second.r;
      at = V3(px + std::sin(r0) * .55, y + .75, pz + std::cos(r0) * .55);
      h = 0;
      v = V3(std::sin(r0) * 2, 1.1, std::cos(r0) * 2);
      sp = sp * .5f;
    }
    at.y += h;
    L.body = phys.drop(A.model(m), at, q, s, v, sp, std::max(.3, ITEM(i.i).kg * std::min(3, i.n)));
    L.still = false;
  }
  pools.matrix(L.h, M4::trs(at, q, V3(s)), {o.snow, 0, 0, 0});
  items[id] = L;
}
/** loose things near you are solid; what rolls away is reported to the camp */
void View::tend(double dt) {
  if (!phys.on()) return;
  const bool chief = g.link && g.link->role != Link::Joined;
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
      } else if (L.body && d > 24) {
        phys.remove(L.body);
        L.body = 0;
      }
    }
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
    pools.matrix(L.h, t.at, {.35, 0, 0, 0});
    if (chief && time - L.told > (t.moving ? .4 : .05) && dist(p.x, p.z, i.x, i.z) > .2) {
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
void View::unstruct(int id) {
  leaves.erase(id);
  auto i = sv.find(id);
  if (i == sv.end()) return;
  for (int h : i->second) pools.del(h);
  sv.erase(i);
}
void View::structure(const Struct& s) {
  if (lit == s.id) lit = 0;
  unstruct(s.id);
  const int L = s.l;
  if (s.t == "roof" || L > vl) return;
  WorldState& st = *g.st;
  const BuildDef& d = *s.d;
  std::vector<int> l;
  const double a = yawOf(s), c = std::cos(a), n = std::sin(a);
  const bool low0 = cut.count(s.id), under = d.kind == Kind::Wall || st.roofAt(s.x, s.z, s.y + .1);
  static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
  const double sn = d.kind == Kind::Edge                                                                                               ? .32
                    : under || (d.hasFire && (s.lit || s.emb > 0)) || in(s.t, {"forge", "smeltpit", "pitkiln", "cauldron", "soappot"}) ? 0
                                                                                                                                       : 1;
  if (d.kind == Kind::Cell) roofed[s.id] = under;
  Look3 base;
  base.snow = d.cat == "Camp" || s.t == "lifeboat" ? sn * .3 : s.t == "tracks" || s.t == "fallenstar" ? 0 : s.t == "whale" ? sn * .25 : sn;
  base.p1 = s.c;
  base.p2 = s.c2;
  base.fade = L > 0 && vl == 9;
  if (s.t == "icebreak" || s.t == "icehole" || s.t == "greenhouse" || s.t == "coldframe" || s.t == "kiln" || s.t == "well") base.snow = 0;
  if (in(s.t, {"crate", "backpack", "gift", "page", "snare", "beartrap", "trailflag", "fallenstar"})) base.floats = true;
  if (s.t == "steps") {
    footing(s, l, base);
    if (l.empty()) l.push_back(pools.add("stoop_tread", s.x, s.y - .16, s.z, a, 1, base));
    sv[s.id] = std::move(l);
    return;
  }
  auto put = [&](const Str& m, double x, double y, double z, double r, double k, const Look3& o) {
    l.push_back(pools.add(m, x, y, z, r, k, o));
  };
  auto add = [&](const Str& m) { put(m, s.x, s.y, s.z, a, 1, base); };
  auto at = [&](double u, double f) { return Vec2d{s.x + u * c + f * n, s.z - u * n + f * c}; };
  if (d.kind == Kind::Edge) {
    const double o = s.open ? 1.75 : 0;
    const bool low = low0 && holds(s.t);
    const Str v = s.t == "wall_door" || s.t == "wall_arch" ? "_d" : s.t == "wall_window" ? "_w" : "";
    Look3 sh = base;
    if (s.t == "wall_door") {
      add(low ? "wall_door_cut" : "wall_door");
      if (low) sh.sy = .28;
      const Vec2d p = at(-.45, 0);
      double& now = swingD.try_emplace(s.id, std::pair{o, 0.}).first->second.first;
      put("door", p.x, s.y, p.z, a + now, 1, sh);
      leaves[s.id] = {l.back(), p.x, s.y, p.z, a, s.id, sh};
    } else if (s.t == "gate") {
      add("gate");
      const Vec2d p = at(-.77, 0);
      double& now = swingD.try_emplace(s.id, std::pair{o, 0.}).first->second.first;
      put("gate_leaf", p.x, s.y, p.z, a + now, 1, base);
      leaves[s.id] = {l.back(), p.x, s.y, p.z, a, s.id, base};
    } else if (s.t == "wall_arch") {
      if (low) sh.sy = .27;
      put("wall_arch", s.x, s.y, s.z, a, 1, sh);
    } else add(low ? s.t == "wall_stone" ? Str("wall_stone_cut") : s.t == "wall_glass" ? Str("wall_glass_cut") : Str("wall_cut") : s.t);
    if (!s.up.empty()) {
      const int cx = s.r ? (int)m::round(s.x / 2) : cellOf(s.x), cz = s.r ? cellOf(s.z) : (int)m::round(s.z / 2);
      auto here = [&](int x, int z) { return st.floors.count(ck(x, z, L)) || st.open(x, z, L); };
      const bool P1 = here(cx, cz), P2 = here(cx - (s.r ? 1 : 0), cz - (s.r ? 0 : 1));
      for (int k = 0; k < 2; k++) {
        const double t = k ? PI : 0;
        const bool mine = k ? P2 : P1;
        for (const Str& u : s.up) {
          const Upg& U = D.upg[u];
          if (U.model.empty()) continue;
          const bool both = P1 == P2, inner = U.slot == "inside";
          if (u != "mossed" && !both && inner != mine) continue;
          if (U.slot == "foot" && (low || mine)) continue;
          const double e = s.t == "wall_stone" ? .035 : 0;
          Look3 q2 = base;
          if (low) q2.sy = .26;
          put(U.model + (U.slot == "foot" ? "" : v), s.x + std::sin(a + t) * e, s.y, s.z + std::cos(a + t) * e, a + t, 1, q2);
        }
      }
    }
  } else if (d.kind == Kind::Wall) {
    if (!low0) add(s.t);
  } else if (s.t == "stairs") {
    add("stairs");
    if (L + 1 <= vl) {
      const int cx = cellOf(s.x), cz = cellOf(s.z);
      static const int TOP[4] = {2, 1, 0, 3};
      for (int e = 0; e < 4; e++)
        if (e != TOP[(int)s.r & 3] && !st.side(cx, cz, e, L + 1) && st.floors.count(ck(cx + DX[e], cz + DZ[e], L + 1)))
          put("railing", s.x + DX[e], s.y + STOREY, s.z + DZ[e], e % 2 * PI / 2, 1, base);
    }
  } else if (s.t == "snowcave") {
    Look3 o = base;
    o.fade = true;
    o.snow = 1;
    put(s.t, s.x, s.y, s.z, a, 1, o);
  } else if (s.t == "bigtent") {
    const bool in0 = inTent == s.id;
    Look3 o = base;
    o.fade = !in0;
    put(in0 ? "bigtent_open" : "bigtent", s.x, s.y, s.z, a, 1, o);
  } else if (s.t == "beartrap") add(s.full ? "beartrap" : "beartrap_shut");
  else if (s.t == "whale") put(s.n > 9 ? "whale" : s.n > 4 ? "whale_cut" : "whale_bones", s.x, s.y, s.z, a, 1, base);
  else if (s.t == "flarefire") {
  } else if (s.t == "page") put("i_page", s.x, s.y + .03, s.z, a, 1, base);
  else if (s.t == "crate") add(s.empty() ? "crate_open" : "crate");
  else if (s.t == "snare") add(s.full ? "snare_full" : "snare");
  else if (s.t == "fishtrap") add(s.n > 0 ? "fishtrap_full" : "fishtrap");
  else if (s.t == "varde") {
    add("varde");
    if (s.wood) put("varde_wood", s.x, s.y, s.z, 0, .55 + s.wood * .056, base);
  } else if (s.t == "dryingrack") {
    add(s.t);
    for (size_t i = 0; i < s.h.size(); i++) {
      const Vec2d p = at(-.84 + i * .24, 0);
      put(s.h[i].i == "fish" ? "dry_fish" : "dry_meat", p.x, s.y + 1.7, p.z, a + PI / 2, 1.15, base);
    }
    if (s.has("smoker")) add("up_rackroof");
  } else {
    Look3 o = base;
    if (!starts(s.t, "rug"))
      o.fade = d.ceiling || s.d->as == "hearth" || s.d->as == "stove" || s.d->as == "kakkel" || s.d->as == "saunastove" || s.t == "forge";
    static const std::unordered_map<Str, std::pair<double, double>> HINGE{
        {"chest", {.46, .29}}, {"seachest", {.47, .3}}, {"ironchest", {.55, .35}}, {"dragonchest", {.52, .31}}};
    if (auto hg = HINGE.find(s.t); hg != HINGE.end() && A.model(s.t + "_b") >= 0) {
      put(s.t + "_b", s.x, s.y, s.z, a, 1, o);
      const Vec2d p = at(0, -hg->second.second);
      auto was = lids.find(s.id);
      Lid q{0, p.x, s.y + hg->second.first, p.z, a, was == lids.end() ? 0 : was->second.now, 0, o};
      Look3 o3 = o;
      o3.rx = -q.now;
      put(s.t + "_l", q.x, q.y, q.z, a, 1, o3);
      q.h = l.back();
      lids[s.id] = q;
    } else {
      put(s.t == "weathervane" ? Str("vane_post") : s.t, s.x, s.y, s.z, a, 1, o);
      if (d.seat.sauna && !(bath.on && bath.id == s.id) && A.model(s.t + "_lid") >= 0) put(s.t + "_lid", s.x, s.y, s.z, a, 1, o);
    }
    for (const Str& u : s.up) {
      const Str& m = D.upg[u].model;
      if (m.empty()) continue;
      if (u == "rockers") {
        for (const Vec2d& p0 : d.seat.at) {
          const Vec2d p = at(p0.x, p0.z);
          put(m, p.x, s.y + d.seat.h, p.z, a, 1, base);
        }
      } else if (u == "kettle" && s.d->as == "campfire") add("up_tripod");
      else {
        Look3 o2 = base;
        o2.fade = s.d->as == "hearth";
        put(m, s.x, s.y, s.z, a, 1, o2);
      }
    }
    if (s.d->as == "hearth" || s.d->as == "stove" || s.d->as == "kakkel" || s.d->as == "saunastove") {
      const int cx = cellOf(s.x), cz = cellOf(s.z);
      Look3 o2 = base;
      o2.fade = true;
      for (int i = 1; L + i < STOREYS && st.floors.count(ck(cx, cz, L + i)); i++)
        if (L + i <= vl) put(s.d->as == "hearth" ? "chimney" : "pipe", s.x, s.y + 1.75 + STOREY * i, s.z, a, 1, o2);
    }
    if (s.t == "toolrack")
      for (int i = 0; i < 12 && i < (int)s.inv.size(); i++) {
        if (!s.inv[i]) continue;
        const ItemDef& k = ITEM(s.inv[i].i);
        const Vec2d p = at(-.55 + .22 * (i % 6), i > 5 ? .24 : .12);
        Look3 o2 = base;
        if (!k.guard && k.tool != "spear" && k.tool != "bow") o2.rz = PI;
        put(k.icon, p.x, s.y + (k.guard ? 1.1 : k.tool == "spear" ? .82 : 1.4), p.z, a, k.guard ? .7 : .82, o2);
      }
    stocked(s, l, base);
  }
  footing(s, l, base);
  sv[s.id] = std::move(l);
}
/** lift away roofs and upper storeys, and lower the near walls of the room you stand in */
void View::cutaway() {
  WorldState& st = *g.st;
  const int lv = st.level(g.x, g.z, g.fy);
  {
    const Struct* c = st.tentAt(g.x, g.z);
    const int id = c && c->t == "bigtent" ? c->id : 0;
    if (id != inTent) {
      const int was = std::exchange(inTent, id);
      for (int q : {was, id})
        if (const Struct* s = st.get(q)) structure(*s);
    }
  }
  const Room* room = st.roomAt(g.x, g.z, g.fy);
  const Struct* under = st.roofAt(g.x, g.z, g.fy);
  const int nl = under ? lv : 9;
  const int rs = (int)clamp(st.snow.deep * .42 / .09, 0, 5);
  const Str key = fmt("%d|%d|%d|%d|%d", st.version, room ? room->id : 0, (int)m::round(yaw / (PI / 4)), nl, rs);
  if (key == cutKey) return;
  cutKey = key;
  const std::set<int> was = std::exchange(cut, {});
  const double cx = std::sin(yaw), cz = std::cos(yaw);
  std::set<int> over, redo;
  static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
  if (room && under)
    for (int k : room->cells) {
      const Cell c = unck(k);
      over.insert(ck(c.x, c.z));
      if (c.l != lv) continue;
      for (int e = 0; e < 4; e++) {
        const Struct* s = st.side(c.x, c.z, e, c.l);
        if (s && holds(s->t) && DX[e] * cx + DZ[e] * cz > .3) {
          cut.insert(s->id);
          st.structsNear(s->x, s->z, 1.1, [&](const Struct& w) {
            if (w.d->kind == Kind::Wall && w.l == c.l && dist(w.x, w.z, s->x, s->z) < .8 && std::fabs(s->r ? w.x - s->x : w.z - s->z) < .3)
              cut.insert(w.id);
          });
        }
      }
    }
  if (nl != vl) {
    vl = nl;
    for (const auto& [id, s] : st.structs)
      if (s->l || s->t == "stairs" || s->d->as == "hearth" || s->d->as == "stove" || s->d->as == "kakkel" || s->d->as == "saunastove")
        redo.insert(id);
    std::vector<int> up;
    for (const auto& [id, i] : st.items)
      if (i.high) up.push_back(id);
    for (int id : up) item(id);
  }
  for (int id : was)
    if (!cut.count(id)) redo.insert(id);
  for (int id : cut)
    if (!was.count(id)) redo.insert(id);
  // roofs: every connected roof that covers part of this room goes
  const auto all = roofPieces(st);
  std::set<int> hide;
  if (under)
    for (const auto& [id, v] : all) {
      const Struct& s = *st.get(id);
      if (s.l >= lv && (over.count(ck(cellOf(s.x), cellOf(s.z))) || &s == under)) hide.insert(v.key);
    }
  Str rk;
  for (int k : hide) rk += std::to_string(k) + ",";
  if (roofV != st.version || rk != roofRoom || rs != roofSnow) {
    roofSnow = rs;
    if (roofV != st.version)
      for (const auto& [id, p] : st.structs) {
        const Struct& s = *p;
        const Kind k = s.d->kind;
        if (dist(s.x, s.z, g.x, g.z) < 40 && (k == Kind::Free || s.t == "stairs" || (k == Kind::Edge && !s.up.empty()) ||
                                              (k == Kind::Cell && s.t != "roof" && roofed[id] != !!st.roofAt(s.x, s.z, s.y + .1))))
          redo.insert(id);
      }
    roofV = st.version;
    roofRoom = rk;
    for (int h : roofs) pools.del(h);
    roofs.clear();
    for (const auto& [id, v] : all)
      if (!hide.count(v.key)) {
        const Struct& s = *st.get(id);
        Look3 o;
        o.fade = true;
        o.p1 = s.c;
        o.p2 = s.c2;
        for (const RoofPiece& p : v.pieces) {
          roofs.push_back(pools.add(p.model, p.x, p.y, p.z, p.r, 1, o));
          Look3 w = o;
          w.snow = 2;
          w.p1 = w.p2 = 0;
          for (int k = 1; k <= rs; k++) roofs.push_back(pools.add(p.model, p.x, p.y + .09 * k, p.z, p.r, 1, w));
        }
      }
  }
  for (int id : redo)
    if (const Struct* s = st.get(id)) structure(*s);
}

// ---------------------------------------------------------------- one-off effects
void View::effect(const J& m) {
  const double x = m["x"].num(), z = m["z"].num(), d = dist(x, z, g.x, g.z);
  if (d > 70) return;
  const double y = m["y"].isNull() ? g.st->ground(x, z) : m["y"].num(), a = m["a"].num();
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
  } else if (k == "build") fx.burst(S, 9, x, y + .2, z, {1.5, .5, .25, .8, .8, 0xe8eef6, .5, 0, 2});
  else if (k == "demolish") {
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
      fx.burst(S, 7, x, g.st->ground(x, z) + st0(x, z) + .1, z, {.9, 1.1, .09, .35, .6, 0xf4f8fd, .7, 2});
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
  const M4 at = M4::trs({p.x, p.y + .01, p.z}, axis({0, 1, 0}, d.kind == Kind::Edge || d.kind == Kind::Stair ? p.r * PI / 2 : p.r), V3(1));
  auto add = [&](const Str& n, double dx = 0) {
    for (const Str& m : {n, n + "_f"}) {
      const int i = A.model(m);
      if (i >= 0) G.parts.push_back({i, at * M4::move({dx, 0, 0})});
    }
  };
  add(t == "roof" ? Str("roof_ridge_eave") : t);
  if (t == "wall_door") add("door", -.45);
  if (t == "gate") add("gate_leaf", -.77);
  if (d.kind == Kind::Cell && t != "roof" && !p.l)
    under(p.x, p.z, p.y, [&](const char* m, double x, double y, double z, double q) {
      if (const int i = A.model(m); i >= 0) G.parts.push_back({i, M4::trs({x, y, z}, axis({0, 1, 0}, q), V3(1))});
    });
}

// ---------------------------------------------------------------- pointing
Ray View::ray(double px, double py) const {
  const double x = px / W * 2 - 1, y = 1 - py / H * 2;
  const V4 a = ivp.full({x, y, -1}), b = ivp.full({x, y, 1});
  const V3 p = a.xyz() * (1. / a.w), e = b.xyz() * (1. / b.w);
  return {p, norm(e - p)};
}
Vec2d View::pick(double px, double py, double plane, bool flat) const {
  const Ray q = ray(px, py);
  double y = plane, x = 0, z = 0;
  for (int i = 0; i < 5; i++) {
    const double t = (y - q.o.y) / q.d.y;
    x = q.o.x + q.d.x * t;
    z = q.o.z + q.d.z * t;
    if (!std::isfinite(x + z)) return {g.x, g.z};
    if (flat) break;
    const double n = g.st->stand(clamp(x, -HALF, HALF), clamp(z, -HALF, HALF), plane);
    if (std::fabs(n - y) < .03) break;
    y = lrp(y, n, .8);
  }
  return {x, z};
}
Vec2d View::pickAt(double px, double py, double y) const {
  const Ray q = ray(px, py);
  const double t = (y - q.o.y) / q.d.y;
  return {q.o.x + q.d.x * t, q.o.z + q.d.z * t};
}
/** the built piece under the cursor, by the shape that is really drawn there */
Struct* View::over(double px, double py) {
  const Ray q = ray(px, py);
  Struct* b = nullptr;
  double bd = 1e9;
  g.st->structsNear(g.x, g.z, 11, [&](Struct& s) {
    if (s.d->hidden || s.ever) return;
    double d = 1e9;
    if (s.t == "roof") {
      if (inside > .5 || s.l > vl) return;
      const double lo[3] = {s.x - 1, s.y - .1, s.z - 1}, hi[3] = {s.x + 1, s.y + 1.1, s.z + 1}, O[3] = {q.o.x, q.o.y, q.o.z},
                   K[3] = {q.d.x, q.d.y, q.d.z};
      double t0 = 0, t1 = 1e9;
      for (int a = 0; a < 3; a++) {
        double u = (lo[a] - O[a]) / K[a], v = (hi[a] - O[a]) / K[a];
        if (u > v) std::swap(u, v);
        t0 = std::max(t0, u);
        t1 = std::min(t1, v);
      }
      if (t0 <= t1) d = t0;
    } else if (auto i = sv.find(s.id); i != sv.end())
      for (int h : i->second) {
        const double t = pools.hit(h, q);
        if (t >= 0 && t < d) d = t;
      }
    if (d > 1e8) return;
    if (s.d->kind == Kind::Cell && s.t != "roof") d += .5;
    if (s.d->kind == Kind::Edge) d += .12;
    if (d < bd) {
      bd = d;
      b = &s;
    }
  });
  return b;
}
/** glow on the piece you would change */
void View::mark(int id) {
  if (id == lit) return;
  if (auto i = sv.find(lit); i != sv.end())
    for (int h : i->second) pools.flash(h, 0);
  lit = id;
  if (auto i = sv.find(id); i != sv.end())
    for (int h : i->second) pools.flash(h, .34);
}
View::Dot View::project(double x, double y, double z) const {
  const V4 c = vp.full({x, y, z});
  const double X = c.x / c.w, Y = c.y / c.w;
  return {(X * .5 + .5) * W, (-Y * .5 + .5) * H, c.w > 0 && std::fabs(X) < 1.1 && std::fabs(Y) < 1.1};
}

// ---------------------------------------------------------------- people and animals
void View::foot(const Str& key, double x, double z, double r0, double moved, const Str& kind, bool run, double y, const Actor* body) {
  WorldState& st = *g.st;
  double& a = steps[key];
  auto say = [&](const char* s) {
    if (onStep) onStep(s, x, z, run);
  };
  const bool beat = kind == "human" && body && body->stepping();
  if (beat) {
    double& last = steps[key + "f"];
    const double f = body->footfall() + 1;
    a = f != last && last ? 9 : 0;
    last = f;
    moved = 0;
  }
  const bool load = beat && body->burden > .5;
  if (st.decked(x, z, y)) {
    a += moved;
    if (a > .8) {
      a = 0;
      say(load ? "woodheavy" : "wood");
    }
    return;
  }
  const double c = std::cos(r0), s0 = std::sin(r0);
  a += moved;
  if (kind == "ski") {
    for (int s : {-1, 1}) tracks.stamp(x + c * .12 * s, z - s0 * .12 * s, .06, .5, r0, 170);
    tracks.tread(x, z, 2);
    if (a > 2.6) {
      a = 0;
      say("ski");
    }
    return;
  }
  if (kind == "clomp") {
    if (a > .5) {
      a = 0;
      say("clomp");
    }
    return;
  }
  if (kind == "sled") {
    for (int s : {-1, 1}) tracks.stamp(x + c * .33 * s, z - s0 * .33 * s, .07, .4, r0, 190);
    tracks.tread(x, z, 2);
    return;
  }
  const double stride = pickN(
      kind, {{"hare", .5},      {"fox", .4},        {"wolf", .5},       {"troll", 1.6}, {"moose", .8}, {"bear", .7},  {"reindeer", .6},
             {"polarbear", .8}, {"arcticfox", .36}, {"roedeer", .55},   {"stoat", .3},  {"otter", .3}, {"lynx", .5},  {"wolverine", .4},
             {"muskox", .7},    {"dog", .42},       {"ptarmigan", .16}, {"raven", .2},  {"seal", .3},  {"walrus", .4}},
      body ? body->speed < 2     ? .5
             : body->speed < 4.4 ? .88
                                 : 1.25
           : .9);
  if (a < stride) return;
  a = 0;
  if (kind != "human" && onTread && dist(x, z, g.x, g.z) < 40) onTread(kind, x, z, body ? body->speed > 4 : false);
  double& sd = steps[key + "s"];
  sd = sd > 0 ? -1 : 1;
  const bool man = kind == "human", tr = kind == "troll";
  const double w = tr ? .34 : man ? .13 : .1;
  double sx = .07, sz = .1;
  if (tr) {
    sx = .3;
    sz = .42;
  } else if (man) {
    sx = .1;
    sz = .17;
  } else if (kind == "seal" || kind == "walrus") sx = sz = .3;
  else if (in(kind, {"hare", "stoat", "ptarmigan", "raven", "arcticfox"})) {
    sx = .05;
    sz = .08;
  } else if (kind == "polarbear" || kind == "bear") {
    sx = .12;
    sz = .16;
  }
  {
    double px = x + c * w * sd, pz = z - s0 * w * sd;
    if (man && body) {
      const V3 L = body->at("footL"), Rr = body->at("footR"), q = L.y < Rr.y ? L : Rr;
      px = q.x;
      pz = q.z;
    }
    tracks.stamp(px, pz, sx, sz, r0, 235);
  }
  tracks.tread(x, z, tr ? 90 : 26);
  const double sn = st.onIce(x, z) ? 0 : st.drift(x, z);
  if (sn > .2 && (man || sx > .1)) {
    const V3 dir(std::sin(r0), 0, std::cos(r0));
    for (int i = 0; i < (man ? run ? 9 : 5 : 7); i++) {
      Spark q{.8, 1.1 + sn, .10, .22, .6, 0xf4f8fd, .75, 5, 1};
      q.dx = dir.x * 1.4;
      q.dz = dir.z * 1.4;
      fx.emit(i % 3 ? Fx3::Soft : Fx3::Chip, x + dir.x * .25 + (R() - .5) * .4, st.ground(x, z) + sn, z + dir.z * .25 + (R() - .5) * .4, q);
    }
  }
  if (man) {
    const bool ice = st.onIce(x, z);
    const char* ground = "snow";
    if (sn < .035 && !ice) {
      const Soil o = g.world->soil(x, z);
      ground = o.bog > .35                                  ? "mud"
               : o.gravel > .4                              ? "gravel"
               : o.slab > .45                               ? "stone"
               : o.leaf > .4 || g.world->forest(x, z) > .45 ? "leaves"
                                                            : "grass";
    }
    say(ice ? "ice" : sn < .035 ? ground : load ? "heavy" : sn > .28 ? "deep" : "snow");
    if (!ice)
      for (int i = 0; i < (run ? 5 : 2); i++) fx.emit(Fx3::Soft, x, st.ground(x, z) + .06, z, {.6, .6, .1, .28, .5, 0xf2f7fd, .5, 2});
  }
}
static const char* const BLOWS[] = {"chop",    "mine",  "stab", "hammer", "slash", "slash2", "sweep", "thrust",
                                    "thrust2", "throw", "hurl", "fire",   "load",  "hurt",   "dig",   "scoop"};
/** arms: what is carried and how, blows on top, the bow as far as it is drawn */
void View::limbs(Actor& a, const Str& an, const Str& held, int f, double v, double vx, double vz, double dt, const Str& key, bool me,
                 bool pulls) {
  a.moved(vx, vz, dt);
  const Str& t = held.empty() ? Str() : ITEM(held).tool;
  const bool free =
      in(an, {"idle", "walk", "run", "wade", "bow", "aim", "cold"}) || has(std::vector<Str>(std::begin(BLOWS), std::end(BLOWS)), an);
  Str c;
  if (free && !held.empty() && an != "cold") {
    if (t == "spear") c = "h_spear";
    else if (t == "maul" || (t == "axe" && ITEM(held).sweep)) c = "h_two";
    else if (held == "sling") c = v < .4 ? "h_tool" : "";
    else if (t == "bow") c = "h_bow";
    else if (t == "crossbow") c = an == "aim" ? "aim" : "h_xbow";
    else if (t == "torch") c = "h_torch";
    else if (t == "lantern") c = "h_lamp";
    else if (t.empty()) c = "h_item";
    else if (v < 3) c = "h_tool";
  }
  if (free && pulls && c.empty()) c = "h_pull";
  const bool guard = free && (c.empty() || in(c, {"h_tool", "h_torch", "h_lamp", "h_item"})) && a.guarded();
  a.carry(c, guard);
  Strike& s = strikes[key];
  s.t += dt;
  if (!me) {
    bool blow = false;
    for (const char* q : BLOWS)
      if (an == q) blow = true;
    if (blow && (s.a != an || !a.striking())) {
      const double sp = held.empty() ? .48 : ITEM(held).spd ? ITEM(held).spd : .5;
      a.strike(an, std::max(.34, sp + .06));
      s.t = 0;
    }
    if (an == "bow") {
      if (s.a != "bow") s.t = 0;
      a.drawTo(std::min(1., s.t / .8));
    } else if (s.a == "bow") a.drawTo(-1);
    if (f & F_DODGE && rollT[key] <= 0) {
      rollT[key] = .46;
      a.play("roll", .05, 1, true);
    }
  } else {
    if (drawK >= 0) a.drawTo(drawK);
    else if (s.a == "bow") a.drawTo(-1);
    if (g.dodge > 0 && rollT[key] <= 0) {
      rollT[key] = .46;
      a.play("roll", .05, 1, true);
    }
  }
  s.a = me ? (drawK >= 0 ? Str("bow") : an) : an;
}
Actor* View::who(PView& p, double dt, bool me) {
  auto& up = actors[p.id];
  if (!up) up = std::make_unique<Actor>("human");
  Actor& a = *up;
  WorldState& st = *g.st;
  const double x = me ? g.x : p.x, z = me ? g.z : p.z;
  const bool ski = me ? g.ski : p.f & F_SKI;
  const Str an = me ? (g.dead ? "dead" : g.sleeping ? "sleep" : g.down() ? "downed" : g.a) : p.a;
  double ro = me ? g.r : p.r;
  const V3 o = a.pos;
  const double feet = me ? g.y : p.known ? p.v[V_Y] : st.ground(x, z), moved = std::hypot(x - o.x, z - o.z);
  const bool sits = an == "sit" || an == "sitback", lies = an == "sleep", low = an == "sitlow";
  a.seated = sits || low;
  double y = me || std::fabs(feet - o.y) > 2 ? feet : lrp(o.y, feet, 1 - std::exp(-dt * 13));
  if (an == "dead") {
    auto d = dolls.find(p.id);
    if (d == dolls.end() && a.visible && a.seen) {
      const int k =
          phys.limp(a, V3(std::sin(a.yaw), 0, std::cos(a.yaw)) * (float)std::min(3., a.speed), {(R() - .5) * 2, .6, (R() - .5) * 2});
      d = dolls.insert({p.id, k}).first;
    }
    if (d != dolls.end() && d->second) {
      a.held.clear();
      phys.pose(d->second, a);
      a.seen = true;
      return nullptr;
    }
    a.visible = false;
    a.pos = {x, y, z};
    return nullptr;
  }
  if (auto d = dolls.find(p.id); d != dolls.end()) {
    phys.remove(d->second);
    dolls.erase(d);
    a.limp = false;
    a.pos = {x, y, z};
    a.play("idle", 0, 1, true);
  }
  a.visible = p.on && (me || st.level(x, z, feet) <= vl);
  if (!lies)
    if (auto b = blankets.find(p.id); b != blankets.end()) {
      pools.del(b->second);
      blankets.erase(b);
    }
  if (!a.visible) {
    a.pos = {x, y, z};
    return nullptr;
  }
  a.seen = true;
  const double sp = a.pace(moved, dt);
  a.lod(zoom);
  Outfit fit;
  fit.ch = p.ch;
  fit.color = p.color;
  fit.hair = p.hair;
  fit.pack = p.pack;
  for (int i = 0; i < SLOTS; i++) fit.eq[i] = p.eq[i];
  for (int i = 0; i < WORN; i++) fit.dy[i] = p.dy[i];
  a.dress(fit, sits || lies || low ? 0 : (int)p.v[V_LOGS], ski, lies ? 2 : sits || low ? 1 : 0);
  a.burden = lrp(a.burden, me && g.kg > g.cap ? 1 : 0, 1 - std::exp(-dt * 4));
  const bool afloat = an == "swim" || an == "tread";
  const Str hold =
      in(an, {"swim", "tread", "plunge", "hang", "climbout", "scoop", "sleep", "downed", "kneel", "sit", "sitback", "sitlow", "play"}) ||
              (me &&
               (bench.on || hearth.on || bath.on || g.ride || (g.gone > 0 && !g.heldItem().empty() && ITEM(g.heldItem()).home > 0))) ||
              p.f & F_RIDE
          ? Str()
      : me ? g.heldItem()
           : p.held;
  a.hold(hold.empty() ? me && bench.on ? Str("hammer") : hold : me ? g.heldTag() : p.heldU);
  if (lies) {
    y = me ? g.bedY : feet;
    const Struct* b = nullptr;
    st.structsNear(x, z, 1.2, [&](const Struct& s) {
      if (!s.d->beds.empty() && y - s.y > -.1 && y - s.y < 1.8 && (!b || dist(s.x, s.z, x, z) < dist(b->x, b->z, x, z))) b = &s;
    });
    if (b) {
      ro = b->r;
      if (!blankets.count(p.id) && b->t != "bedroll" && b->d->cat != "Camp") {
        Look3 k;
        k.snow = 0;
        k.p1 = b->c ? b->c : b->t == "doublebed" || b->t == "bunkbed" ? 4 : 0;
        blankets[p.id] = pools.add("blanket", x, y - .42, z, ro, b->t == "bunkbed" ? .92 : 1, k);
      }
    }
  }
  if (sits) {
    const Struct* b = nullptr;
    double bd = 1.1;
    st.structsNear(x, z, 1.2, [&](const Struct& s) {
      if (!s.d->hasSeat || std::fabs(s.y - feet) > .8) return;
      const double e = dist(s.x, s.z, x, z);
      if (e < bd) {
        bd = e;
        b = &s;
      }
    });
    if (b) {
      y = b->y + b->d->seat.h + (b->d->seat.rock ? .02 + std::sin(time * 1.7) * .008 : 0);
      ro = b->r;
    } else y = feet + .03;
  }
  if (!lies && !sits && y < .4 && g.world->open(x, z) && !st.floorAt(x, z)) {
    const double bed = g.world->height(x, z), H = 1.13 * a.scale * std::max(.8, a.tall);
    y = afloat ? -H + std::sin(time * 2.1 + x) * .045 : std::max(bed, -.95);
  }
  const bool ice0 = in(an, {"plunge", "hang", "climbout"});
  double raise = 0;
  if (ice0) {
    double& T = steps[p.id + "ice" + an];
    if (a.cur != an) T = 0;
    T += dt;
    if (me) T = an == "climbout" ? g.sunk.climb : g.sunk.t;
    const double H = 1.13 * a.scale * std::max(.8, a.tall);
    y = an == "plunge" ? (T < .2    ? lrp(.05, -H * .75, T / .2)
                          : T < .48 ? lrp(-H * .75, -H - .42, smooth(.2, .48, T))
                                    : lrp(-H - .42, -H, smooth(.48, .9, T)))
        : an == "hang" ? -H + std::sin(time * 2.4) * .03
                       : lrp(-H, 0, smooth(.18, .74, T / 1.7));
  } else if (!lies && !sits && !low && !st.decked(x, z, feet)) {
    const double sn = st.drift(x, z);
    if (ski) {
      const double sx = std::sin(ro), cx = std::cos(ro);
      double top = sn;
      for (double q : {-.75, -.4, .45, .9}) top = std::max(top, st.drift(x + sx * q, z + cx * q) - .03 - (q > .8 ? .05 : 0));
      raise = std::max(0., top - .035);
    } else raise = std::max(0., sn - (ski ? .05 : fit.eq[FEET] == "snowshoes" ? .16 : .62));
    double& e = steps[p.id + "up"];
    e = lrp(e, raise, 1 - std::exp(-dt * 9));
    raise = e;
    y += raise;
  }
  {
    double& h = hatSnow[p.id];
    const bool roof = st.roofAt(x, z, feet) || st.tentAt(x, z);
    h = clamp(h + dt * (g.w.snow > .1 && !roof && !afloat && !ice0 ? g.w.snow * .022 * std::max(1, g.speed) : roof ? -.12 : -.012));
    a.snowy = afloat || ice0 ? 0 : h * .95;
  }
  a.pos = {x, y, z};
  a.yaw = me || std::fabs(wrapPi(ro - a.yaw)) > 2.4 || lies || sits ? ro : a.yaw + wrapPi(ro - a.yaw) * (1 - std::exp(-dt * 16));
  const bool run = an == "run", go = in(an, {"walk", "run", "wade"});
  double& roll = rollT[p.id];
  roll = std::max(0., roll - dt);
  double vx = 0, vz = 0;
  if (me) {
    vx = g.moving > .1 ? g.vx : 0;
    vz = g.moving > .1 ? g.vz : 0;
  } else if (moved < 1.5 && dt > 1e-4) {
    vx = (x - o.x) / dt;
    vz = (z - o.z) / dt;
  }
  if (o.x == 0 && o.z == 0) vx = vz = 0;
  bool pulls = false, reins = false;
  for (const auto& [id, m] : g.mobs) {
    if (m.k == "sled" && m.a == p.id) pulls = true;
    if (m.k == "dogsled" && m.a == p.id) reins = true;
  }
  if (reins) {
    a.moved(vx * .35, vz * .35, dt);
    a.carry("h_xbow", false);
  } else limbs(a, an, hold, me ? g.f : p.f, sp, vx, vz, dt, p.id, me, pulls);
  bool blow = in(an, {"bow", "aim"});
  for (const char* q : BLOWS)
    if (an == q) blow = true;
  const bool sneak = (me ? g.f : p.f) & F_SNEAK;
  if (roll <= 0) {
    if (go || (blow && sp > .5)) a.play(an == "wade" ? "wade" : sneak ? "sneak" : run ? "run" : "walk", .18);
    else if (blow) a.play("idle", .18);
    else a.play(an == "downed" && a.cur != "downed" ? "fall" : an, .18, 1);
  }
  const double fy = y;
  a.ground = ski || lies || sits || low || afloat || ice0 || y < -.05
                 ? nullptr
                 : std::function<double(double, double)>([&st, fy, raise](double u, double v) { return st.stand(u, v, fy) + raise; });
  {
    double ly = 0;
    if (me) ly = looks && !ski ? wrapPi(lookA - ro) : 0;
    else
      for (const auto& [id, q] : g.players)
        if (id != p.id && q.on) {
          const double qx = id == g.me ? g.x : q.x, qz = id == g.me ? g.z : q.z;
          if (dist(qx, qz, x, z) < 4) ly = wrapPi(std::atan2(qx - x, qz - z) - ro);
        }
    if (std::fabs(ly) > 2) ly = 0;
    a.lookAt(in(an, {"idle", "walk", "sit", "wade", "run"}) ? ly : 0, 0);
  }
  a.update(dt);
  phys.walker(-1 - (int)std::distance(g.players.begin(), g.players.find(p.id)), {x, y, z}, .3, 1.5, dt);
  if (afloat || (y < -.12 && !ice0)) {
    double& w = steps[p.id + "w"];
    if ((w += dt * (afloat && moved < .01 ? .5 : 1) + moved * .3) > .8) {
      w = 0;
      ripple(x, z, afloat ? 1 : .6);
      if (me && onStep) onStep(afloat ? "swim" : "wade", x, z, run);
    }
  } else if (!reins && moved > .002 && moved < 3 && !ice0 && !in(an, {"sleep", "downed", "sit", "sitback"}))
    foot(p.id, x, z, ro, moved, an == "ski" ? "ski" : ski ? "clomp" : "human", run, me ? g.fy : feet, &a);
  if (hold.size() && ITEM(hold).tool == "bow" && hold != "sling") { // the string, and the arrow on it
    const M4 B = a.grab();
    const double L = hold == "longbow" ? .72 : .62;
    const V3 A0 = B.at({0, L, .15}), A1 = B.at({0, -L, .15});
    const bool pull = a.cur != "roll" && (me ? drawK > .03 : strikes[p.id].a == "bow" && strikes[p.id].t > .05);
    const V3 m = pull ? a.at("handR") + (a.at("handR") - a.at("foreR")) * .16f : (A0 + A1) * .5f;
    r.under.line(A0, m, .011, hexc(0xe8dcc0), 1, eye);
    r.under.line(m, A1, .011, hexc(0xe8dcc0), 1, eye);
    if (pull) {
      const V3 to = B.at({0, .06, 0}), d = norm(to - m);
      const Str ar = [&] {
        if (me)
          if (const Str i = g.shaft(); !i.empty()) return i;
        return Str("arrow");
      }();
      const V3 ax = norm(cross(V3(0, 1, 0), d));
      pools.once(A.model(ITEM(ar).icon), M4::trs(m + d * .36f, axis(ax, std::acos(clamp(d.y, -1, 1))), V3(1)));
    }
  }
  if ((p.known ? p.v[V_SHOW] : -5) < 7 && !lies && R() < dt * (run ? 3 : 1.1)) {
    Spark s{.12, .25, .08, .5, 1.4, 0xffffff, .3};
    const V3 h = a.at("head");
    s.dx = std::sin(ro) * .5;
    s.dz = std::cos(ro) * .5;
    fx.emit(Fx3::Soft, h.x + std::sin(ro) * .24, h.y + .16, h.z + std::cos(ro) * .24, s);
  }
  return &a;
}
void View::sync(double dt) {
  WorldState& st = *g.st;
  if (nearK > .05) {
    const double y = yaw - .5;
    lamps.push_back({g.x + std::sin(y) * 2.4, g.y + 2.1, g.z + std::cos(y) * 2.4, 0xffd9b0, 9 * nearK, 9, 0});
  }
  for (auto& [id, p] : g.players) {
    Actor* a = who(p, dt, id == g.me);
    if (!a || a->held.empty()) continue;
    const Str h = id == g.me ? g.heldItem() : p.held;
    if (h.empty()) continue;
    const Str& t = ITEM(h).tool;
    if (t == "torch") {
      const V3 v = a->tip(.66);
      flame(v.x, v.y, v.z, .32, dt);
      lamps.push_back({v.x, v.y + .4, v.z, 0xffa648, 9, 15, .22});
    } else if (t == "lantern" && !(id == g.me && g.h < (int)g.inv.size() && broken(g.inv[g.h]))) {
      const V3 v = a->tip(-.25);
      lamps.push_back({v.x, v.y + .6, v.z, h == "heartlamp" ? 0xff6a58u : 0xffc070u, 9, 16, .04});
    }
  }
  for (auto i = actors.begin(); i != actors.end();)
    if (!g.players.count(i->first)) i = actors.erase(i);
    else ++i;
  auto lean = [&](double x, double z, double r0, double e) {
    const double sx = std::sin(r0) * e, sz = std::cos(r0) * e;
    return -std::atan2(st.ground(x + sx, z + sz) - st.ground(x - sx, z - sz), e * 2);
  };
  for (auto& [id, m] : g.mobs) {
    if (m.k == "dogsled") {
      sledge(id, m, dt);
      continue;
    }
    const double y = st.ground(m.x, m.z) + (m.k == "sled" ? afloatOn(id, m.x, m.z, m.r, dt) : 0);
    if (m.k == "sled") {
      Look3 o;
      o.snow = .4;
      o.rx = lean(m.x, m.z, m.r, .7);
      int& h = sled[id];
      if (!h) {
        h = pools.add("sled", m.x, y, m.z, m.r);
        sled[-id] = pools.add("sled_load", 0, -50, 0);
      }
      pools.put(h, m.x, y, m.z, m.r, 1, o);
      bool full = false;
      if (auto c = g.conts.find("e" + std::to_string(id)); c != g.conts.end())
        for (const Stack& s : c->second)
          if (s) full = true;
      o.snow = .3;
      pools.put(sled[-id], m.x, full ? y : -50, m.z, m.r, 1, o);
      const Str pk = "m" + std::to_string(id);
      double &px = steps[pk + "x"], &pz = steps[pk + "z"];
      const double mv = px ? std::hypot(m.x - px, m.z - pz) : 0;
      if (mv > .004) foot(pk, m.x, m.z, m.r, mv, "sled", false, y);
      px = m.x;
      pz = m.z;
      if (!m.a.empty())
        if (auto o2 = actors.find(m.a); o2 != actors.end())
          r.under.line({m.x + std::sin(m.r) * .95, y + .35, m.z + std::cos(m.r) * .95}, o2->second->pos + V3(0, .85, 0), .035,
                       hexc(0x8a7350), 1, eye);
      continue;
    }
    if (onBeast && m.d) {
      Str& w = wasDoing[id];
      if (w != m.a) {
        if (!w.empty()) onBeast(m, w);
        w = m.a;
      }
    }
    if (gone.count(id)) continue;
    if (pieces(id, m, dt)) continue;
    auto& up = mobs[id];
    const BossDef* bd = D.bosses.get(m.k);
    const Str kin = bd && !bd->npc.empty()  ? bd->npc
                    : m.k == "drowned"      ? "npc_draug"
                    : m.k == "haugling"     ? "npc_haugbui"
                    : m.k == "huldraskygge" ? "npc_huldra"
                    : m.k == "gjenganger"   ? "npc_draug"
                                            : "";
    const bool crew = m.k == "crew" || m.k == "pedlar", npc = m.k == "sami" || m.k == "nisse" || crew || !kin.empty();
    const Str rg = m.d->rig.empty() ? m.k : m.d->rig;
    if (!up) {
      if (!npc && !A.hasRig(rg)) {
        mobs.erase(id);
        continue;
      }
      up = std::make_unique<Actor>(npc ? Str("human") : rg, !kin.empty() ? kin : npc && !crew ? "npc_" + m.k : Str());
      if (crew) {
        Outfit o;
        const int c = atoi(m.own.c_str());
        o.ch = m.k == "pedlar" ? Str("roald") : c >= 0 && c < (int)D.crew.size() ? D.crew[c].look : Str("eirik");
        up->dress(o, 0, false);
      }
      if (!m.d->tint.empty()) up->tint = hexc(m.d->tint) * (m.k == "ghostwolf" ? 5.f : 1.25f);
      up->pos = {m.x, y, m.z};
      up->yaw = m.r;
      up->scale = m.k == "nisse" ? .5 : m.d->size;
    }
    Actor& a = *up;
    const V3 was = a.pos;
    const double mv = std::hypot(m.x - was.x, m.z - was.z), sp = a.pace(mv, dt), yw = a.yaw;
    a.scale = m.k == "nisse" ? .5 : m.d->size;
    if (m.a == "die" && dist(m.x, m.z, g.x, g.z) < 30 && corpses.size() < 8) {
      const auto h = blows.find(id);
      const double ba = h == blows.end() ? m.r : h->second.first, bn = h == blows.end() ? 10 : h->second.second,
                   k = clamp(1.2 + bn * .045, 1.2, 4.2) / std::max(.6, m.d->r * 1.6);
      if (const int doll = phys.limp(a, V3(std::sin(yw), 0, std::cos(yw)) * (float)std::min(7., sp),
                                     {std::sin(ba) * k, .8 + k * .3, std::cos(ba) * k})) {
        gone[id] = time;
        corpses.push_back({std::move(up), doll, 0, was});
        mobs.erase(id);
        continue;
      }
    }
    const bool afloat = m.d->feet() > 1 && !m.alt && g.world->open(m.x, m.z);
    a.sink = afloat ? m.k == "beaver" ? .3 : m.k == "swan" ? .1 : .06 : 0;
    if (afloat && mv > .002 && R() < dt * (1.2 + sp * 2)) ripple(m.x, m.z, .3);
    if (dist(m.x, m.z, g.x, g.z) < 30 && m.d->mood != "boss" && R() < dt / 14 && m.a != "die" && m.a != "sleep" && onWork) {
      static const std::unordered_map<Str, const char*> C{{"sheep", "callsheep"},
                                                          {"reddeer", "callreddeer"},
                                                          {"boar", "callboar"},
                                                          {"duck", "callduck"},
                                                          {"swan", "callswan"},
                                                          {"grouse", "callgrouse"},
                                                          {"eagle", "calleagle"},
                                                          {"squirrel", "callsquirrel"},
                                                          {"raven", "callraven"},
                                                          {"seal", "callseal"},
                                                          {"moose", "callmoose"},
                                                          {"fox", "callfox"},
                                                          {"gjenganger", "callgjenganger"},
                                                          {"frostspider", "callfrostspider"}};
      if (const auto q = C.find(m.k); q != C.end()) onWork(q->second, m.x, m.z);
    }
    double hi = 0;
    if (!afloat && !m.alt && !st.decked(m.x, m.z, y)) {
      const double sn = std::max(0., st.drift(m.x, m.z) - (npc ? .55 : m.d->r * .95 + .02));
      double& e = steps["u" + std::to_string(id)];
      e = lrp(e, sn, 1 - std::exp(-dt * 8));
      hi = e;
    }
    a.visible = m.alt > -.9;
    a.pos = {m.x, y + m.alt + hi, m.z};
    a.yaw = yw + wrapPi(m.r - yw) * (1 - std::exp(-dt * 14));
    if (m.alt) a.pitch = 0;
    else if (m.k != "troll" && !npc) a.pitch = lrp(a.pitch, lean(m.x, m.z, m.r, .5), 1 - std::exp(-dt * 9));
    const bool near0 = dist(m.x, m.z, g.x, g.z) < 24;
    const double fy = y;
    a.ground = near0 && !m.alt && !npc
                   ? std::function<double(double, double)>([&st, fy, hi](double u, double v) { return st.stand(u, v, fy) + hi; })
                   : nullptr;
    if (dt > 1e-4) a.moved(mv < 2 ? (m.x - was.x) / dt : 0, mv < 2 ? (m.z - was.z) / dt : 0, dt);
    a.lod(zoom);
    {
      double ly = 0;
      if (in(m.a, {"idle", "look", "walk", "sit"}) && dist(m.x, m.z, g.x, g.z) < 14 && (m.k == "dog" || m.a == "look" || npc))
        ly = wrapPi(std::atan2(g.x - m.x, g.z - m.z) - a.yaw);
      a.lookAt(std::fabs(ly) < 1.9 ? ly : 0, 0);
    }
    if (crew) { // people of the camp sit, sleep and work like anyone
      const bool lies = m.a == "sleep", sits = m.a == "sit" || m.a == "sitback";
      const Struct* b = nullptr;
      if (lies || sits)
        st.structsNear(m.x, m.z, 1.4, [&](const Struct& q) {
          if ((lies ? !q.d->beds.empty() : q.d->hasSeat) && (!b || dist(q.x, q.z, m.x, m.z) < dist(b->x, b->z, m.x, m.z))) b = &q;
        });
      if (b) {
        a.pos.y = b->y + (lies ? b->d->lie + (b->d->beds.empty() ? 0 : b->d->beds[0][2]) : b->d->seat.h);
        a.yaw = b->r;
        a.ground = nullptr;
      }
      a.hold(m.a == "chop" ? "ironaxe" : m.a == "hammer" ? "hammer" : m.a == "walk" && isNight(g.t) ? "lantern" : "");
      a.carry(a.held == "lantern" ? "h_lamp" : "", false);
      if (m.a == "chop" || m.a == "hammer") {
        if (!a.striking()) {
          a.strike(m.a, m.a == "chop" ? .95 : .62);
          if (dist(m.x, m.z, g.x, g.z) < 16) {
            fx.emit(Fx3::Chip, m.x + std::sin(m.r) * .6, y + .7, m.z + std::cos(m.r) * .6, {1.4, 2, .07, .04, .6, 0xb98b5c, 1, 9});
            if (onWork) onWork(m.a == "chop" ? "chop" : "hammer", m.x, m.z);
          }
        }
      }
      if (a.held == "lantern") {
        const V3 v = a.tip(-.25);
        lamps.push_back({v.x, v.y + .6, v.z, 0xffc070, 7, 13, .04});
      }
    } else if (npc) a.carry("", false);
    if (m.d->mood == "boss") bossPose(a, id, m, bd, dt);
    else if (m.k == "gjenganger") {
      a.lift = 1 + night;
      const V3 h = a.at("head");
      lamps.push_back({h.x, h.y + .3, h.z, 0x7af0d0, 3, 5, .15});
      if (R() < dt * 4)
        fx.emit(Fx3::Glow, m.x + (R() - .5) * .6, y + R() * 1.6, m.z + (R() - .5) * .6, {.1, .4, .05, .01, 1.2, 0x7af0d0, .8, 0, .5});
      if (m.a == "attack") {
        if (!a.striking()) a.strike("slash2", 1.1);
        a.play("idle", .15);
      } else
        a.play(m.a == "howl" || m.a == "roar" ? "roar" : in(m.a, {"walk", "trot", "run"}) ? "walk" : m.a == "die" ? "fall" : "idle", .2, 1);
    } else if (m.a == "limp") {
      const double v = A.gait(rg, "limp");
      a.play("limp", .25, v > 0 ? clamp(sp / v, .45, 2.2) : 1);
    } else if (
        !npc &&
        m.a ==
            "idle") { // nobody stands still for long: snow is shaken off, an ear scratched, moss dug out; herds lie down when all is quiet
      Idle& q = idles[id];
      q.t -= dt;
      const double me = dist(m.x, m.z, g.x, g.z);
      if (q.t < 0) {
        if (q.a.empty()) {
          static const char* const HUNT[] = {"shake", "scratch", "stretch", "look", "bed"};
          static const char* const GRAZE[] = {"scrape", "shake", "look", "bed", "scrape"};
          const Str c =
              (m.d->dmg > 0 && m.d->brain != "guard") || a.rig.clip("scratch") >= 0 ? HUNT[(int)(R() * 5)] : GRAZE[(int)(R() * 5)];
          if (a.rig.clip(c) >= 0 && !(c == "bed" && (me < 15 || m.d->r < .2))) {
            q.a = c;
            q.t = c == "bed" ? 9 + R() * 12 : c == "scrape" ? a.dur(c) * (1 + (int)(R() * 2)) : a.dur(c);
          } else q.t = 1 + R() * 3;
        } else {
          q.a.clear();
          q.t = 2.5 + R() * 6;
        }
      }
      if (q.a == "bed" && me < 11) {
        q.a.clear();
        q.t = 3;
      }
      a.play(q.a.empty() ? Str("idle") : q.a, q.a == "bed" ? .7 : .28, 1);
      if (q.a == "shake" && R() < dt * 34 && me < 26)
        fx.emit(Fx3::Soft, m.x + (R() - .5) * m.d->r, y + hi + m.d->r * 1.7, m.z + (R() - .5) * m.d->r,
                {1.5, .9, .07, .2, .7, 0xf4f8fd, .7, 3});
      if (q.a == "scrape" && R() < dt * 9 && me < 26)
        fx.emit(Fx3::Chip, m.x + std::sin(m.r) * m.d->r, y + hi + .08, m.z + std::cos(m.r) * m.d->r,
                {.9, 1.3, .06, .04, .5, 0xf4f8fd, .9, 7});
    } else {
      idles.erase(id);
      a.play(m.a == "chop" || m.a == "hammer" ? "idle" : m.a, m.a == "attack" ? .1 : m.a == "down" ? .45 : .22, 1);
    }
    if (!npc && m.d->r > .3 && m.a != "die" && dist(m.x, m.z, g.x, g.z) < 20 && (m.k != "troll") &&
        R() < dt * (m.a == "run"                     ? 2.6
                    : m.a == "weak" || m.a == "down" ? 1.6
                                                     : .8)) {
      const V3 h = a.at("head");
      Spark s{.1, .22, .09, .42 + m.d->r * .3, 1.3, 0xffffff, .26};
      s.dx = std::sin(m.r) * .5;
      s.dz = std::cos(m.r) * .5;
      fx.emit(Fx3::Soft, h.x + std::sin(m.r) * m.d->r * .55, h.y, h.z + std::cos(m.r) * m.d->r * .55, s);
    }
    a.update(dt);
    if (near0 && !m.alt) phys.walker(id, a.pos, clamp(m.d->r * a.scale, .12, .8), std::max(.3, m.d->r * 2.4 * a.scale), dt);
    if (mv > .002 && mv < 3 && !m.alt && !afloat)
      foot("m" + std::to_string(id), m.x, m.z, m.r, mv,
           m.d->r > 1.2       ? "troll"
           : npc              ? "human"
           : m.d->rig.empty() ? m.k
                              : m.d->rig,
           false, y, npc && m.d->r < .6 ? &a : nullptr);
    if (a.flash > 0) a.flash = std::max(0., a.flash - dt * 6);
  }
  phys.walkersDone();
  for (auto i = gone.begin(); i != gone.end();)
    if (time - i->second > 6 && !g.mobs.count(i->first)) i = gone.erase(i);
    else ++i;
  for (size_t i = 0; i < corpses.size();) {
    Corpse& c = corpses[i];
    c.t += dt;
    phys.pose(c.doll, *c.a);
    const V3 at = phys.middle(c.doll);
    c.a->sink = (c.t > 7 ? (c.t - 7) * .45 : 0) - (st.decked(at.x, at.z, at.y) ? 0 : std::max(0., st.drift(at.x, at.z) - .10));
    c.a->lod(zoom);
    if (c.t > 7 && R() < dt * 20) fx.emit(Fx3::Soft, at.x + (R() - .5), at.y, at.z + (R() - .5), {.4, .3, .2, .7, .9, 0xeef3fa, .5});
    if (c.t > 9 || dist(at.x, at.z, g.x, g.z) > 45) {
      phys.remove(c.doll);
      corpses.erase(corpses.begin() + i);
    } else i++;
  }
  for (auto i = mobs.begin(); i != mobs.end();)
    if (!g.mobs.count(i->first)) i = mobs.erase(i);
    else ++i;
  for (auto i = wasDoing.begin(); i != wasDoing.end();)
    if (!g.mobs.count(i->first)) i = wasDoing.erase(i);
    else ++i;
  for (auto i = sled.begin(); i != sled.end();)
    if (!g.mobs.count(std::abs(i->first))) {
      pools.del(i->second);
      i = sled.erase(i);
    } else ++i;
}
void View::flame(double x, double y, double z, double k, double dt) {
  const double s = std::fmod(x * 7.3 + z * 3.1, 1);
  fx.flame(x, y - .12 * k, z, k * 1.02, s, 1.35);
  if (k > .6) {
    fx.flame(x - .17 * k, y - .1 * k, z + .1 * k, k * .66, s + .37, 1.2);
    fx.flame(x + .18 * k, y - .1 * k, z + .04 * k, k * .58, s + .71, 1.3);
  }
  const double n = 7 * dt * (.6 + k * .7);
  for (int i = 0; i < 13 && (i < n || R() < n - i); i++) {
    const double u = (R() - .5) * .45 * k, v = (R() - .5) * .45 * k;
    fx.emit(Fx3::Glow, x + u, y, z + v, {.18 * k, 1.5 * std::sqrt(k), .42 * k, .06, .55, R() < .4 ? 0xffb93eu : 0xf07a14u, .12, 0, .8});
  }
  if (R() < dt * 2.4 * k) fx.emit(Fx3::Glow, x, y + .3, z, {.5, 1.8, .035, .02, 2, 0xffb060, 1, 0, .5});
}
void View::fires(double dt) {
  g.st->structsNear(g.x, g.z, 44, [&](Struct& s) {
    homely(s, dt);
    const BuildDef& d = *s.d;
    if (s.l > vl) return;
    const double sn = std::sin(s.r), cs = std::cos(s.r);
    if (d.hasFire || s.t == "varde") {
      if (d.seat.sauna && !d.seat.low) { // smoke from its pipe, or out of the hole under the eaves
        if (!s.lit) return;
        const auto& q = d.steam.at;
        const bool vent = s.t == "smokesauna";
        const double u = vent ? -.8 : q[0], f = vent ? d.box[1] + .1 : q[2] - (s.t == "saunahut" ? .15 : .1);
        if (R() < dt * (vent ? 7 : 4))
          fx.emit(Fx3::Soft, s.x + u * cs + f * sn,
                  s.y + (vent                   ? 1.55
                         : s.t == "tentsauna"   ? 2.35
                         : s.t == "barrelsauna" ? 2.55
                                                : 2.9),
                  s.z - u * sn + f * cs, {.15, 1.0, .22, 1.5, 3.2, vent ? 0x6a6460u : 0x9aa4b2u, .3, 0, .5});
        s.fuel = std::max(1., s.fuel - dt * d.fire.burn * g.speed);
        lamps.push_back({s.x + sn * (d.box[1] + .55), s.y + .9, s.z + cs * (d.box[1] + .55), 0xffb060, 4, 4.5, .06});
        return;
      }
      if (!s.lit) return;
      const bool hearth = s.d->as == "hearth",
                 stove = s.d->as == "stove" || s.d->as == "campstove" || s.d->as == "kakkel" || s.d->as == "saunastove",
                 varde = s.t == "varde";
      const double sg = surges_.count(s.id) ? surges_[s.id] : 0;
      const double f = s.ever ? 1 : clamp(.45 + s.fuel / 200, .4, 1) * lrp(1, s.hot, .55) * (1 + .45 * sg), ox = hearth ? .06 : 0,
                   y = s.y + (d.flame[0] ? d.flame[0]
                                         : pickN(s.t,
                                                 {{"campfire", .22},
                                                  {"hearth", .42},
                                                  {"stove", .5},
                                                  {"torchpost", 1.68},
                                                  {"campstove", .3},
                                                  {"varde", 1.5},
                                                  {"brazier", .72},
                                                  {"longfire", .2},
                                                  {"bronzebrazier", .72}},
                                                 .3));
      if (s.t == "longfire")
        for (int k : {-1, 1}) flame(s.x + std::cos(s.r) * .75 * k, y, s.z - std::sin(s.r) * .75 * k, .85 * f, dt);
      const double dim = this->hearth.id == s.id ? lrp(1, .16, this->hearth.in) : 1;
      if (stove) lamps.push_back({s.x + sn * .7, s.y + .8, s.z + cs * .7, 0xffa040, 8 * f * lrp(1, dim, .6), 12, .12});
      else {
        if (!hearth && sparks.size() < 6) sparks.push_back(V4(s.x, y + .25, s.z, varde ? 3 : 1));
        flame(s.x + sn * ox, y, s.z + cs * ox,
              (d.flame[1] ? d.flame[1]
                          : pickN(s.t,
                                  {{"campfire", 1},
                                   {"hearth", .85},
                                   {"torchpost", .42},
                                   {"varde", 3.2},
                                   {"brazier", .8},
                                   {"bronzebrazier", .9},
                                   {"longfire", 1.15}},
                                  .6)) *
                  f,
              dt);
        lamps.push_back({s.x + (hearth ? sn * .7 : 0), y + (varde ? 3 : .75), s.z + (hearth ? cs * .7 : 0), 0xffa23e,
                         (d.flame[1] ? 5 + 9 * d.flame[1]
                                     : pickN(s.t,
                                             {{"campfire", 11},
                                              {"hearth", 11},
                                              {"torchpost", 6},
                                              {"varde", 60},
                                              {"brazier", 10},
                                              {"bronzebrazier", 11},
                                              {"longfire", 16}},
                                             8)) *
                             f * dim,
                         varde            ? 34.
                         : d.flame[1] > 2 ? 30.
                                          : 17.,
                         .2});
      }
      double tall = 0;
      if (hearth || stove)
        for (int i = s.l + 1; i < STOREYS && g.st->floors.count(ck(cellOf(s.x), cellOf(s.z), i)); i++) tall += STOREY;
      const double chim = tall + (hearth ? 4.4 : stove ? 4.7 : varde ? 4 : 1.2);
      if (R() < dt * (s.d->as == "torchpost" ? 1 : 4))
        fx.emit(Fx3::Soft, s.x, s.y + chim, s.z, {.15, 1.1, .3, 1.7, 3.4, varde ? 0x5a5560u : 0x9aa4b2u, .26, 0, .5});
      if (!s.ever && !varde) s.fuel = std::max(1., s.fuel - dt * d.fire.burn * upMul(s, &Upg::burn) * g.speed);
    } else if (s.t == "flarefire") {
      const bool fl = s.n == 1;
      if (fl) {
        lamps.push_back({s.x, s.y + 2.2, s.z, 0xff5a48, 44, 38, .3});
        if (R() < dt * 40) fx.emit(Fx3::Glow, s.x, s.y + .2, s.z, {1.2, 3.2, .1, .02, .8, 0xff8070, 1, 3, .4});
        if (R() < dt * 9) fx.emit(Fx3::Soft, s.x, s.y + .4, s.z, {.2, 1.4, .3, 1.6, 2.6, 0xc06a60, .3, 0, .5});
      } else {
        for (int i = 0; i < 5; i++)
          flame(s.x + std::sin(i * 2.4 + s.id) * .55 * std::sqrt(i), s.y + .16, s.z + std::cos(i * 2.4 + s.id) * .55 * std::sqrt(i),
                .55 + .1 * (i % 3), dt);
        lamps.push_back({s.x, s.y + 1, s.z, 0xffa23e, 15, 15, .3});
      }
    } else if (d.light) {
      const bool wall = d.kind == Kind::Wall;
      lamps.push_back(
          {s.x + (wall ? sn * .4 : 0),
           s.y + pickN(s.t, {{"candle", .5},      {"lantern", .5},     {"lanternpost", 1.6},  {"snowlantern", .6}, {"yuletree", 1.7},
                             {"starlamp", 1.7},   {"forge", 1.2},      {"candelabra", 1.45},  {"oillamp", .35},    {"chandelier", 1.85},
                             {"sconce", 1.75},    {"nightstand", .85}, {"silvercandle", 1.5}, {"soaplamp", .3},    {"claylamp", .3},
                             {"suncatcher", 1.6}, {"sunchariot", 1.3}, {"smeltpit", .9},      {"pitkiln", .7},     {"icelantern", .4},
                             {"garland", 1.95},   {"camplamp", 1.5},   {"fallenstar", .7}},
                       1),
           s.z + (wall ? cs * .4 : 0),
           s.t == "forge" || s.t == "smeltpit" || s.t == "pitkiln" ? 0xff6a2au
           : s.t == "suncatcher"                                   ? 0xd8e8ffu
           : s.t == "sunchariot"                                   ? 0xffd070u
           : s.t == "fallenstar"                                   ? 0x9ad8ffu
                                                                   : 0xffc47au,
           d.light * 6, 10, .06});
    }
  });
  const Poi& sp = g.world->poi("spring");
  if (dist(sp.x, sp.z, g.x, g.z) < 40) {
    if (R() < dt * 14) {
      const double u = (R() - .5) * 4, v = (R() - .5) * 4;
      fx.emit(Fx3::Soft, sp.x + u, sp.y + .2, sp.z + v, {.1, .7, .6, 2.4, 3, 0xeef4fa, .2, 0, .5});
    }
    lamps.push_back({sp.x, sp.y + 1.2, sp.z, 0x7fd8ff, 5, 10, .02});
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
    const double k = std::fmod(p.t, 1), y = g.st->ground(p.x, p.z) + .15, s = 1 + k * .8;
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

// ---------------------------------------------------------------- a frame
void View::update(double dt, double rdt) {
  time += dt;
  lamps.clear();
  fx.begin();
  pools.clearOnce();
  r.flat.v.clear();
  r.under.v.clear();
  night = 1 - dayLight(g.t);
  inside = lrp(inside, g.st->roofAt(g.x, g.z, g.fy) ? 1 : 0, 1 - std::exp(-dt * 5));
  if (dist(g.x, g.z, nx, nz) > 2.5 || std::fabs(yawT - ry) > .1 || std::fabs(zoomT - rz) > 1.2) refreshNodes();
  terrain->update(g.x, g.z);
  tracks.center(g.x, g.z);
  tracks.update(dt * std::min(4, g.speed), g.w.snow);
  drifts.follow(*g.st, g.x, g.z, dt);
  r.deepTex = drifts.tex;
  sparks.clear();
  if ((waterT -= rdt) < 0) {
    waterT = .25;
    r.water_ = q.mirror && waterNear();
  }
  cutaway();
  sync(dt);
  phys.step(dt, {g.x, g.y, g.z});
  tend(dt);
  fires(dt);
  cooking(dt);
  lidsMove(dt);
  saunas(dt);
  flights(dt);
  loose(dt);
  bossTick(dt);
  smith(dt);
  // camera: on a hillside it climbs until the ground behind the player no longer stands in the way
  if (take.on) {
    yaw = yawT = take.yaw;
    zoomT = take.zoom;
  }
  yaw += wrapPi(yawT - yaw) * (1 - std::exp(-rdt * 8));
  zoom = lrp(zoom,
             bench.on    ? 2.75
             : hearth.on ? 3.15
             : bath.on   ? 4.7
             : close     ? 5.4
                         : zoomT + duel * std::max(0., duelZ - zoomT),
             1 - std::exp(-rdt * (bench.on || hearth.on || bath.on ? 5 : 7)));
  nearK = lrp(nearK, close ? 1 : 0, 1 - std::exp(-rdt * 6));
  V3 look(g.x + clamp(g.vx * .22, -1.6, 1.6), g.y + 1 - .08 * nearK, g.z + clamp(g.vz * .22, -1.6, 1.6));
  {
    double w = 0;
    V3 to(0);
    for (const auto& [id, f] : g.foes)
      if (auto m = g.mobs.find(id); m != g.mobs.end()) {
        const double d = dist(m->second.x, m->second.z, g.x, g.z);
        if (d < 34) {
          w = std::max(w, clamp((34 - d) / 8));
          const double big = std::max(0., m->second.d->r - 1.2) + (m->second.k == "hraesvelg" ? .9 : 0);
          duelZ = lrp(duelZ, 19 + big * 9.5, 1 - std::exp(-rdt * 2));
          const double k = std::min(.3 + big * .07, (4.6 + big * 1.8) / std::max(1., d));
          to = V3((m->second.x - g.x) * k, 0, (m->second.z - g.z) * k);
        }
      }
    duel = lrp(duel, close || bench.on || hearth.on || bath.on ? 0 : w, 1 - std::exp(-rdt * 2.2));
    lean = mix(lean, w > 0 ? to : V3(0), 1 - std::exp(-rdt * 2.6));
    look = look + lean * (float)duel;
  }
  if (bench.on) look = V3(bench.at.x, bench.at.y + .98, bench.at.z);
  if (hearth.on) look = hearth.at;
  if (bath.on) look = bath.at;
  if (len(focus - look) > 25) focus = look;
  focus = mix(focus, look, 1 - std::exp(-rdt * 6));
  const double base = lrp(.62, .98, clamp((zoom - 7) / 24)), sy = std::sin(yaw), cy = std::cos(yaw);
  {
    const double re = std::cos(base) * zoom;
    double t = 0;
    for (int i = 1; i <= 9; i++) {
      const double d = re * i / 9 + .6, h = g.world->height(focus.x + sy * d, focus.z + cy * d) + lrp(1.1, .35, nearK) - focus.y;
      if (h > 0) t = std::max(t, h / d);
    }
    const double want =
        std::max(lrp(lrp(lrp(lrp(base, .2, nearK), .5, bench.in), .66, hearth.in), .47, bath.in), std::min(1.36, std::atan(t) + .06));
    pitch = lrp(pitch, want, 1 - std::exp(-rdt * (want > pitch || bench.on || hearth.on || bath.on ? 4 : 1.6)));
  }
  if (take.on) {
    zoom = take.zoom;
    pitch = take.pitch;
    focus = V3(g.x + take.dx, g.y + take.up, g.z + take.dz);
  }
  shake = std::max(0., shake - rdt * 1.6);
  auto sh = [&](double k) { return std::sin(time * 47 * k + k * 9) * shake * shake * .8; };
  eye = {focus.x + sy * std::cos(pitch) * zoom + sh(1), focus.y + std::sin(pitch) * zoom + sh(1.3),
         focus.z + cy * std::cos(pitch) * zoom + sh(.8)};
  V3 to(focus.x + sh(1.1) * .5, focus.y, focus.z);
  if (beside >= 0 && nearK < .02) {
    to = {focus.x - cy * beside, focus.y + .6, focus.z + sy * beside - 2};
    const V3 e = eye + V3(-cy * beside, 0, sy * beside);
    for (double low = 3.5; low >= 0; low -= .5) { // as low as the hills in front allow
      eye = e - V3(0, low, 0);
      bool clear = true;
      for (int i = 0; i < 16 && clear; i++) {
        const V3 p = mix(eye, to, i / 20.);
        clear = p.y > g.world->height(p.x, p.z) + 1.4;
      }
      if (clear) break;
    }
  }
  const M4 V = M4::look(eye, to);
  M4 P = M4::persp(fov, (double)W / H, r.nearZ, r.farZ);
  r.tanY = std::tan(fov / 2);
  r.tanX = r.tanY * W / H;
  P.m[8] -= (float)(.38 * nearK * side + .36 * bench.in + .34 * hearth.in + .30 * bath.in);
  vp = P * V;
  ivp = vp.inverse();
  FrameData& f = r.f;
  f.vp = vp;
  f.eye = V4(eye, time);
  f.fwd = V4(norm(to - eye), 0);
  f.right = {V.m[0], V.m[4], V.m[8], 0};
  f.up = {V.m[1], V.m[5], V.m[9], 0};
  f.focus = V4(V3(g.x, g.y, g.z), hearth.on || bath.on || take.on ? 0 : 1);
  light(dt);
}
void View::light(double dt) {
  const Weather& w = g.w;
  const double t = g.t, alt = sunAlt(t), day = dayLight(t), cl = w.cloud, hr = (hourOf(t) - 12) / 24 * PI * 2,
               sunUp = smooth(-3.5, 2.5, alt), moonK = 1 - smooth(-9, -2, alt);
  const bool moon = moonK > .5;
  if (moon) {
    const double ma = std::sin(t * 6.28) * .7 + 2.3;
    sunDir = {std::sin(ma) * .62, .78, std::cos(ma) * .62};
  } else {
    const double az = hr * .75 + PI, el = lrp(.42, .62, clamp(alt / 11));
    sunDir = {-std::sin(az) * std::cos(el), std::sin(el), std::cos(az) * std::cos(el)};
  }
  sunDir = norm(sunDir);
  FrameData& f = r.f;
  const double sr = m::round(clamp(zoom * 1.12, 15, 40) / 3) * 3, S = sr * 2 / q.shadow, fwd = sr * .22;
  const V3 c(m::round((g.x - std::sin(yaw) * fwd) / S) * S, g.y, m::round((g.z - std::cos(yaw) * fwd) / S) * S);
  if (tick % q.shadowEvery == 0) f.shadow = M4::ortho(sr, sr, 1, 130) * M4::look(c + sunDir * 70, c);
  const V3 sc = moon ? V3(.56, .70, 1) : SUNC(alt);
  const double sunI = moon ? .95 * smooth(.5, .9, moonK) * (1 - cl * .7) : 2.7 * sunUp * (1 - cl * .82);
  const V3 sky = mix(SKYC(alt), V3(.62, .68, .76), cl * .4 * day), gnd = GNDC(alt);
  const double hemi = lrp(1.35, 1.75, day) * lrp(1, .8, cl * (1 - day)) * lrp(1, .62, inside * .8);
  const V3 fog = mix(FOGC(alt), V3(.60, .67, .76) * lrp(.16, 1, day), clamp(cl * .7));
  const double stormy = w.kind == Sky::Blizzard ? w.wind : 0,
               dens = lrp(lrp(.0045, .030, w.fog * (w.kind == Sky::Blizzard ? .55 : 1)) + stormy * .012, .003, inside * .85) *
                      (23 / std::max(14., zoom));
  snowK = lrp(snowK, clamp(.52 + g.st->snow.deep * .75 + w.snow * .3), std::min(1., dt * .4));
  const bool bz = w.kind == Sky::Blizzard;
  const double low =
      clamp((bz ? .12 : w.fog * 1.3) + smooth(.55, .1, std::fabs(alt - 1) / 9) * .30 * (1 - w.wind) + (1 - day) * .16) * (1 - inside);
  f.more = V4(g.st->snow.deep, 1 / (2 * sr), 0, 0);
  f.mist = V4(low, g.y - .4, lrp(.0002, .0010, 1 - day) * (1 + w.fog * 1.5 + w.snow) * (1 - inside * .5), 0);
  f.sunDir = V4(sunDir, (sunI > .2 ? clamp(sunI / 2) : 0) * (1 - w.snow * .8));
  f.sunLight = V4(sc * (sunI * lrp(1, .55, inside)), 1 - day);
  f.sky = V4(sky * hemi, snowK);
  f.gnd = V4(gnd * hemi, w.aurora * lrp(.11, .19, isPolarNight(t) ? 1 : 0) * (1 - inside * .6));
  f.fog = V4(fog, dens);
  f.wind = {std::sin(w.windDir), std::cos(w.windDir), w.wind, lrp(1.7, .9, day)};
  f.misc = {lrp(1.5, .7, day) * (1 - inside * .5), std::min(t, 11.) / 10, tracks.cxw, tracks.czw};
  // lamps: nearest sources win the pool
  auto rank = [&](const Lamp& a) { return dist(a.x, a.z, g.x, g.z) + std::fabs(a.y - g.y - 1) * 1.2 - a.i * .12; };
  std::sort(lamps.begin(), lamps.end(), [&](const Lamp& a, const Lamp& b) { return rank(a) < rank(b); });
  for (int i = 0; i < LAMPS; i++) {
    if (i >= q.lights || i >= (int)lamps.size()) {
      f.lampAt[i] = {};
      f.lampCol[i] = {};
      continue;
    }
    const Lamp& l = lamps[i];
    const double fl =
        1 + (std::sin(time * 11 + l.x * 7) * .5 + std::sin(time * 23 + l.z * 5) * .3 + std::sin(time * 5.3 + l.x) * .4) * l.flick;
    f.lampAt[i] = {l.x, l.y, l.z, l.r};
    f.lampCol[i] = V4(hexc(l.c) * (l.i * fl * lrp(1.15, .5, day * (1 - inside * .6)) * clamp((46 - dist(l.x, l.z, g.x, g.z)) / 10)), 0);
  }
  const double ws = w.wind * 11, amt = w.snow < .04 ? 0 : clamp(w.snow * (w.kind == Sky::Blizzard ? 1 : .62));
  fx.embers = sparks;
  fx.gale = (1 - inside) * clamp((w.wind - .34) * 1.9) * clamp(g.st->snow.deep * 5);
  fx.update(dt, focus, std::sin(w.windDir) * ws, std::cos(w.windDir) * ws, amt, mix(sky, V3(1), .35 + day * .4), inside * .93);
  const double warm = g.vit(V_WARM, 90), top = g.vit(V_TOP, 100), hp = g.vit(V_HP, 100) / (top ? top : 100) * 100;
  Post& p = r.post;
  p.expose = lrp(lrp(1.35, 1.16, day), lrp(1.7, 1.25, day), inside);
  p.grey = clamp((26 - warm) / 26) * .55 + (isPolarNight(t) ? .05 : 0);
  p.vig = stormy * .25 + (1 - day) * .3;
  p.red = clamp((38 - hp) / 38) * .55 * (.75 + .25 * std::sin(time * 5));
  p.tint = {1 + inside * .05, 1, 1 - inside * .05};
  p.bloom = lrp(.34, .14, day) * lrp(1, .35, hearth.in);
  p.expose *= lrp(1, .82, hearth.in);
}
void View::render(GLuint out) {
  std::vector<Actor*> l;
  for (auto& [id, a] : actors)
    if (a->visible) l.push_back(a.get());
  for (auto& [id, a] : mobs)
    if (a->visible) l.push_back(a.get());
  for (Corpse& c : corpses) l.push_back(c.a.get());
  for (Actor* a : l) a->submit(pools);
  r.draw(pools, l, fx, *terrain, tracks, tick++ % q.shadowEvery == 0, W, H, out);
}
/** trade resolution for frame rate, in small steps, so slow machines stay fluid */
void View::adapt(double raw, double limit) {
  const double T = std::max(16.7, limit ? 1000 / limit : 0);
  if (!adaptive || raw > .4) return;
  acc += raw;
  cnt++;
  if (acc < 1.2) return;
  const double ms = acc / cnt * 1000;
  acc = cnt = 0;
  if (ms > T * 1.27 && scale > .5) {
    scale = std::max(.5, scale * (ms > T * 2 ? .8 : .9));
    calm = -6;
    resize(W, H, dens);
  } else if (ms < T * 1.06 && scale < 1) {
    if (++calm > 5) {
      calm = 0;
      scale = std::min(1., scale * 1.08);
      resize(W, H, dens);
    }
  }
}
/** is there water to mirror anything in this picture */
bool View::waterNear() const {
  for (int i = -6; i <= 6; i++)
    for (int j = -6; j <= 6; j++) {
      const double x = g.x + i * 6, z = g.z + j * 6;
      if (seen(x, z, 4) && g.world->isWater(x, z)) return true;
    }
  return false;
}
