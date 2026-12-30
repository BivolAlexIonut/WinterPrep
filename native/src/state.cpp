#include "state.h"
static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
static int ekey(int cx, int cz, int v, int l) { return ck(cx, cz, l) * 2 + v; }
double upSum(const Struct& s, double Upg::* k) {
  double a = 0;
  for (const auto& u : s.up)
    if (const Upg* q = D.upg.get(u)) a += q->*k;
  return a;
}
double upMul(const Struct& s, double Upg::* k) {
  double a = 1;
  for (const auto& u : s.up)
    if (const Upg* q = D.upg.get(u)) a *= q->*k;
  return a;
}
bool fits(const Str& t, const Str& i) {
  const BuildDef* b = D.build.get(t);
  const ItemDef* d = D.items.get(i);
  if (!b || !d) return true;
  if (!b->accept.empty()) return has(b->accept, i);
  const Str& a = b->acceptKind;
  if (a.empty()) return true;
  if (a == "food") return d->food || d->water || i == "flour" || i == "beans" || i == "chaga";
  if (a == "wear") return d->wear >= 0;
  return !d->tool.empty() || d->mul || d->wear == OFF;
}

J Struct::json() const {
  J s = J::obj();
  if (!up.empty()) s.set("up", J::list(up));
  if (c) s.set("c", c);
  if (c2) s.set("c2", c2);
  if (cb) s.set("cb", cb);
  if (hasInv) s.set("inv", invJson(inv));
  if (d->hasFire || t == "varde" || t == "flarefire") {
    s.set("lit", lit);
    s.set("fuel", fuel);
    if (hot != 1) s.set("hot", hot);
    bool any = false;
    for (const Spit& q : ck)
      if (q) any = true;
    if (any) {
      J l = J::arr();
      for (const Spit& q : ck) l.push(q.json());
      s.set("ck", l);
    }
  }
  if (ever) s.set("ever", true);
  if (open) s.set("open", true);
  if (full) s.set("full", true);
  if (emb) s.set("emb", emb);
  if (res) s.set("res", res);
  if (ket >= 0) s.set("ket", ket);
  if (at) s.set("at", at);
  if (die) s.set("die", die);
  if (n || t == "tracks" || t == "page" || t == "fishtrap") s.set("n", n);
  if (t == "varde" || wood) s.set("wood", r3(wood));
  if (t == "varde" || resin) s.set("resin", r3(resin));
  if (!rune.empty()) s.set("rune", rune);
  if (!text.empty()) s.set("x", text);
  if (!name.empty()) s.set("name", name);
  if (!h.empty()) {
    J l = J::arr();
    for (const auto& q : h) l.push(J::obj({{"i", q.i}, {"t", q.t}}));
    s.set("h", l);
  }
  J j = J::obj({{"id", id}, {"t", t}, {"x", x}, {"z", z}, {"y", y}, {"r", r}, {"hp", hp}});
  if (l) j.set("l", l);
  j.set("s", std::move(s));
  return j;
}
Struct Struct::from(const J& j) {
  Struct o;
  o.id = j["id"].i();
  o.t = j["t"].str();
  o.d = D.build.get(o.t);
  o.x = j["x"].num();
  o.z = j["z"].num();
  o.y = j["y"].num();
  o.r = j["r"].num();
  o.hp = j["hp"].num();
  o.l = j["l"].i();
  const J& s = j["s"];
  for (const auto& u : s["up"].items()) o.up.push_back(u.str());
  o.c = s["c"].i();
  o.c2 = s["c2"].i();
  o.cb = s["cb"].num();
  o.hasInv = s["inv"].isArr();
  o.inv = invFrom(s["inv"]);
  o.lit = (bool)s["lit"];
  o.ever = (bool)s["ever"];
  o.open = (bool)s["open"];
  o.full = (bool)s["full"];
  o.fuel = s["fuel"].num();
  o.hot = s["hot"].num(1);
  for (const J& q : s["ck"].items()) o.ck.push_back(Spit::from(q));
  o.emb = s["emb"].num();
  o.res = s["res"].num();
  o.ket = s["ket"].num(-1);
  o.at = s["at"].num();
  o.die = s["die"].num();
  o.n = s["n"].i();
  o.wood = s["wood"].num();
  o.resin = s["resin"].num();
  o.rune = s["rune"].str();
  o.text = s["x"].str();
  o.name = s["name"].str();
  for (const auto& q : s["h"].items()) o.h.push_back({q["i"].str(), q["t"].num()});
  return o;
}
J Ground::json() const {
  J j = J::obj({{"id", id}, {"i", i}, {"n", n}, {"x", x}, {"z", z}});
  if (d >= 0) j.set("d", d);
  if (!u.empty()) j.set("u", J::list(u));
  if (high) j.set("y", y);
  if (c.any()) j.set("c", c.json());
  return j;
}
Ground Ground::from(const J& j) {
  Ground g;
  const Stack s = Stack::from(j);
  g.id = j["id"].i();
  g.i = s.i;
  g.n = s.n;
  g.d = s.d;
  g.u = s.u;
  g.c = s.c;
  g.x = j["x"].num();
  g.z = j["z"].num();
  g.high = j.has("y") && j["y"].num();
  g.y = j["y"].num();
  return g;
}
J NodeState::json() const { return gone >= 0 ? J::obj({{"gone", gone}}) : J::obj({{"hp", hp}}); }
NodeState NodeState::from(const J& j) {
  NodeState n;
  n.hp = j["hp"].num(-1);
  n.gone = j["gone"].num(-1);
  return n;
}

