#include "grow.h"
static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
const std::vector<GrowPlan> GROWS{
    {"room", "Room", "wall_window",
     "A room against the outside of a wall. It gets floor, walls, windows and roof, and a way in from the house.", true, true, true, true,
     true, false, 3, 2},
    {"storey", "Storey", "loft", "The roof goes up and a floor goes in under it, with stairs. Over the whole house, or only a part of it.",
     true, true, true, false, false, true, 3, 3},
    {"tower", "Tower", "stairs", "A room with another room on top, and stairs between. From up there you see them coming.", true, true,
     true, true, true, false, 2, 3},
    {"veranda", "Veranda", "railing", "A deck along the wall with a roof on carved posts, and a railing round it. No walls.", true, true,
     false, false, false, false, 3, 1},
    {"balcony", "Balcony", "wall_glass", "Out from an upper storey, with a railing and a door.", true, true, false, false, false, false, 2,
     1},
    {"porch", "Porch", "wall_door", "A small hall with a door at each end. The cold stops there, and so does the snow on your boots.", true,
     true, true, true, true, false, 2, 1},
    {"sun", "Glass room", "wall_glass", "Tall windows on every side. In the dark months you lie there and look at the northern lights.",
     true, true, false, true, false, false, 3, 2},
    {"store", "Stone store", "wall_stone", "Thick stone, no windows and one heavy door. Nothing gets in, and nothing freezes.", true, true,
     false, true, false, false, 2, 2},
    {"open", "Open it up", "wall_arch", "Point at a wall between two rooms, and it becomes one large room, an arch or a door.", false,
     false, false, true, false, false, 1, 1}};
