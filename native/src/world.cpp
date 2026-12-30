/** The mountain valley generator.
 *  Water first (coast, fjord arms, lake, tarn, river), then rock with its cliffs and ledges, then landmarks that
 *  each look for a site that suits them, then trails routed over the finished land and cut into it, then plants.
 *  The finished valley is walked from the beach; if a landmark cannot be reached, other sites are drawn. */
#include "world.h"
#include <cstring>
static constexpr int C = 2, M = SPAN / C + 1;
static inline int at(int i, int j) { return j * M + i; }
static inline double gx(int i) { return i * C - HALF; }
static void swap(Str& s, const char* a, const char* b) {
  const size_t i = s.find(a);
  if (i != Str::npos) s.replace(i, strlen(a), b);
}
Str valleyName(int seed) {
  static const char* A[] = {"Skarv",  "Ulve",  "Orn",    "Rein", "Is",   "Storm", "Raud",
                            "Trolle", "Ravne", "Bjorne", "Kvit", "Sval", "Hauke", "Mork"};
  static const char* B[] = {"dalen", "fjord", "vik", "heim", "botn", "nes", "skaret", "lia"};
  Rng R(seed ^ 0x55aa);
  const int a = ifloor(R() * 14), b = ifloor(R() * 8);
  Str s = Str(A[a]) + B[b];
  swap(s, "Orn", "Ørn");
  swap(s, "Bjorne", "Bjørne");
  swap(s, "Mork", "Mørk");
  return s;
}
static Seg polyDist(double x, double z, const std::vector<Vec2d>& p) {
  double d = 1e9, t = 0;
  for (size_t i = 0; i + 1 < p.size(); i++) {
    const Seg e = segDist(x, z, p[i].x, p[i].z, p[i + 1].x, p[i + 1].z);
    if (e.d < d) {
      d = e.d;
      t = (i + e.t) / (p.size() - 1);
    }
  }
  return {d, t};
}
double Lay::coast(double z) const { return -196 + k * noise(z * .0065, 1.5 + bend, seed) + 14 * noise(z * .027, 7.5, seed); }
// everything is worked out with the fjord in the west, then mirrored
double Lay::sea(double u, double z) const {
  double d = u - coast(z);
  for (const auto& a : arms) {
    const Seg e = polyDist(u, z, a.p);
    d = std::min(d, e.d - lrp(a.w, 7, e.t * e.t));
  }
  return d + noise(u * .045, z * .045, seed + 3) * 4;
}
double Lay::riv(double u, double z) const { return polyDist(u, z, river).d + noise(u * .07, z * .07, seed) * 1.6; }
double Lay::pool(const Round& q, double u, double z) const { return dist(u, z, q.x, q.z) - q.r + noise(u * .05, z * .05, seed + 2) * 8; }

double Lay::pond(double u, double z) const {
  double d = 1e9;
  for (const Round& q : ponds)
    d = std::min(d, dist(u, z, q.x, q.z) - q.r + noise(u * .055, z * .055, seed + 4) * 6 + noise(u * .16, z * .16, seed + 6) * 1.6);
  return d;
}