// ---------------------------------------------------------------- shapes
struct Push {
  double x = 0, z = 0;
  bool hit = false;
};
static Push obb(double px, double pz, double r, double cx, double cz, double a, double hx, double hz) {
  const double c = m::cos(a), s = m::sin(a), dx = px - cx, dz = pz - cz, lx = dx * c - dz * s, lz = dx * s + dz * c,
               qx = clamp(lx, -hx, hx), qz = clamp(lz, -hz, hz);
  double ox = lx - qx, oz = lz - qz;
  const double d = m::hypot(ox, oz);
  if (d >= r) return {};
  if (d > 1e-5) {
    const double k = (r - d) / d;
    ox *= k;
    oz *= k;
  } else {
    const double ex = hx - std::fabs(lx), ez = hz - std::fabs(lz);
    if (ex < ez) {
      ox = (lx < 0 ? -1 : 1) * (ex + r);
      oz = 0;
    } else {
      ox = 0;
      oz = (lz < 0 ? -1 : 1) * (ez + r);
    }
  }
  return {ox * c + oz * s, -ox * s + oz * c, true};
}
struct Quad {
  Vec2d p[4];
};
static Quad corners(double x, double z, double a, double hx, double hz) {
  const double c = m::cos(a), s = m::sin(a);
  Quad q;
  const double U[4][2] = {{hx, hz}, {-hx, hz}, {-hx, -hz}, {hx, -hz}};
  for (int i = 0; i < 4; i++) q.p[i] = {x + U[i][0] * c + U[i][1] * s, z - U[i][0] * s + U[i][1] * c};
  return q;
}
static bool sat(const Quad& A, const Quad& B) {
  for (const Quad* P : {&A, &B})
    for (int i = 0; i < 2; i++) {
      const double nx = P->p[i + 1].z - P->p[i].z, nz = P->p[i].x - P->p[i + 1].x;
      double a0 = 1e9, a1 = -1e9, b0 = 1e9, b1 = -1e9;
      for (const auto& p : A.p) {
        const double d = p.x * nx + p.z * nz;
        a0 = std::min(a0, d);
        a1 = std::max(a1, d);
      }
      for (const auto& p : B.p) {
        const double d = p.x * nx + p.z * nz;
        b0 = std::min(b0, d);
        b1 = std::max(b1, d);
      }
      if (a1 <= b0 + 1e-4 || b1 <= a0 + 1e-4) return false;
    }
  return true;
}

// ---------------------------------------------------------------- the index of pieces
int WorldState::edgeKey(const Struct& s) {
  return s.r == 0 ? ekey(cellOf(s.x), (int)m::round(s.z / CELL), 0, s.l) : ekey((int)m::round(s.x / CELL), cellOf(s.z), 1, s.l);
}
void WorldState::link(Struct* s) {
  if (s->t == "snowfence" || s->t == "pathstone" || s->d->tent) shields++;
  if (s->d->hasFire && s->d->fire.heat > 35 && s->d->cat != "Camp" && !s->ever) snow.yards.push_back({s->id, {s->x, s->z}});
  sb[key(s->x, s->z)].push_back(s);
  const int k = ck(cellOf(s->x), cellOf(s->z), s->l);
  switch (s->d->kind) {
    case Kind::Cell: (s->t == "roof" ? roofs : floors)[k] = s; break;
    case Kind::Stair: stairs[k] = s; break;
    case Kind::Edge: edges[edgeKey(*s)] = s; break;
    default: break;
  }
  version++;
}
void WorldState::unlink(Struct* s) {
  if (s->t == "snowfence" || s->t == "pathstone" || s->d->tent) shields--;
  for (size_t i = 0; i < snow.yards.size(); i++)
    if (snow.yards[i].first == s->id) {
      snow.yards.erase(snow.yards.begin() + i);
      break;
    }
  auto& l = sb[key(s->x, s->z)];
  l.erase(std::remove(l.begin(), l.end(), s), l.end());
  const int k = ck(cellOf(s->x), cellOf(s->z), s->l);
  auto drop = [&](std::map<int, Struct*>& m, int k) {
    auto i = m.find(k);
    if (i != m.end() && i->second == s) m.erase(i);
  };
  switch (s->d->kind) {
    case Kind::Cell: drop(s->t == "roof" ? roofs : floors, k); break;
    case Kind::Stair: drop(stairs, k); break;
    case Kind::Edge: drop(edges, edgeKey(*s)); break;
    default: break;
  }
  version++;
}
Struct* WorldState::add(Struct s) {
  if (!s.d) s.d = D.build.get(s.t);
  if (!s.d) return nullptr;
  const int id = s.id;
  if (Struct* o = get(id)) {
    unlink(o);
    structs.erase(id);
  }
  auto& p = structs[id] = std::make_unique<Struct>(std::move(s));
  link(p.get());
  return p.get();
}
bool WorldState::remove(int id) {
  Struct* s = get(id);
  if (!s) return false;
  unlink(s);
  structs.erase(id);
  return true;
}
Struct* WorldState::side(int cx, int cz, int k, int l) const {
  return at(edges, k == 0 ? ekey(cx, cz, 0, l) : k == 2 ? ekey(cx, cz + 1, 0, l) : k == 3 ? ekey(cx, cz, 1, l) : ekey(cx + 1, cz, 1, l));
}
double WorldState::ramp(const Struct& s, double x, double z) const {
  const double a = yawOf(s);
  return s.y + clamp(((x - s.x) * m::sin(a) + (z - s.z) * m::cos(a)) / 2 + .5) * STOREY;
}
int WorldState::level(double x, double z, double y) const {
  if (floors.empty()) return 0;
  const int cx = cellOf(x), cz = cellOf(z);
  for (int l = STOREYS - 1; l > 0; l--) {
    const Struct* f = at(floors, ck(cx, cz, l));
    if (f && f->y + FLOOR_TOP <= y + STEP) return l;
    const Struct* s = at(stairs, ck(cx, cz, l - 1));
    if (s && y > s->y + STOREY * .55) return l;
  }
  return 0;
}
Struct* WorldState::roofFrom(double x, double z, int l0) const {
  const int cx = cellOf(x), cz = cellOf(z);
  for (int l = l0; l < STOREYS; l++) {
    if (Struct* r = at(roofs, ck(cx, cz, l))) return r;
    if (Struct* f = at(floors, ck(cx, cz, l + 1))) return f;
  }
  return nullptr;
}
double WorldState::stand(double x, double z, double y) const {
  if (!floors.empty()) {
    const int cx = cellOf(x), cz = cellOf(z);
    double best = -1e9;
    for (int l = 0; l < STOREYS; l++) {
      const int k = ck(cx, cz, l);
      if (const Struct* f = at(floors, k)) {
        const double h = f->y + FLOOR_TOP;
        if (h <= y + STEP && h > best) best = h;
      }
      if (const Struct* s = at(stairs, k)) {
        const double h = ramp(*s, x, z);
        if (h <= y + STEP && h > best) best = h;
      }
    }
    if (best > -1e8) return best;
  }
  return ground(x, z);
}
bool WorldState::decked(double x, double z, double y) const {
  return floors.count(ck(cellOf(x), cellOf(z), level(x, z, y))) || climbing(x, z, y);
}
bool WorldState::climbing(double x, double z, double y) const {
  for (int l = 0; l < STOREYS - 1; l++) {
    const Struct* s = at(stairs, ck(cellOf(x), cellOf(z), l));
    if (s && std::fabs(ramp(*s, x, z) - y) < .5) return true;
  }
  return false;
}
bool WorldState::aloft(double x, double z, double y) const { return y > ground(x, z) + .3 && stand(x, z, y) > y - .5; }
bool WorldState::barred(double x, double z, double y, bool up) const {
  if (!floors.empty()) {
    if (const Struct* f = floorAt(x, z)) {
      if (f->y + FLOOR_TOP > y + STEP) return true;
    } else if (stoopAt(x, z) > y + STEP) return true;
  }
  const int cx = cellOf(x), cz = cellOf(z);
  for (int l = 0; l < STOREYS - 1; l++) {
    const Struct* s = at(stairs, ck(cx, cz, l));
    if (s && y > s->y - .4) {
      const double h = ramp(*s, x, z);
      if (h > y + STEP && y < s->y + STOREY - .3) return true;
    }
  }
  return up && stand(x, z, y) < y - .8;
}
const std::vector<Stoop>& WorldState::stoops() const {
  if (stoopV == version) return stoopL;
  stoopV = version;
  stoopL.clear();
  for (const auto& [k, s] : edges) {
    if (s->l || (s->t != "wall_door" && s->t != "wall_arch" && s->t != "steps")) continue;
    const double nx = s->r ? 1 : 0, nz = s->r ? 0 : 1;
    const Struct *a = floorAt(s->x + nx * .5, s->z + nz * .5), *b = floorAt(s->x - nx * .5, s->z - nz * .5);
    if ((a != nullptr) == (b != nullptr)) continue;
    const double g = a ? -1 : 1;
    Stoop q;
    q.id = s->id;
    q.x = s->x + nx * g * .1;
    q.z = s->z + nz * g * .1;
    q.nx = nx * g;
    q.nz = nz * g;
    q.top = (a ? a : b)->y + FLOOR_TOP;
    int n = 0;
    bool lands = false;
    for (double lift : {.2, .26, .33}) {
      q.lift = lift;
      for (n = 0; n < 20 && !lands; n++) {
        const double u = (n + .5) * RUN, x = q.x + q.nx * u, z = q.z + q.nz * u;
        if (floorAt(x, z) || q.top - (n + 1) * lift <= world->surface(x, z) + .06) {
          lands = true;
          break;
        }
      }
      if (lands) break;
    }
    if (!lands) continue; /* the hill falls away faster than any stairs: a door over a drop */
    if (q.top - world->surface(q.x + q.nx * .35, q.z + q.nz * .35) < .24) n = 0;
    q.n = n;
    if (n) stoopL.push_back(q);
  }
  return stoopL;
}
double WorldState::stoopAt(double x, double z) const {
  double h = -1e9;
  if (edges.empty()) return h;
  for (const Stoop& q : stoops()) {
    const double dx = x - q.x, dz = z - q.z, u = dx * q.nx + dz * q.nz;
    if (u < -.12 || u > (q.n + .6) * RUN || std::fabs(dx * q.nz - dz * q.nx) > WIDE) continue;
    h = std::max(h, q.top - std::max(0., u) / RUN * q.lift);
  }
  return h;
}
double WorldState::ground(double x, double z) const {
  if (const Struct* f = floorAt(x, z)) return f->y + FLOOR_TOP;
  const Poi& b = world->bridge();
  const double h = std::max(world->surface(x, z), stoopAt(x, z));
  if (std::fabs(x - b.x) < 6.4 && std::fabs(z - b.z) < 6.4 && dist(x, z, b.x, b.z) < 6.4) {
    const double c = m::cos(b.rot), s = m::sin(b.rot), lx = (x - b.x) * c - (z - b.z) * s, lz = (x - b.x) * s + (z - b.z) * c;
    if (std::fabs(lx) < 1 && std::fabs(lz) < 6) {
      const double e = std::fabs(lz) - 4.05;
      return e <= 0 ? std::max(b.y + .34, h) : std::max(h, b.y + .34 - e * .56);
    }
  }
  return h;
}

