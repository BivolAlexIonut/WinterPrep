#include "state.h"
constexpr int PN = 768;
double SnowField::lie(const World& w, double x, double z) const {
  const int i = (int)clamp(x + HALF, 0, PN - 1), j = (int)clamp(z + HALF, 0, PN - 1);
  if (pat.empty()) pat.assign((size_t)PN * PN, 255);
  uint8_t& c = pat[(size_t)j * PN + i];
  if (c != 255) return c / 100.;
  const double h = w.height(x, z);
  double k = 0;
  if (h > .02) {
    double ring = 0;
    for (int q = 0; q < 8; q++) ring += w.height(x + m::sin(q * .785) * 7, z + m::cos(q * .785) * 7);
    const double hollow = clamp((ring / 8 - h) * .28, -.45, .6), f = w.forest(x, z), sl = w.slope(x, z);
    k = (1 + hollow + noise(x * .09, z * .09, 211) * .3 + noise(x * .31, z * .31, 212) * .12) * lrp(1, .6, smooth(.35, .8, f)) *
        lrp(1, .35, smooth(.45, 1.1, sl)) * smooth(.02, .5, h);
    if (w.gen == 3) {
      const Soil o = w.soil(x, z);
      k *= 1 - .92 * clamp(o.warm * 1.2);
    }
  }
  c = (uint8_t)clamp(k * 100, 0, 254);
  return c / 100.;
}
double SnowField::fresh(const WorldState& st, double x, double z) const {
  if (st.floorAt(x, z) || st.stoopAt(x, z) > -1e8) return 0;
  double k = lie(*st.world, x, z);
  if (k <= 0) return 0;
  if (!st.roofs.empty() && st.roofAt(x, z)) k *= .12;
  if (!st.edges.empty() || st.shields) {
    double wall = 0, fence = 1;
    st.structsNear(x, z, st.shields ? 7 : 1.6, [&](const Struct& s) {
      if (s.t == "pathstone") {
        if (dist(s.x, s.z, x, z) < .85) fence = 0;
      } else if (s.t == "snowfence") fence = std::min(fence, .3 + .1 * dist(s.x, s.z, x, z));
      else if (s.d->kind == Kind::Edge && !s.l && s.t != "steps" && dist(s.x, s.z, x, z) < 1.6 && (isWall(s.t) || s.t == "palisade"))
        wall = 1;
      else if (s.d->tent && dist(s.x, s.z, x, z) < s.d->tent) fence = 0;
    });
    k *= (1 + wall * gale * .55) * std::min(1., fence);
  }
  double f = deep * k;
  if (f > .16)
    for (const auto& [id, q] : yards) {
      const double d = dist(q.x, q.z, x, z);
      if (d < 15) f = std::min(f, lrp(.16 + (.1 + .14 * gale) * std::min(1., k), 1.5, smooth(8, 15, d)));
    }
  return f;
}
double SnowField::cell(const WorldState& st, int k) const {
  if (k < 0) return 0;
  const double x = cx(k), z = cz(k), f = fresh(st, x, z);
  const auto i = dents.find(k);
  return i == dents.end() ? f : std::min(f, i->second.left + std::max(0., fallen - i->second.at) * lie(*st.world, x, z));
}
double SnowField::at(const WorldState& st, double x, double z) const {
  const double u = (x + HALF) * 2 - .5, v = (z + HALF) * 2 - .5;
  const int i = ifloor(u), j = ifloor(v);
  if (i < 0 || j < 0 || i >= N - 1 || j >= N - 1) return 0;
  const double a = u - i, b = v - j;
  const int k = j * N + i;
  return (cell(st, k) * (1 - a) + cell(st, k + 1) * a) * (1 - b) + (cell(st, k + N) * (1 - a) + cell(st, k + N + 1) * a) * b;
}
void SnowField::press(const WorldState& st, int k, double left) {
  if (k < 0 || cell(st, k) <= left + .004) return;
  dents[k] = {(float)left, (float)fallen};
  changed[k] = 1;
  version++;
}
double SnowField::dig(const WorldState& st, double x, double z, double r, double amount, double floor) {
  double n = 0;
  const int i0 = ifloor((x + HALF) * 2), j0 = ifloor((z + HALF) * 2), q = iceil(r * 2) + 1;
  for (int j = j0 - q; j <= j0 + q; j++)
    for (int i = i0 - q; i <= i0 + q; i++) {
      if (i < 0 || j < 0 || i >= N || j >= N) continue;
      const int k = j * N + i;
      const double d = dist(cx(k), cz(k), x, z);
      if (d > r + .18) continue;
      const double c = cell(st, k);
      if (c <= floor) continue;
      const double t = std::max(floor, c - amount * (1 - .35 * std::min(1., d / std::max(r, .1))));
      n += c - t;
      press(st, k, t);
    }
  return n;
}
void SnowField::tread(const WorldState& st, double x, double z, double r, double k, double floor) {
  const int n = iceil(r * 2);
  const int i0 = ifloor((x + HALF) * 2), j0 = ifloor((z + HALF) * 2);
  for (int j = -n; j <= n; j++)
    for (int i = -n; i <= n; i++) {
      const int q = key((i0 + i + .5) / 2 - HALF, (j0 + j + .5) / 2 - HALF);
      if (q < 0 || dist(cx(q), cz(q), x, z) > r) continue;
      const double c = cell(st, q);
      if (c > floor + .02) press(st, q, c - (c - floor) * k);
    }
}
void SnowField::step(double days, double fall, double wind, bool storm, double thaw) {
  const double add = fall * days * 5 * (.2 + (storm ? .27 * smooth(.4, 1, wind) : 0));
  fallen += add;
  deep += add;
  gale = storm ? std::min(1., gale + days * 6) : std::max(0., gale - days * .5);
  /* it packs down by itself: a third of what is above the old snow goes in a day */ deep -=
      std::max(0., deep - .09) * (1 - std::exp(-days * ((fall > .3 ? .45 : 1.6) + 1.9 * thaw)));
  if (thaw > 0) deep = std::max(std::min(deep, .07), deep - days * thaw * .12);
  deep = std::min(.88, deep);
}
void SnowField::prune(const WorldState& st) {
  for (auto i = dents.begin(); i != dents.end();) {
    const double x = cx(i->first), z = cz(i->first), f = deep * lie(*st.world, x, z);
    if (i->second.left + (fallen - i->second.at) * lie(*st.world, x, z) >= f - .01 && f > 0) i = dents.erase(i);
    else ++i;
  }
}
J SnowField::json(const WorldState& st, size_t most) const {
  std::vector<std::pair<double, int>> l;
  for (const auto& [k, d] : dents) {
    const double c = cell(st, k), f = fresh(st, cx(k), cz(k));
    if (f - c > .05) l.push_back({f - c, k});
  }
  if (l.size() > most) {
    std::nth_element(l.begin(), l.begin() + most, l.end(), [](auto& a, auto& b) { return a.first > b.first; });
    l.resize(most);
  }
  J d = J::arr();
  for (const auto& q : l) {
    d.push(q.second);
    d.push(iceil(cell(st, q.second) * 100));
  }
  return J::obj({{"d", r3(deep)}, {"f", r3(fallen)}, {"g", r2(gale)}, {"c", d}});
}
void SnowField::load(const J& j) {
  if (!j.isObj()) return;
  deep = clamp(j["d"].num(.1), 0, 2);
  fallen = j["f"].num();
  gale = j["g"].num();
  dents.clear();
  const auto& l = j["c"].items();
  for (size_t i = 0; i + 1 < l.size(); i += 2) {
    const int k = l[i].i(-1);
    if (k >= 0 && k < N * N) dents[k] = {(float)(l[i + 1].num() / 100), (float)fallen};
  }
  version++;
}