/** where the water goes, before there is any land */
static Lay layout(int seed, int gen) {
  Rng R(seed ^ 0x9e3779);
  Lay y;
  y.seed = seed;
  y.flip = R() < .5 ? 1 : -1;
  y.k = 32 + R() * 22;
  y.bend = R() * 50;
  const int n = R() < .55 ? 2 : 1, first = R() < .5 ? 1 : -1;
  for (int a = 0; a < n; a++) {
    const double z0 = (a ? -first : first) * (95 + R() * 135), len = 120 + R() * (a ? 70 : 130);
    std::vector<Vec2d> p{{y.coast(z0) - 30, z0}};
    double d = (R() - .5) * .7;
    for (int i = 1; i <= 5; i++) {
      d += (R() - .5) * .8;
      d = clamp(d, -.85, .85);
      p.push_back({p[i - 1].x + m::cos(d) * (len + 30) / 5, p[i - 1].z + m::sin(d) * (len + 30) / 5});
    }
    const double w = 20 + R() * 12;
    y.arms.push_back({p, w});
  }
  auto away = [&](double x, double z) {
    double d = x - y.coast(z);
    for (const auto& a : y.arms) d = std::min(d, polyDist(x, z, a.p).d - a.w);
    return d;
  };
  auto seek = [&](auto f, auto ok) {
    Round b = f();
    double bs = -1e9;
    for (int i = 0; i < 60; i++) {
      const Round q = f();
      const double s = ok(q);
      if (s > bs) {
        bs = s;
        b = q;
      }
    }
    return b;
  };
  y.lake = seek(
      [&] {
        Round q;
        q.x = -40 + R() * 190;
        q.z = -140 + R() * 280;
        q.r = 36 + R() * 22;
        return q;
      },
      [&](const Round& q) {
        const double v = std::min(0., away(q.x, q.z) - q.r - 45);
        return v + R() * 8;
      });
  y.plain = seek(
      [&] {
        Round q;
        q.x = 20 + R() * 230;
        const int s = R() < .5 ? -1 : 1;
        q.z = s * (150 + R() * 115);
        q.r = 74 + R() * 20;
        return q;
      },
      [&](const Round& q) {
        const double v = std::min(0., away(q.x, q.z) - 95) + std::min(0., dist(q.x, q.z, y.lake.x, y.lake.z) - y.lake.r - q.r - 25) * 1.5;
        return v + R() * 20;
      });
  y.tarn = seek(
      [&] {
        Round q;
        q.x = -60 + R() * 330;
        q.z = -250 + R() * 500;
        q.r = 15 + R() * 12;
        return q;
      },
      [&](const Round& q) {
        const double v = std::min(0., away(q.x, q.z) - 60) + std::min(0., dist(q.x, q.z, y.lake.x, y.lake.z) - 125) +
                         std::min(0., dist(q.x, q.z, y.plain.x, y.plain.z) - y.plain.r - 30);
        return v + R() * 8;
      });
  // the river rises in the far mountains, rests in the lake and finds the nearest arm of the fjord
  const Vec2d src{334, clamp(y.lake.z + (y.plain.z > 0 ? -1 : 1) * (60 + R() * 150), -300, 300)}, L{y.lake.x, y.lake.z};
  std::vector<Vec2d> heads;
  for (const auto& a : y.arms) heads.push_back(a.p.back());
  heads.push_back({y.coast(y.lake.z + 30) - 12, y.lake.z + (R() - .5) * 90});
  std::stable_sort(heads.begin(), heads.end(),
                   [&](const Vec2d& a, const Vec2d& b) { return dist(a.x, a.z, L.x, L.z) < dist(b.x, b.z, L.x, L.z); });
  const Vec2d end = heads[0];
  auto run = [&](Vec2d a, Vec2d b, int n, double amp) {
    const double dx = b.x - a.x, dz = b.z - a.z;
    double l = m::hypot(dx, dz);
    if (!l) l = 1;
    for (int i = 0; i < n; i++) {
      const double t = i / (double)n, o = m::sin(t * PI) * (R() - .5) * 2 * amp;
      y.river.push_back({a.x + dx * t - dz / l * o, a.z + dz * t + dx / l * o});
    }
  };
  run(src, L, 6, 46);
  run(L, end, 4, 24);
  y.river.push_back(end);
  if (gen == 3) {
    Rng Q(seed ^ 0x3c0de5);
    const int n = 6 + ifloor(Q() * 3);
    for (int i = 0; i < n; i++) {
      Round b;
      double bs = -1e9;
      const double rr = i < 2 ? 23 + Q() * 8 : 11 + Q() * 9;
      for (int k = 0; k < 80; k++) {
        Round q;
        q.x = -150 + Q() * 470;
        q.z = -300 + Q() * 600;
        q.r = rr;
        double v = std::min(0., away(q.x, q.z) - rr - 30) + std::min(0., dist(q.x, q.z, y.lake.x, y.lake.z) - y.lake.r - rr - 30) +
                   std::min(0., dist(q.x, q.z, y.tarn.x, y.tarn.z) - y.tarn.r - rr - 30) +
                   std::min(0., dist(q.x, q.z, y.plain.x, y.plain.z) - y.plain.r - rr - 14) +
                   std::min(0., polyDist(q.x, q.z, y.river).d - rr - 24);
        for (const Round& o : y.ponds) v += std::min(0., dist(o.x, o.z, q.x, q.z) - o.r - rr - 55);
        v += Q() * 6;
        if (v > bs) {
          bs = v;
          b = q;
        }
      }
      if (bs > -8) y.ponds.push_back(b);
    }
  }
  return y;
}
World::World(int seed, int gen) : seed(seed), gen(gen), lay(layout(seed, gen)) {
  const double f = lay.flip;
  lake = {lay.lake.x * f, lay.lake.z, lay.lake.r};
  plain = {lay.plain.x * f, lay.plain.z, lay.plain.r};
  for (const auto& p : lay.river) river.push_back({p.x * f, p.z});
  generate(0);
}
double World::field(const std::vector<float>& A, double x, double z) const {
  const double a = clamp((x + HALF) / 2, 0, M - 1.001), b = clamp((z + HALF) / 2, 0, M - 1.001);
  const int i = (int)a, j = (int)b, q = j * M + i;
  const double s = a - i, t = b - j;
  return ((double)A[q] * (1 - s) + (double)A[q + 1] * s) * (1 - t) + ((double)A[q + M] * (1 - s) + (double)A[q + M + 1] * s) * t;
}
Poi& World::poi(const char* id) {
  for (auto& p : pois)
    if (p.id == id) return p;
  static Poi none;
  return none;
}
double World::ice(double x, double z, double t) const {
  double k = 1;
  if (gen == 3) {
    const double o = field(openF, x, z);
    if (o < 0) return -.3;
    k = smooth(0, 5, o);
  }
  const double n = noise(x * .06, z * .06, seed + 60), grow = std::min(t, 11.), cd = sea(x, z), rd = riverDist(x, z);
  const double v = cd < 6 && rd > 9  ? 1.25 + grow * .125 - std::max(0., -cd) * (gen == 3 ? .006 : .0225) + n * .2
                   : pool(x, z) < 10 ? 1.32 + grow * .06 + n * .34 - smooth(9, 0, rd) * .45
                                     : 1 + grow * .05 + n * .32;
  return k < 1 ? lrp(-.1, v, k) : v;
}
double World::forest(double x, double z) const {
  const int s = seed;
  const double h = height(x, z), g = smooth(-.14, .3, fbm(x * .015, z * .015, s + 80, 3) + .1),
               glade = smooth(-.42, -.2, noise(x * .034, z * .034, s + 83)), edge = 20 + 7 * noise(x * .02, z * .02, s + 84);
  return clamp(g * glade * smooth(edge, edge - 6, h) * smooth(1.25, .75, slope(x, z)) * smooth(3, 17, sea(x, z)) *
               (1 - .94 * smooth(plain.r + 8, plain.r - 14, dist(x, z, plain.x, plain.z))));
}
const char* World::biome(double x, double z) const {
  const double h = height(x, z);
  if (h < -.05)
    return open(x, z)       ? onFjord(x, z)    ? "Open sea"
                              : pool(x, z) < 8 ? "Open lake"
                                               : "The rapids"
           : onFjord(x, z)  ? "The fjord"
           : pool(x, z) < 8 ? "Frozen lake"
                            : "Frozen river";
  if (h > 38) return "The summits";
  if (h > 20) return "High fell";
  if (dist(x, z, plain.x, plain.z) < plain.r) return "The plateau";
  if (sea(x, z) < 22) return "Fjord shore";
  if (slope(x, z) > .9) return "Cliffs";
  if (gen == 3) {
    const Soil q = soil(x, z);
    if (q.burn > .5) return "Burnt forest";
    if (q.warm > .4) return "Warm ground";
    if (q.bog > .5) return "The mire";
    if (q.meadow > .55 && forest(x, z) < .4) return "Old pasture";
    if (pool(x, z) < 16) return "Lakeside";
  }
  if (riverDist(x, z) < 22) return "River valley";
  return forest(x, z) > .5 ? h > 12 ? "Mountain birch" : "Forest" : "Valley";
}
Soil World::soil(double x, double z) const { return soil(x, z, height(x, z), slope(x, z), forest(x, z)); }
Soil World::soil(double x, double z, double h, double sl, double f) const {
  Soil q;
  if (gen != 3 || h < -.4) return q;
  const int s = seed;
  const double sd = sea(x, z), rd = riverDist(x, z), pd = lay.pond(x * lay.flip, z), fine = noise(x * .06, z * .06, s + 135) * .16,
               off = smooth(plain.r + 4, plain.r + 26, dist(x, z, plain.x, plain.z));
  q.burn = burnt.r > 0
               ? smooth(burnt.r, burnt.r - 13, dist(x, z, burnt.x, burnt.z) + noise(x * .05, z * .05, s + 136) * 13) * smooth(4, 14, sd)
               : 0;
  for (const Poi& p : pois)
    if (p.id == "spring") q.warm = smooth(27, 11, dist(x, z, p.x, p.z) + fine * 30);
  q.bog = smooth(.10, .26, noise(x * .0115 + 41, z * .0115, s + 130) + fine) * smooth(12.5, 8, h) * smooth(.34, .18, sl) *
          smooth(13, 24, sd) * off * (1 - q.burn) * (1 - q.warm);
  q.meadow = smooth(.0, .2, noise(x * .0125, z * .0125 + 17, s + 131) + fine) * smooth(17, 11, h) * smooth(.6, .36, sl) *
             smooth(12, 22, sd) * (1 - f * .85) * (1 - q.bog) * (1 - q.burn);
  q.gravel = std::max(smooth(17, 10, rd) * smooth(1, 4, rd), smooth(8, 2.5, pd + fine * 9)) * smooth(-.2, .5, h) * smooth(.8, .5, sl);
  q.slab = smooth(.24, .42, noise(x * .027, z * .027 + 5, s + 132) + fine) * smooth(2.2, 4, h) * smooth(.95, .6, sl) * (1 - q.bog) *
           (1 - f * .6);
  q.leaf = clamp(f * 1.3 - .2) * smooth(.02, .22, noise(x * .015 + 3, z * .015, s + 133) + fine);
  q.lichen = smooth(11, 16, h) * smooth(.0, .24, noise(x * .021, z * .021, s + 134) + fine) * smooth(.8, .5, sl);
  return q;
}
void World::plant(const char* k, double x, double z, double s, Rng& R) {
  Node n;
  n.id = (int)nodes.size();
  n.k = D.nodes.index(k);
  n.d = &D.nodes.list[n.k].second;
  n.x = x;
  n.z = z;
  n.y = height(x, z);
  n.r = R() * PI * 2;
  n.s = s;
  n.v = ifloor(R() * 8);
  nodes.push_back(n);
  const int i = ifloor((x + HALF) / 16), j = ifloor((z + HALF) / 16);
  if (i >= 0 && j >= 0 && i < 48 && j < 48) buckets[i * 48 + j].push_back(n.id);
}
const Str& nodeModel(const Node& n) {
  const auto& l = n.d->models;
  const Str& k = n.name();
  return k == "lingon" || k == "cloud" ? l[0] : l[n.v % l.size()];
}