// ---------------------------------------------------------------- collision
Vec2d WorldState::collide(double x, double z, double r, bool, double y) const {
  const World& w = *world;
  const double L = HALF - 14;
  x = clamp(x, -L, L);
  z = clamp(z, -L, L);
  auto shove = [&](const Push& o) {
    if (o.hit) {
      x += o.x;
      z += o.z;
    }
  };
  for (int pass = 0; pass < 2; pass++) {
    w.near(x, z, r + 2.2, [&](const Node& n) {
      if (!n.d->block || gone(n.id)) return;
      const double rr = n.d->r * n.s + r, dx = x - n.x, dz = z - n.z, q = dx * dx + dz * dz;
      if (q < rr * rr && q > 1e-8) {
        const double l = std::sqrt(q), k = (rr - l) / l;
        x += dx * k;
        z += dz * k;
      }
    });
    for (const Poi& p : w.pois)
      if (!p.boxes.empty() && std::fabs(p.x - x) < 14 && std::fabs(p.z - z) < 14)
        for (const Box& b : p.boxes) {
          const double c = m::cos(p.rot), s = m::sin(p.rot);
          shove(obb(x, z, r, p.x + b.ox * c + b.oz * s, p.z - b.ox * s + b.oz * c, p.rot, b.hx, b.hz));
        }
    structsNear(x, z, r + 2.6, [&](const Struct& s) {
      const BuildDef& d = *s.d;
      const bool edge = d.kind == Kind::Edge;
      if (s.y > y + 1.5 || s.y + (edge ? 2.3 : 1.1) < y + .15) return;
      if (edge) {
        if (s.t == "steps") return;
        const double a = yawOf(s);
        const bool arch = s.t == "wall_arch";
        if (isDoor(s.t) || arch) {
          const double c = m::cos(a), q = m::sin(a);
          for (double e : {-.8, 0., .8}) {
            if (!e && (s.open || arch || ajar)) continue;
            shove(obb(x, z, r, s.x + e * c, s.z - e * q, a, e ? .27 : .55, .14));
          }
          return;
        }
        shove(obb(x, z, r, s.x, s.z, a, 1.04, s.t == "fence" || s.t == "railing" ? .08 : .15));
      } else if (d.shell) {
        const double dx = x - s.x, dz = z - s.z, l = m::hypot(dx, dz), a = std::fabs(wrapPi(m::atan2(dx, dz) - s.r));
        if (std::fabs(l - d.shell) < r + .08 && l > 1e-4 && a > .34) {
          const double to = l < d.shell ? d.shell - r - .08 : d.shell + r + .08;
          x = s.x + dx / l * to;
          z = s.z + dz / l * to;
        }
      } else if (d.kind == Kind::Free && d.hasBox && d.box[0] > .05) shove(obb(x, z, r, s.x, s.z, s.r, d.box[0], d.box[1]));
    });
  }
  return {x, z};
}
Pos WorldState::move(double x, double z, double dx, double dz, double r, bool mob, double y) const {
  if (const Struct* f = floors.empty() ? nullptr : floorAt(x, z))
    if (y < f->y + FLOOR_TOP - STEP) y = f->y + FLOOR_TOP;
  const int n = std::max(1, iceil(m::hypot(dx, dz) / .22));
  for (int i = 0; i < n; i++) {
    Vec2d q = collide(x + dx / n, z + dz / n, r, mob, y);
    double nx = q.x, nz = q.z;
    const bool up = aloft(x, z, y);
    if (barred(nx, nz, y, up)) {
      if (!barred(nx, z, y, up)) nz = z;
      else if (!barred(x, nz, y, up)) nx = x;
      else break;
    }
    const double h0 = y, h1 = stand(nx, nz, y), l = m::hypot(nx - x, nz - z);
    if (l > 1e-4 && !up && !floorAt(nx, nz) && !floorAt(x, z) && (h1 - h0) / l > 1.25 &&
        stoopAt(nx, nz) < -1e8) { // too steep: slide along the contour
      const double gx = ground(x + .3, z) - ground(x - .3, z), gz = ground(x, z + .3) - ground(x, z - .3);
      double g = m::hypot(gx, gz);
      if (!g) g = 1;
      const double k = ((nx - x) * gx + (nz - z) * gz) / g;
      nx -= gx / g * k;
      nz -= gz / g * k;
      q = collide(nx, nz, r, mob, y);
      nx = q.x;
      nz = q.z;
      double e = m::hypot(nx - x, nz - z);
      if (!e) e = 1;
      if ((ground(nx, nz) - h0) / e > 1.3) break;
    }
    x = nx;
    z = nz;
    y = stand(x, z, y);
  }
  return {x, z, y};
}
bool WorldState::sight(double ax, double az, double bx, double bz, double y) const {
  if (edges.empty()) return true;
  const int n = iceil(dist(ax, az, bx, bz) / .5);
  for (int i = 1; i < n; i++) {
    const double x = ax + (bx - ax) * i / n, z = az + (bz - az) * i / n;
    bool hit = false;
    structsNear(x, z, 1.2, [&](const Struct& s) {
      if (s.y < y + 1.6 && s.y + 2.2 > y + .6 && (isWall(s.t) || s.t == "palisade" || s.t == "gate") && !(isDoor(s.t) && s.open) &&
          obb(x, z, .05, s.x, s.z, yawOf(s), 1, .15).hit)
        hit = true;
    });
    if (hit) return false;
  }
  return true;
}

