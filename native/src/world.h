/** Deterministic world: terrain, water, landmarks and resource nodes grown from a seed.
 *  Same rules as generator 2 of the TypeScript version, so the same number gives the same valley. */
#pragma once
#include "data.h"
#include <memory>
struct Node {
  int id;
  const NodeDef* d;
  int k;
  double x, z, y, r, s;
  int v;
  const Str& name() const { return D.nodes.list[k].first; }
};
struct Box {
  double hx, hz, ox, oz;
};
struct Poi {
  Str id, name, model;
  double x = 0, z = 0, y = 0, rot = 0, flat = 0;
  std::vector<Box> boxes;
  bool label = true;
  double clear = -1, shelter = 0;
  double keep() const { return clear >= 0 ? clear : flat * .95; }
};
struct Round {
  double x = 0, z = 0, r = 0;
};
struct Lay {
  int flip = 1;
  double k = 0, bend = 0;
  int seed = 0;
  struct Arm {
    std::vector<Vec2d> p;
    double w;
  };
  std::vector<Arm> arms;
  std::vector<Vec2d> river;
  Round lake, tarn, plain; /** lakes fed by springs, which never freeze (generation 3) */
  std::vector<Round> ponds;
  double pond(double u, double z) const;
  double coast(double z) const;
  double sea(double u, double z) const;
  double riv(double u, double z) const;
  double pool(const Round& q, double u, double z) const;
};
/** what the ground is made of under the snow, each 0..1 */
struct Soil {
  double bog = 0, meadow = 0, gravel = 0, slab = 0, burn = 0, leaf = 0, lichen = 0, warm = 0;
};
struct World {
  int seed, gen; /** the first node of what was added after the valley was finished */
  int seam0 = 1 << 30, vein0 = 1 << 30;
  Round burnt;
  std::vector<float> h;
  std::vector<Node> nodes;
  std::vector<Poi> pois;
  Vec2d start;
  Round lake, plain;
  std::vector<Vec2d> river;
  Lay lay;
  std::vector<std::vector<Vec2d>> trails;
  /** 2 m fields: metres to the sea, to the river, trail strength, bare rock; and what covers the ground, for drawing */
  std::vector<float> seaF, rivF, trailF, rockF, openF;
  std::vector<uint8_t> cover, cover2, cover3;
  /** gen 2 is the land of versions 1.3 to 2.2, 25 the same with more iron, 3 has open water and many kinds of ground */
  explicit World(int seed, int gen = 3);
  Soil soil(double x, double z) const;
  Soil soil(double x, double z, double h, double sl, double f) const; /** water that carries nobody: one swims */
  bool open(double x, double z) const { return gen == 3 && isWater(x, z) && field(openF, x, z) < 0; }
  double field(const std::vector<float>& A, double x, double z) const;
  /** metres inland, negative out on the fjord */
  double sea(double x, double z) const { return field(seaF, x, z); }
  bool onFjord(double x, double z) const { return sea(x, z) < 6; }
  double pool(double x, double z) const {
    const double u = x * lay.flip;
    double d = std::min(lay.pool(lay.lake, u, z), lay.pool(lay.tarn, u, z));
    return lay.ponds.empty() ? d : std::min(d, lay.pond(u, z));
  }
  double riverDist(double x, double z) const { return field(rivF, x, z); }
  double height(double x, double z) const {
    const double fx = clamp(x + HALF, 0, SPAN - 1e-3), fz = clamp(z + HALF, 0, SPAN - 1e-3);
    const int ix = (int)fx, iz = (int)fz;
    const double u = fx - ix, v = fz - iz;
    const float* q = &h[iz * GRID + ix];
    return ((double)q[0] * (1 - u) + (double)q[1] * u) * (1 - v) + ((double)q[GRID] * (1 - u) + (double)q[GRID + 1] * u) * v;
  }
  double surface(double x, double z) const { return std::max(0., height(x, z)); }
  bool isWater(double x, double z) const { return height(x, z) < -.05; }
  double slope(double x, double z) const {
    return m::hypot(height(x + .7, z) - height(x - .7, z), height(x, z + .7) - height(x, z - .7)) / 1.4;
  }
  /** ice thickness: 1 carries a walker, 0 is open water; it grows through the season */
  double ice(double x, double z, double t) const;
  double forest(double x, double z) const;
  const char* biome(double x, double z) const;
  Poi& poi(const char* id);
  const Poi& poi(const char* id) const { return const_cast<World*>(this)->poi(id); }
  const Poi& bridge() const { return pois[bridgeAt]; }
  void plant(const char* k, double x, double z, double s, Rng& R);
  /** something solid stands within r */ bool near_(double x, double z, double r) const {
    bool y = false;
    near(x, z, r, [&](const Node& n) {
      if (n.d->block) y = true;
    });
    return y;
  }
  template <class F> void near(double x, double z, double r, F fn) const {
    const int a = std::max(0, ifloor((x - r + HALF) / 16)), b = ifloor((x + r + HALF) / 16), c = std::max(0, ifloor((z - r + HALF) / 16)),
              d = ifloor((z + r + HALF) / 16);
    const double rr = r * r;
    for (int i = a; i <= b && i < 48; i++)
      for (int j = c; j <= d && j < 48; j++)
        for (int id : buckets[i * 48 + j]) {
          const Node& n = nodes[id];
          if ((n.x - x) * (n.x - x) + (n.z - z) * (n.z - z) <= rr) fn(n);
        }
  }

  private:
  void generate(int attempt);
  bool sound() const;
  void paint();
  void scatter();
  void outcrops();
  void seams();
  void veins();
  std::vector<int> buckets[48 * 48];
  int bridgeAt = 0;
};
Str valleyName(int seed);
const Str& nodeModel(const Node& n);
