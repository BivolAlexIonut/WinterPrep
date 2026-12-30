/** What the land does by itself: rings on open water, tracks left before you came, steam, and the small things on the ground. */
#include "view.h"
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
void View::nature(double dt) {
  for (size_t i = 0; i < rings.size();) {
    Ring& q = rings[i];
    q.t += dt;
    const double T = 1.9;
    if (q.t > T) {
      rings.erase(rings.begin() + i);
      continue;
    }
    const double k = q.t / T, R = .25 + q.s * 1.25 * k;
    const V3 c = hexc(0xd8ecf8);
    for (int j = 0; j < 22; j++) {
      const double a = j * PI / 11, b = a + PI / 11;
      r.flat.line({q.x + std::cos(a) * R, .035, q.z + std::sin(a) * R}, {q.x + std::cos(b) * R, .035, q.z + std::sin(b) * R}, .02 + .03 * k,
                  c, .26 * (1 - k) * std::min(1., k * 6), eye);
    }
    i++;
  }
  // animals that crossed here an hour ago
  if ((spoorT -= dt) <= 0) {
    spoorT = .3;
    freshTrack.clear();
    for (size_t i = 0; i < spoors.size();) {
      Spoor& s = spoors[i];
      s.t += .3;
      if (s.t > 420) {
        spoors.erase(spoors.begin() + i);
        continue;
      }
      s.on.resize(s.p.size());
      for (size_t j = 0; j + 1 < s.p.size(); j++) {
        const Vec2d a = s.p[j], b = s.p[j + 1];
        const double d = dist(a.x, a.z, g.x, g.z);
        if (d > 33) s.on[j] = 0;
        else if (d < 27 && !s.on[j]) {
          s.on[j] = 1;
          const double l = dist(a.x, a.z, b.x, b.z), r0 = std::atan2(a.x - b.x, a.z - b.z);
          for (int m = 0; m < s.n; m++) {
            const double o = (m - (s.n - 1) / 2.) * .7, ox = std::cos(r0) * o, oz = -std::sin(r0) * o;
            for (double u = 0; u < l; u += .1) {
              const double x = lrp(b.x, a.x, u / l) + ox, z = lrp(b.z, a.z, u / l) + oz;
              if (!g.world->isWater(x, z)) foot("spoor" + std::to_string(m), x, z, r0, .1, s.k, false, g.st->ground(x, z), nullptr);
            }
          }
        }
        if (d < 4 && s.t > 1) {
          freshTrack = s.k;
          if (!s.told) {
            s.told = true;
            newTrack = s.k;
          }
        }
      }
      i++;
    }
  }
  // springs smoke in the cold, and so does water that will not freeze
  if (g.world->gen == 3) {
    if (R() < dt * 9) {
      const double a = R() * 6.283, d = std::sqrt(R()) * 26, x = g.x + std::sin(a) * d, z = g.z + std::cos(a) * d;
      const bool wet = g.world->open(x, z);
      if (wet || g.world->soil(x, z).warm > .5) {
        Spark s{.15, .5, .5, 2.2, 3.6, 0xe6eef6, wet ? .13 : .2, -.05, .4};
        s.dx = std::sin(g.w.windDir) * g.w.wind * .8;
        s.dz = std::cos(g.w.windDir) * g.w.wind * .8;
        fx.emit(Fx3::Soft, x, wet ? .15 : g.world->height(x, z) + .1, z, s);
      }
    }
  }
}
/** twigs, tufts and pebbles, grown from the place itself so they never need remembering */
void View::litter() {
  const World& w = *g.world;
  constexpr double S = 1.7;
  const double rad = std::min(44., vr.f + 6);
  std::unordered_map<int, char> want;
  const int c0 = ifloor((g.x - rad) / S), c1 = iceil((g.x + rad) / S), d0 = ifloor((g.z - rad) / S), d1 = iceil((g.z + rad) / S);
  const bool rich = w.gen == 3;
  std::vector<const Struct*> huts;
  for (const auto& [id, s] : g.st->structs)
    if (s->d->seat.sauna && !s->d->seat.low && dist(s->x, s->z, g.x, g.z) < rad) huts.push_back(&*s);
  for (int i = c0; i <= c1; i++)
    for (int j = d0; j <= d1; j++) {
      const double q0 = hash3(i, j, 91);
      if (q0 > .5 * q.clutter) continue;
      const double x = (i + hash3(i, j, 92)) * S, z = (j + hash3(i, j, 93)) * S;
      if (!seen(x, z, 2) || std::fabs(x) > HALF - 6 || std::fabs(z) > HALF - 6 || dist(x, z, g.x, g.z) > rad) continue;
      bool under = false;
      for (const Struct* s : huts)
        if (dist(s->x, s->z, x, z) < 3) {
          const double c = std::cos(s->r), n = std::sin(s->r), u = (x - s->x) * c - (z - s->z) * n, f = (x - s->x) * n + (z - s->z) * c;
          under |= std::fabs(u) < s->d->box[0] + .3 && std::fabs(f) < s->d->box[1] + .55;
        }
      if (under) continue;
      const int key = (i + 600) * 1400 + j + 600;
      if (bits.count(key)) {
        want[key] = 1;
        continue;
      }
      const double h = w.height(x, z);
      if (h < .3 || w.slope(x, z) > .9 || g.st->floorAt(x, z)) continue;
      const double f = w.forest(x, z), u = hash3(i, j, 94), v = u * 40;
      const char* m = nullptr;
      double sn = .5, sc = .75 + std::fmod(v, 1) * .6, sway = 0;
      if (rich) {
        const Soil o = w.soil(x, z);
        auto pick = [&](std::initializer_list<const char*> l) { m = l.begin()[(size_t)(std::fmod(v * 7.3, 1) * l.size()) % l.size()]; };
        if (o.burn > .4) {
          if (q0 < .22) pick({"lit_char", "twigs", "lit_char", "pebbles"});
          sn = .2;
        } else if (o.warm > .4) {
          pick({"lit_moss", "pebbles", "lit_fern"});
          sn = 0;
        } else if (o.bog > .35) {
          pick({"lit_sedge", "lit_sedge", "lit_moss", "lit_sedge"});
          sn = .3;
        } else if (o.gravel > .4) {
          if (q0 < .3) pick({"pebbles", "lit_stones", "lit_stones"});
          sn = .25;
        } else if (o.meadow > .3) {
          pick({"lit_straw", "lit_straw", "tuft", "lit_straw"});
          sn = .25;
        } else if (o.leaf > .4) {
          pick({"lit_leaves", "twigs", "lit_fern", "lit_leaves"});
          sn = .2;
        } else if (o.slab > .5) {
          if (q0 < .2) pick({"lit_moss", "pebbles", "lit_stones"});
          sn = .3;
        } else if (o.lichen > .3) {
          if (q0 < .34) pick({"lit_moss", "pebbles", "lit_sedge"});
          sn = .4;
        }
        if (m) sway = in(m, {"lit_sedge", "lit_straw", "lit_fern", "tuft"}) ? 5 : 0;
      }
      if (!m) {
        if (q0 > .095 * q.clutter) continue;
        m = h > 14    ? "pebbles"
            : f > .35 ? (rich && u > .5 && u < .62 ? "lit_fern"
                         : u < .62                 ? "twigs"
                         : u < .82                 ? "tuft"
                                                   : "pebbles")
            : u < .62 ? "tuft"
                      : "pebbles";
        sway = m[1] == 'u' ? 5 : 0;
      }
      want[key] = 1;
      Look3 o;
      o.snow = sn;
      o.sway = sway;
      bits[key] = pools.add(m, x, h - .02, z, v, sc, o);
    }
  for (auto i = bits.begin(); i != bits.end();)
    if (!want.count(i->first)) {
      pools.del(i->second);
      i = bits.erase(i);
    } else ++i;
}