bool WorldState::apart(double x, double z, double y, double bx, double bz, double by) {
  if (edges.empty()) return false;
  const Room *a = roomAt(x, z, y), *b = roomAt(bx, bz, by);
  if (a != b && ((a && a->closed) || (b && b->closed))) return true;
  const double l = dist(x, z, bx, bz) - .3;
  if (l <= 0) return false;
  const int n = iceil(l / .18);
  for (int i = 1; i <= n; i++) {
    const double k = l * i / n / (l + .3), u = x + (bx - x) * k, v = z + (bz - z) * k;
    bool hit = false;
    structsNear(u, v, 1.2, [&](const Struct& s) {
      if (s.y < y + 1.6 && s.y + 2.2 > y + .6 && isWall(s.t) && !(isDoor(s.t) && s.open) && obb(u, v, .04, s.x, s.z, yawOf(s), 1, .13).hit)
        hit = true;
    });
    if (hit) return true;
  }
  return false;
}

// ---------------------------------------------------------------- rooms
void WorldState::buildRooms() {
  roomV = version;
  rooms.clear();
  roomList.clear();
  std::set<int> seen;
  auto here = [&](int x, int z, int l) { return floors.count(ck(x, z, l)) || open(x, z, l); };
  for (const auto& [k0, f0] : floors) {
    if (seen.count(k0)) continue;
    auto own = std::make_unique<Room>();
    Room& R = *own;
    R.id = f0->id;
    std::vector<Cell> q{unck(k0)};
    seen.insert(k0);
    double ins = 0;
    int faces = 0;
    auto go = [&](int x, int z, int l) {
      if (seen.insert(ck(x, z, l)).second) q.push_back({x, z, l});
    };
    while (!q.empty()) {
      const Cell c = q.back();
      q.pop_back();
      const int k = ck(c.x, c.z, c.l);
      Struct* f = at(floors, k);
      R.cells.push_back(k);
      R.x += c.x * 2 + 1;
      R.z += c.z * 2 + 1;
      const Struct* over = at(roofs, k);
      if (stairs.count(k)) go(c.x, c.z, c.l + 1);
      else if (over) {
        ins += upSum(*over, &Upg::ins);
        faces++;
      } else if (!floors.count(ck(c.x, c.z, c.l + 1))) R.closed = false;
      if (f) {
        if (!c.l) {
          ins += upSum(*f, &Upg::ins);
          faces++;
        }
        R.kos += std::min(1., upSum(*f, &Upg::kos));
      } else go(c.x, c.z, c.l - 1);
      for (int e = 0; e < 4; e++) {
        Struct* s = side(c.x, c.z, e, c.l);
        const int nx = c.x + DX[e], nz = c.z + DZ[e];
        if (s && isWall(s->t)) {
          if (s->t == "wall_door" && !has(R.doors, s)) {
            R.doors.push_back(s);
            if (s->open) R.openDoor = true;
          }
          if (!here(nx, nz, c.l)) {
            ins += upSum(*s, &Upg::ins) + (s->t == "wall_glass" ? -.08 : 0);
            faces++;
          }
          R.kos += upSum(*s, &Upg::kos) * .5;
          continue;
        }
        if (!here(nx, nz, c.l)) {
          R.closed = false;
          continue;
        }
        go(nx, nz, c.l);
      }
    }
    R.ins = clamp(ins / std::max(1, faces) * 1.9, 0, .7);
    R.x /= R.cells.size();
    R.z /= R.cells.size();
    if (R.cells.size() > 160) R.closed = false;
    for (int k : R.cells) rooms[k] = &R;
    roomList.push_back(std::move(own));
  }
  std::map<Room*, std::map<Str, int>> count;
  auto of = [&](int k) {
    auto i = rooms.find(k);
    return i == rooms.end() ? nullptr : i->second;
  };
  static const double less[4] = {1, .4, .2, .1};
  for (const auto& [id, p] : structs) {
    Struct& s = *p;
    const BuildDef& d = *s.d;
    if (d.kind == Kind::Cell || d.kind == Kind::Stair) continue;
    const double own = upSum(s, &Upg::kos);
    double x = s.x, z = s.z;
    if (d.kind == Kind::Wall) {
      x += m::sin(s.r) * .3;
      z += m::cos(s.r) * .3;
    }
    const bool edge = d.kind == Kind::Edge;
    auto add = [&](Room* r) {
      if (!r) return;
      if (d.hasFire && !has(r->fires, &s)) r->fires.push_back(&s);
      if (d.kos) {
        const int n = count[r][s.t]++;
        r->kos += (d.kos + (edge ? 0 : own) + (s.c && !edge ? 1 : 0)) * less[std::min(n, 3)];
      }
    };
    if (edge) {
      if (d.kos) {
        Room *a = of(ck(cellOf(x + (s.r ? .5 : 0)), cellOf(z + (s.r ? 0 : .5)), s.l)),
             *b = of(ck(cellOf(x - (s.r ? .5 : 0)), cellOf(z - (s.r ? 0 : .5)), s.l));
        add(a);
        if (b != a) add(b);
      }
    } else add(of(ck(cellOf(x), cellOf(z), s.l)));
  }
  for (auto& r : roomList) r->kos = std::min(100., m::round(r->kos));
}
Room* WorldState::room(double x, double z, int l) {
  if (roomV != version) buildRooms();
  auto i = rooms.find(ck(cellOf(x), cellOf(z), l));
  return i == rooms.end() ? nullptr : i->second;
}
const Struct* WorldState::tentAt(double x, double z) const {
  const Struct* b = nullptr;
  structsNear(x, z, 2.6, [&](const Struct& s) {
    if (s.d->tent && dist(s.x, s.z, x, z) < s.d->tent) b = &s;
  });
  return b;
}
double WorldState::shelter(double x, double z, double y) {
  if (tentAt(x, z)) return .97;
  bool lee = false;
  structsNear(x, z, 3, [&](const Struct& s) {
    if (s.t == "windbreak") lee = true;
  });
  for (const Poi& p : world->pois)
    if (p.shelter && dist(p.x, p.z, x, z) < p.shelter) return .92;
  const Room* r = roomAt(x, z, y);
  if (r && r->closed) return r->openDoor ? .8 : 1;
  const int l = level(x, z, y);
  double v = roofAt(x, z, y) ? .45 : 0;
  int walls = 0;
  structsNear(x, z, 2.6, [&](const Struct& s) {
    if (s.l == l && (isWall(s.t) || s.t == "palisade" || s.t == "gate")) walls++;
  });
  v += std::min(.3, walls * .1) + (lee ? .5 : 0);
  return std::min(.75, v);
}
bool WorldState::supported(int cx, int cz, int l) const {
  auto bears = [&](int x, int z) {
    for (int e = 0; e < 4; e++) {
      const Struct* w = side(x, z, e, l - 1);
      if (w && holds(w->t)) return true;
    }
    bool p = false;
    structsNear(x * 2 + 1, z * 2 + 1, 1.5, [&](const Struct& s) {
      if (s.t == "post" && s.l == l - 1 && std::fabs(s.x - x * 2 - 1) <= 1.05 && std::fabs(s.z - z * 2 - 1) <= 1.05) p = true;
    });
    return p;
  };
  std::vector<Cell> q{{cx, cz, 0}};
  std::set<int> seen{ck(cx, cz)};
  for (size_t i = 0; i < q.size(); i++) {
    const Cell c = q[i];
    if (bears(c.x, c.z)) return true;
    if (c.l < 2)
      for (int e = 0; e < 4; e++) {
        const int a = c.x + DX[e], b = c.z + DZ[e];
        if (floors.count(ck(a, b, l)) && seen.insert(ck(a, b)).second) q.push_back({a, b, c.l + 1});
      }
  }
  return false;
}
bool WorldState::stands(const Struct& s) const {
  const int l = s.l, cx = cellOf(s.x), cz = cellOf(s.z);
  const Kind k = s.d->kind;
  auto deck = [&](int x, int z) { return floors.count(ck(x, z, l)) > 0; };
  auto rim = [&](int x, int z) {
    if (!open(x, z, l)) return false;
    for (int e = 0; e < 4; e++)
      if (deck(x + DX[e], z + DZ[e])) return true;
    return false;
  };
  if (k == Kind::Wall) {
    bool on = false;
    structsNear(s.x, s.z, .85, [&](const Struct& q) {
      if (q.l == l && q.d->kind == Kind::Edge) on = true;
    });
    return on;
  }
  if (k == Kind::Cell && s.t != "roof") return !l || supported(cx, cz, l);
  if (s.t == "roof") return deck(cx, cz) || rim(cx, cz);
  if (k == Kind::Edge) {
    const int ax = s.r ? (int)m::round(s.x / 2) : cx, az = s.r ? cz : (int)m::round(s.z / 2), bx = s.r ? ax - 1 : ax,
              bz = s.r ? az : az - 1;
    return (!l && !isWall(s.t) && s.t != "wall_arch") || deck(ax, az) || deck(bx, bz) || rim(ax, az) || rim(bx, bz);
  }
  return k == Kind::Stair || l > 0 ? deck(cx, cz) : true;
}
/** everything that would hang in the air if this piece were gone */
std::vector<int> WorldState::orphans(const Struct& g) {
  Struct* s = get(g.id);
  const int v = version;
  if (s) unlink(s);
  std::vector<int> out;
  for (const auto& [id, q] : structs)
    if (q.get() != s && std::fabs(q->x - g.x) < 7 && std::fabs(q->z - g.z) < 7 && q->l >= g.l && !q->d->hidden && !stands(*q))
      out.push_back(id);
  if (s) {
    link(s);
    version = v + 1;
  }
  return out;
}