J GrowSpec::json() const {
  return J::obj({{"plan", plan},
                 {"w", w},
                 {"d", d},
                 {"floor", floor},
                 {"wall", wall},
                 {"way", way},
                 {"light", light},
                 {"out", out ? 1 : 0},
                 {"whole", whole ? 1 : 0},
                 {"p", c},
                 {"p2", c2},
                 {"rp", rc}});
}
GrowSpec GrowSpec::from(const J& j) {
  GrowSpec s;
  auto one = [](const Str& v, std::initializer_list<const char*> l) {
    for (const char* q : l)
      if (v == q) return v;
    return Str(*l.begin());
  };
  s.plan = one(j["plan"].str(), {"room", "storey", "tower", "veranda", "balcony", "porch", "sun", "store", "open"});
  s.floor = one(j["floor"].str(), {"floor", "floor_plank", "floor_stone"});
  s.wall = one(j["wall"].str(), {"wall", "wall_stone"});
  s.way = one(j["way"].str(), {"wall_arch", "wall_door", "none"});
  s.w = (int)clamp(j["w"].i(3), 1, 6);
  s.d = (int)clamp(j["d"].i(2), 1, 5);
  s.light = (int)clamp(j["light"].i(1), 0, 3);
  s.out = (bool)j["out"];
  s.whole = (bool)j["whole"];
  const double np = (double)D.paints.size() - 1;
  s.c = (int)clamp(j["p"].i(), 0, np);
  s.c2 = (int)clamp(j["p2"].i(), 0, np);
  s.rc = (int)clamp(j["rp"].i(), 0, np);
  return s;
}
std::vector<Str> recast(const Str& t) {
  if (isWall(t) || t == "wall_arch") return {"wall", "wall_window", "wall_glass", "wall_door", "wall_arch", "wall_stone"};
  if (starts(t, "floor")) return {"floor", "floor_plank", "floor_stone"};
  return {};
}
namespace {
/** the house as it would be, and the list of what it takes to get there */
struct Draft {
  const WorldState& real;
  WorldState st;
  Growth g;
  int next = -1;
  const GrowSpec& s;
  Draft(const WorldState& r, const GrowSpec& s, double x, double z) : real(r), st(r.world), s(s) {
    st.nodes = r.nodes;
    st.snow.deep = r.snow.deep;
    for (const auto& [id, q] : r.structs)
      if (std::fabs(q->x - x) < 22 && std::fabs(q->z - z) < 22) st.add(*q);
  }
  bool fail(const Str& why) {
    if (g.why.empty()) g.why = why.empty() ? Str("It does not fit here") : why;
    return false;
  }
  void drop(int id) {
    if (Struct* q = st.get(id)) {
      if (id > 0) g.rm.push_back(id);
      else
        g.add.erase(std::remove_if(g.add.begin(), g.add.end(),
                                   [&](const GrowPiece& a) { return a.t == q->t && a.p.l == q->l && dist(a.p.x, a.p.z, q->x, q->z) < .1; }),
                    g.add.end());
      st.remove(id);
    }
  }
  void show(const Str& t, const Placed& p) {
    GrowPiece q{t, p, 0, 0};
    const BuildDef& d = BUILD(t);
    if (d.paint) q.c = t == "roof" ? s.rc : s.c;
    if (!d.trim.empty()) q.c2 = s.c2;
    if (starts(t, "floor") || t == "loft") q.c = 0;
    g.add.push_back(q);
  }
  /** lay one piece by the ordinary rules. A piece that will not go still shows, in red, where it would have stood */
  bool lay(const Str& t, double x, double z, double rot, int l, bool must = true) {
    const Placed p = st.place(t, x, z, rot, t == "loft" ? l - 1 : l);
    if (!p.ok) {
      if (must) show(t, p);
      return must ? fail(p.why) : false;
    }
    for (int id : p.rm) drop(id);
    Struct q;
    q.id = next--;
    q.t = t;
    q.x = p.x;
    q.z = p.z;
    q.y = p.y;
    q.r = p.r;
    q.l = p.l;
    st.add(std::move(q));
    show(t, p);
    return true;
  }
  /** the middle of side `e` of a tile, a hair inside it */
  static Vec2d mid(int cx, int cz, int e) { return {cx * 2 + 1 + DX[e] * .92, cz * 2 + 1 + DZ[e] * .92}; }
  bool wall(int cx, int cz, int e, int l, const Str& t) {
    const Vec2d m = mid(cx, cz, e);
    return lay(t, m.x, m.z, 0, l);
  }
  bool deck(int cx, int cz, int l) const { return st.floors.count(ck(cx, cz, l)) > 0; }
  /** take out whatever stands on this side, with the pictures on it, and put something else there */
  bool swap(int cx, int cz, int e, int l, const Str& t) {
    if (Struct* q = st.side(cx, cz, e, l)) {
      if (q->t == t) return true;
      const Struct old = *q;
      std::vector<int> hung;
      for (int id : st.orphans(old)) {
        const Struct* o = st.get(id);
        if (o->d->kind == Kind::Wall) hung.push_back(id);
        else if (!holds(t)) return fail("That wall holds up what is above it. Leave an arch");
      }
      for (int id : hung) drop(id);
      drop(old.id);
      if (t == "none") return true;
      // where a wall stood another may stand, however close the furniture is
      Placed p;
      p.ok = true;
      p.x = old.x;
      p.z = old.z;
      p.y = old.y;
      p.r = old.r;
      p.l = old.l;
      Struct n;
      n.id = next--;
      n.t = t;
      n.x = p.x;
      n.z = p.z;
      n.y = p.y;
      n.r = p.r;
      n.l = p.l;
      st.add(std::move(n));
      show(t, p);
      return true;
    }
    return t == "none" || wall(cx, cz, e, l, t);
  }
  /** which wall goes at place i of n along a side */
  Str lit(int i, int n) const {
    if (s.plan == "sun") return "wall_glass";
    if (s.plan == "store") return "wall_stone";
    if (s.light == 3) return "wall_glass";
    if (s.light == 2 || (s.light == 1 && (n < 3 ? i == n / 2 : i % 2 == 1))) return "wall_window";
    return s.wall;
  }
  Str ground() const { return s.plan == "sun" ? "floor_plank" : s.plan == "store" ? "floor_stone" : s.floor; }
  /** walls round a set of tiles wherever nothing stands and nothing joins */
  bool enclose(const std::vector<Cell>& in, int l, const std::set<std::pair<int, int>>& skip = {}) {
    bool ok = true;
    for (int e = 0; e < 4; e++) {
      std::map<int, std::vector<int>> rows;
      for (const Cell& c : in)
        if (!deck(c.x + DX[e], c.z + DZ[e], l) && !st.side(c.x, c.z, e, l) && !skip.count({ck(c.x, c.z, l), e}))
          rows[e & 1 ? c.x : c.z].push_back(e & 1 ? c.z : c.x);
      for (auto& [row, v] : rows) {
        std::sort(v.begin(), v.end());
        for (int i = 0; i < (int)v.size(); i++) ok &= wall(e & 1 ? row : v[i], e & 1 ? v[i] : row, e, l, lit(i, (int)v.size()));
      }
    }
    return ok;
  }
  bool cover(const std::vector<Cell>& in, int l) {
    bool ok = true;
    for (const Cell& c : in)
      if (!st.roofs.count(ck(c.x, c.z, l)) && !deck(c.x, c.z, l + 1)) ok &= lay("roof", c.x * 2 + 1, c.z * 2 + 1, 0, l);
    return ok;
  }
  /** an upper floor over these tiles, from the walls inward; a post where the span is too wide */
  bool over(std::vector<Cell> left, int l) {
    for (int round = 0; round < 12 && !left.empty(); round++) {
      const size_t was = left.size();
      for (size_t i = 0; i < left.size();)
        if (deck(left[i].x, left[i].z, l) || lay("loft", left[i].x * 2 + 1, left[i].z * 2 + 1, 0, l, false)) left.erase(left.begin() + i);
        else i++;
      if (left.size() == was) { // nothing reaches this far: a carved post in the middle of what is left
        bool put = false;
        for (const Cell& c : left)
          for (const Vec2d& o : {Vec2d{0, 0}, Vec2d{.8, .8}, Vec2d{-.8, .8}, Vec2d{.8, -.8}, Vec2d{-.8, -.8}})
            if (!put && lay("post", c.x * 2 + 1 + o.x, c.z * 2 + 1 + o.z, 0, l - 1, false)) put = true;
        if (!put) return lay("loft", left[0].x * 2 + 1, left[0].z * 2 + 1, 0, l);
      }
    }
    return true;
  }
  /** a tile and a turn for the stairs from l to l + 1: a step free below, a step free above, best along a wall */
  bool climb(const std::vector<Cell>& in, int l) {
    static const int LO[4] = {0, 3, 2, 1}, HI[4] = {2, 1, 0, 3};
    double bs = -1;
    Cell bc{};
    int br = 0;
    auto has = [&](int x, int z) {
      for (const Cell& c : in)
        if (c.x == x && c.z == z) return true;
      return false;
    };
    auto open = [&](int x, int z, int e, int lv) {
      const Struct* q = st.side(x, z, e, lv);
      return !q || q->t == "wall_arch";
    };
    for (const Cell& c : in)
      for (int r = 0; r < 4; r++) {
        const int a = LO[r], b = HI[r];
        if (!deck(c.x + DX[a], c.z + DZ[a], l) || !open(c.x, c.z, a, l) || st.stairs.count(ck(c.x + DX[a], c.z + DZ[a], l))) continue;
        if (!has(c.x + DX[b], c.z + DZ[b]) || !open(c.x, c.z, b, l + 1)) continue;
        if (!st.place("stairs", c.x * 2 + 1, c.z * 2 + 1, r * 2, l).ok) continue;
        double k = 1;
        for (int e = 0; e < 4; e++)
          if (const Struct* q = st.side(c.x, c.z, e, l)) k += q->t == "wall_door" ? -2 : isWall(q->t) ? 1 : 0;
        if (k > bs) {
          bs = k;
          bc = c;
          br = r;
        }
      }
    if (bs < 0) return fail("No room for the stairs. They need three free tiles in a row, so move some furniture");
    return lay("stairs", bc.x * 2 + 1, bc.z * 2 + 1, br * 2, l);
  }
};
struct Spot {
  int x = 0, z = 0, e = -1;
  double d = 1e9;
};
/** the outer side of the house nearest to a point: from inside or outside, whatever is closest */
Spot edgeNear(const WorldState& st, double x, double z, int l) {
  Spot b;
  for (const auto& [k, f] : st.floors) {
    const Cell c = unck(k);
    if (c.l != l || std::fabs(f->x - x) > 14 || std::fabs(f->z - z) > 14) continue;
    for (int e = 0; e < 4; e++) {
      if (st.floors.count(ck(c.x + DX[e], c.z + DZ[e], l))) continue;
      const double mx = c.x * 2 + 1 + DX[e], mz = c.z * 2 + 1 + DZ[e], tx = std::fabs(DZ[e]) * clamp(x - mx, -1, 1),
                   tz = std::fabs(DX[e]) * clamp(z - mz, -1, 1);
      const double q = dist(mx + tx, mz + tz, x, z) + ((x - mx) * DX[e] + (z - mz) * DZ[e] < -.2 ? .35 : 0);
      if (q < b.d) b = {c.x, c.z, e, q};
    }
  }
  return b;
}
} // namespace
Growth grow(const WorldState& real, const GrowSpec& wish, double x, double z, double y) {
  GrowSpec s = wish;
  s.w = (int)clamp(s.w, 1, 6);
  s.d = (int)clamp(s.d, 1, 5);
  s.light = (int)clamp(s.light, 0, 3);
  Draft D_(real, s, x, z);
  Draft& d = D_;
  WorldState& st = d.st;
  auto finish = [&]() -> Growth {
    Growth& g = d.g;
    std::map<Str, int> n;
    for (const GrowPiece& p : g.add)
      for (const auto& [i, k] : BUILD(p.t).cost) n[i] += k;
    for (const auto& [i, k] : n) g.cost.push_back({i, k});
    double sx = 0, sz = 0;
    for (const GrowPiece& p : g.add) {
      sx += p.p.x;
      sz += p.p.z;
      g.y = p.p.y;
    }
    if (!g.add.empty()) {
      g.x = sx / g.add.size();
      g.z = sz / g.add.size();
    }
    g.ok = g.why.empty() && (!g.add.empty() || !g.rm.empty());
    if (g.ok)
      for (RoofForm& f : roofForms(st))
        if (std::any_of(f.tiles.begin(), f.tiles.end(), [](const RoofForm::Tile& t) { return t.id < 0; })) g.roof.push_back(std::move(f));
    if (!g.ok && g.why.empty()) g.why = "Nothing to do here";
    return std::move(g);
  };
  const int here = st.level(x, z, y);
  if (s.plan == "open") {
    const int cx = cellOf(x), cz = cellOf(z);
    const double fx = x / 2 - cx, fz = z / 2 - cz, ds[4] = {fz, 1 - fx, 1 - fz, fx};
    int e = 0;
    for (int i = 1; i < 4; i++)
      if (ds[i] < ds[e]) e = i;
    const int l = std::max(0, here);
    const Struct* w = st.side(cx, cz, e, l);
    if (!w || !holds(w->t)) d.fail("Point at a wall inside the house");
    else if (!d.deck(cx, cz, l) || !d.deck(cx + DX[e], cz + DZ[e], l)) d.fail("There is no room on the other side. Add one there first");
    else if (w->t == s.way) d.fail("It is that already");
    else d.swap(cx, cz, e, l, s.way);
    return finish();
  }
  if (s.plan == "storey") {
    // the part of the house under the cursor, and its topmost floor
    int cx = cellOf(x), cz = cellOf(z);
    if (!d.deck(cx, cz, 0)) {
      const Spot q = edgeNear(st, x, z, 0);
      if (q.e < 0 || q.d > 5) {
        d.fail("Point at the house");
        return finish();
      }
      cx = q.x;
      cz = q.z;
    }
    int l = 0;
    while (l + 1 < STOREYS && (d.deck(cx, cz, l + 1) || st.open(cx, cz, l + 1))) l++;
    std::vector<Cell> in{{cx, cz, l}};
    if (l + 1 >= STOREYS) {
      d.fail("Three storeys is as high as logs will go");
      return finish();
    }
    auto solid = [&](int a, int b) { return d.deck(a, b, l) || st.open(a, b, l); };
    if (s.whole) {
      std::set<int> seen{ck(cx, cz)};
      for (size_t i = 0; i < in.size() && in.size() < 90; i++)
        for (int e = 0; e < 4; e++) {
          const int a = in[i].x + DX[e], b = in[i].z + DZ[e];
          if (solid(a, b) && !d.deck(a, b, l + 1) && seen.insert(ck(a, b)).second) in.push_back({a, b, l});
        }
    } else {
      in.clear();
      const int a0 = cellOf(x - (s.w - 1)), b0 = cellOf(z - (s.d - 1));
      for (int a = a0; a < a0 + s.w; a++)
        for (int b = b0; b < b0 + s.d; b++)
          if (solid(a, b) && !d.deck(a, b, l + 1)) in.push_back({a, b, l});
      if (in.empty()) {
        d.fail("Point at the house");
        return finish();
      }
    }
    if (!s.whole || in.size() > 1)
      if (d.over(in, l + 1)) {
        std::vector<Cell> up;
        for (const Cell& c : in)
          if (d.deck(c.x, c.z, l + 1)) up.push_back(c);
        if (d.enclose(up, l + 1)) {
          // stairs only where none come up yet
          bool have = false;
          for (const auto& [k, q] : st.stairs)
            if (unck(k).l == l && std::fabs(q->x - x) < 20 && std::fabs(q->z - z) < 20)
              for (int e = 0; e < 4; e++)
                for (const Cell& c : up)
                  if (cellOf(q->x) + DX[e] == c.x && cellOf(q->z) + DZ[e] == c.z) have = true;
          if (have || d.climb(up, l)) d.cover(up, l + 1);
        }
      }
    if (d.g.add.empty()) d.fail("The house is too small for that. Add a room first");
    return finish();
  }
  // everything else leans against a side of the house
  const bool aloft = s.plan == "balcony";
  int l = aloft ? std::max(1, here) : 0;
  Spot q = edgeNear(st, x, z, l);
  if (aloft && q.e < 0) {
    d.fail("A balcony needs an upper storey to step out from");
    return finish();
  }
  if (q.e < 0 || q.d > 12) {
    d.fail("Point at a side of the house");
    return finish();
  }
  if (aloft && l == 1)
    if (const Spot r = edgeNear(st, x, z, 2); r.e >= 0 && here >= 2 && r.d < q.d) {
      q = r;
      l = 2;
    }
  const int e = q.e, tx = std::abs(DZ[e]), tz = std::abs(DX[e]);
  const double along = tx ? x : z;
  const int first = (int)std::floor((along - (s.w - 1)) / 2), pick = tx ? q.x : q.z, from = (int)clamp(first, pick - s.w + 1, pick);
  std::vector<Cell> in;
  for (int o = 1; o <= s.d; o++)
    for (int i = 0; i < s.w; i++) in.push_back({(tx ? from + i : q.x) + DX[e] * o, (tz ? from + i : q.z) + DZ[e] * o, l});
  bool ok = true;
  for (const Cell& c : in)
    if (d.deck(c.x, c.z, l)) {
      d.fail("The house is in the way there. Make it smaller, or point at another wall");
      return finish();
    }
  for (const Cell& c : in) ok &= d.lay(aloft ? Str("loft") : d.ground(), c.x * 2 + 1, c.z * 2 + 1, 0, l);
  if (!ok) return finish();
  const bool airy = s.plan == "veranda" || aloft;
  const Str way = airy ? Str("wall_door") : s.way;
  // the way in: the side nearest the middle that really meets the house
  const int back = (e + 2) % 4;
  int bi = -1;
  double bd = 1e9;
  for (int i = 0; i < s.w; i++) {
    const Cell& c = in[i];
    if (!d.deck(c.x + DX[back], c.z + DZ[back], l)) continue;
    const double k = std::fabs(i - (s.w - 1) / 2.) + (st.side(c.x, c.z, back, l) && st.side(c.x, c.z, back, l)->t == "wall_door" ? -9 : 0);
    double block = 0;
    st.structsNear(c.x * 2 + 1 + DX[back] * 1.6, c.z * 2 + 1 + DZ[back] * 1.6, .95, [&](const Struct& f) {
      if (f.d->kind == Kind::Free && f.l == l && f.d->hasBox && f.d->box[0] > .1) block = 4;
    });
    if (k + block < bd) {
      bd = k + block;
      bi = i;
    }
  }
  const Struct* old = bi < 0 ? nullptr : st.side(in[bi].x, in[bi].z, back, l);
  if (bi >= 0 && !(old && old->t == "wall_door" && way != "none")) {
    if (way == "none") { // the whole length opens
      for (int i = 0; i < s.w && ok; i++)
        if (d.deck(in[i].x + DX[back], in[i].z + DZ[back], l)) ok &= d.swap(in[i].x, in[i].z, back, l, "none");
    } else ok &= d.swap(in[bi].x, in[bi].z, back, l, way);
  }
  if (!ok) return finish();
  if (airy) {
    const int far = (s.d - 1) * s.w;
    const int gap = aloft ? -1 : s.w / 2;
    for (int i = 0; i < s.w; i++)
      if (i != gap) ok &= d.wall(in[far + i].x, in[far + i].z, e, l, "railing");
      else {
        const Vec2d m = Draft::mid(in[far + i].x, in[far + i].z, e);
        d.lay("steps", m.x, m.z, 0, l, false);
      }
    for (int o = 0; o < s.d; o++)
      for (int side : {0, s.w - 1}) {
        const Cell& c = in[o * s.w + side];
        const int k = tx ? (side ? 1 : 3) : (side ? 2 : 0);
        if (!d.deck(c.x + DX[k], c.z + DZ[k], l)) ok &= d.wall(c.x, c.z, k, l, "railing");
        if (s.w == 1) {
          const int k2 = tx ? 1 : 2;
          if (!d.deck(c.x + DX[k2], c.z + DZ[k2], l) && !st.side(c.x, c.z, k2, l)) ok &= d.wall(c.x, c.z, k2, l, "railing");
          break;
        }
      }
    if (!aloft) {
      for (int i = 0; i <= s.w; i++) { // a post at every corner between two tiles along the outer edge
        const Cell& c = in[far + std::min(i, s.w - 1)];
        const double u = i < s.w ? -.82 : .82, v = .82, px = c.x * 2 + 1 + tx * u + DX[e] * v, pz = c.z * 2 + 1 + tz * u + DZ[e] * v;
        d.lay("post", px, pz, 0, l, false);
      }
      ok &= d.cover(in, l);
    }
    if (!ok) d.fail("");
    return finish();
  }
  // a door to the outside in the middle of the far wall
  std::set<std::pair<int, int>> skip;
  if (s.out || s.plan == "porch") {
    const Cell& c = in[(s.d - 1) * s.w + s.w / 2];
    if (!d.deck(c.x + DX[e], c.z + DZ[e], l)) ok &= d.wall(c.x, c.z, e, l, "wall_door");
  }
  if (!ok || !d.enclose(in, l, skip)) return finish();
  if (s.plan == "tower") {
    if (d.over(in, 1) && d.enclose(in, 1) && d.climb(in, 0)) {
      std::vector<Cell> up;
      for (const Cell& c : in)
        if (d.deck(c.x, c.z, 1) || st.open(c.x, c.z, 1)) up.push_back(c);
      d.cover(up, 1);
    }
  } else d.cover(in, l);
  return finish();
}
