#include "roof.h"
double RoofForm::h(const Tile& t, double x, double z) const {
  double b = -9;
  for (int i : t.in) {
    const RoofSpan& s = spans[(size_t)i];
    const double along = s.ax ? x : z, lo = (s.ax ? s.z0 : s.x0) * 2., hi = ((s.ax ? s.z1 : s.x1) + 1) * 2., c = s.ax ? z : x;
    if ((s.cut0 && along < s.a0 - 1e-6) || (s.cut1 && along > s.a1 + 1e-6)) continue;
    b = std::max(b, PITCH * std::min(c - lo, hi - c));
  }
  return b < -8 ? 0 : b;
}
double RoofForm::over(double x, double z) const {
  const Tile* t = tile(ifloor(x / 2), ifloor(z / 2));
  return t ? h(*t, x, z) : -9;
}
double roofTop(const std::vector<RoofForm>& all, double x, double z, double none) {
  double b = -1e9;
  for (const RoofForm& f : all)
    if (const double q = f.over(x, z); q > -5) b = std::max(b, f.y + q + ROOF_THICK);
  return b < -1e8 ? none : b;
}
/** every rectangle of tiles that cannot be made larger */
static std::vector<RoofSpan> largest(const std::set<std::pair<int, int>>& on) {
  std::vector<RoofSpan> out;
  auto row = [&](int x0, int x1, int z) {
    for (int x = x0; x <= x1; x++)
      if (!on.count({x, z})) return false;
    return true;
  };
  auto col = [&](int x, int z0, int z1) {
    for (int z = z0; z <= z1; z++)
      if (!on.count({x, z})) return false;
    return true;
  };
  for (const auto& [x0, z0] : on) {
    int wide = 1 << 20;
    for (int z1 = z0; on.count({x0, z1}); z1++) {
      int w = 0;
      while (w < wide && on.count({x0 + w, z1})) w++;
      wide = w;
      const int x1 = x0 + wide - 1;
      if (row(x0, x1, z1 + 1) || row(x0, x1, z0 - 1) || col(x0 - 1, z0, z1)) continue;
      out.push_back({x0, x1, z0, z1, true, 0, 0, false, false});
    }
  }
  return out;
}
static void lay(RoofForm& f, const std::set<std::pair<int, int>>& on) {
  std::vector<RoofSpan> all = largest(on);
  auto w = [](const RoofSpan& s) { return s.x1 - s.x0 + 1; };
  auto d = [](const RoofSpan& s) { return s.z1 - s.z0 + 1; };
  // the widest house carries the ridge, wings run into it
  std::sort(all.begin(), all.end(), [&](const RoofSpan& a, const RoofSpan& b) {
    const int p = std::min(w(a), d(a)), q = std::min(w(b), d(b));
    if (p != q) return p > q;
    if (w(a) * d(a) != w(b) * d(b)) return w(a) * d(a) > w(b) * d(b);
    return std::tie(a.x0, a.z0, a.x1) < std::tie(b.x0, b.z0, b.x1);
  });
  std::set<std::pair<int, int>> bare = on;
  for (RoofSpan s : all) {
    if (bare.empty()) break;
    int ox0 = 1 << 20, ox1 = -ox0, oz0 = ox0, oz1 = -ox0;
    for (int x = s.x0; x <= s.x1; x++)
      for (int z = s.z0; z <= s.z1; z++)
        if (bare.erase({x, z})) {
          ox0 = std::min(ox0, x);
          ox1 = std::max(ox1, x);
          oz0 = std::min(oz0, z);
          oz1 = std::max(oz1, z);
        }
    if (ox1 < ox0) continue;
    s.ax = w(s) != d(s) ? w(s) > d(s) : !(ox0 == s.x0 && ox1 == s.x1 && (oz0 != s.z0 || oz1 != s.z1));
    const int r0 = s.ax ? s.x0 : s.z0, r1 = s.ax ? s.x1 : s.z1, o0 = s.ax ? ox0 : oz0, o1 = s.ax ? ox1 : oz1;
    const double half = std::min(w(s), d(s)); // that far into a larger roof it has sunk below it
    s.a0 = std::max(o0 * 2. - half, r0 * 2.);
    s.a1 = std::min((o1 + 1) * 2. + half, (r1 + 1) * 2.);
    s.cut0 = s.a0 > r0 * 2. + 1e-6;
    s.cut1 = s.a1 < (r1 + 1) * 2. - 1e-6;
    f.spans.push_back(s);
  }
  for (RoofForm::Tile& t : f.tiles)
    for (int i = 0; i < (int)f.spans.size(); i++) {
      const RoofSpan& s = f.spans[(size_t)i];
      const double a = (s.ax ? t.x : t.z) * 2.;
      if (t.x >= s.x0 && t.x <= s.x1 && t.z >= s.z0 && t.z <= s.z1 && a + 2 > s.a0 + 1e-6 && a < s.a1 - 1e-6) t.in.push_back(i);
    }
}
std::vector<RoofForm> roofForms(WorldState& st) {
  static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
  std::vector<RoofForm> out;
  std::set<int> seen;
  for (const auto& [k0, r0] : st.roofs) {
    if (!seen.insert(k0).second) continue;
    RoofForm f;
    f.key = (int)out.size() + 1;
    f.l = r0->l;
    f.y = r0->y;
    std::set<std::pair<int, int>> on;
    std::vector<Cell> q{unck(k0)};
    while (!q.empty()) {
      const Cell c = q.back();
      q.pop_back();
      const Struct& s = *st.roofs.at(ck(c.x, c.z, f.l));
      on.insert({c.x, c.z});
      f.at[ck(c.x, c.z)] = (int)f.tiles.size();
      f.tiles.push_back({c.x, c.z, s.id, s.c, s.c2, {}});
      for (int e = 0; e < 4; e++) {
        const int a = c.x + DX[e], b = c.z + DZ[e], k = ck(a, b, f.l);
        const auto i = st.roofs.find(k);
        if (i != st.roofs.end() && std::fabs(i->second->y - f.y) < .05 && seen.insert(k).second) q.push_back({a, b, f.l});
      }
    }
    lay(f, on);
    f.room = -f.key;
    for (const RoofForm::Tile& t : f.tiles)
      if (const Room* rm = st.roomAt(t.x * 2 + 1, t.z * 2 + 1, f.y - 2.3)) {
        f.room = rm->id;
        break;
      }
    out.push_back(std::move(f));
  }
  return out;
}
Flue flueOf(const WorldState& st, const std::vector<RoofForm>& all, const Struct& s) {
  Flue f;
  const auto& q = s.d->flue;
  if (!q.kind) return f;
  const double c = std::cos(yawOf(s)), n = std::sin(yawOf(s));
  f.x = s.x + q.u * c + q.f * n;
  f.z = s.z - q.u * n + q.f * c;
  f.y0 = s.y + q.y;
  f.r = q.r;
  const bool in = st.roofAt(s.x, s.z, s.y + .1) != nullptr;
  if (!in) {
    if (q.kind == Flue::Hood) return f;
    f.kind = (Flue::Kind)q.kind;
    f.y1 = f.y0 + (q.kind == Flue::Stone ? 1.6 : 1.1);
    return f;
  }
  f.kind = (Flue::Kind)q.kind;
  // above every floor and roof there, and clear of a ridge close by, or the wind would press the smoke back
  double top = roofTop(all, f.x, f.z, -1e9);
  if (top < -1e8) top = roofTop(all, s.x, s.z, f.y0 + .3);
  f.roof = top;
  double near = top;
  for (int i = 0; i < 8; i++) near = std::max(near, roofTop(all, f.x + 1.6 * std::sin(i * PI / 4), f.z + 1.6 * std::cos(i * PI / 4), -1e9));
  f.y1 = std::max(top + .95, near + .45);
  return f;
}
