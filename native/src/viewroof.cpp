/** The picture of a roof: one skin of snow over the whole of it, turf and boards at its edges, logs in the gables, carved boards along
 *  them, ice under the eaves. The shape itself is in roof.h. Also pipes and chimneys. */
#include "roof.h"
#include "view_in.h"
namespace {
constexpr int N = 8;
constexpr double G = 2. / N, EAVE = .38, GABLE = .22, LOG_R = .15, LOG_STEP = .285;
constexpr int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
enum Layer { PLAIN_ = 0, BARK = 1, BIRCH = 2, WOOD = 3, END = 4, PAINT = 5, MOSS = 13, SNOW = 14 };
double lum(uint32_t c) {
  auto l = [](int v) { return std::pow(v / 255., 2.2); };
  return .3 * l(c >> 16 & 255) + .59 * l(c >> 8 & 255) + .11 * l(c & 255);
}
float coatA(uint32_t c) { return (float)(.55 + .45 * lum(c)); }
float coatB(uint32_t c) { return (float)(.05 + .4 * lum(c)); }
/** how one step of a tile's side ends */
enum Side : char { Joined, Eave, Gable, Butt };
struct Maker {
  const RoofForm& f;
  const WorldState& st;
  double deep;
  V3 o;
  std::vector<Wrought>& out;
  struct Rim {
    double x0, z0, x1, z1;
  };
  std::vector<Rim> rims;
  std::vector<V4> warm; /** pipes that keep the snow away: x, z, radius */
  std::vector<std::array<std::array<Side, N>, 4>> sides;
  std::unordered_map<int64_t, V3> soft;
  double tileH(const RoofForm::Tile& t, double x, double z) const { return f.h(t, x, z); }
  static void step(const RoofForm::Tile& t, int e, double u, double off, double& x, double& z) {
    const double X = t.x * 2, Z = t.z * 2;
    x = e == 1 ? X + 2 + off : e == 3 ? X - off : X + u;
    z = e == 2 ? Z + 2 + off : e == 0 ? Z - off : Z + u;
  }
  Maker(const RoofForm& f_, const WorldState& st_, double deep_, const std::vector<V4>& warm_, V3 o_, std::vector<Wrought>& out_)
      : f(f_), st(st_), deep(deep_), o(o_), out(out_), warm(warm_) {
    sides.resize(f.tiles.size());
    for (size_t i = 0; i < f.tiles.size(); i++) {
      const auto& t = f.tiles[i];
      for (int e = 0; e < 4; e++) {
        const auto* n = f.tile(t.x + DX[e], t.z + DZ[e]);
        const bool wall = !n && st.floors.count(ck(t.x + DX[e], t.z + DZ[e], f.l + 1)) > 0;
        for (int k = 0; k < N; k++) {
          double x0, z0, x1, z1;
          step(t, e, k * G, 0, x0, z0);
          step(t, e, (k + 1) * G, 0, x1, z1);
          const double a = tileH(t, x0, z0), b = tileH(t, x1, z1);
          Side s = Gable;
          if (n && std::max(a - f.h(*n, x0, z0), b - f.h(*n, x1, z1)) < .03) s = Joined;
          else if (wall) s = Butt;
          else if (!n) {
            double p, q;
            step(t, e, (k + .5) * G, .1, p, q);
            if (tileH(t, p, q) < (a + b) / 2 - .02) s = Eave;
          }
          sides[i][e][k] = s;
          if (s == Eave || s == Gable) {
            const double w = s == Eave ? EAVE : GABLE;
            step(t, e, k * G, w, x0, z0);
            step(t, e, (k + 1) * G, w, x1, z1);
            rims.push_back({x0, z0, x1, z1});
          }
        }
      }
    }
    // steps in one line become one: fewer to measure against
    std::vector<Rim> r;
    for (const Rim& q : rims)
      if (!r.empty() && std::fabs(r.back().x1 - q.x0) + std::fabs(r.back().z1 - q.z0) < 1e-6 &&
          std::fabs((q.x1 - q.x0) * (r.back().z1 - r.back().z0) - (q.z1 - q.z0) * (r.back().x1 - r.back().x0)) < 1e-9)
        r.back().x1 = q.x1, r.back().z1 = q.z1;
      else r.push_back(q);
    rims.swap(r);
  }
  double edge(double x, double z) const {
    double b = 9;
    for (const Rim& r : rims) {
      const double ax = std::min(r.x0, r.x1), bx = std::max(r.x0, r.x1), az = std::min(r.z0, r.z1), bz = std::max(r.z0, r.z1);
      const double dx = std::max({ax - x, 0., x - bx}), dz = std::max({az - z, 0., z - bz});
      b = std::min(b, dx * dx + dz * dz);
    }
    return std::sqrt(b);
  }
  /** the top of the snow */
  double snow(const RoofForm::Tile& t, double x, double z) const {
    const double H = tileH(t, x, z);
    double sum = 0;
    for (int i = 0; i < 8; i++) {
      const double a = i * PI / 4, px = x + std::sin(a) * .36, pz = z + std::cos(a) * .36;
      const auto* q = f.tile(ifloor(px / 2), ifloor(pz / 2));
      const double v = f.h(q ? *q : t, px, pz);
      sum += std::fabs(v - H) > .5 ? H : v;
    }
    const double fine = noise(x * 2.9, z * 2.9, 71) - .5, broad = noise(x * .8 + 9, z * .8, 72) - .5;
    double d = deep * (1 + .55 * broad + .28 * fine) + clamp((sum / 8 - H) * 1.5, -deep * .45, .3);
    const double k = 1 - clamp(edge(x, z) / (.10 + deep * .75));
    d *= std::sqrt(std::max(0., 1 - k * k));
    for (const V4& w : warm) {
      const double q = dist(x, z, w.x, w.y) - w.z;
      d *= clamp((q + .02) / .4) * .96 + .04;
    }
    return f.y + H + ROOF_THICK + std::max(0., d);
  }
  Wrought* s = nullptr;
  int vert(V3 p, V3 n, uint32_t c, double u, double v, int layer, float mark = .5f) {
    s->v.push_back({p - o, n, c, (float)u, (float)v, layer, mark});
    return (int)s->v.size() - 1;
  }
  void quad(V3 a, V3 b, V3 c, V3 d, uint32_t col, int layer, float mark, double u0, double u1, double v0, double v1) {
    const V3 n = norm(cross(b - a, d - a) + cross(c - b, a - b) * 1e-4f);
    const int i = vert(a, n, col, u0, v0, layer, mark);
    vert(b, n, col, u1, v0, layer, mark);
    vert(c, n, col, u1, v1, layer, mark);
    vert(d, n, col, u0, v1, layer, mark);
    for (int k : {0, 1, 2, 0, 2, 3}) s->i.push_back(i + k);
  }
  static int64_t key(const V3& p) {
    auto r = [](float v) { return (int64_t)std::llround(v * 32) & 0x1fffff; };
    return r(p.x) << 42 | r(p.y) << 21 | r(p.z);
  }
  /** a patch of the snow, (n+1) x (m+1) points */
  std::vector<std::pair<int, int64_t>> loose; /** corners that still want a soft normal: which shape is implied by the order */
  template <class F> void sheet(const RoofForm::Tile& t, int n, int m, const F& at) {
    std::vector<V3> p((size_t)(n + 1) * (m + 1));
    std::vector<double> h(p.size());
    for (int j = 0; j <= m; j++)
      for (int i = 0; i <= n; i++) {
        double x, z;
        at(i, j, x, z);
        const size_t q = (size_t)j * (n + 1) + i;
        p[q] = V3(x, snow(t, x, z), z);
        h[q] = p[q].y;
      }
    const int b = (int)s->v.size();
    for (const V3& q : p) {
      const int i = vert(q, {0, 1, 0}, 0xeef4fb, q.x, q.z, SNOW);
      loose.push_back({i, key(q)});
    }
    for (int j = 0; j < m; j++)
      for (int i = 0; i < n; i++) {
        const int a = j * (n + 1) + i, c = a + 1, d = a + n + 1, e = d + 1;
        // the fold of a valley or a ridge must lie along an edge
        double x0, z0, x1, z1, x2, z2, x3, z3;
        at(i, j, x0, z0);
        at(i + 1, j, x1, z1);
        at(i, j + 1, x2, z2);
        at(i + 1, j + 1, x3, z3);
        const double mid = tileH(t, (x0 + x3) / 2, (z0 + z3) / 2);
        const bool one =
            std::fabs(mid - (tileH(t, x0, z0) + tileH(t, x3, z3)) / 2) <= std::fabs(mid - (tileH(t, x1, z1) + tileH(t, x2, z2)) / 2) + 1e-9;
        int q[6] = {a, c, e, a, e, d};
        if (!one) {
          const int w[6] = {a, c, d, c, e, d};
          std::copy(w, w + 6, q);
        }
        for (int k = 0; k < 6; k += 3) {
          V3 nn = cross(p[(size_t)q[k + 1]] - p[(size_t)q[k]], p[(size_t)q[k + 2]] - p[(size_t)q[k]]);
          const bool turn = nn.y < 0;
          if (turn) nn = nn * -1.f;
          for (int r = 0; r < 3; r++) {
            s->i.push_back(b + q[k + (turn && r ? 3 - r : r)]);
            soft[key(p[(size_t)q[k + r]])] += nn;
          }
        }
      }
  }
  void rod(V3 a, V3 b, double r, double r2, uint32_t col, int layer, float mark, int seg, uint32_t cap, double v0) {
    const V3 d = norm(b - a), u = norm(cross(std::fabs(d.y) > .9 ? V3(1, 0, 0) : V3(0, 1, 0), d)), w = cross(d, u);
    const double L = len(b - a);
    const int at = (int)s->v.size();
    for (int i = 0; i <= seg; i++) {
      const double t = i * 2 * PI / seg;
      const V3 n = u * (float)std::cos(t) + w * (float)std::sin(t);
      vert(a + n * (float)r, n, col, t * r + v0 * 3.7, v0, layer, mark);
      vert(b + n * (float)r2, n, col, t * r + v0 * 3.7, v0 + L, layer, mark);
      if (i < seg) {
        const int q = at + i * 2;
        for (int k : {0, 2, 1, 1, 2, 3}) s->i.push_back(q + k);
      }
    }
    if (!cap) return;
    for (int e = 0; e < 2; e++) {
      const V3 c = e ? b : a, n = e ? d : d * -1.f;
      const double R = e ? r2 : r;
      const int m = vert(c, n, cap, .5, .5, END);
      for (int i = 0; i <= seg; i++) {
        const double t = i * 2 * PI / seg;
        vert(c + (u * (float)std::cos(t) + w * (float)std::sin(t)) * (float)R, n, cap, .5 + std::cos(t) * .5, .5 + std::sin(t) * .5, END);
      }
      for (int i = 0; i < seg; i++)
        for (int k : {0, e ? i + 1 : i + 2, e ? i + 2 : i + 1}) s->i.push_back(m + k);
    }
  }
  /** a strip that hangs over the edge of the wall, and what one sees of the layers at its rim */
  void rim(const RoofForm::Tile& t, int e, int k, Side sd) {
    const double w = sd == Eave ? EAVE : GABLE, u0 = k * G, u1 = u0 + G;
    sheet(t, 1, 3,
          [&](int i, int j, double& x, double& z) { step(t, e, i ? u1 : u0, j == 3 ? w : w * j * (sd == Eave ? .36 : .42), x, z); });
    double x0, z0, x1, z1;
    step(t, e, u0, w, x0, z0);
    step(t, e, u1, w, x1, z1);
    const double h0 = f.y + tileH(t, x0, z0), h1 = f.y + tileH(t, x1, z1);
    const bool turn = e == 0 || e == 1;
    auto band = [&](double a, double b, uint32_t c, int layer, float mark, double g) {
      const V3 p(x0, h0 + a, z0), q(x1, h1 + a, z1), r(x1, h1 + b, z1), s_(x0, h0 + b, z0);
      const double s0 = (e & 1 ? z0 : x0), s1 = (e & 1 ? z1 : x1);
      if (turn) quad(q, p, s_, r, c, layer, mark, s1 * g, s0 * g, a, b);
      else quad(p, q, r, s_, c, layer, mark, s0 * g, s1 * g, a, b);
    };
    band(0, .07, 0xa87b4f, WOOD, .5f, 1);
    band(.07, .1, 0x8a5a3c, BARK, .5f, 1);
    band(.1, ROOF_THICK + .012, 0x59602f, MOSS, .5f, 1);
    // the boards seen from below
    double a0, b0, a1, b1;
    step(t, e, u0, 0, a0, b0);
    step(t, e, u1, 0, a1, b1);
    const V3 p(a0, f.y + tileH(t, a0, b0), b0), q(a1, f.y + tileH(t, a1, b1), b1), r(x1, h1, z1), s_(x0, h0, z0);
    if (turn) quad(p, q, r, s_, 0x946941, WOOD, .5f, 0, w, u0, u1);
    else quad(q, p, s_, r, 0x946941, WOOD, .5f, 0, w, u0, u1);
    if (sd == Gable) { // the carved board that keeps the turf in, and a flat one on top of it against the wet
      double X0, Z0, X1, Z1;
      step(t, e, u0, w + .045, X0, Z0);
      step(t, e, u1, w + .045, X1, Z1);
      const uint32_t red = 0xa8322d;
      const float m = coatB(red);
      auto pt = [&](bool end, bool far, double y) {
        return V3(end ? (far ? X1 : x1) : (far ? X0 : x0), (end ? h1 : h0) + y, end ? (far ? Z1 : z1) : (far ? Z0 : z0));
      };
      auto face = [&](V3 a, V3 b, V3 c, V3 d, double v0, double v1) {
        if (turn) std::swap(b, d);
        const V3 n = norm(cross(b - a, d - a));
        const double ends[4][2] = {{v0, u0}, {v0, u1}, {v1, u1}, {v1, u0}};
        int i = 0;
        for (int q = 0; q < 4; q++) {
          const int w = turn && q % 2 ? 4 - q : q;
          const int k_ = vert(q == 0 ? a : q == 1 ? b : q == 2 ? c : d, n, red, ends[w][0], ends[w][1], PAINT, m);
          if (!q) i = k_;
        }
        for (int k_ : {0, 1, 2, 0, 2, 3}) s->i.push_back(i + k_);
      };
      const double lo = -.10, hi = ROOF_THICK + .06;
      face(pt(0, 1, lo), pt(1, 1, lo), pt(1, 1, hi), pt(0, 1, hi), 0, .4);
      face(pt(0, 1, hi), pt(1, 1, hi), pt(1, 0, hi), pt(0, 0, hi), .4, .45);
      face(pt(0, 0, lo), pt(1, 0, lo), pt(1, 1, lo), pt(0, 1, lo), .5, .55);
      face(pt(1, 0, lo), pt(0, 0, lo), pt(0, 0, hi), pt(1, 0, hi), .5, .9);
    }
  }
  void corner(const RoofForm::Tile& t, int e, int g, Side a, Side b) {
    const double wa = a == Eave ? EAVE : GABLE, wb = b == Eave ? EAVE : GABLE;
    const double cx = t.x * 2 + (e == 1 || g == 1 ? 2 : 0), cz = t.z * 2 + (e == 2 || g == 2 ? 2 : 0);
    auto where = [&](double i, double j, double& x, double& z) {
      x = cx + DX[e] * wa * i + DX[g] * wb * j;
      z = cz + DZ[e] * wa * i + DZ[g] * wb * j;
    };
    const double st3[4] = {0, .4, .75, 1};
    sheet(t, 3, 3, [&](int i, int j, double& x, double& z) { where(st3[i], st3[j], x, z); });
    auto side = [&](bool first) {
      double x0, z0, x1, z1;
      where(first ? 1 : 0, first ? 0 : 1, x0, z0);
      where(1, 1, x1, z1);
      const V3 n0(first ? DX[e] : DX[g], 0, first ? DZ[e] : DZ[g]);
      const double h0 = f.y + tileH(t, x0, z0), h1 = f.y + tileH(t, x1, z1);
      auto band = [&](double lo, double hi, uint32_t c, int layer, float mark, double off = 0) {
        const V3 d = n0 * (float)off;
        V3 p = V3(x0, h0 + lo, z0) + d, q = V3(x1, h1 + lo, z1) + d, r = V3(x1, h1 + hi, z1) + d, s_ = V3(x0, h0 + hi, z0) + d;
        if (dot(cross(q - p, s_ - p), n0) < 0) std::swap(p, q), std::swap(r, s_);
        quad(p, q, r, s_, c, layer, mark, 0, first ? wb : wa, lo, hi);
      };
      band(0, .07, 0xa87b4f, WOOD, .5f);
      band(.07, .1, 0x8a5a3c, BARK, .5f);
      band(.1, ROOF_THICK + .012, 0x59602f, MOSS, .5f);
      if ((first ? a : b) == Gable) {
        band(-.10, ROOF_THICK + .06, 0xa8322d, PAINT, coatB(0xa8322d), .045);
        const V3 d = n0 * .045f;
        V3 p(x0, h0 + ROOF_THICK + .06, z0), q(x1, h1 + ROOF_THICK + .06, z1), r = q + d, s_ = p + d;
        if (cross(q - p, s_ - p).y < 0) std::swap(p, q), std::swap(r, s_);
        quad(p, q, r, s_, 0xa8322d, PAINT, coatB(0xa8322d), 0, .3, 0, .05);
        // the end of the board
        V3 e0(x1, h1 - .10, z1), e1 = e0 + d, e2 = e1 + V3(0, ROOF_THICK + .16, 0), e3 = e0 + V3(0, ROOF_THICK + .16, 0);
        const V3 n1(first ? DX[g] : DX[e], 0, first ? DZ[g] : DZ[e]);
        if (dot(cross(e1 - e0, e3 - e0), n1) < 0) std::swap(e0, e1), std::swap(e2, e3);
        quad(e0, e1, e2, e3, 0xa8322d, PAINT, coatB(0xa8322d), 0, .05, 0, .4);
      }
    };
    side(true);
    side(false);
    double x1, z1, x2, z2, x3, z3;
    where(1, 0, x1, z1);
    where(1, 1, x2, z2);
    where(0, 1, x3, z3);
    V3 p(cx, f.y + tileH(t, cx, cz), cz), q(x1, f.y + tileH(t, x1, z1), z1), r(x2, f.y + tileH(t, x2, z2), z2),
        s_(x3, f.y + tileH(t, x3, z3), z3);
    if (cross(q - p, s_ - p).y > 0) std::swap(q, s_);
    quad(p, q, r, s_, 0x946941, WOOD, .5f, 0, .3, 0, .3);
  }
  void tile(size_t ti) {
    const RoofForm::Tile& t = f.tiles[ti];
    const auto& sd = sides[ti];
    const double X = t.x * 2, Z = t.z * 2;
    sheet(t, N, N, [&](int i, int j, double& x, double& z) {
      x = X + i * G;
      z = Z + j * G;
    });
    for (int j = 0; j < 2; j++)
      for (int i = 0; i < 2; i++) { // four boards of ceiling, folded where the roof is
        const double x = X + i, z = Z + j;
        auto p = [&](double a, double b) { return V3(x + a, f.y + tileH(t, x + a, z + b), z + b); };
        const V3 a = p(0, 0), b = p(1, 0), c = p(1, 1), d = p(0, 1), m = p(.5, .5);
        for (const auto& [q, r] : {std::pair{a, b}, {b, c}, {c, d}, {d, a}}) {
          const V3 n = norm(cross(r - m, q - m)) * (cross(r - m, q - m).y > 0 ? -1.f : 1.f);
          const int k = vert(m, n, 0x946941, m.x, m.z, WOOD);
          vert(q, n, 0x946941, q.x, q.z, WOOD);
          vert(r, n, 0x946941, r.x, r.z, WOOD);
          const bool up = cross(q - m, r - m).y > 0;
          for (int w : {0, up ? 2 : 1, up ? 1 : 2}) s->i.push_back(k + w);
        }
      }
    for (int e = 0; e < 4; e++) {
      const auto* n = f.tile(t.x + DX[e], t.z + DZ[e]);
      for (int k = 0; k < N; k++)
        if (sd[e][k] == Eave || sd[e][k] == Gable) rim(t, e, k, sd[e][k]);
      // logs up into the gable
      if (std::any_of(sd[e].begin(), sd[e].end(), [](Side q) { return q == Gable || q == Butt; })) {
        int row = 0;
        for (double y = .13; y < 12; y += LOG_STEP, row++) {
          bool any = false;
          double from = -1;
          for (int i = 0; i <= 41; i++) {
            const double u = std::min(2., i / 20.);
            double x, z;
            step(t, e, u, 0, x, z);
            const double H = tileH(t, x, z);
            any |= H > y;
            const bool on = i < 41 && H > y + .05 && (!n || f.h(*n, x, z) < y + .1);
            if (on && from < 0) from = u;
            if (!on && from >= 0) {
              const double to = std::min(2., (i - 1) / 20.);
              if (to > from + .04) {
                double x0, z0, x1, z1;
                step(t, e, from, 0, x0, z0);
                step(t, e, to, 0, x1, z1);
                rod(V3(x0, f.y + y, z0), V3(x1, f.y + y, z1), LOG_R, LOG_R, row % 2 ? 0x946941 : 0xa87b4f, WOOD,
                    coatA(row % 2 ? 0x946941 : 0xa87b4f), 9, from > .01 || to < 1.99 ? 0xd9b27c : 0, (e & 1 ? z0 : x0) + row * 1.3);
              }
              from = -1;
            }
          }
          if (!any) break;
        }
      }
      if (std::all_of(sd[e].begin(), sd[e].end(), [](Side q) { return q == Eave; })) {
        double x0, z0, x1, z1;
        step(t, e, 0, EAVE - .02, x0, z0);
        step(t, e, 2, EAVE - .02, x1, z1);
        const double y = f.y - PITCH * EAVE;
        rod(V3(x0, y + .13, z0), V3(x1, y + .13, z1), .08, .08, 0xe4e0d6, BIRCH, .5f, 9, 0xd9b27c, e & 1 ? z0 : x0);
        for (int i = 0; i < 12; i++) { // ice, where the warmth of the house runs down
          const double r = hash3(t.x * 7 + e, t.z * 11 + i, 5), L = .05 + .34 * r * r, u = 2 * (i + hash3(i, t.x, t.z + e)) / 12;
          double x, z;
          step(t, e, u, EAVE - .01, x, z);
          rod(V3(x, y + .06, z), V3(x, y + .05 - L, z), .010 + L * .05, .0015, 0xc4dcea, PLAIN_, .5f, 6, 0, 0);
        }
      }
    }
    for (int e = 0; e < 4; e++) { // the corner between this side and the next
      const int g = (e + 1) & 3;
      const Side a = sd[e][e == 0 || e == 2 ? (g == 1 ? N - 1 : 0) : (g == 2 ? N - 1 : 0)],
                 b = sd[g][g == 0 || g == 2 ? (e == 1 ? N - 1 : 0) : (e == 2 ? N - 1 : 0)];
      auto free_ = [](Side q) { return q == Eave || q == Gable; };
      if (free_(a) && free_(b) && !f.tile(t.x + DX[e] + DX[g], t.z + DZ[e] + DZ[g])) corner(t, e, g, a, b);
    }
  }
  void make() {
    std::vector<size_t> order(f.tiles.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&](size_t a, size_t b) { return std::tie(f.tiles[a].c, f.tiles[a].c2) < std::tie(f.tiles[b].c, f.tiles[b].c2); });
    std::vector<std::pair<size_t, size_t>> part; // shape, first loose corner
    const size_t first = out.size();
    int n = 0;
    for (size_t i : order) {
      const auto& t = f.tiles[i];
      if (out.size() == first || out.back().c != t.c || out.back().c2 != t.c2 || ++n > 45) {
        out.push_back({});
        out.back().c = t.c;
        out.back().c2 = t.c2;
        part.push_back({out.size() - 1, loose.size()});
        n = 0;
      }
      s = &out.back();
      tile(i);
    }
    for (size_t p = 0; p < part.size(); p++)
      for (size_t q = part[p].second; q < (p + 1 < part.size() ? part[p + 1].second : loose.size()); q++)
        out[part[p].first].v[(size_t)loose[q].first].n = norm(soft[loose[q].second] + V3(0, 1e-9, 0));
  }
};
} // namespace
V3 roofShape(const RoofForm& f, const WorldState& st, double deep, const std::vector<V4>& warm, std::vector<Wrought>& out) {
  double x = 0, z = 0;
  for (const auto& t : f.tiles) {
    x += t.x * 2 + 1;
    z += t.z * 2 + 1;
  }
  const V3 o(m::round(x / f.tiles.size()), f.y, m::round(z / f.tiles.size()));
  Maker(f, st, deep, warm, o, out).make();
  return o;
}
const std::vector<RoofForm>& View::roofing() {
  if (formV != g.st->version) {
    forms = roofForms(*g.st);
    formV = g.st->version;
  }
  return forms;
}
/** grass that hangs over the eaves: where, and which way it faces */
static std::vector<V4> fringes(const RoofForm& f, const WorldState& st) {
  std::vector<V4> out;
  for (const auto& t : f.tiles)
    for (int e = 0; e < 4; e++) {
      const int nx = t.x + DX[e], nz = t.z + DZ[e];
      if (f.tile(nx, nz) || st.floors.count(ck(nx, nz, f.l + 1))) continue;
      const double cx = t.x * 2 + 1 + DX[e] * 1., cz = t.z * 2 + 1 + DZ[e] * 1.;
      if (std::fabs(f.h(t, cx, cz)) > .01) continue;
      out.push_back({(float)cx, (float)f.y, (float)cz, (float)std::atan2(DX[e], DZ[e])});
    }
  return out;
}
void View::layRoofs(int snow) {
  WorldState& st = *g.st;
  roofing();
  roofLaid = snow;
  std::vector<V4> warm;
  for (const auto& [id, s] : st.structs)
    if (s->d->flue.kind)
      if (const Flue f = flueOf(st, forms, *s); f.kind && f.roof > -1e8)
        warm.push_back({(float)f.x, (float)f.z, (float)(f.kind == Flue::Stone ? .42 : f.r + .06), 0});
  for (int h : roofs) pools.del(h);
  roofs.clear();
  for (const auto& l : roofParts)
    for (const RoofPart& p : l) A.free(p.name);
  roofParts.assign(forms.size(), {});
  eaves.assign(forms.size(), {});
  int n = 0;
  for (size_t i = 0; i < forms.size(); i++) {
    std::vector<Wrought> s;
    const V3 o = roofShape(forms[i], st, .10 + .085 * snow, warm, s);
    for (const Wrought& q : s) {
      const Str name = "roof:" + std::to_string(n++);
      if (A.shape(name, q) >= 0) roofParts[i].push_back({name, o, q.c, q.c2});
    }
    eaves[i] = fringes(forms[i], st);
  }
}
/** a pipe, a chimney or a hood, from the fire to the open air */
void View::flue(const Struct& s, std::vector<int>& l, const Look3& base) {
  const Flue f = flueOf(*g.st, roofing(), s);
  if (!f.kind) return;
  Look3 o = base;
  o.fade = o.tight = true;
  o.snow = 0;
  // under a roof that has been lifted away only what stands in this storey is shown
  const bool cutOff = vl < 9 && g.st->roofAt(s.x, s.z, s.y + .1);
  const double lid = s.y + STOREY * (vl - s.l + 1) - .05, y1 = cutOff ? std::min(f.y1, lid) : f.y1, a = yawOf(s);
  double y = f.y0;
  if (f.kind == Flue::Hood) {
    Look3 q = o;
    q.veil = cutOff;
    l.push_back(pools.add("flue_hood", f.x, y, f.z, a, f.r / .5, q));
    y += .62 * f.r / .5;
  }
  const bool stone = f.kind == Flue::Stone;
  const double k = stone ? 1 : f.kind == Flue::Hood ? 1.25 : f.r / .09;
  if (y1 > y + .05) {
    const int n = std::max(1, (int)m::round(y1 - y));
    const double step = (y1 - y) / n;
    for (int i = 0; i < n; i++) {
      Look3 q = o;
      q.veil = cutOff && f.kind == Flue::Hood;
      q.sy = step / k;
      l.push_back(pools.add(stone ? "flue_stone" : "flue_pipe", f.x, y + step * i, f.z, a + (stone ? PI * (i & 1) : i * 1.9), k, q));
    }
  }
  if (cutOff && f.y1 > lid) return;
  Look3 c = o;
  c.snow = stone ? .8 : 0;
  l.push_back(pools.add(stone ? "flue_crown" : "flue_cap", f.x, y1, f.z, a, k, c));
  if (!stone && f.roof > -1e8 && f.roof < y1) l.push_back(pools.add("flue_collar", f.x, f.roof - .10, f.z, a, k, o));
}