void World::generate(int attempt) {
  const double ta = Rng(seed ^ 0x7177)() * 6.283, co = m::cos(ta), si = m::sin(ta);
  const Lay& y = lay;
  Rng R((uint32_t)((seed ^ 0x1f35) + attempt * 7919));
  std::vector<float> H(M * M), SEA(M * M), RIV(M * M), MT(M * M), OPEN(gen == 3 ? M * M : 0);
  const bool g3 = gen == 3;
  const Round P = y.plain;
  const int f = y.flip;
  // ---- 1. rock and water
  for (int j = 0; j < M; j++)
    for (int i = 0; i < M; i++) {
      const double x = gx(i), z = gx(j), u = x * f;
      const int q = at(i, j);
      const double cd = y.sea(u, z), rd = y.riv(u, z), ld = y.pool(y.lake, u, z), td = y.pool(y.tarn, u, z),
                   pd = dist(u, z, P.x, P.z) - P.r + noise(u * .024, z * .024, seed + 22) * 26;
      SEA[q] = (float)cd;
      RIV[q] = (float)rd;
      // the noise lattice is turned and bent, or ranges would line up with the edges of the map
      const double wx = x + noise(x * .0113 + 3.1, z * .0113, seed + 31) * 34 + noise(x * .031, z * .031 + 7.7, seed + 32) * 9,
                   wz = z + noise(x * .0113, z * .0113 + 9.4, seed + 33) * 34 + noise(x * .031 + 5.2, z * .031, seed + 34) * 9,
                   X = wx * co - wz * si, Z = wx * si + wz * co, wild = noise(X * .011, Z * .011, seed + 21);
      // valleys stay open near water, but here and there the wall comes right down to it
      const double keep =
                       std::min({smooth(5, 34 + 40 * clamp(.5 - wild), cd), smooth(7, 26 + 46 * clamp(.55 + wild), rd), smooth(5, 58, ld),
                                 smooth(4, 44, td), smooth(-6, 58, pd), g3 ? smooth(3, 36, OPEN[q] = (float)y.pond(u, z)) : 1.}),
                   rim = std::max(smooth(306, 384, std::fabs(z) + wild * 34), smooth(296, 384, u + wild * 34)),
                   low = fbm(X * .0058, Z * .0058, seed + 11, 3) * 1.5;
      const double mt = clamp((low + .16 + smooth(-40, 330, u) * .34 + rim * .9) * 1.15) * keep,
                   rg = 1 - std::fabs(noise(X * .0125, Z * .0125, seed + 40)), rg2 = 1 - std::fabs(noise(X * .031, Z * .031, seed + 41));
      MT[q] = (float)mt;
      double h = std::max(1., 3.6 + fbm(X * .012, Z * .012, seed, 4) * 8.5 + fbm(X * .05, Z * .05, seed + 5, 2) * 1.2);
      h = lrp(h, 4.6 + fbm(x * .02, z * .02, seed + 3, 2) * 2.4, smooth(26, -10, pd));
      h += m::pow(mt, 1.3) * (17 + 40 * rg * rg + 11 * rg2) + rim * keep * 14;
      {
        const double k = std::max(0., noise(X * .043, Z * .043, seed + 70) - .22);
        h += k * k * 26 * keep;
      } // rocky knolls among the trees
      if (g3) {
        const double gu = smooth(.90, .995, 1 - std::fabs(noise(X * .0165 + 9, Z * .0165, seed + 71))) * smooth(3.4, 6, h) *
                          smooth(24, 14, h),
                     tr = smooth(.1, .5, noise(X * .019, Z * .019 + 3, seed + 72));
        h -= gu * (1.6 + 1.6 * tr);
        h += (noise(X * .075, Z * .075, seed + 73) + .5 * noise(X * .15, Z * .15, seed + 74)) * .55 * smooth(2.5, 5, h) * keep;
      } // gullies and swells
      const double cliff = smooth(-.12, .22, noise(X * .0085, Z * .0085, seed + 60)) * smooth(5, 11, h) * smooth(.04, .16, mt);
      if (cliff > 0) {
        const double st = 7.5 + 3.5 * noise(X * .004, Z * .004, seed + 61), b = (h + noise(X * .03, Z * .03, seed + 62) * 2.6) / st,
                     fr = b - std::floor(b);
        h = lrp(h, (std::floor(b) + smooth(.66, .98, fr) + fr * .16 - .08) * st, cliff * .92);
      }
      h = lrp(-2.6, h, smooth(-9, 13, ld));
      h = lrp(-2.2, h, smooth(-7, 9, td));
      if (g3 && OPEN[q] < 11) {
        h = lrp(-2.5, h, smooth(-6, 9.5, OPEN[q]));
        for (size_t k = 0; k < y.ponds.size() && k < 2; k++)
          if (y.ponds[k].r > 18) {
            const double e = dist(u, z, y.ponds[k].x, y.ponds[k].z);
            h = std::max(h, lrp(1.6, -2.6, smooth(2.6, 7.2, e)));
          }
      }
      const double bw = 6 + 18 * clamp(.5 + wild);
      h = lrp(h, .9 + cd * .05, smooth(bw, 3, cd));
      if (cd < 6) h = lrp(h, clamp(cd * .16 - .1, -9, 1), smooth(6, 0, cd));
      if (cd > -30) h = std::min(h, lrp(-1.1, h, smooth(3, 12.5, rd)));
      H[q] = (float)h;
    }
  if (g3)
    for (int q = 0; q < M * M; q++)
      OPEN[q] = (float)std::min((double)OPEN[q], SEA[q] + 104. + noise((q % M) * .11, (q / M) * .11, seed + 75) * 13);
  auto hh = [&](double x, double z) { return field(H, x, z); };
  auto fld = [&](const std::vector<float>& A, double x, double z) {
    return (double)A[at((int)clamp(m::round((x + HALF) / C), 0, M - 1), (int)clamp(m::round((z + HALF) / C), 0, M - 1))];
  };
  auto rough = [&](double x, double z, double r) {
    const double c = hh(x, z);
    double mx = 0;
    for (int i = 0; i < 8; i++) {
      const double a = i * .785;
      mx = std::max(mx, std::fabs(hh(x + m::sin(a) * r, z + m::cos(a) * r) - c));
    }
    return mx;
  };

  // ---- 2. landmarks: each looks for a place that suits it, away from the others
  pois.clear();
  auto put = [&](const Str& id, const char* name, double x, double z, double flat, const char* model = "", double rot = 0,
                 std::vector<Box> boxes = {}, bool label = true) -> Poi& {
    Poi p;
    p.id = id;
    p.name = name;
    p.x = x;
    p.z = z;
    p.flat = flat;
    p.model = model;
    p.rot = rot;
    p.boxes = std::move(boxes);
    p.label = label;
    pois.push_back(p);
    return pois.back();
  };
  auto seek = [&](auto ok, double sep = 60, double box = 318, int tries = 900) {
    Vec2d b;
    double bs = -1e9;
    for (int i = 0; i < tries; i++) {
      const double x = (R() * 2 - 1) * box, z = (R() * 2 - 1) * box;
      double s = ok(x, z);
      if (s <= -1e8) continue;
      for (const auto& p : pois) {
        const double d = dist(p.x, p.z, x, z) - sep;
        if (d < 0) s += d * 1.6;
      }
      if (s > bs) {
        bs = s;
        b = {x, z};
      }
    }
    return b;
  };
  auto land = [&](double x, double z, double r) {
    return fld(SEA, x, z) > r && fld(RIV, x, z) > r && hh(x, z) > .7 && std::fabs(y.pool(y.lake, x * f, z)) > r * .5 &&
           y.pool(y.lake, x * f, z) > r && y.pool(y.tarn, x * f, z) > r && (!g3 || fld(OPEN, x, z) > r * .6);
  };
  // the beach: gentle shore with room behind it
  const Vec2d S = seek(
      [&](double x, double z) {
        const double cd = fld(SEA, x, z);
        if (cd < 9 || cd > 17 || fld(RIV, x, z) < 34 || std::fabs(z) > 230) return -1e9;
        double t = 0;
        for (int r : {10, 20, 34}) t += rough(x, z, r);
        return -t * 1.6 - std::fabs(cd - 13);
      },
      0, 330, 2600);
  auto toSea = [&](double x, double z) {
    double b = 0, bs = 1e9;
    for (int i = 0; i < 24; i++) {
      const double a = i * .2618, d = fld(SEA, x + m::sin(a) * 14, z + m::cos(a) * 14);
      if (d < bs) {
        bs = d;
        b = a;
      }
    }
    return b;
  };
  put("start", "Landing beach", S.x, S.z, 9, "", 0, {}, false);
  start = S;
  const double sa = toSea(S.x, S.z), side = sa + 1.35;
  put("rowboat", "Rowing boat", S.x + m::sin(sa) * 6 + m::sin(side) * 7, S.z + m::cos(sa) * 6 + m::cos(side) * 7, 3, "rowboat", sa + 1.2,
      {{.8, 1.9, 0, 0}}, false);
  auto fromS = [&](double x, double z, double a, double b) {
    const double d = dist(x, z, S.x, S.z);
    return d < a ? (d - a) * .7 : d > b ? (b - d) * .4 : 0;
  };
  auto shore = [&](double a, double b, double sep = 26) {
    return seek(
        [&](double x, double z) {
          const double cd = fld(SEA, x, z);
          return cd < 9 || cd > 19 || fld(RIV, x, z) < 20 ? -1e9 : -rough(x, z, 8) * 3 + fromS(x, z, a, b);
        },
        sep, 330, 1600);
  };
  {
    const Vec2d a = shore(55, 95);
    put("rorbu", "Fisherman’s rorbu", a.x, a.z, 9, "rorbu", toSea(a.x, a.z), {{2.7, 2.1, 0, .2}});
    const Vec2d b = shore(70, 130, 24);
    put("hjell", "Stockfish racks", b.x, b.z, 5, "hjell", toSea(b.x, b.z) + .3, {{1.2, 2.8, 0, 0}}, false);
  }
  {
    const double x = P.x * f + (R() - .5) * 30, z = P.z + (R() - .5) * 30, r = R() * 6.28;
    put("lavvu", "Áilu’s camp", x, z, 11, "lavvu", r, {{1.7, 1.7, 0, 0}});
  }
  {
    const Vec2d a =
        seek([&](double x, double z) { return land(x, z, 24) && hh(x, z) < 15 ? -rough(x, z, 15) * 4 + fromS(x, z, 90, 190) : -1e9; });
    const double rot = R() * 6.28, q = rot + 1.2;
    put("farm", "Abandoned farm", a.x, a.z, 15, "farmhouse", rot, {{3.6, 2.4, 0, 0}});
    put("stabbur", "Stabbur", a.x + m::sin(q) * 19, a.z + m::cos(q) * 19, 6, "stabbur", rot - 1.1, {{1.8, 1.8, 0, 0}}, false);
  }
  {
    const Vec2d a =
        seek([&](double x, double z) { return land(x, z, 24) && hh(x, z) < 26 ? -rough(x, z, 14) * 3 + fromS(x, z, 210, 420) : -1e9; }, 95);
    put("church", "Stave church", a.x, a.z, 14, "stavechurch", R() * 6.28, {{4.4, 3.2, 0, 0}});
  }
  /** foot of a rock wall: level in front, steep behind; the front faces downhill */
  struct Spot {
    double x, z, r;
  };
  auto wall = [&](double a, double b, double sep, double hi = 34) {
    const Vec2d p = seek(
        [&](double x, double z) {
          if (!land(x, z, 14) || hh(x, z) > hi) return -1e9;
          const double c = hh(x, z);
          double up = 0, ua = 0;
          for (int i = 0; i < 12; i++) {
            const double q = i * .5236, d = hh(x + m::sin(q) * 9, z + m::cos(q) * 9) - c;
            if (d > up) {
              up = d;
              ua = q;
            }
          }
          const double fl = std::fabs(hh(x - m::sin(ua) * 9, z - m::cos(ua) * 9) - c);
          return std::min(up, 9.) * 2 - fl * 3 + fromS(x, z, a, b);
        },
        sep);
    const double c = hh(p.x, p.z);
    double up = -9, rot = 0;
    for (int i = 0; i < 24; i++) {
      const double q = i * .2618, d = hh(p.x + m::sin(q) * 9, p.z + m::cos(q) * 9) - c;
      if (d > up) {
        up = d;
        rot = q + PI;
      }
    }
    return Spot{p.x, p.z, rot};
  };
  {
    const Spot a = wall(170, 420, 90);
    put("mine", "Old mine", a.x, a.z, 11, "minegate", a.r, {{4.4, 2.2, 0, -2.2}, {.6, .8, 0, 1.6}});
    const Spot b = wall(150, 420, 80, 24);
    put("den", "Bear den", b.x, b.z, 8, "den", b.r, {{2.6, 1.7, 0, -1}});
  }
  for (int i = 1; i <= 3; i++) {
    const Spot a = wall(i == 1 ? 70 : 130, i == 1 ? 170 : 420, 70);
    put("cave" + std::to_string(i), "Overhang", a.x, a.z, 6, "cave", a.r,
        {{3.3, .8, 0, -2.5}, {.75, 1.7, 2.75, -.4}, {.75, 1.7, -2.75, -.4}})
        .shelter = 2.6;
  }
  {
    const Vec2d a = seek(
        [&](double x, double z) {
          return land(x, z, 20) && hh(x, z) > 9 ? -rough(x, z, 8) * 3 + fromS(x, z, 220, 460) + std::min(10., hh(x, z) * .4) : -1e9;
        },
        80);
    put("spring", "Hot spring", a.x, a.z, 8, "hotspring");
  }
  // summits: the best height in each quarter of the map
  {
    struct V {
      const char *id, *name;
      int a, b;
    };
    for (const V& v : {V{"varde1", "South-west varde", -1, 1}, V{"varde2", "South-east varde", 1, 1},
                       V{"varde3", "North-west varde", -1, -1}, V{"varde4", "North-east varde", 1, -1}}) {
      const Vec2d a = seek(
          [&](double x, double z) {
            return x * v.a < 24 || z * v.b < 24 || !land(x, z, 12) || std::fabs(x) > 306 || std::fabs(z) > 306
                       ? -1e9
                       : std::min(34., hh(x, z)) * 1.7 - rough(x, z, 6) * 1.5 + std::min(0., dist(x, z, S.x, S.z) - 110) * .3;
          },
          75, 306, 2200);
      put(v.id, v.name, a.x, a.z, 5).clear = 7;
    }
  }
  {
    const Vec2d a = seek([&](double x, double z) { return land(x, z, 22) ? -rough(x, z, 9) * 4 + fromS(x, z, 120, 330) : -1e9; }, 62);
    put("mound", "Burial mounds", a.x, a.z, 8, "mound", .6, {{3.4, 2.7, 0, 0}});
    const double q = R() * 6.28;
    put("mound2", "Burial mound", a.x + m::sin(q) * 18, a.z + m::cos(q) * 18, 6, "mound", 1.9, {{3.4, 2.7, 0, 0}}, false);
  }
  {
    const Vec2d a =
        seek([&](double x, double z) { return land(x, z, 14) && hh(x, z) > 8 ? -rough(x, z, 5) * 3 + fromS(x, z, 170, 430) : -1e9; }, 55);
    put("petrified", "Troll stone", a.x, a.z, 5, "trollstone", 2.4, {{1.1, .9, 0, 0}});
  }
  {
    const Vec2d a = seek(
        [&](double x, double z) {
          return land(x, z, 20) && hh(x, z) > 12 && hh(x, z) < 34 ? -rough(x, z, 9) * 3 + fromS(x, z, 140, 400) : -1e9;
        },
        70);
    put("seter", "Mountain dairy", a.x, a.z, 9, "seter", R() * 6.28, {{2.5, 1.9, 0, 0}});
  }
  {
    const Vec2d a =
        seek([&](double x,
                 double z) { return land(x, z, 16) ? -rough(x, z, 9) * 4 + std::min(12., hh(x, z)) * .5 + fromS(x, z, 160, 430) : -1e9; },
             65);
    put("circle", "Stone ring", a.x, a.z, 9, "stonering");
  }
  {
    const Vec2d a = shore(120, 330, 60);
    put("light", "Lighthouse", a.x, a.z, 6, "lighthouse", toSea(a.x, a.z), {{1.5, 1.5, 0, 0}});
  }
  {
    Vec2d b{S.x + m::sin(sa) * 80, S.z + m::cos(sa) * 80};
    double bs = -1e9;
    for (int i = 0; i < 700; i++) {
      const double x = (R() * 2 - 1) * 336, z = (R() * 2 - 1) * 300, cd = fld(SEA, x, z);
      if (cd > -50 || cd < -84) continue;
      const double s = -std::fabs(cd + 64) + fromS(x, z, 90, 220);
      if (s > bs) {
        bs = s;
        b = {x, z};
      }
    }
    put("ship", "DS Havørna", b.x, b.z, 0, "shipwreck", R() * 6.28, {{2.7, 8.8, 0, 0}});
  }
  for (int i = 1; i <= 5; i++) {
    const Vec2d a =
        seek([&](double x, double z) { return land(x, z, 12) ? -rough(x, z, 4) * 3 + fromS(x, z, 80 + i * 20, 460) : -1e9; }, 72);
    put("rune" + std::to_string(i), "Runestone", a.x, a.z, 4, "", 0, {}, false);
  }

  // ---- 3. level the sites
  for (auto& p : pois) {
    p.y = p.id == "ship" ? 0 : std::max(.9, hh(p.x, p.z));
    if (!p.flat) continue;
    const double r = p.flat * 2;
    const int i0 = ifloor((p.x - r + HALF) / C), i1 = iceil((p.x + r + HALF) / C), j0 = ifloor((p.z - r + HALF) / C),
              j1 = iceil((p.z + r + HALF) / C);
    for (int j = std::max(0, j0); j <= std::min(M - 1, j1); j++)
      for (int i = std::max(0, i0); i <= std::min(M - 1, i1); i++) {
        const double d = dist(gx(i), gx(j), p.x, p.z);
        const int q = at(i, j);
        if (d < r && SEA[q] > -2) H[q] = (float)lrp(p.y, H[q], smooth(p.flat * .85, r, d));
      }
  }

  // ---- 4. trails: cheapest way from the beach to everything, then cut into the slope
  constexpr int T = 4, N = SPAN / T + 1;
  std::vector<double> cost(N * N, 1e9);
  std::vector<int> from(N * N, -1);
  std::vector<float> th(N * N);
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) th[j * N + i] = H[at(i * 2, j * 2)];
  auto cell = [&](double x, double z) {
    return (int)clamp(m::round((z + HALF) / T), 0, N - 1) * N + (int)clamp(m::round((x + HALF) / T), 0, N - 1);
  };
  std::vector<std::pair<double, int>> heap;
  auto push = [&](double c, int k) {
    heap.emplace_back(c, k);
    size_t i = heap.size() - 1;
    while (i) {
      const size_t p = (i - 1) >> 1;
      if (heap[p].first <= heap[i].first) break;
      std::swap(heap[p], heap[i]);
      i = p;
    }
  };
  auto pop = [&] {
    const auto r = heap[0], l = heap.back();
    heap.pop_back();
    if (!heap.empty()) {
      heap[0] = l;
      size_t i = 0;
      for (;;) {
        size_t c = i * 2 + 1;
        if (c >= heap.size()) break;
        if (c + 1 < heap.size() && heap[c + 1].first < heap[c].first) c++;
        if (heap[i].first <= heap[c].first) break;
        std::swap(heap[c], heap[i]);
        i = c;
      }
    }
    return r;
  };
  // buildings are walked around, not through
  std::vector<char> built(N * N);
  for (const auto& p : pois)
    for (const auto& b : p.boxes) {
      const double c = m::cos(p.rot), q = m::sin(p.rot), cx = p.x + b.ox * c + b.oz * q, cz = p.z - b.ox * q + b.oz * c,
                   R0 = std::max(b.hx, b.hz) + 3;
      for (double x = cx - R0; x <= cx + R0; x += 2)
        for (double z = cz - R0; z <= cz + R0; z += 2) {
          const double dx = x - cx, dz = z - cz;
          if (std::fabs(dx * c - dz * q) < b.hx + 2.2 && std::fabs(dx * q + dz * c) < b.hz + 2.2) built[cell(x, z)] = 1;
        }
    }
  /** where a trail ends: at the door, or at the foot of a cairn */
  auto door = [&](const Poi& p) -> Vec2d {
    const double d = std::max(p.flat * .75, 5.);
    return !p.boxes.empty()        ? Vec2d{p.x + m::sin(p.rot) * d, p.z + m::cos(p.rot) * d}
           : starts(p.id, "varde") ? Vec2d{p.x + 2.4, p.z}
                                   : Vec2d{p.x, p.z};
  };
  const int s0 = cell(S.x, S.z);
  cost[s0] = 0;
  push(0, s0);
  while (!heap.empty()) {
    const auto [c, k] = pop();
    if (c > cost[k]) continue;
    const int i = k % N, j = k / N;
    for (int a = -1; a <= 1; a++)
      for (int b = -1; b <= 1; b++) {
        if ((!a && !b) || i + a < 3 || j + b < 3 || i + a > N - 4 || j + b > N - 4) continue;
        const int n = k + b * N + a;
        const double l = a && b ? 5.657 : 4, g = std::fabs((double)th[n] - (double)th[k]) / l,
                     wet = (double)th[n] < .2 ? (fld(SEA, (i + a) * T - HALF, (j + b) * T - HALF) < 2 ? 9 : 2.2) : 0,
                     e = c + l * (1 + g * g * 26 + (g > .9 ? 12 : 0) + wet + (built[n] ? 40 : 0) +
                                  (g3 && (double)th[n] < .3 && fld(OPEN, (i + a) * T - HALF, (j + b) * T - HALF) < 5 ? 90 : 0));
        if (e < cost[n]) {
          cost[n] = e;
          from[n] = k;
          push(e, n);
        }
      }
  }
  std::vector<float> tw(M * M), ty(M * M);
  static const std::set<Str> major = {"farm", "church", "mine", "lavvu", "seter", "rorbu", "light", "varde1", "varde2", "varde3", "varde4"};
  trails.clear();
  struct Bridge {
    double x, z, a;
  };
  bool bridged = false;
  Bridge B{};
  auto route = [&](const Poi& p) {
    const Vec2d d = door(p);
    int k = cell(d.x, d.z), guard = 0;
    std::vector<Vec2d> pts{d};
    while (k != s0 && from[k] >= 0 && guard++ < 900) {
      k = from[k];
      pts.push_back({(double)(k % N) * T - HALF, (double)(k / N) * T - HALF});
    }
    for (int q = 0; q < 2; q++) {
      auto o = pts;
      for (size_t i = 1; i + 1 < pts.size(); i++)
        o[i] = {(pts[i - 1].x + pts[i].x * 2 + pts[i + 1].x) / 4, (pts[i - 1].z + pts[i].z * 2 + pts[i + 1].z) / 4};
      pts = o;
    }
    return pts;
  };
  std::vector<std::pair<Str, std::vector<Vec2d>>> goals;
  for (const auto& p : pois)
    if (p.id != "start" && p.id != "ship" && p.id != "rowboat") goals.emplace_back(p.id, route(p));
  // the bridge stands where the first of the main trails meets the river, square across it
  for (const auto& [id, t] : goals) {
    if (!major.count(id) || bridged) continue;
    for (size_t i = 0; i + 1 < t.size() && !bridged; i++)
      for (int k = 0; k < 4; k++) {
        const double x = lrp(t[i].x, t[i + 1].x, k / 4.), z = lrp(t[i].z, t[i + 1].z, k / 4.);
        const Seg e = polyDist(x * f, z, y.river);
        if (e.d < 1.2 && fld(SEA, x, z) > 16 && y.pool(y.lake, x * f, z) > 14) {
          const int n = (int)y.river.size() - 1, q = std::min(n - 1, ifloor(e.t * n));
          const Vec2d a = y.river[q], b = y.river[q + 1];
          B = {x, z, m::atan2(-(b.z - a.z), (b.x - a.x) * f)};
          bridged = true;
          break;
        }
      }
  }
  auto onto = [&](Vec2d p) -> Vec2d {
    if (!bridged) return p;
    const double c = m::cos(B.a), q = m::sin(B.a), dx = p.x - B.x, dz = p.z - B.z, u = dx * c - dz * q, v = dx * q + dz * c;
    if (std::fabs(u) > 11 || std::fabs(v) > 15) return p;
    const double k = u * smooth(8.5, 15, std::fabs(v));
    return {B.x + k * c + v * q, B.z - k * q + v * c};
  };
  for (const auto& [id, raw] : goals) {
    const bool big = major.count(id) > 0;
    std::vector<Vec2d> pts;
    for (size_t i = 0; i < raw.size(); i++) {
      if (i) pts.push_back(onto({(raw[i - 1].x + raw[i].x) / 2, (raw[i - 1].z + raw[i].z) / 2}));
      pts.push_back(onto(raw[i]));
    }
    struct L3 {
      double x, z, h;
    };
    std::vector<L3> line;
    for (size_t i = 0; i + 1 < pts.size(); i++)
      for (int t = 0; t < 3; t++) {
        const double x = lrp(pts[i].x, pts[i + 1].x, t / 3.), z = lrp(pts[i].z, pts[i + 1].z, t / 3.);
        line.push_back({x, z, hh(x, z)});
      }
    for (int q = 0; q < 70; q++)
      for (size_t i = 1; i + 1 < line.size(); i++)
        if (line[i].h > .35) line[i].h = std::max(.4, line[i].h * .4 + (line[i - 1].h + line[i + 1].h) * .3);
    if (big) trails.push_back(pts);
    for (const auto& l : line) {
      if (l.h < .4 || hh(l.x, l.z) < .3) continue;
      const int rr = big ? 6 : 5, i0 = ifloor((l.x - rr + HALF) / C), j0 = ifloor((l.z - rr + HALF) / C);
      for (int j = std::max(0, j0); j <= std::min(M - 1, j0 + rr + 1); j++)
        for (int i = std::max(0, i0); i <= std::min(M - 1, i0 + rr + 1); i++) {
          const double d = dist(gx(i), gx(j), l.x, l.z), v = smooth(rr, 1.9, d);
          const int q = at(i, j);
          if (v > tw[q]) {
            tw[q] = (float)v;
            ty[q] = (float)l.h;
          }
        }
    }
  }
  for (size_t q = 0; q < H.size(); q++)
    if (tw[q] > 0 && (double)H[q] > .3) H[q] = (float)lrp(H[q], ty[q], tw[q]);
  {
    if (!bridged) B = {y.river[3].x * f, y.river[3].z, 0};
    const double c = m::cos(B.a), s = m::sin(B.a);
    put("bridge", "Bridge", B.x, B.z, 0, "footbridge", B.a, {}, false);
    bridgeAt = (int)pois.size() - 1;
    for (int j = 0; j < M; j++)
      for (int i = 0; i < M; i++) {
        const double dx = gx(i) - B.x, dz = gx(j) - B.z;
        if (std::fabs(dx) > 13 || std::fabs(dz) > 13) continue;
        const double lx = dx * c - dz * s, lz = std::fabs(dx * s + dz * c);
        const int q = at(i, j);
        if (std::fabs(lx) < 6 && lz > 2.6 && lz < 13)
          H[q] = (float)lrp(H[q], std::max((double)H[q], 1.04), smooth(6, 3.4, std::fabs(lx)) * smooth(13, 8, lz));
      }
  }
  // here and there the river is too quick to freeze, but never where people cross it
  if (g3) {
    for (int j = 0; j < M; j++)
      for (int i = 0; i < M; i++) {
        const int q = at(i, j);
        if (RIV[q] > 12 || SEA[q] < 12) continue;
        const double x = gx(i), z = gx(j);
        double tr = 0;
        for (int a = -3; a <= 3; a++)
          for (int b = -3; b <= 3; b++)
            if (i + a >= 0 && i + a < M && j + b >= 0 && j + b < M) tr = std::max(tr, (double)tw[at(i + a, j + b)]);
        const double v = noise(x * .017, z * .017 + 2, seed + 76);
        if (tr > .02 || v < .08 || dist(x, z, B.x, B.z) < 22 || y.pool(y.lake, x * f, z) < 6) continue;
        OPEN[q] = (float)std::min((double)OPEN[q], RIV[q] - 7 * smooth(.08, .2, v));
      }
    Rng Q(seed ^ 0xb0b0);
    burnt = {0, 0, 0};
    double bs = -1e9;
    for (int i = 0; i < 160; i++) {
      const double x = (Q() * 2 - 1) * 280, z = (Q() * 2 - 1) * 280;
      if (!land(x, z, 30) || hh(x, z) > 15) continue;
      double v = -rough(x, z, 20) * .8 + Q() * 5 - std::fabs(dist(x, z, S.x, S.z) - 170) * .05;
      for (const auto& p : pois)
        if (p.flat) v += std::min(0., dist(p.x, p.z, x, z) - 52) * .5;
      if (v > bs) {
        bs = v;
        burnt = {x, z, 38 + Q() * 16};
      }
    }
  }
  // signposts where the trails leave the farm and the church road
  for (int i = 0; i < 2 && i < (int)trails.size(); i++) {
    const auto& t = trails[i];
    const Vec2d p = t[ifloor(t.size() * (i ? .5 : .6))];
    put("sign" + std::to_string(i + 1), "Signpost", p.x + 2.4, p.z + 1.4, 2, "signpost", R() * 6.28, {}, false);
  }

  // ---- 5. fine grid with small unevenness, off the trails
  h.assign(GRID * GRID, 0);
  for (int j = 0; j < GRID; j++)
    for (int i = 0; i < GRID; i++) {
      const double x = i - HALF, z = j - HALF;
      double v = hh(x, z);
      if (v > 1.2) {
        const double t = fld(tw, x, z), mt = fld(MT, x, z);
        v += (noise(x * .19, z * .19, seed + 90) * .22 + noise(x * .47, z * .47, seed + 91) * .1 * (1 + mt * 2.5)) * (1 - t) *
             smooth(1.2, 2.6, v);
      }
      h[j * GRID + i] = (float)v;
    }
  for (auto& p : pois)
    if (p.id != "ship") p.y = p.id == "bridge" ? .75 : height(p.x, p.z);
  if (attempt < 8 && !sound()) return generate(attempt + 1);
  seaF = std::move(SEA);
  rivF = std::move(RIV);
  trailF = std::move(tw);
  rockF = std::move(MT);
  openF = std::move(OPEN);
  if (g3) {
    for (int j = 0; j < GRID; j++)
      for (int i = 0; i < GRID; i++) {
        const double x = i - HALF, z = j - HALF;
        float& v = h[j * GRID + i];
        if (v < 1) continue;
        const double t = field(trailF, x, z);
        if (t > .5) continue;
        const Soil q = soil(x, z, v, .1, .2);
        if (q.bog > .05) v += (float)((std::fabs(noise(x * .42, z * .42, seed + 92)) * .55 - .16) * q.bog * (1 - t * 2));
        if (q.slab > .05) v += (float)(smooth(-.1, .25, noise(x * .16, z * .16, seed + 93)) * .5 * q.slab * (1 - t * 2));
      }
    for (auto& p : pois)
      if (p.id != "ship" && p.id != "bridge") p.y = height(p.x, p.z);
  }
  paint();
  scatter();
  if (gen >= 25 || g3) outcrops();
  seam0 = (int)nodes.size();
  if (g3) {
    seams();
    vein0 = (int)nodes.size();
    veins();
  }
}
/** every landmark can be walked to from the beach, and no two stand in each other's yard */
bool World::sound() const {
  constexpr int N = 384;
  std::vector<char> seen(N * N);
  auto c = [](double x, double z) { return ifloor((z + HALF) / 2) * N + ifloor((x + HALF) / 2); };
  std::vector<int> q{c(start.x, start.z)};
  std::vector<float> S(N * N);
  for (int k = 0; k < N * N; k++) S[k] = (float)std::max(0., height((k % N) * 2 - HALF + 1, (k / N) * 2 - HALF + 1));
  seen[q[0]] = 1;
  while (!q.empty()) {
    const int k = q.back(), i = k % N, j = k / N;
    q.pop_back();
    for (int n : {i < N - 7 ? k + 1 : -1, i > 6 ? k - 1 : -1, j < N - 7 ? k + N : -1, j > 6 ? k - N : -1})
      if (n >= 0 && !seen[n] && (double)S[n] - (double)S[k] < 1.9) {
        seen[n] = 1;
        q.push_back(n);
      }
  }
  for (const auto& p : pois) {
    bool ok = false;
    for (double a = 0; a < 6.3 && !ok; a += .5)
      for (int r : {2, 5})
        if (seen[c(clamp(p.x + m::sin(a) * r, -380, 380), clamp(p.z + m::cos(a) * r, -380, 380))]) {
          ok = true;
          break;
        }
    if (!ok && p.id != "ship") return false;
    if (p.flat > 4 && p.label)
      for (const auto& o : pois)
        if (&o != &p && o.flat > 4 && o.label && dist(o.x, o.z, p.x, p.z) < (o.flat + p.flat) * .85) return false;
  }
  return true;
}
/** what lies on the ground, for drawing: forest floor, heath, scree, and trail (low half) or glacier (high half) */
void World::paint() {
  constexpr int N = 384;
  cover.assign(N * N * 4, 0);
  cover2.assign(N * N * 4, 0);
  cover3.assign(N * N * 4, 0);
  const int s = seed;
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      const double x = (i + .5) * 2 - HALF, z = (j + .5) * 2 - HALF, h = height(x, z);
      uint8_t* q = &cover[(j * N + i) * 4];
      if (h < -.3) continue;
      const double f = forest(x, z), sl = slope(x, z), wind = noise(x * .035, z * .035, s + 120), t = field(trailF, x, z), sd = sea(x, z);
      q[0] = (uint8_t)(clamp(f * 1.25 - .25) * 255);
      q[1] = (uint8_t)(clamp(smooth(.05, .5, wind) * (1 - f) * smooth(30, 16, h) * smooth(1.2, 3, h)) * 255);
      q[2] = (uint8_t)(clamp(smooth(.42, .8, sl) * .7 + smooth(.25, .6, noise(x * .05, z * .05, s + 121)) * smooth(12, 24, h) +
                             smooth(9, 1, sd) * smooth(-1, 2, sd) * .8) *
                       255);
      const double ice = smooth(38, 46, h) * smooth(-.1, .3, noise(x * .012, z * .012, s + 122)) * smooth(.75, .4, sl);
      q[3] = (uint8_t)(ice > .25 ? 128 + ice * 127 : clamp(t) * 120);
      if (gen == 3) {
        const Soil o = soil(x, z, h, sl, f);
        uint8_t *a = &cover2[(j * N + i) * 4], *b = &cover3[(j * N + i) * 4];
        auto B = [](double v) { return (uint8_t)(clamp(v) * 255); };
        a[0] = B(o.bog);
        a[1] = B(o.meadow);
        a[2] = B(o.gravel);
        a[3] = B(o.slab);
        b[0] = B(o.burn);
        b[1] = B(o.leaf);
        b[2] = B(o.lichen);
        b[3] = B(o.warm);
      }
    }
}
/** plants, stone and driftwood, by altitude, wetness and shelter */
void World::scatter() {
  Rng R(seed ^ 0x51ab);
  const double S = 3.3;
  const int n = ifloor(SPAN / S);
  const Vec2d st = start;
  auto add = [&](const char* k, double x, double z, double s = 1) { plant(k, x, z, s, R); };
  const double F = lay.flip;
  const Round P = lay.plain;
  nodes.reserve(14000);
  double inland = 0;
  {
    double bs = -1;
    for (int i = 0; i < 16; i++) {
      const double a = i * .3927, d = sea(st.x + m::sin(a) * 18, st.z + m::cos(a) * 18);
      if (d > bs) {
        bs = d;
        inland = a;
      }
    }
  }
  const double si = m::sin(inland), co = m::cos(inland);
  auto I = [&](double f, double u) { return Vec2d{st.x + si * f + co * u, st.z + co * f - si * u}; };
  auto put = [&](const char* k, Vec2d p) { add(k, p.x, p.z); };
  for (int i = 0; i < 9; i++) put("sticks", I(8 + m::cos(i * .7) * (5 + i % 2 * 5), m::sin(i * .7) * (7 + i % 2 * 6)));
  for (int i = 0; i < 4; i++) put("stones", I(8 + m::cos(i * 1.4 + 1) * 6, m::sin(i * 1.4 + 1) * 9));
  for (int i = 0; i < 6; i++) put("reeds", I(1 + R() * 4, (i % 2 ? 11 : -12) + (i % 2 ? 1 : -1) * i * 1.6));
  for (int i = 0; i < 5; i++) put("birch", I(16 + R() * 8, -14 + i * 7));
  for (int i = 0; i < 6; i++) put("lingon", I(12 + i % 3 * 5, (i % 2 ? 1 : -1) * (10 + i * 2.5)));
  for (int i = 0, k = 0; i < 60 && k < 11; i++) {
    const double a = 21 + R() * 26, b = -20 + R() * 40;
    const Vec2d p = I(a, b);
    if (height(p.x, p.z) < 1 || slope(p.x, p.z) > 1 || sea(p.x, p.z) < 12) continue;
    bool no = false;
    for (const auto& q : pois)
      if (q.id != "start" && dist(p.x, p.z, q.x, q.z) < q.flat + 3) {
        no = true;
        break;
      }
    if (no) continue;
    add(k % 4 == 3 ? "pine" : k % 4 == 2 ? "birch" : "spruce", p.x, p.z, .8 + R() * .3);
    k++;
  }
  {
    const Poi mine = poi("mine");
    for (int i = 0; i < 10; i++) {
      const double a = mine.rot - 1.3 + i * .29, x = mine.x + m::sin(a) * (14 + R() * 8), z = mine.z + m::cos(a) * (14 + R() * 8);
      add(i % 2 ? "iron" : "coal", x, z);
    }
  }
  for (int cz = 0; cz < n; cz++)
    for (int cx = 0; cx < n; cx++) {
      const double x = -HALF + (cx + .12 + R() * .76) * S, z = -HALF + (cz + .12 + R() * .76) * S, r1 = R(), r2 = R(), r3 = R(),
                   h = height(x, z);
      if (std::fabs(x) > HALF - 8 || std::fabs(z) > HALF - 8) continue;
      const double cd = sea(x, z);
      if (h < .12) {
        if (gen == 3 && open(x, z)) {
          if (h > -1.2 && r1 < .09 && cd > 6) add("mussels", x, z);
          else if (h > -.5 && r1 < .5 && cd > 6 && pool(x, z) < 6) add("cattail", x, z, .8 + r3 * .4);
          continue;
        }
        if (h > -.25 && r1 < .3 && cd > 6) add("reeds", x, z);
        continue;
      }
      const double sl = slope(x, z), t = field(trailF, x, z);
      if (sl > 1.35 || t > .42) continue;
      bool skip = dist(x, z, st.x, st.z) < 12;
      for (const auto& p : pois)
        if (dist(x, z, p.x, p.z) < p.keep()) skip = true;
      if (skip) continue;
      const double f = forest(x, z), rd = riverDist(x, z), wet = smooth(24, 8, std::min(rd, pool(x, z))),
                   b = noise(x * .013, z * .013, seed + 90), belt = smooth(13, 20, h), pd = dist(x * F, z, P.x, P.z) - P.r;
      const bool old = noise(x * .02, z * .02, seed + 95) > .3;
      if (gen == 3) {
        const Soil o = soil(x, z, h, sl, f);
        if (o.burn > .45) {
          if (r1 < .34 * o.burn) add(r2 < .82 ? "burnt" : "dead", x, z, .8 + r3 * .4);
          else if (r2 < .02) add("coal", x, z);
          else if (r2 < .05) add("windfall", x, z);
          else if (r2 < .075) add("bones", x, z);
          else if (r2 < .1) add("sticks", x, z);
          continue;
        }
        if (o.bog > .45) {
          if (r1 < .045) add(r2 < .5 ? "dead" : "birch", x, z, .5 + r3 * .25);
          else if (r2 < .022) add("iron", x, z, .8 + r3 * .3);
          else if (r2 < .058) add("peat", x, z, .8 + r3 * .5);
          else if (r2 < .16) add("cotton", x, z, .8 + r3 * .5);
          else if (r2 < .2) add("reeds", x, z);
          else if (r2 < .225) add("cloud", x, z, .9 + r3 * .3);
          else if (r2 < .245) add("moss", x, z);
          continue;
        }
        if (o.slab > .5 && r1 < .25) {
          if (r2 < .3) add("mossrock", x, z, .7 + r3 * .8);
          else if (r2 < .4) add("boulder", x, z, .6 + r3 * .7);
          else if (r2 < .47) add("stones", x, z);
          else if (r2 < .53) add("juniper", x, z, .7 + r3 * .5);
          else if (r2 < .555 && r3 < .6) add(r3 < .35 ? "iron" : "coal", x, z);
          continue;
        }
        if (o.gravel > .4 && r1 < .5) {
          if (r2 < .16) add("willow", x, z, .7 + r3 * .5);
          else if (r2 < .24) add("stones", x, z);
          else if (r2 < .3) add("rock", x, z, .5 + r3 * .5);
          else if (r2 < .34) add("driftwood", x, z);
          continue;
        }
        if (o.meadow > .5 && r1 > f * .5) {
          if (r2 < .075) add("hay", x, z, .8 + r3 * .5);
          else if (r2 < .1) add("rosehip", x, z);
          else if (r2 < .115) add("birch", x, z, .8 + r3 * .4);
          else if (r2 < .13) add("juniper", x, z, .8 + r3 * .5);
          else if (r2 < .14) add("mossrock", x, z, .6 + r3 * .6);
          else if (r2 < .15) add("sticks", x, z);
          continue;
        }
        if (r1 < f * .74 && o.leaf > .5 && r2 < .72) {
          add("birch", x, z, .8 + r3 * .45);
          continue;
        }
      }
      if (r1 < f * .74) {
        const char* k = r2 < .03    ? "dead"
                        : r2 < .05  ? "windfall"
                        : belt > .5 ? (r2 < .74 ? "birch" : "spruce")
                        : wet > .45 ? (r2 < .8 ? "birch" : "spruce")
                        : b > .12   ? (r2 < .8 ? "spruce" : "birch")
                        : b < -.14  ? (r2 < .76   ? "pine"
                                       : r2 < .92 ? "birch"
                                                  : "spruce")
                        : r2 < .42  ? "spruce"
                        : r2 < .7   ? "pine"
                                    : "birch";
        add(k, x, z, (belt > .5 ? .55 : old ? 1.02 : .8) + r3 * (belt > .5 ? .25 : .42));
        continue;
      }
      const double q = r2;
      if (h > 17 || sl > .55) {
        if (q < .055) add("rock", x, z, .8 + r3 * .7);
        else if (q < .073) add("boulder", x, z, .8 + r3 * .6);
        else if (q < .082 && sl < .9) add("crag", x, z, .8 + r3 * .7);
        else if (q < .094) add("stones", x, z);
        else if (h > 13 && q < .107) add(r3 < .55 ? "iron" : "coal", x, z);
        else if (h > 24 && q < .118) add("iceblock", x, z, .7 + r3 * .8);
        else if (h < 30 && q < .17) add("scrub", x, z, .8 + r3 * .5);
        else if (q < .18) add("moss", x, z);
        else if (q < .186) add("bones", x, z);
        continue;
      }
      if (cd < 9) {
        if (q < .11) add("driftwood", x, z);
        else if (q < .135) add("amber", x, z);
        else if (q < .2) add("stones", x, z);
        else if (q < .24) add("rock", x, z, .6 + r3 * .4);
        continue;
      }
      if (q < .026) add("sticks", x, z);
      else if (q < .040) add("stones", x, z);
      else if (q < .050) add("rock", x, z, .7 + r3 * .4);
      else if (q < .055) add("boulder", x, z, .7 + r3 * .5);
      else if (q < .082 && f > .1) add("sapling", x, z, .7 + r3 * .5);
      else if (q < .106) add("juniper", x, z, .8 + r3 * .5);
      else if (q < .146 && f > .1) add("lingon", x, z, .9 + r3 * .3);
      else if (q < .165 && (wet > .15 || pd < 12)) add("cloud", x, z, .9 + r3 * .3);
      else if (q < .176 && f > .2) add("chaga", x, z);
      else if (pd < 0 && q < .21) add(r3 < .5 ? "scrub" : "reeds", x, z, .8);
      else if (wet > .4 && q < .24) add("reeds", x, z);
      else if (f > .4 && q < .196) add("moss", x, z);
      else if (f < .3 && q < .196) add(r3 < .5 ? "rosehip" : "scrub", x, z);
      else if (q > .994) add("windfall", x, z);
    }
}
/** black bands in the rock, spread over the whole valley. Planted after everything else, so an older winter keeps its trees where they were */
void World::seams() {
  Rng R(seed ^ 0x5ea115);
  std::vector<Vec2d> at_;
  const double F = 26;
  for (int n = 0; n < 34; n++) {
    Vec2d b;
    double bs = -1e9;
    const double far = n < 7 ? 46 + n * 13 : 0;
    for (int i = 0; i < 160; i++) {
      const double a = R() * 6.283, d = far ? far + R() * 22 : 0, x = far ? start.x + m::sin(a) * d : (R() - .5) * (SPAN - 40),
                   z = far ? start.z + m::cos(a) * d : (R() - .5) * (SPAN - 40);
      if (std::fabs(x) > HALF - 14 || std::fabs(z) > HALF - 14 || height(x, z) < 1.4 || sea(x, z) < 8 || field(trailF, x, z) > .3 ||
          isWater(x, z))
        continue;
      const double sl = slope(x, z);
      if (sl > .8) continue;
      bool no = false;
      for (const Poi& p : pois)
        if (dist(p.x, p.z, x, z) < p.keep() + 4) no = true;
      for (const Vec2d& q : at_)
        if (dist(q.x, q.z, x, z) < F) no = true;
      if (no) continue;
      double v = R() * 1.4 + sl * 2.4 - forest(x, z) * 1.2;
      if (height(x, z) > 10) v += .4;
      for (int k = 0; k < 8 && far; k++)
        if (field(trailF, x + m::sin(k * .785) * 11, z + m::cos(k * .785) * 11) > .4) {
          v += 1.5;
          break;
        }
      if (v > bs) {
        bs = v;
        b = {x, z};
      }
    }
    if (bs < -1e8) continue;
    at_.push_back(b);
    const int k = 2 + (R() < .45);
    for (int i = 0; i < k; i++) {
      const double a = R() * 6.283, x = b.x + m::sin(a) * (i ? 1.7 + R() * 1.3 : 0), z = b.z + m::cos(a) * (i ? 1.7 + R() * 1.3 : 0);
      if (height(x, z) < .6 || isWater(x, z)) continue;
      bool no = false;
      near(x, z, 1.1, [&](const Node& q) {
        if (q.d->block) no = true;
      });
      if (!no) plant("coal", x, z, .85 + R() * .35, R);
    }
  }
}
/** copper, tin, silver and the rest: outcrops of two to four stones, each kind where it belongs. After the coal, so nothing that stood before moves */
void World::veins() {
  struct K {
    const char* k;
    int n, by;
    double lo, hi, rock, wet;
    int most;
  };
  static const K L[] = {{"copper", 15, 4, 0, 99, 1.6, 0, 3}, {"tinstone", 11, 3, 3, 99, 1.1, 0, 2},  {"soapstone", 9, 2, 0, 99, .8, 0, 3},
                        {"flintrock", 9, 2, 0, 9, 0, .8, 2}, {"claybank", 13, 4, .3, 7, -1, 2.6, 3}, {"silverlead", 8, 0, 9, 99, 3, 0, 2},
                        {"quartz", 9, 1, 6, 99, 2.4, 0, 2},  {"garnetrock", 7, 0, 7, 99, 2.4, 0, 2}};
  Rng R(seed ^ 0xb20e2e);
  std::vector<std::pair<Vec2d, int>> at_;
  int kind = 0;
  for (const K& q : L) {
    kind++;
    for (int n = 0; n < q.n; n++) {
      Vec2d b;
      double bs = -1e9;
      const double far = n < q.by ? 38 + n * 17 : 0;
      for (int i = 0; i < 220; i++) {
        const double a = R() * 6.283, d = far + R() * 26, x = far ? start.x + m::sin(a) * d : (R() - .5) * (SPAN - 40),
                     z = far ? start.z + m::cos(a) * d : (R() - .5) * (SPAN - 40), r = R();
        if (std::fabs(x) > HALF - 14 || std::fabs(z) > HALF - 14) continue;
        const double h = height(x, z);
        if (h < std::max(.7, far ? 0 : q.lo) || h > q.hi || field(trailF, x, z) > .3 || isWater(x, z)) continue;
        const double sl = slope(x, z);
        if (sl > .85 || (!q.wet && sea(x, z) < 6)) continue;
        bool no = false;
        for (const Poi& p : pois)
          if (dist(p.x, p.z, x, z) < p.keep() + 4) no = true;
        for (const auto& [v, w] : at_)
          if (dist(v.x, v.z, x, z) < (w == kind ? far ? 24 : 42 : 11)) no = true;
        if (no) continue;
        double v = r * 1.5 + std::min(.8, sl) * q.rock - forest(x, z) * .9;
        if (q.wet)
          for (int k = 0; k < 8; k++)
            if (isWater(x + m::sin(k * .785) * 7, z + m::cos(k * .785) * 7)) {
              v += q.wet;
              break;
            }
        if (v > bs) {
          bs = v;
          b = {x, z};
        }
      }
      if (bs < -1e8) continue;
      at_.push_back({b, kind});
      const int k = 1 + ifloor(R() * q.most);
      for (int i = 0; i < k; i++) {
        const double a = R() * 6.283, d = i ? 1.7 + R() * 1.4 : 0, x = b.x + m::sin(a) * d, z = b.z + m::cos(a) * d;
        if (height(x, z) < .5 || isWater(x, z)) continue;
        bool no = false;
        near(x, z, 1.3, [&](const Node& o) {
          if (o.d->block) no = true;
        });
        if (!no) plant(q.k, x, z, .85 + R() * .35, R);
      }
    }
  }
}
/** a few places with ore and coal within a morning's walk of the beach, so nobody has to find the old mine first */
void World::outcrops() {
  Rng R(seed ^ 0x0feb0b);
  std::vector<Vec2d> at_;
  for (int n = 0; n < 5; n++) {
    const double a0 = 52 + n * 34, a1 = a0 + 36;
    Vec2d b;
    double bs = -1e9;
    for (int i = 0; i < 500; i++) {
      const double a = R() * 6.283, d = a0 + R() * (a1 - a0), x = start.x + m::sin(a) * d, z = start.z + m::cos(a) * d;
      if (std::fabs(x) > HALF - 14 || std::fabs(z) > HALF - 14 || height(x, z) < 1.4 || slope(x, z) > .75 || sea(x, z) < 16 ||
          field(trailF, x, z) > .3)
        continue;
      bool no = false;
      for (const Poi& p : pois)
        if (dist(p.x, p.z, x, z) < p.keep() + 5) no = true;
      for (const Vec2d& q : at_)
        if (dist(q.x, q.z, x, z) < 45) no = true;
      if (no) continue;
      double v = R() * 2 - forest(x, z) * 3;
      if (gen == 3) v += soil(x, z).bog * 3;
      bool by = false;
      for (int k = 0; k < 8; k++)
        if (field(trailF, x + m::sin(k * .785) * 12, z + m::cos(k * .785) * 12) > .4) by = true;
      if (by) v += 5;
      if (v > bs) {
        bs = v;
        b = {x, z};
      }
    }
    if (bs < -1e8) continue;
    at_.push_back(b);
    for (int k = 0; k < 5; k++) {
      const double a = k * 1.257 + R() * .6, d = k ? 2.1 + R() * 1.5 : 0, x = b.x + m::sin(a) * d, z = b.z + m::cos(a) * d;
      plant(k == 2 || k == 4 ? "coal" : "iron", x, z, .85 + R() * .35, R);
    }
  }
}
