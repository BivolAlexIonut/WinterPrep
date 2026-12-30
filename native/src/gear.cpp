#include "actor.h"
/** What a smith has done to a thing, where one can see it. Every part is fitted to the width of the model at its height. */
void showGear(Pools& p, const Stack& s, const M4& at, double flash, double heat, const Str& look, double k, bool held) {
  if (!s.n) return;
  const ItemDef& d = ITEM(s.i);
  int base = held ? A.model(d.icon + "_held") : -1;
  const bool hb = base >= 0;
  if (!hb) base = A.model(d.icon);
  if (base < 0) return;
  const Model& M = A.models[base];
  const bool any = !s.u.empty() || heat > 0;
  int temper = 0, edge = 0;
  for (const Str& u : s.u) {
    if (u.size() == 2 && u[0] == 't' && u[1] >= '1' && u[1] <= '5') temper = std::max(temper, u[1] - '0');
    if (u == "honed") edge = 1;
    if (u == "steeled") edge = 2;
  }
  const bool tl = !look.empty() && D.mods.has(look) && (D.mods[look].slot == "temper" || D.mods[look].slot == "edge");
  p.once(base, at, any ? V4(-1 - temper, -edge, flash + (tl ? k * .5 : 0), -heat) : V4(0, 0, flash, 0));
  if (s.u.empty()) return;
  const Str cl = classOf(s.i);
  const double top = M.hi.y, lo = M.lo.y;
  const bool bow = cl == "bow", xbow = cl == "crossbow", shield = cl == "off", blade = cl == "sword" || cl == "knife",
             wear = d.wear >= 0 && !shield;
  auto part = [&](const char* n, V3 c, Qt q, V3 sc, const Str& u) {
    const bool on = u == look;
    p.once(A.model(n), at * M4::trs(c, q, sc * (float)(on ? 1 + k * .25 : 1)), V4(-1, 0, on ? k * .8 : 0, -heat * .5));
  };
  auto cut = [&](double y) { return M.cut(y); };
  auto ring = [&](const char* n, double y, double h, double grow, const Str& u, double least = .02) {
    const auto c = cut(y);
    part(n, {(c[0] + c[1]) / 2, y, (c[2] + c[3]) / 2}, {},
         {std::max(least, (c[1] - c[0]) / 2. + grow), h, std::max(least, (c[3] - c[2]) / 2. + grow)}, u);
  };
  // how far up the bare haft goes, before a head or a blade begins
  double neck = top * .5;
  if (!blade && !bow && !shield && !wear) {
    auto wide = [&](double y) {
      const auto c = cut(y);
      return (double)(c[1] - c[0]);
    };
    double w0 = 1e9;
    for (double y : {top * .12, top * .22, top * .3}) w0 = std::min(w0, wide(y));
    neck = top * .3;
    while (neck < top * .94 && wide(neck + top * .035) < std::max(.05, w0 * 1.55)) neck += top * .015;
  }
  int rn = 0, holes = 0;
  for (const Str& u : s.u)
    if (D.mods[u].slot == "rune") rn++;
  holes = sockets(s);
  int at0 = 0;
  // where runes sit: along the blade, on the head and down the haft, on the limbs of a bow, round a shield
  auto spot = [&](int i, V3& c, double& h, double& deep) {
    if (shield || wear) {
      const double r = std::min(M.hi.x - M.lo.x, M.hi.y - M.lo.y) * (holes > 1 ? .24 : 0), a = i * 2 * PI / std::max(1, holes);
      const bool flat = M.hi.y - M.lo.y < (M.hi.z - M.lo.z) * .6;
      (void)flat;
      c = {(M.lo.x + M.hi.x) / 2 + std::sin(a) * r, (M.lo.y + M.hi.y) / 2 + std::cos(a) * r, 0};
      h = .13;
      const auto q = cut(c.y);
      deep = std::max(std::fabs(q[2]), std::fabs(q[3]));
      c.z = 0;
      return;
    }
    static const double SW[4] = {.36, .52, .67, .8}, KN[4] = {.5, .66, .8, .36}, HD[4] = {.9, .56, .45, .34}, SP[4] = {.66, .56, .46, .36},
                        BO[4] = {.34, -.34, .56, -.56}, XB[4] = {.34, .5, .2, .62};
    const double* F = bow ? BO : xbow ? XB : cl == "sword" ? SW : cl == "knife" ? KN : cl == "spear" ? SP : HD;
    const bool headed = !bow && !xbow && !blade && cl != "spear";
    const double y = headed ? i ? neck - .1 - .085 * i : lrp(neck + .03, top, cl == "axe" || cl == "pick" ? .5 : .42) : top * F[i & 3];
    const auto q = cut(y);
    const double w = q[1] - q[0];
    c = {(q[0] + q[1]) / 2, y, (q[2] + q[3]) / 2};
    if (!blade && !bow && !xbow && cl != "spear" && !i) c.x = (q[0] + q[1]) / 2 * .55;
    h = blade ? clamp(w * .72, .040, .075) : clamp(w * .8, .05, .075);
    if (bow) h = .07;
    deep = (q[3] - q[2]) / 2;
  };
  for (const Str& u : s.u) {
    const Mod& m = D.mods[u];
    if (m.slot == "rune") {
      V3 c;
      double h, deep;
      spot(at0++, c, h, deep);
      const int g = A.model("rg_" + m.rune);
      const bool on = u == look;
      for (int f : {1, -1}) {
        if ((wear || shield) && f < 0) continue;
        if (!wear && !shield)
          p.once(A.model("gp_socket"),
                 at * M4::trs({c.x, c.y, c.z + f * (deep + .0008)}, axis({0, 1, 0}, f < 0 ? PI : 0), V3(h * 1.22, h * 1.22, h * .3)),
                 V4(-1, 0, on ? k * .4 : 0, -heat * .4));
        const double e = (wear || shield ? deep : deep) + .004;
        p.once(g,
               at * M4::trs({c.x, c.y, (wear || shield ? 0 : c.z) + f * e}, axis({0, 1, 0}, f < 0 ? PI : 0), V3(h * (on ? 1 + k * .4 : 1))),
               V4(0, 0, on ? k * .4 : 0, 0));
      }
      continue;
    }
    if (!wear && !shield && etched(u)) {
      const bool on = u == look;
      p.once(etching(base, s.i, u), at, V4(-1, 0, on ? k * .7 : 0, -heat * .6));
    }
    if (u == "grip") {
      if (bow) ring("gp_grip", 0, .2, .006, u, .03);
      else ring("gp_grip", 0, blade ? .17 : .22, .005, u, .024);
    } else if (u == "longhaft") {
      const auto c = cut(lo + .02);
      const double w = std::max(.02, (c[1] - c[0]) / 2. + .002);
      part("gp_long", {(c[0] + c[1]) / 2, lo + .02, (c[2] + c[3]) / 2}, {}, {w, .3, w}, u);
    } else if (u == "light") {
      const auto c = cut(lo + .02);
      if (blade) part("gp_lobes", {(c[0] + c[1]) / 2, lo + .012, (c[2] + c[3]) / 2}, {}, V3(cl == "sword" ? .03 : .021), u);
      else part("gp_pommel", {(c[0] + c[1]) / 2, lo, (c[2] + c[3]) / 2}, {}, V3(.036), u);
    } else if (u == "riveted") {
      if (shield) {
        for (int i = 0; i < 8; i++) {
          const double a = i * PI / 4, r = (M.hi.x - M.lo.x) * .36;
          const auto c = cut((M.lo.y + M.hi.y) / 2 + std::cos(a) * r);
          part("gp_pommel", {(M.lo.x + M.hi.x) / 2 + std::sin(a) * r, (M.lo.y + M.hi.y) / 2 + std::cos(a) * r, c[3]}, {}, V3(.022), u);
        }
      } else
        for (double y : bow             ? std::vector<double>{.17, -.17}
                        : cl == "spear" ? std::vector<double>{neck - .05, top * .3}
                        : blade         ? std::vector<double>{}
                                        : std::vector<double>{neck - .035, neck - .11})
          ring("gp_collar", y, .05, .002, u, .02);
    } else if (u == "weighted") ring("gp_strap", neck - .035, .075, .004, u, .024);
    else if (u == "horned") {
      if (!xbow)
        for (double y : {top * .72, lo * .72}) ring("gp_horn", y, .09, .004, u, .02);
      else ring("gp_horn", neck - .19, .07, .003, u, .02);
    } else if (u == "sinew") {
      if (!xbow)
        for (double y : {top * .93, lo * .93}) ring("gp_grip", y, .06, .004, u, .017);
      else ring("gp_grip", neck - .02, .05, .004, u, .017);
    } else if (u == "rimmed") {
      const double w = (M.hi.x - M.lo.x) / 2, h = (M.hi.y - M.lo.y) / 2, z = (M.hi.z - M.lo.z) / 2;
      const bool up = z < h * .6;
      part("gp_rim", (M.lo + M.hi) * .5f, up ? axis({1, 0, 0}, PI / 2) : Qt{}, {w * 1.01, std::max(w, h) * 1.2, (up ? h : z) * 1.01}, u);
    }
  }
  if (look == "sockets")
    for (int i = rn; i < holes; i++) {
      V3 c;
      double h, deep;
      spot(i, c, h, deep);
      p.once(A.model("gp_socket"), at * M4::trs({c.x, c.y, c.z + deep + .003}, {}, V3(h * .75)), V4(0, 0, k * .4, 0));
    }
}
