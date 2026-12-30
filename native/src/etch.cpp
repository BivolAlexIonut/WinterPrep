/** What a smith cuts and hammers into a weapon: its own name in runes, a serpent, a knot without an end, a bright edge.
 *  The lines are laid over the real surface of whatever is improved, front and back, so they follow every curve of it. */
#include "actor.h"
namespace {
struct Face3 {
  V3 a, b, c, na, nb, nc;
};
/** a weapon as seen from in front and from behind */
struct Relief {
  static constexpr int B = 64;
  std::vector<Face3> f;
  std::vector<int> bin[B];
  double y0 = 0, y1 = 1;
  V3 lo, hi;
  int row(double y) const { return (int)clamp((y - y0) / (y1 - y0) * B, 0, B - 1); }
  explicit Relief(int m) {
    std::vector<V3> p, n;
    std::vector<int> ix;
    A.mesh(m, p, n, ix);
    lo = A.models[m].lo;
    hi = A.models[m].hi;
    y0 = lo.y;
    y1 = std::max<double>(hi.y, lo.y + .01);
    for (size_t i = 0; i + 2 < ix.size(); i += 3) {
      Face3 q{p[ix[i]], p[ix[i + 1]], p[ix[i + 2]], n[ix[i]], n[ix[i + 1]], n[ix[i + 2]]};
      const double area = std::fabs((q.b.x - q.a.x) * (q.c.y - q.a.y) - (q.b.y - q.a.y) * (q.c.x - q.a.x));
      if (area < 1e-9) continue;
      const int k = (int)f.size();
      f.push_back(q);
      const int r0 = row(std::min({q.a.y, q.b.y, q.c.y})), r1 = row(std::max({q.a.y, q.b.y, q.c.y}));
      for (int r = r0; r <= r1; r++) bin[r].push_back(k);
    }
  }
  bool at(double x, double y, int side, double& z, V3& n) const {
    if (y < y0 || y > y1) return false;
    bool hit = false;
    double best = -1e9;
    for (int k : bin[row(y)]) {
      const Face3& q = f[k];
      const double d = (q.b.y - q.c.y) * (q.a.x - q.c.x) + (q.c.x - q.b.x) * (q.a.y - q.c.y),
                   u = ((q.b.y - q.c.y) * (x - q.c.x) + (q.c.x - q.b.x) * (y - q.c.y)) / d,
                   v = ((q.c.y - q.a.y) * (x - q.c.x) + (q.a.x - q.c.x) * (y - q.c.y)) / d, w = 1 - u - v;
      if (u < -1e-4 || v < -1e-4 || w < -1e-4) continue;
      const double h = (q.a.z * u + q.b.z * v + q.c.z * w) * side;
      if (h > best) {
        best = h;
        hit = true;
        z = h * side;
        n = norm(q.na * (float)u + q.nb * (float)v + q.nc * (float)w);
      }
    }
    if (hit && n.z * side < .05) n = V3(0, 0, side);
    return hit;
  }
  bool solid(double x, double y) const {
    double z;
    V3 n;
    return at(x, y, 1, z, n);
  }
};
/** a stretch of metal one can write on: `u` runs along it from 0 to 1, `v` across it from -1 to 1 */
struct Field {
  bool upright = true;
  double from = 0, to = 1;
  std::vector<double> mid, half;
  bool ok = false;
  double wide = 0;
  double len() const { return std::fabs(to - from); }
  double pick(const std::vector<double>& l, double u) const {
    const double k = clamp(u) * (l.size() - 1);
    const int i = std::min((int)k, (int)l.size() - 2);
    return lrp(l[i], l[i + 1], k - i);
  }
  V3 at(double u, double v) const {
    const double s = lrp(from, to, u), t = pick(mid, u) + v * pick(half, u);
    return upright ? V3(t, s, 0) : V3(s, t, 0);
  }
};
Field survey(const Relief& r, bool upright, double from, double to, double start, double least = -1e9, double most = 1e9) {
  Field f;
  f.upright = upright;
  f.from = from;
  f.to = to;
  constexpr int N = 40, M = 90;
  const double a = std::max(least, (double)(upright ? r.lo.x : r.lo.y)), b = std::min(most, (double)(upright ? r.hi.x : r.hi.y));
  double c = start;
  for (int i = 0; i < N; i++) {
    const double s = lrp(from, to, i / (N - 1.));
    double bl = 0, bh = 0, bd = 1e9, run = NAN;
    for (int j = 0; j <= M; j++) {
      const double t = lrp(a, b, j / (double)M);
      const bool in = j < M && (upright ? r.solid(t, s) : r.solid(s, t));
      if (in && std::isnan(run)) run = t;
      if (!in && !std::isnan(run)) {
        const double e = lrp(a, b, (j - 1) / (double)M), d = c < run ? run - c : c > e ? c - e : 0;
        if (d < bd - 1e-9) {
          bd = d;
          bl = run;
          bh = e;
        }
        run = NAN;
      }
    }
    if (bd > 1e8) {
      f.mid.push_back(f.mid.empty() ? c : f.mid.back());
      f.half.push_back(0);
      continue;
    }
    f.mid.push_back((bl + bh) / 2);
    f.half.push_back((bh - bl) / 2);
    c = lrp(c, (bl + bh) / 2, .6);
  }
  for (int pass = 0; pass < 3; pass++)
    for (std::vector<double>* l : {&f.mid, &f.half}) {
      const std::vector<double> q = *l;
      for (size_t i = 1; i + 1 < q.size(); i++) (*l)[i] = (q[i - 1] + q[i] * 2 + q[i + 1]) / 4;
    }
  for (double h : f.half) f.wide += h / f.half.size();
  f.ok = f.wide > .008 && f.len() > .05;
  return f;
}
/** where there is room to write on a thing of this kind */
std::vector<Field> fields(const Relief& r, const Str& cl) {
  std::vector<Field> l;
  const double top = r.hi.y;
  auto put = [&](Field f) {
    if (f.ok) l.push_back(std::move(f));
  };
  auto width = [&](double y) {
    double a = 1e9, b = -1e9;
    for (int j = 0; j <= 60; j++) {
      const double x = lrp(r.lo.x, r.hi.x, j / 60.);
      if (r.solid(x, y)) {
        a = std::min(a, x);
        b = std::max(b, x);
      }
    }
    return b > a ? b - a : 0.;
  };
  if (cl == "sword") put(survey(r, true, std::max(.165, top * .18), top * .88, 0));
  else if (cl == "knife") put(survey(r, true, std::max(.1, top * .34), top * .86, 0));
  else if (cl == "bow") {
    put(survey(r, true, top * .24, top * .84, 0));
    put(survey(r, true, r.lo.y * .24, r.lo.y * .84, 0));
  } else if (cl == "crossbow") put(survey(r, true, r.lo.y * .4, top * .5, 0));
  else { // the head sits at the top of a shaft: look for the rows that are wider than it
    const double shaft = std::max(.03, width(top * .3));
    double a = 1e9, b = -1e9;
    for (int i = 0; i <= 60; i++) {
      const double y = lrp(top * .45, top * .995, i / 60.);
      if (width(y) > shaft * (cl == "spear" ? 1.5 : 2.1)) {
        a = std::min(a, y);
        b = std::max(b, y);
      }
    }
    if (b < a) return l;
    if (cl == "spear") put(survey(r, true, lrp(a, b, .12), lrp(a, b, .9), 0));
    else {
      const double y = (a + b) / 2;
      if (cl == "axe") {
        const bool right = r.hi.x > -r.lo.x;
        const double e = right ? r.hi.x : r.lo.x;
        put(survey(r, false, e * .2, e * .86, y, a, b));
        if (std::fabs(right ? r.lo.x : r.hi.x) > .75 * std::fabs(e))
          put(survey(r, false, (right ? r.lo.x : r.hi.x) * .2, (right ? r.lo.x : r.hi.x) * .86, y, a, b));
      } else if (cl == "pick") {
        for (double e : {(double)r.lo.x, (double)r.hi.x})
          if (std::fabs(e) > .08) put(survey(r, false, e * .14, e * .8, y, a, b));
      } else put(survey(r, false, r.lo.x * .88, r.hi.x * .88, y, a, b));
    }
  }
  return l;
}
struct Ink {
  uint32_t c;
  double glow = 0;
};
/** pulls lines over the surface and turns them into thin raised ribbons */
struct Pen {
  const Relief& r;
  Etched out;
  int side = 1;
  explicit Pen(const Relief& r) : r(r) {}
  /** a line through `p` in the plane of the weapon, `w` wide at each point, `e` metres proud of it */
  void line(const std::vector<V3>& p0, const std::function<double(double)>& w, const std::function<double(double)>& e, Ink c) {
    if (p0.size() < 2) return;
    std::vector<V3> p;
    for (size_t i = 0; i + 1 < p0.size(); i++) {
      const double L = len(p0[i + 1] - p0[i]);
      const int n = std::max(1, (int)std::ceil(L / .0075));
      for (int k = 0; k < n; k++) p.push_back(mix(p0[i], p0[i + 1], k / (double)n));
    }
    p.push_back(p0.back());
    int was = -1;
    const int N = (int)p.size();
    for (int i = 0; i < N; i++) {
      const V3 d = norm(p[std::min(N - 1, i + 1)] - p[std::max(0, i - 1)] + V3(1e-7, 0, 0)), q(-d.y, d.x, 0);
      const double u = i / (double)(N - 1), h = w(u) / 2;
      double z0, z1;
      V3 n0, n1;
      const V3 a = p[i] + q * (float)h, b = p[i] - q * (float)h;
      if (!r.at(a.x, a.y, side, z0, n0) || !r.at(b.x, b.y, side, z1, n1)) {
        was = -1;
        continue;
      }
      const double up = e(u) * side;
      const int k = (int)out.v.size();
      out.v.push_back({V3(a.x, a.y, z0 + up), norm(n0 + q * .55f), c.c, c.glow});
      out.v.push_back({V3(p[i].x, p[i].y, (z0 + z1) / 2 + up * 1.35), norm(n0 + n1), c.c, c.glow});
      out.v.push_back({V3(b.x, b.y, z1 + up), norm(n1 - q * .55f), c.c, c.glow});
      if (was >= 0)
        for (int s : {0, 1}) {
          const int A0 = was + s, B0 = was + s + 1, A1 = k + s, B1 = k + s + 1;
          if (side > 0)
            for (int t : {A0, B0, A1, B0, B1, A1}) out.i.push_back(t);
          else
            for (int t : {A0, A1, B0, B0, A1, B1}) out.i.push_back(t);
        }
      was = k;
    }
  }
  void line(const std::vector<V3>& p, double w, double e, Ink c) {
    line(p, [w](double) { return w; }, [e](double) { return e; }, c);
  }
  /** a groove filled with colour */ void inlay(const std::vector<V3>& p, double w, Ink c, double e = .0011) {
    line(p, w * 1.75, e * .45, {0x15171b});
    line(p, w, e, c);
  }
};
const char* const FUTHARK[26] = {"ansuz",  "berkano", "kenaz", "dagaz",  "ehwaz",   "fehu",   "gebo",    "hagalaz", "isaz",
                                 "jera",   "kenaz",   "laguz", "mannaz", "nauthiz", "othala", "perthro", "kenaz",   "raidho",
                                 "sowilo", "tiwaz",   "uruz",  "wunjo",  "wunjo",   "algiz",  "jera",    "algiz"};
std::vector<Str> spell(const Str& name) {
  std::vector<Str> l;
  for (char ch : lower(name)) {
    if (ch >= 'a' && ch <= 'z') l.push_back(FUTHARK[ch - 'a']);
    else if (ch == ' ' && !l.empty()) l.push_back("");
  }
  return l;
}
/** a word along the metal, centred on `v`, in letters `h` high */
void write(Pen& pen, const Field& f, const Str& name, double u0, double u1, double v, double h, Ink c) {
  auto l = spell(name);
  const double L = f.len(), step = h * .82;
  int most = (int)((u1 - u0) * L / step);
  if (most < 2) return;
  if ((int)l.size() > most) l.resize((size_t)most);
  double s = u0 * L;
  const int flip = pen.side;
  for (const Str& k : l) {
    s += step;
    if (k.empty()) {
      pen.inlay({f.at((s - step * .55) / L, v - .04), f.at((s - step * .45) / L, v + .04)}, h * .1, c);
      continue;
    }
    const auto it = D.strokes.find(k);
    if (it == D.strokes.end()) continue;
    const double u = (s - step / 2) / L, hw = std::max(.004, f.pick(f.half, u));
    for (const auto& q : it->second) {
      std::vector<V3> p;
      for (size_t i = 0; i + 1 < q.size(); i += 2) p.push_back(f.at(u + q[i] * h * .92 / L, (v + (q[i + 1] - .5) * h / hw) * flip));
      pen.inlay(p, h * .13, c, .001);
    }
  }
}
void knot(Pen& pen, const Field& f, double u0, double u1, double amp, int turns, Ink c) {
  const double w = std::min(.0075, f.wide * .15);
  for (int k : {0, 1}) {
    std::vector<V3> p;
    const int N = turns * 14;
    for (int i = 0; i <= N; i++) {
      const double s = i / (double)N;
      p.push_back(f.at(lrp(u0, u1, s), amp * std::sin(s * turns * PI + k * PI) * std::min(1., std::min(s, 1 - s) * turns * 1.6 + .02)));
    }
    auto e = [=](double s) { return .0011 + .0007 * std::cos(s * turns * PI * 1. + (k ? PI : 0)); };
    pen.line(p, w * 1.7, .0005, {0x15171b});
    pen.line(p, [=](double) { return w; }, e, c);
  }
  for (double u : {u0, u1}) pen.inlay({f.at(u, -amp * 1.25), f.at(u, amp * 1.25)}, w * .7, c);
}
void serpent(Pen& pen, const Field& f, double u0, double u1, double amp) {
  const double w = std::min(.015, f.wide * .26);
  const int N = 90, waves = std::max(1, (int)std::lround((u1 - u0) * f.len() / (f.wide * 4.4)));
  std::vector<V3> p;
  for (int i = 0; i <= N; i++) {
    const double s = i / (double)N;
    p.push_back(f.at(lrp(u0, u1, s),
                     amp * std::sin(s * waves * 2 * PI) * (.55 + .45 * std::sin(PI * clamp(s * 1.1))) * (s > .94 ? (1 - s) / .06 : 1)));
  }
  auto body = [=](double s) { return w * (.22 + .78 * smooth(0, .4, s)) * (s > .9 ? 1 - .3 * (s - .9) / .1 : 1); };
  pen.line(p, [=](double s) { return body(s) * 1.5; }, [](double) { return .0005; }, {0x121316});
  pen.line(p, body, [](double) { return .0012; }, {0x9c1f1c, .16});
  pen.line(p, [=](double s) { return body(s) * .2; }, [](double) { return .0017; }, {0xf0c060, .1}); // scales along the back, then the head
  const double L = f.len(), W = std::min(f.wide, .058), hu = W * .55 / L, hv = .30;
  const std::vector<V3> h{f.at(u1 - hu * .2, 0), f.at(u1 + hu * .5, 0), f.at(u1 + hu, 0)};
  pen.line(
      h, [=](double s) { return W * hv * 2.1 * (1 - s * .75) * (.55 + .45 * smooth(0, .25, s)); }, [](double) { return .0013; },
      {0x9c1f1c, .16});
  for (int k : {1, -1}) pen.line({f.at(u1 + hu * .22, k * .13), f.at(u1 + hu * .4, k * .11)}, W * .09, .0021, {0xffd870, .75});
  for (int k : {1, -1})
    pen.line({f.at(u1 + hu, 0), f.at(u1 + hu * 1.35, k * .05), f.at(u1 + hu * 1.6, k * .16)}, W * .035, .001, {0x9c1f1c, .2});
}
}
bool etched(const Str& u) {
  static const std::set<Str> L{"honed", "steeled", "riveted", "barbed", "weighted", "horned", "t2", "t3", "t4", "t5"};
  return L.count(u) > 0;
}
/** the lines one improvement leaves on this weapon, as a model of its own. Drawn once and kept */
int etching(int base, const Str& item, const Str& u) {
  const Str key = "et_" + A.models[base].name + "_" + u;
  if (const int m = A.model(key); m >= 0) return m;
  static std::map<Str, std::shared_ptr<Relief>> seen;
  if (seen.size() > 24) seen.clear();
  auto& R = seen[A.models[base].name + (A.finer ? "+" : "")];
  if (!R) R = std::make_shared<Relief>(base);
  const Str cl = classOf(item);
  const auto l = fields(*R, cl);
  Pen pen(*R);
  const Ink bronze{0xe0b04a, .03}, bright{0xf4f7fa, .05}, gold{0xffd27a, .10};
  for (size_t n = 0; n < l.size(); n++)
    for (int side : {1, -1}) {
      const Field& f = l[n];
      pen.side = side;
      const bool blade = cl == "sword" || cl == "knife" || cl == "spear";
      const double W = f.wide;
      auto rim = [&](double v, double w) {
        for (int k : {1, -1}) {
          std::vector<V3> p;
          for (int i = 0; i <= 24; i++) p.push_back(f.at(.03 + .93 * i / 24, k * v));
          pen.inlay(p, w, bright, .0009);
        }
      };
      if (u == "honed") rim(.86, W * .05);
      else if (u == "steeled") {
        rim(.88, W * .07);
        rim(.73, W * .035);
      } else if (u == "riveted") {
        knot(pen, f,
             blade                                            ? .02
             : cl == "maul" || cl == "hammer" || cl == "club" ? .22
                                                              : .04,
             blade                                            ? .24
             : cl == "bow" || cl == "crossbow"                ? .5
             : cl == "maul" || cl == "hammer" || cl == "club" ? .78
                                                              : .40,
             .5,
             blade                                            ? 4
             : cl == "maul" || cl == "hammer" || cl == "club" ? 5
                                                              : 3,
             bronze);
        if (blade || cl == "axe" || cl == "pick")
          for (double q : {blade ? .275 : .42})
            for (int k : {1, -1}) pen.line({f.at(q - .002, k * .42), f.at(q + W * .16 / f.len(), k * .42)}, W * .16, .0022, bronze);
      } else if (u == "barbed") serpent(pen, f, blade ? .31 : .46, blade ? .86 : .84, blade ? .36 : .40);
      else if (u == "weighted") {
        for (double q : {.05, .10, .90, .95}) pen.inlay({f.at(q, -.86), f.at(q, .86)}, .006, bronze);
        for (double q : {.165, .835})
          for (int i = -2; i <= 2; i++) pen.line({f.at(q - .012, i * .34), f.at(q + .012, i * .34)}, .011, .0024, bronze);
      } else if (u == "horned") {
        for (double q = .1; q < .95; q += .17) { pen.inlay({f.at(q, -.7), f.at(q + .06, 0), f.at(q, .7)}, W * .16, {0xf1e6cc}); }
      } else if (u[0] == 't') {
        const int t = u[1] - '0';
        const Ink c = t == 5 ? Ink{0xffcf6a, .7} : t == 4 ? Ink{0x9fdcff, .6} : t == 3 ? gold : bright;
        const double h = std::min(blade ? .03 : .026, W * (blade ? .40 : .36));
        write(pen, f, ITEM(item).name, blade ? .30 : .08, blade ? .9 : .94, -.56, h, c);
        if (t > 2) write(pen, f, ITEM(item).name, blade ? .30 : .08, blade ? .9 : .94, .56, h, c);
        if (t > 3) { rim(.955, W * .03); }
      }
    }
  return A.add(key, pen.out);
}
