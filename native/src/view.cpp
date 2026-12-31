/** The picture: what stands where, the camera, light, one frame. */
#include "view_in.h"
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
      o.fade = o.tight = true;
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
  base.fade = base.tight = L > 0 && vl == 9;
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
    } else if (s.t == "gate" || s.t == "fencegate") {
      add(s.t);
      const Vec2d p = at(-.77, 0);
      double& now = swingD.try_emplace(s.id, std::pair{o, 0.}).first->second.first;
      put(s.t + "_leaf", p.x, s.y, p.z, a + now, 1, base);
      leaves[s.id] = {l.back(), p.x, s.y, p.z, a, s.id, base};
    } else if (s.t == "wall_arch") {
      put(low ? "wall_arch_cut" : "wall_arch", s.x, s.y, s.z, a, 1, sh);
    } else add(low ? s.t == "wall_stone" ? Str("wall_stone_cut") : s.t == "wall_glass" ? Str("wall_glass_cut") : Str("wall_cut") : s.t);
    if (L > 0 && holds(s.t) && s.t != "wall_stone") put("wall_sill", s.x, s.y, s.z, a, 1, base); // no draught between the storeys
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
    o.tight = true;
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
        o2.fade = o2.tight = s.d->as == "hearth";
        put(starts(m, "bx_") ? m + "_" + s.t : m, s.x, s.y, s.z, a, 1, o2);
      }
    }
    flue(s, l, base);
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
      if (s->l || s->t == "stairs" || s->d->flue.kind) redo.insert(id);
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
  const auto& all = roofing();
  std::set<int> hide;
  if (under)
    for (const RoofForm& f : all)
      if (f.l >= lv)
        for (const RoofForm::Tile& t : f.tiles)
          if (over.count(ck(t.x, t.z)) || t.id == under->id) {
            hide.insert(f.key);
            break;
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
    if (roofV != st.version || roofLaid != rs) layRoofs(rs);
    roofV = st.version;
    roofRoom = rk;
    for (int h : roofs) pools.del(h);
    roofs.clear();
    for (const RoofForm& f : all)
      if (!hide.count(f.key)) {
        for (const auto& p : roofParts[(size_t)f.key - 1]) {
          Look3 o;
          o.fade = o.tight = true;
          o.snow = 0;
          o.p1 = p.c;
          o.p2 = p.c2;
          roofs.push_back(pools.add(p.name, p.at.x, p.at.y, p.at.z, 0, 1, o));
        }
        for (const V4& e : eaves[(size_t)f.key - 1]) {
          Look3 o;
          o.fade = o.tight = true;
          o.sway = 1.5;
          roofs.push_back(pools.add("roof_fringe", e.x, e.y, e.z, e.w, 1, o));
        }
      }
  }
  for (int id : redo)
    if (const Struct* s = st.get(id)) structure(*s);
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
Struct* View::over(double px, double py, double* far) {
  const Ray q = ray(px, py);
  Struct* b = nullptr;
  double bd = 1e9;
  g.st->structsNear(g.x, g.z, 11, [&](Struct& s) {
    if (s.d->hidden || s.ever) return;
    double d = 1e9;
    if (s.t == "roof") {
      if (inside > .5 || s.l > vl) return;
      double h = 0;
      for (const RoofForm& f : roofing())
        if (const RoofForm::Tile* t = f.tile(cellOf(s.x), cellOf(s.z)); t && t->id == s.id) h = f.h(*t, s.x, s.z);
      const double lo[3] = {s.x - 1, s.y + h - .5, s.z - 1}, hi[3] = {s.x + 1, s.y + h + .7, s.z + 1}, O[3] = {q.o.x, q.o.y, q.o.z},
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
  if (far) *far = bd;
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
  // behind a house more of it is let through than when one only stands beside it
  if (--hidIn <= 0) {
    hidIn = 6;
    hidTo = 0;
    for (double h : {.5, 1.5}) {
      const V3 b(g.x, g.y + h, g.z);
      const Dot d = project(b.x, b.y, b.z);
      double t = 1e9;
      if (d.ok && over(d.x, d.y, &t) && t < len(b - eye) - 1) hidTo += .5;
    }
  }
  hid = lrp(hid, hidTo, 1 - std::exp(-rdt * 7));
  f.focus = V4(V3(g.x, g.y, g.z), hearth.on || bath.on || take.on ? 0 : 1 + hid);
  findWater();
  r.water_ = q.mirror && !r.wet.empty();
  light(dt);
}
void View::light(double dt) {
  const Weather& w = g.w;
  const double t = g.t, alt = sunAlt(t), day = dayLight(t), cl = w.cloud, hr = (hourOf(t) - 12) / 24 * PI * 2,
               sunUp = smooth(-3.5, 2.5, alt);
  const bool moon = alt < -8;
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
  // while the sun is just under the ridge the whole southern sky is a lamp: rose light from low down, long soft shade
  const double tw = moon ? 0 : smooth(-8.4, -4.5, alt) * (1 - sunUp);
  const V3 sc = moon ? V3(.56, .70, 1) : mix(SUNC(alt), V3(1, .80, .78), tw);
  const double sunI = moon ? 1.35 * smooth(-7.6, -11, alt) * (1 - cl * .7) : 3.5 * sunUp * (1 - cl * .82) + 1.15 * tw * (1 - cl * .7);
  const V3 sky = mix(SKYC(alt), V3(.62, .68, .76), cl * .4 * day), gnd = GNDC(alt);
  const double hemi = lrp(1.24, 1.42, day) * lrp(1, .8, cl * (1 - day)) * lrp(1, .62, inside * .8);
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
      f.lampBox[i] = {};
      f.lampCol[i] = {};
      continue;
    }
    const Lamp& l = lamps[i];
    const double fl =
        1 + (std::sin(time * 11 + l.x * 7) * .5 + std::sin(time * 23 + l.z * 5) * .3 + std::sin(time * 5.3 + l.x) * .4) * l.flick;
    f.lampAt[i] = {l.x, l.y, l.z, l.r};
    f.lampBox[i] = {};
    if (const Room* q = l.loose ? nullptr : g.st->roomAt(l.x, l.z, l.y - .5); q && q->closed && !q->cells.empty()) {
      V4& b = f.lampBox[i];
      b = {1e6, 1e6, -1e6, -1e6};
      for (int k : q->cells) {
        const Cell c = unck(k);
        b.x = std::min(b.x, (float)(c.x * CELL));
        b.y = std::min(b.y, (float)(c.z * CELL));
        b.z = std::max(b.z, (float)((c.x + 1) * CELL));
        b.w = std::max(b.w, (float)((c.z + 1) * CELL));
      }
    }
    f.lampCol[i] = V4(hexc(l.c) * (l.i * fl * lrp(1.15, .5, day * (1 - inside * .6)) * clamp((46 - dist(l.x, l.z, g.x, g.z)) / 10)), 0);
  }
  const double ws = w.wind * 11, amt = w.snow < .04 ? 0 : clamp(w.snow * (w.kind == Sky::Blizzard ? 1 : .62));
  fx.embers = sparks;
  fx.gale = (1 - inside) * clamp((w.wind - .34) * 1.9) * clamp(g.st->snow.deep * 5);
  fx.update(dt, focus, std::sin(w.windDir) * ws, std::cos(w.windDir) * ws, amt, mix(sky, V3(1), .35 + day * .4), inside * .93);
  const double warm = g.vit(V_WARM, 90), top = g.vit(V_TOP, 100), hp = g.vit(V_HP, 100) / (top ? top : 100) * 100;
  Post& p = r.post;
  p.expose = lrp(lrp(1.42, 1.20, day), lrp(1.95, 1.45, day), inside);
  p.grey = clamp((26 - warm) / 26) * .55 + (isPolarNight(t) ? .05 : 0);
  p.vig = stormy * .25 + (1 - day) * .3;
  p.red = clamp((38 - hp) / 38) * .55 * (.75 + .25 * std::sin(time * 5));
  p.tint = {1 + inside * .05, 1, 1 - inside * .05};
  p.bloom = lrp(.34, .14, day) * lrp(1, .35, hearth.in);
  p.expose *= lrp(1, .82, hearth.in);
  if (!q.aces) p.expose *= lrp(1, .80, sunUp * (1 - inside)); // without the film curve bright snow would burn out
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
/** the squares of eight metres in sight that hold any water. Land does not move, so each square is looked at once */
void View::findWater() {
  constexpr double T = 8;
  constexpr int N = (int)(HALF * 2 / T) + 40;
  if (wetMap.empty()) wetMap.assign((size_t)N * N, 0);
  const int cx = ifloor(g.x / T), cz = ifloor(g.z / T), R = 16;
  const float* m = vp.m;
  std::vector<V3> l;
  for (int i = cx - R; i <= cx + R; i++)
    for (int j = cz - R; j <= cz + R; j++) {
      const double x = i * T, z = j * T;
      { // against the sides of the picture, with a square's half diagonal to spare
        const float X = (float)(x + T / 2), Z = (float)(z + T / 2), cX = m[0] * X + m[8] * Z + m[12], cY = m[1] * X + m[9] * Z + m[13],
                    W_ = m[3] * X + m[11] * Z + m[15], e = 6.f * (1 + std::fabs(m[0]) + std::fabs(m[5]));
        if (W_ < -e || std::fabs(cX) > W_ + e || std::fabs(cY) > W_ + e) continue;
      }
      const int a = i + N / 2, b = j + N / 2;
      if (a < 0 || b < 0 || a >= N || b >= N) continue;
      char& w = wetMap[(size_t)b * N + a];
      if (!w) {
        w = 1;
        for (double u = 0; u <= T && w == 1; u += 1)
          for (double v = 0; v <= T && w == 1; v += 1)
            if (g.world->height(x + u, z + v) < .12) w = 2;
      }
      if (w < 2) continue;
      const V3 p(x, 0, z), r_(x + T, 0, z), f(x, 0, z + T), e(x + T, 0, z + T);
      for (const V3& c : {p, f, r_, r_, f, e}) l.push_back(c);
    }
  if (l.size() == r.wet.size() && (l.empty() || !memcmp(l.data(), r.wet.data(), l.size() * sizeof(V3)))) return;
  r.wet.swap(l);
  r.wetV = 1;
}