// ---------------------------------------------------------------- placing pieces
Placed WorldState::place(const Str& t, double x, double z, double rot, int l) const {
  const BuildDef* dp = D.build.get(t);
  const World& w = *world;
  const int cx = cellOf(x), cz = cellOf(z);
  if (t == "loft") l = std::min(l + 1, STOREYS - 1);
  const Struct* deck = at(floors, ck(cx, cz, l));
  const Struct* base = at(floors, ck(cx, cz, 0));
  const double here = deck ? deck->y + FLOOR_TOP : l ? (base ? base->y : w.surface(x, z)) + FLOOR_TOP + l * STOREY : ground(x, z);
  Placed p;
  p.x = x;
  p.z = z;
  p.y = here;
  p.r = rot;
  p.l = l;
  auto bad = [&](const Str& why) {
    Placed q = p;
    q.ok = false;
    q.why = why;
    return q;
  };
  auto done = [&](const Str& why) {
    Placed q = p;
    q.ok = why.empty();
    q.why = why;
    return q;
  };
  if (!dp) return bad("");
  const BuildDef& d = *dp;
  const double X = cx * 2 + 1, Z = cz * 2 + 1;
  Str why;
  auto clear = [](const Node& n) { return "Clear the " + lower(n.d->name) + " first"; };
  if (d.kind == Kind::Cell && t == "roof") {
    p.x = X;
    p.z = Z;
    p.r = 0;
    const Struct* f = deck;
    double fy;
    if (f) fy = f->y;
    else if (open(cx, cz, l)) fy = at(stairs, ck(cx, cz, l - 1))->y + STOREY - FLOOR_TOP;
    else {
      p.y = w.surface(X, Z) + 2.4 + l * STOREY;
      return bad("A roof needs a floor beneath it");
    }
    p.y = fy + FLOOR_TOP + 2.3;
    if (roofs.count(ck(cx, cz, l))) return bad("Already roofed");
    if (floors.count(ck(cx, cz, l + 1)) || stairs.count(ck(cx, cz, l))) return bad("There is a storey above");
    bool walls = false;
    structsNear(X, Z, 5.2, [&](const Struct& s) {
      if (holds(s.t) && s.l == l) walls = true;
    });
    return done(walls ? "" : "Raise a wall near by first");
  }
  if (d.kind == Kind::Cell && l > 0) {
    p.x = X;
    p.z = Z;
    p.r = 0;
    const Struct* below = at(floors, ck(cx, cz, l - 1));
    bool known = below;
    double y = below ? below->y + STOREY : 0;
    for (int e = 0; e < 4 && !known; e++) {
      const Struct* f = at(floors, ck(cx + DX[e], cz + DZ[e], l));
      if (!f) f = at(floors, ck(cx + DX[e], cz + DZ[e], l - 1));
      if (f) {
        y = f->y + (f->l == l ? 0 : STOREY);
        known = true;
      }
    }
    if (!known) return bad("Nothing to rest an upper floor on");
    p.y = y;
    if (deck) {
      p.y = y + .05;
      return bad("There is a floor here");
    }
    if (open(cx, cz, l)) return bad("The stairs come up here");
    if (!supported(cx, cz, l)) return bad("Needs walls or a post beneath");
    if (const Struct* r = at(roofs, ck(cx, cz, l - 1))) p.rm.push_back(r->id);
    return done("");
  }
  if (d.kind == Kind::Cell) {
    p.x = X;
    p.z = Z;
    p.r = 0;
    if (deck) {
      p.y = deck->y + .05;
      return bad("There is a floor here");
    }
    double lo = 1e9, hi = -1e9;
    static const int O[5][2] = {{0, 0}, {2, 0}, {0, 2}, {2, 2}, {1, 1}};
    for (const auto& o : O) {
      const double h = w.height(cx * 2 + o[0], cz * 2 + o[1]);
      lo = std::min(lo, h);
      hi = std::max(hi, h);
    }
    double y = hi + .06;
    {
      const Struct* by = nullptr;
      for (int e = 0; e < 4; e++)
        if (const Struct* f = at(floors, ck(cx + DX[e], cz + DZ[e])))
          if (!by || std::fabs(f->y - hi) < std::fabs(by->y - hi)) by = f;
      if (by) {
        y = by->y;
        if (hi - y > .95 && hi - y < 1.5) y += .6;
        else if (y - lo > 3.4 && y - lo < 4) y -= .6;
      }
    }
    p.y = y;
    if (lo < .15) {
      p.y = std::max(y, .1);
      return bad("Not on water or ice");
    }
    if (hi - y > .95) return bad("The hill rises too steeply here");
    if (y - lo > 3.4) return bad("Too high above the ground");
    w.near(X, Z, 2.4, [&](const Node& n) {
      if (n.d->block && !gone(n.id) && std::fabs(n.x - X) < 1 + n.d->r * .8 && std::fabs(n.z - Z) < 1 + n.d->r * .8) why = clear(n);
    });
    for (const Poi& q : w.pois)
      if (q.id != "start" && q.flat && dist(q.x, q.z, X, Z) < std::max(4., q.flat * .7)) why = "Too close to " + q.name;
    structsNear(X, Z, 2, [&](const Struct& s) {
      if (s.d->kind == Kind::Free && std::fabs(s.x - X) < 1.1 && std::fabs(s.z - Z) < 1.1)
        why = "The " + lower(s.d->name) + " is in the way";
    });
    return done(why);
  }
  if (d.kind == Kind::Stair) {
    const int r = (int)m::round(std::fmod(std::fmod(rot, 8) + 8, 8) / 2) % 4;
    p.x = X;
    p.z = Z;
    p.r = r;
    p.y = deck ? deck->y + FLOOR_TOP : here;
    if (!deck) return bad("Stairs stand on a floor");
    if (l >= STOREYS - 1) return bad("High enough");
    if (stairs.count(ck(cx, cz, l))) return bad("There are stairs here");
    if (open(cx, cz, l)) return bad("The stairs come up here");
    structsNear(X, Z, 1.6, [&](const Struct& s) {
      const bool in = s.d->kind == Kind::Free && std::fabs(s.x - X) < 1.05 && std::fabs(s.z - Z) < 1.05;
      if (s.l == l && in && !starts(s.t, "rug")) why = "The " + lower(s.d->name) + " is in the way";
      if (s.l == l + 1 && in) why = "Clear the floor above first";
    });
    static const int LO[4] = {0, 3, 2, 1}, HI[4] = {2, 1, 0, 3};
    const Struct *low = side(cx, cz, LO[r], l), *top = side(cx, cz, HI[r], l + 1);
    if (low && holds(low->t) && low->t != "wall_arch" && !isDoor(low->t)) why = "The lowest step needs open floor in front. Turn it with R";
    if (top && isWall(top->t) && !isDoor(top->t)) why = "A wall upstairs blocks the top step";
    if (stairs.count(ck(cx, cz, l + 1))) why = "Those stairs above need this floor";
    if (!why.empty()) return bad(why);
    if (const Struct* q = at(roofs, ck(cx, cz, l))) p.rm.push_back(q->id);
    if (const Struct* q = at(floors, ck(cx, cz, l + 1))) p.rm.push_back(q->id);
    return done("");
  }
  if (d.kind == Kind::Edge) {
    const double fx = x / 2 - cx, fz = z / 2 - cz, ds[4] = {fz, 1 - fx, 1 - fz, fx};
    int k = 0;
    for (int i = 1; i < 4; i++)
      if (ds[i] < ds[k]) k = i;
    const int r = k & 1;
    const double EX = k == 1 ? cx * 2 + 2 : k == 3 ? cx * 2 : cx * 2 + 1, EZ = k == 0 ? cz * 2 : k == 2 ? cz * 2 + 2 : cz * 2 + 1;
    const int ox = cx + DX[k], oz = cz + DZ[k];
    const Struct *f = deck ? deck : at(floors, ck(ox, oz, l)), *hole = open(cx, cz, l)   ? at(stairs, ck(cx, cz, l - 1))
                                                                       : open(ox, oz, l) ? at(stairs, ck(ox, oz, l - 1))
                                                                                         : nullptr;
    p.x = EX;
    p.z = EZ;
    p.r = r;
    p.y = f ? f->y + FLOOR_TOP : hole ? hole->y + STOREY : l ? here : w.surface(EX, EZ) - .05;
    if (side(cx, cz, k, l)) return bad("That side is taken");
    if (l && !f && !hole) return bad("Nothing up here to stand on");
    if (holds(t) && !f && !hole) return bad("Walls stand on a floor");
    if (t == "steps") {
      const Struct *A_ = at(floors, ck(cx, cz, 0)), *B_ = at(floors, ck(ox, oz, 0));
      if (l || (!A_ && !B_)) return bad("Steps lean against the side of a floor");
      if (A_ && B_) return bad("There is a floor on both sides");
      if ((A_ ? A_ : B_)->y + FLOOR_TOP -
              w.surface(EX + (EX - ((A_ ? cx : ox) * 2 + 1)) * .35, EZ + (EZ - ((A_ ? cz : oz) * 2 + 1)) * .35) <
          .24)
        return bad("The ground is level enough here");
    }
    if (!f && !hole && w.isWater(EX, EZ)) return bad("Not on ice");
    const Quad me = corners(EX, EZ, r * PI / 2, .95, .1);
    if (!l)
      w.near(EX, EZ, 2.2, [&](const Node& n) {
        if (n.d->block && !gone(n.id) && obb(n.x, n.z, n.d->r * .8, EX, EZ, r * PI / 2, 1, .12).hit) why = clear(n);
      });
    structsNear(EX, EZ, 2.6, [&](const Struct& s) {
      const BuildDef& q = *s.d;
      if (s.l == l && q.kind == Kind::Free && s.t != "post" && q.hasBox && q.box[0] > .1 &&
          sat(me, corners(s.x, s.z, s.r, q.box[0] - .06, q.box[1] - .06)))
        why = "The " + lower(q.name) + " is in the way";
    });
    if (t != "wall_arch") {
      static const int LO[4] = {0, 3, 2, 1}, HI[4] = {2, 1, 0, 3};
      const int T[2][3] = {{cx, cz, k}, {ox, oz, (k + 2) % 4}};
      for (const auto& q : T) {
        const Struct *lo = at(stairs, ck(q[0], q[1], l)), *up = l ? at(stairs, ck(q[0], q[1], l - 1)) : nullptr;
        if (lo && LO[(int)lo->r] == q[2] && !isDoor(t)) why = "That would block the stairs";
        if (up && HI[(int)up->r] == q[2] && !isDoor(t)) why = "That would block the stairs";
      }
    }
    return done(why);
  }
  if (d.kind == Kind::Wall) {
    const Struct* s = nullptr;
    double bd = 1.7;
    structsNear(x, z, 2.6, [&](const Struct& q) {
      if (q.l != l || !isWall(q.t) || q.t == "wall_door") return;
      const double n = q.r ? std::fabs(x - q.x) : std::fabs(z - q.z), a = q.r ? std::fabs(z - q.z) : std::fabs(x - q.x);
      if (a < 1.05 && n < bd) {
        bd = n;
        s = &q;
      }
    });
    if (!s) return bad("Point at a wall");
    const bool win = s->t == "wall_window" || s->t == "wall_glass";
    const int sg = (s->r ? x - s->x : z - s->z) >= 0 ? 1 : -1;
    const double along = d.window ? 0 : m::round(clamp(s->r ? z - s->z : x - s->x, -.6, .6) * 4) / 4;
    bool clad = false;
    for (const auto& u : s->up) {
      const Str& q = D.upg[u].slot;
      if (q == "inside" || q == "outside") clad = true;
    }
    const double off = .17 + (clad ? .06 : 0);
    if (s->r) {
      p.x = s->x + sg * off;
      p.z = s->z + along;
      p.r = sg * PI / 2;
    } else {
      p.x = s->x + along;
      p.z = s->z + sg * off;
      p.r = sg > 0 ? 0 : PI;
    }
    p.y = s->y;
    if (d.window && !win) why = "Curtains need a window";
    structsNear(p.x, p.z, .55, [&](const Struct& q) {
      if (q.l == l && q.d->kind == Kind::Wall && std::fabs(q.r - p.r) < .1 && q.d->high == d.high) why = "Something hangs here already";
    });
    return done(why);
  }
  // free-standing
  const double a = rot * PI / 4;
  if (deck) {
    x = m::round(x * 8) / 8;
    z = m::round(z * 8) / 8;
  }
  p.x = x;
  p.z = z;
  p.r = a;
  p.y = deck ? deck->y + FLOOR_TOP : here;
  if (!deck && !l && d.hasBox && std::min(d.box[0], d.box[1]) > .28 && !d.hasFire && d.cat != "Camp") {
    const double c0 = m::cos(a), s0 = m::sin(a);
    double top = p.y;
    for (int q = 0; q < 4; q++) {
      const double u = (q & 1 ? 1 : -1) * d.box[0], v = (q & 2 ? 1 : -1) * d.box[1];
      top = std::max(top, w.surface(x + u * c0 + v * s0, z - u * s0 + v * c0));
    }
    p.y = std::min(top, p.y + .7);
  }
  if (l && !deck) return bad(open(cx, cz, l) ? "Not over the stairs" : "Nothing up here to stand on");
  if (d.onice) {
    if (!w.isWater(x, z) || deck) return bad("Stand it on lake or fjord ice");
    if (w.ice(x, z, 99) < .5) return bad("Never freezes here");
  } else if (w.isWater(x, z) && !deck) return bad("Not on ice");
  if (!deck && w.slope(x, z) > .75) return bad("Too steep");
  if (t == "campfire" && deck && deck->t != "floor_stone") return bad("It would burn the floor. Use a stone floor or a hearth");
  if (t == "snowcave" && !deck && drift(x, z) < .7) return bad("The snow is not deep enough. It should reach your hips");
  if ((d.snowy || t == "snowman" || t == "snowlantern" || t == "snare") && deck) return bad("Needs snow");
  if (d.ceiling && !roofs.count(ck(cx, cz, l)) && !floors.count(ck(cx, cz, l + 1))) return bad("Hangs from a ceiling");
  const double hx = std::max(d.box[0], .12), hz = std::max(d.box[1], .12);
  const Quad me = corners(x, z, a, hx, hz);
  if (d.box[0] > .05 && stairs.count(ck(cx, cz, l))) why = "The stairs are here";
  if (!l)
    w.near(x, z, 2.4, [&](const Node& n) {
      if (n.d->block && !gone(n.id) && obb(n.x, n.z, n.d->r * n.s * .9, x, z, a, hx, hz).hit) why = clear(n);
    });
  auto layer = [](const Str& k, const BuildDef& q) { return starts(k, "rug") ? 1 : q.ceiling ? 2 : 0; };
  const int mine = layer(t, d);
  structsNear(x, z, 3, [&](const Struct& s) {
    if (s.l != l) return;
    const BuildDef& q = *s.d;
    if (q.kind == Kind::Edge) {
      if (t != "post" && sat(me, corners(s.x, s.z, yawOf(s), 1.02, .13))) why = "Too close to the wall";
    } else if (q.kind == Kind::Free) {
      const int o = layer(s.t, q);
      if (o != mine) return;
      if (sat(me, corners(s.x, s.z, s.r, std::max(q.box[0], o ? .5 : .1), std::max(q.box[1], o ? .4 : .1))))
        why = "Something is in the way";
    }
  });
  if (l && d.box[0] > .05)
    structsNear(x, z, 2.4, [&](const Struct& s) {
      const bool h = s.d->as == "hearth";
      if (s.l < l && (h || s.d->as == "stove" || s.d->as == "kakkel" || s.d->as == "saunastove") &&
          sat(me, corners(s.x - m::sin(s.r) * .14, s.z - m::cos(s.r) * .14, s.r, h ? .4 : .16, h ? .32 : .16)))
        why = "The chimney comes up here";
    });
  if (!l)
    for (const Poi& q : w.pois)
      for (const Box& b : q.boxes)
        if (dist(q.x, q.z, x, z) < 14 && obb(x, z, .4, q.x, q.z, q.rot, b.hx, b.hz).hit) why = "Something is in the way";
  return done(why);
}

