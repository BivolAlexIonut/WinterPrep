/** Beasts that walk on legs worked out as they go: the king crab, the ice weavers, and the mountain that got up.
 *  Feet stay where they were put until the body has gone too far from them; then they step, never two neighbours at once. */
#include "view.h"
namespace {
struct Leg {
  double hx, hy, hz, fx, fz;
  int set;
};
M4 along(V3 a, V3 b, V3 front, double w, double over = 1) {
  V3 d = b - a;
  const double l = std::max(1e-3f, len(d));
  d = d * (float)(1 / l);
  V3 x = cross(d, front);
  if (len(x) < 1e-3) x = cross(d, V3(1, 0, 0));
  x = norm(x);
  const V3 z = cross(x, d);
  M4 q;
  const float s = (float)w, h = (float)(l * over);
  q.m[0] = x.x * s;
  q.m[1] = x.y * s;
  q.m[2] = x.z * s;
  q.m[4] = d.x * h;
  q.m[5] = d.y * h;
  q.m[6] = d.z * h;
  q.m[8] = z.x * s;
  q.m[9] = z.y * s;
  q.m[10] = z.z * s;
  q.m[12] = a.x;
  q.m[13] = a.y;
  q.m[14] = a.z;
  return q;
}
/** where the middle joint goes when the ends are known */
V3 joint(V3 a, V3& b, double l1, double l2, V3 pole) {
  V3 d = b - a;
  double L = len(d);
  const double mx = (l1 + l2) * .995;
  if (L > mx) {
    b = a + d * (float)(mx / L);
    d = b - a;
    L = mx;
  }
  L = std::max(L, std::fabs(l1 - l2) + .02);
  const V3 n = d * (float)(1 / L);
  const double k = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = std::sqrt(std::max(0., l1 * l1 - k * k));
  V3 p = pole - n * dot(pole, n);
  p = len(p) < 1e-3 ? V3(0, 1, 0) : norm(p);
  return a + n * (float)k + p * (float)h;
}
}
bool View::legged(int id, const MView& m, double dt) {
  const bool crab = m.k == "kongekrabbe" || m.k == "krabbunge", spider = m.k == "edderdronning" || m.k == "frostspider",
             giant = m.k == "jutul";
  if (!crab && !spider && !giant) return false;
  Chain& c = chains[id];
  c.t += dt;
  c.flash = std::max(0., c.flash - dt * 5);
  const double S = m.k == "krabbunge"       ? .36
                   : m.k == "frostspider"   ? .46
                   : m.k == "edderdronning" ? 1.45
                                            : 1,
               sn = std::sin(m.r), cs = std::cos(m.r);
  const V3 F(sn, 0, cs), X(cs, 0, -sn), UP(0, 1, 0);
  // thin legs stand on the crust, a mountain goes in to the ankles
  auto crust = [&](double x, double z) {
    const double h = g.st->ground(x, z);
    return std::max(h, top(x, z) - (giant ? .45 : .05));
  };
  const double gy = crust(m.x, m.z);
  const bool dies = m.a == "die", stun = m.a == "stagger";
  const V4 fl(0, 0, c.flash * .7, giant ? 1 : 0);
  static const std::vector<Leg> CRAB{{1.25, 0, .35, 2.7, 1.15, 0},   {1.35, 0, -.25, 3.0, -.2, 1},   {1.2, 0, -.8, 2.6, -1.6, 0},
                                     {-1.25, 0, .35, -2.7, 1.15, 1}, {-1.35, 0, -.25, -3.0, -.2, 0}, {-1.2, 0, -.8, -2.6, -1.6, 1}},
      SPID{{.36, 0, .6, 1.35, 1.95, 0},   {.42, 0, .3, 1.95, .75, 1},   {.42, 0, 0, 1.95, -.6, 0},   {.36, 0, -.3, 1.4, -1.8, 1},
           {-.36, 0, .6, -1.35, 1.95, 1}, {-.42, 0, .3, -1.95, .75, 0}, {-.42, 0, 0, -1.95, -.6, 1}, {-.36, 0, -.3, -1.4, -1.8, 0}},
      GIANT{{1.15, 0, 0, 1.5, .25, 0}, {-1.15, 0, 0, -1.5, -.1, 1}};
  const std::vector<Leg>& L = crab ? CRAB : spider ? SPID : GIANT;
  const size_t N = L.size();
  if (!c.set) {
    c.set = true;
    c.p.assign(N * 2, {});
    c.w.assign(N, -1);
    c.bend.assign(8, 0);
    c.k = giant ? 4.2 : crab ? 1.2 * S : 1.0 * S;
    for (size_t i = 0; i < N; i++) {
      const V3 h(m.x + (float)(L[i].fx * S * cs + L[i].fz * S * sn), 0, m.z + (float)(-L[i].fx * S * sn + L[i].fz * S * cs));
      c.p[i] = c.p[N + i] = {h.x, (float)crust(h.x, h.z), h.z};
    }
    c.r = m.x;
    c.phase = m.z;
  }
  double vx = dt > 1e-4 ? (m.x - c.r) / dt : 0, vz = dt > 1e-4 ? (m.z - c.phase) / dt : 0;
  if (std::hypot(vx, vz) > 40) vx = vz = 0;
  c.r = m.x;
  c.phase = m.z;
  const double sp = std::hypot(vx, vz);
  Str an;
  double k = -1;
  if (auto M = moves.find(id); M != moves.end() && m.a == "act") {
    an = M->second.an;
    k = M->second.t / std::max(.05, M->second.T);
  }
  const bool winding = k >= 0 && k < 1;
  const double blow = k >= 1 ? std::max(0., 1 - (k - 1) * 2.4) : 0;
  auto ease = [&](int i, double to, double rate) { return c.bend[i] += (to - c.bend[i]) * (1 - std::exp(-dt * rate)); };
  const double under = m.alt < 0 ? m.alt : 0, up = m.alt > 0 ? m.alt : 0;
  double H = giant ? 4.25 : crab ? 1.2 * S : 1.0 * S;
  if (stun) H *= giant ? .42 : .55;
  if (dies) H *= .18;
  if (winding && !giant) H *= .8;
  if (blow > 0 && !giant) H *= 1.15;
  c.k += (H - c.k) * (1 - std::exp(-dt * (giant ? stun || dies ? 2.6 : 2 : 9)));
  const double sway = giant ? 1 : .35;
  // the feet
  bool busy[2] = {false, false};
  for (size_t i = 0; i < N; i++)
    if (c.w[i] >= 0) busy[L[i].set] = true;
  double lx = 0, lz = 0, ly = 0;
  const double T = giant ? std::max(.38, .72 - sp * .06) : std::max(.09, .2 - sp * .012), lead = giant ? .5 : .16;
  for (size_t i = 0; i < N; i++) {
    const V3 want(m.x + (float)((L[i].fx * cs + L[i].fz * sn) * S + vx * lead), 0,
                  m.z + (float)((-L[i].fx * sn + L[i].fz * cs) * S + vz * lead));
    V3& f = c.p[i];
    V3& from = c.p[N + i];
    const double far = dist(f.x, f.z, want.x, want.z), lim = (giant ? .9 : .5 * S) + (giant ? .35 : .25 * S) * std::min(1., sp / 4);
    const bool stomp = giant && an == "stomp" && winding;
    if (far > 9 * S + 3 || up > .3 || under < -.4) {
      f = {want.x, (float)(crust(want.x, want.z) + up + under), want.z};
      c.w[i] = -1;
    } else if (c.w[i] < 0 && !stomp && !stun && !dies && ((far > lim && !busy[1 - L[i].set]) || far > lim * 2.4)) {
      c.w[i] = 0;
      from = f;
      busy[L[i].set] = true;
    }
    if (c.w[i] >= 0) {
      c.w[i] += dt / T;
      const double u = std::min(1., c.w[i]), e = u * u * (3 - 2 * u), h = std::sin(PI * u) * (giant ? 1.25 : .42 * S);
      f = {(float)lrp(from.x, want.x, e), 0, (float)lrp(from.z, want.z, e)};
      f.y = (float)(crust(f.x, f.z) + h);
      if (u >= 1) {
        c.w[i] = -1;
        if (giant) {
          const double d = dist(f.x, f.z, g.x, g.z);
          shake = std::max(shake, clamp(.55 - d / 60));
          fx.burst(Fx3::Soft, 14, f.x, f.y + .2, f.z, {2.2, 1.1, .6, 1.8, 1.2, 0xeef4fc, .6, 0, 1.6});
          tracks.stamp(f.x, f.z, .8, 1.05, m.r, 235);
          if (onWork) onWork("stomp", f.x, f.z);
        } else if (dist(f.x, f.z, g.x, g.z) < 25) {
          if (onWork) onWork(S > 1.3 ? "bigleg" : "leg", f.x, f.z);
          tracks.stamp(f.x, f.z, .07 * S + .03, .07 * S + .03, 0, 220);
          if (S > 1 - 1e-6 && R() < .3) fx.burst(Fx3::Soft, 2, f.x, f.y, f.z, {.6, .5, .12, .4, .5, 0xeef4fc, .5});
        }
      }
    }
    if (stomp && i == 0) {
      f = {(float)(m.x + sn * 1.6 + cs * .6), (float)(gy + 2.6 * std::min(1., k * 1.6) * (k > .9 ? (1 - k) * 10 : 1)),
           (float)(m.z + cs * 1.6 - sn * .6)};
    }
    if (dies) {
      f.x = (float)lrp(f.x, m.x + (L[i].fx * cs) * S * .6, dt * 3);
      f.z = (float)lrp(f.z, m.z - (L[i].fx * sn) * S * .6, dt * 3);
    }
    lx += f.x - m.x;
    lz += f.z - m.z;
    ly += f.y;
  }
  lx /= N;
  lz /= N;
  ly /= N;
  const double bob = giant ? std::fabs(std::sin(c.t * 1.1)) * .06 : std::sin(c.t * 3) * .03 * S, lift = std::min(up + 0., 5.);
  V3 B(m.x + (float)(lx * sway * .5),
       (float)((up > .3 || under < -.4 ? gy + up + under : lrp(gy, ly, .6)) + c.k + bob + (up > .3 ? 0 : lift)),
       m.z + (float)(lz * sway * .5));
  if (stun && !giant) B = B + X * (float)(std::sin(time * 26) * .05 * S);
  const double lean = ease(0,
                           giant      ? (stun       ? 1.05
                                         : dies     ? 1.35
                                         : blow > 0 ? .42
                                         : winding  ? an == "throw" || an == "roar" ? -.28 : -.12
                                                    : .1 + sp * .03)
                           : winding  ? -.22
                           : blow > 0 ? .25
                                      : 0,
                           giant ? 4 : 12),
               roll = giant ? std::sin(c.t * .9) * .03 + (c.w[0] >= 0   ? -.07
                                                          : c.w[1] >= 0 ? .07
                                                                        : 0)
                            : 0;
  c.bend[1] += (roll - c.bend[1]) * (1 - std::exp(-dt * 5));
  const Qt Q = mul(axis(UP, m.r), mul(axis({1, 0, 0}, lean), axis({0, 0, 1}, c.bend[1])));
  const M4 body = M4::trs(B, Q, V3(1));
  auto at = [&](double x, double y, double z) { return body.at({(float)x, (float)y, (float)z}); };
  auto seg = [&](const char* n, V3 a, V3 b, double w, double over = 1) { pools.once(A.model(n), along(a, b, F, w, over), fl); };
  if (!giant) {
    pools.once(A.model(crab ? "crab_body" : "spider_body"), body * M4::trs({}, {}, V3(S)), fl);
    const char *l1 = crab ? "crab_leg" : "spider_leg", *l2 = crab ? "crab_foot" : "spider_foot";
    const double a = (crab ? 1.5 : 1.45) * S, b = (crab ? 2.15 : 1.95) * S;
    for (size_t i = 0; i < N; i++) {
      const V3 h = at(L[i].hx * S, (crab ? -.05 : .02) * S, L[i].hz * S);
      V3 f = c.p[i];
      const V3 out = norm(X * (float)L[i].fx + F * (float)(L[i].fz * .4));
      const V3 n = joint(h, f, a, b, UP * 1.f + out * .55f);
      seg(l1, h, n, S * (crab ? 1.05 : 1));
      seg(l2, n, f, S * (crab ? 1.05 : 1));
    }
    if (crab) {
      const double open_ = ease(2,
                                winding    ? .75
                                : blow > 0 ? -.08
                                           : .25 + .12 * std::sin(c.t * 2.2),
                                16),
                   reach = ease(3,
                                winding    ? .1
                                : blow > 0 ? 1
                                           : .35,
                                winding ? 9 : 24),
                   high = ease(4,
                               winding    ? 1
                               : blow > 0 ? .05
                                          : .4 + .08 * std::sin(c.t * 1.7),
                               winding ? 9 : 24);
      for (int s : {-1, 1}) {
        const bool lead_ = an != "attack" || (int)(c.t * 2) % 2 == (s > 0);
        const double rr = lead_ ? reach : .35, hh = lead_ ? high : .4;
        const V3 sh = at(s * 1.05 * S, -.05 * S, 1.0 * S);
        V3 w = at(s * (1.25 - .7 * rr) * S, (.1 + 1.5 * hh) * S, (1.75 + 1.25 * rr) * S);
        const V3 el = joint(sh, w, 1.15 * S, 1.15 * S, X * (float)s + UP * .5f);
        seg("crab_leg", sh, el, S * 1.25);
        seg("crab_leg", el, w, S * 1.1);
        const V3 dir = norm(F * (float)(1 - .55 * hh) + UP * (float)(.75 * hh - .25 * rr) - X * (float)(s * .25));
        const M4 cl = along(w, w + dir, X * (float)-s, S * 1.35, S * 1.35);
        pools.once(A.model("crab_claw"), cl, fl);
        pools.once(A.model("crab_pinch"), cl * M4::trs({0, .55f, .1f}, axis({1, 0, 0}, open_), V3(1)), fl);
      }
    }
    if (!m.d || S >= 1)
      lamps.push_back({B.x + F.x * 1.6 * S, B.y + .5 * S, B.z + F.z * 1.6 * S, crab ? 0xffc080u : 0x90d8ffu, 4 * S, 7 * S, .04});
    if (spider && R() < dt * 5 * S)
      fx.emit(Fx3::Glow, B.x + (R() - .5) * 2 * S, B.y + .8 * S, B.z + (R() - .5) * 2 * S, {.1, .2, .05, .01, 1.4, 0xbfe8ff, .9, -.05, .5});
  } else {
    pools.once(A.model("jutul_torso"), body, fl);
    for (size_t i = 0; i < N; i++) {
      const V3 h = at(L[i].hx, .1, 0);
      V3 f = c.p[i] + V3(0, .55f, 0);
      const V3 n = joint(h, f, 2.35, 2.35, F + X * (float)(L[i].hx > 0 ? .25 : -.25));
      seg("jutul_limb", h, n, 1.75, 1.06);
      seg("jutul_limb", n, f, 1.6, 1.06);
      pools.once(A.model("jutul_foot"), M4::trs(c.p[i], axis(UP, m.r), V3(1)), fl);
    }
    const double nod = std::sin(c.t * .8) * .04 + (stun ? .5 : 0);
    pools.once(A.model("jutul_head"),
               body * M4::trs({0, 5.0f, .75f}, mul(axis(UP, std::sin(c.t * .5) * .15), axis({1, 0, 0}, nod - lean * .5)), V3(1.15f)), fl);
    for (int s : {-1, 1}) {
      const V3 sh = at(s * 2.55, 4.35, .1);
      V3 h;
      const double swing = std::sin(c.t * 1.1 + (s > 0 ? 0 : PI)) * std::min(1., sp * .6);
      if (stun || dies) h = {(float)(m.x + sn * 4.2 + cs * 2.1 * s), (float)(gy + .3), (float)(m.z + cs * 4.2 - sn * 2.1 * s)};
      else if (an == "swipe" && k >= 0) {
        const double q = winding ? -1.15 * std::min(1., k * 1.5) : lrp(1.2, .2, clamp((k - 1) * 1.6)) * (k > 1 ? 1 : 0),
                     a = m.r - q * 1.1 + .15;
        h = s > 0 ? V3((float)(m.x + std::sin(a) * 6), (float)(gy + (winding ? 3.4 : 1.1)), (float)(m.z + std::cos(a) * 6))
                  : at(s * 3.4, 1.4, 1.2);
      } else if ((an == "throw" || an == "roar") && k >= 0) h = winding ? at(s * 2.6, 8.4, .3) : at(s * 2.2, 2.2, 4.6);
      else h = at(s * 3.5, .7 + .1 * std::sin(c.t + s), .7 + swing * 1.8);
      V3& now = c.hand[s > 0];
      if (!c.hands || len(now - h) > 14) now = h;
      now = now + (h - now) * (float)(1 - std::exp(-dt * (blow > 0 ? 16 : 5)));
      V3 w = now;
      const V3 el = joint(sh, w, 2.75, 2.9, X * (float)s * .8f - F * .7f + UP * .1f);
      seg("jutul_limb", sh, el, 1.65, 1.06);
      seg("jutul_limb", el, w, 1.5, 1.02);
      pools.once(A.model("jutul_hand"), along(w, w + norm(w - el), F, 1.05, 1.05), fl);
    }
    c.hands = true;
    const V3 heart = at(0, 2.75, 1.7);
    lamps.push_back({heart.x, heart.y, heart.z, 0xffa040, stun ? 60. : 26., 16, .12});
    if (R() < dt * (stun ? 50 : 14))
      fx.emit(Fx3::Glow, heart.x + (R() - .5), heart.y + (R() - .5), heart.z, {.6, 1.2, .16, .02, 1.3, 0xffb060, 1, 0, .4});
    if (R() < dt * 10) {
      const V3 q = at((R() - .5) * 5, 5.5, .4);
      fx.emit(Fx3::Soft, q.x, q.y, q.z, {.5, -.3, .2, .7, 2.2, 0xf2f7fd, .6, 1});
    }
    if (stun && !c.fell) {
      c.fell = true;
      shake = 1;
      if (onWork) onWork("stomp", m.x, m.z);
      for (int s : {-1, 1})
        fx.burst(Fx3::Soft, 30, m.x + sn * 4 + cs * 2 * s, gy + .3, m.z + cs * 4 - sn * 2 * s,
                 {4, 2.4, .8, 2.6, 1.6, 0xeef4fc, .7, 0, 1.4});
    }
    if (!stun) c.fell = false;
  }
  if (stun && R() < dt * 9) {
    const V3 q = at((R() - .5) * 2, giant ? 5.5 : 1.2 * S, .5);
    fx.emit(Fx3::Glow, q.x, q.y, q.z, {.1, .1, giant ? .3 : .12, .05, .7, 0xffe070, 1});
  }
  return true;
}