std::map<int, RoofTile> roofPieces(WorldState& st) {
  std::map<int, RoofTile> out;
  std::set<int> seen;
  int region = 0;
  for (const auto& [k0, r0] : st.roofs) {
    if (seen.count(k0)) continue;
    region++;
    const int L = r0->l;
    struct C {
      int x, z;
      Struct* s;
    };
    std::vector<C> cells;
    std::vector<Cell> q{unck(k0)};
    seen.insert(k0);
    auto on = [&](int x, int z) { return st.roofs.count(ck(x, z, L)) > 0; };
    while (!q.empty()) {
      const Cell c = q.back();
      q.pop_back();
      cells.push_back({c.x, c.z, st.roofs[ck(c.x, c.z, L)]});
      for (int e = 0; e < 4; e++) {
        const int a = c.x + DX[e], b = c.z + DZ[e];
        if (on(a, b) && seen.insert(ck(a, b, L)).second) q.push_back({a, b, L});
      }
    }
    int x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;
    for (const auto& c : cells) {
      x0 = std::min(x0, c.x);
      x1 = std::max(x1, c.x);
      z0 = std::min(z0, c.z);
      z1 = std::max(z1, c.z);
    }
    const bool ax = x1 - x0 >= z1 - z0;
    constexpr double RISE = 1.1; // ridge along x?
    for (const auto& c : cells) {
      int a = 0, b = 0;
      if (ax) {
        while (on(c.x, c.z - a - 1)) a++;
        while (on(c.x, c.z + b + 1)) b++;
      } else {
        while (on(c.x - a - 1, c.z)) a++;
        while (on(c.x + b + 1, c.z)) b++;
      }
      RoofTile T;
      const int lv = std::min(a, b);
      const double y = c.s->y + lv * RISE, X = c.x * 2 + 1, Z = c.z * 2 + 1;
      const bool mid = a == b, near0 = a < b, eave = !lv;
      const double r = ax ? (near0 ? PI : 0) : (near0 ? -PI / 2 : PI / 2), ra = ax ? 0 : PI / 2;
      if (mid) T.pieces.push_back({eave ? "roof_ridge_eave" : "roof_ridge", X, y, Z, ra});
      else {
        T.pieces.push_back({eave ? "roof_eave" : "roof_slope", X, y, Z, r});
        if (std::abs(a - b) == 1 && near0) T.pieces.push_back({"roof_cap", X + (ax ? 0 : 1), y + RISE + .2, Z + (ax ? 1 : 0), ra});
      }
      for (int e : {-1, 1})
        if (!(ax ? on(c.x + e, c.z) : on(c.x, c.z + e))) {
          const double gx = X + (ax ? e : 0), gz = Z + (ax ? 0 : e), gr = ax ? (near0 ? PI : 0) : r;
          for (int i = 0; i < lv; i++) T.pieces.push_back({"gable_fill", gx, c.s->y + i * RISE, gz, ra});
          T.pieces.push_back({mid ? "gable_ridge" : "gable_slope", gx, y, gz, mid ? ra : gr});
          if (!mid) T.pieces.push_back({"bargeboard", gx + (ax ? e * .06 : 0), y - .02, gz + (ax ? 0 : e * .06), gr});
        }
      T.key = region;
      const Room* rm = st.roomAt(X, Z, c.s->y - 2.3);
      T.room = rm ? rm->id : -region;
      out[c.s->id] = std::move(T);
    }
  }
  return out;
}
