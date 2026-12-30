/** A close look at a fire: what hangs over it and how brown it is, the pot, wood flying in, lids of chests. */
#include "view.h"
static V3 local(const Struct& s, double u, double y, double f, double turn) {
  const double c = std::cos(turn), n = std::sin(turn);
  return {s.x + u * c + f * n, s.y + y, s.z - u * n + f * c};
}
/** which way the food of this fire looks: a hearth or a stove has a front, a campfire turns to whoever tends it */
double View::frontOf(const Struct& s) const {
  if (s.d->as != "campfire" && s.d->as != "brazier") return s.r;
  auto i = fronts.find(s.id);
  return i == fronts.end() ? s.r : i->second;
}
/** where the i-th thing over a fire sits */
V3 View::dish(const Struct& s, int i) const {
  const std::vector<Str> l = places(s);
  if (i < 0 || i >= (int)l.size()) return {s.x, s.y + .6, s.z};
  const double t = frontOf(s);
  int n = 0;
  for (const Str& q : l)
    if (q == "spit") n++;
  if (!s.d->dish.empty()) {
    const auto it = s.d->dish.find(l[i]);
    if (it != s.d->dish.end()) {
      const size_t k = l[i] == "spit" ? (size_t)i : 0;
      const auto& q = it->second[std::min(k, it->second.size() - 1)];
      return local(s, q[0], q[1], q[2], t);
    }
  }
  if (l[i] == "oven") return local(s, s.d->as == "hearth" ? -.62 : 0, .62, .5, t);
  if (l[i] == "pot") {
    if (s.d->as == "campfire") return local(s, 0, .47, -.06, t);
    if (s.d->as == "hearth") return local(s, 0, .62, .12, t);
    if (s.d->as == "stove") return local(s, 0, 1.5, -.02, t);
    if (s.d->as == "kakkel") return local(s, 0, .84, .34, t);
    if (s.d->as == "longfire") return local(s, 0, .5, 0, t);
    if (s.d->as == "brazier" || s.d->as == "bronzebrazier") return local(s, 0, .95, -.12, t);
    return local(s, 0, .62, -.06, t);
  }
  if (s.d->as == "campfire") {
    const double a = (i - 1) * .92;
    return local(s, std::sin(a) * .43, .60, std::cos(a) * .43, t);
  }
  if (s.d->as == "hearth") return local(s, -.36 + .24 * i, .74, .50, t);
  if (s.d->as == "kakkel") return local(s, i ? .29 : -.29, .81, .33, t);
  if (s.d->as == "longfire") return local(s, -.8 + .8 * i, .62, .3, t);
  if (s.d->as == "stove") return i < 2 ? local(s, i ? .2 : -.2, 1.5, .13, t) : local(s, 0, .94, .24, t);
  if (s.d->as == "brazier" || s.d->as == "bronzebrazier") return local(s, i ? .19 : -.19, .95, .12, t);
  return local(s, i ? .13 : -.13, .62, .09, t);
}
void View::cooking(double dt) {
  g.st->structsNear(g.x, g.z, 26, [&](const Struct& s) {
    if (s.ck.empty() || s.l > vl) return;
    const std::vector<Str> l = places(s);
    const double t = frontOf(s);
    const bool open = s.d->as == "campfire" || s.d->as == "hearth" || s.d->as == "longfire", close = hearth.on && hearth.id == s.id;
    const double heat = blaze(s);
    for (size_t i = 0; i < l.size() && i < s.ck.size(); i++) {
      const Spit& q = s.ck[i];
      const Recipe* r_ = q ? D.recipe(q.r) : nullptr;
      const int key = s.id * 8 + (int)i;
      if (!r_) {
        flips.erase(key);
        continue;
      }
      const Recipe& rc = *r_;
      const V3 p = dish(s, (int)i);
      auto smoke = [&](double n, uint32_t c, double al) {
        if (R() < dt * n)
          fx.emit(Fx3::Soft, p.x + (R() - .5) * .16, p.y + .12, p.z + (R() - .5) * .16, {.08, .75, .06, .5, 1.7, c, al, 0, .5});
      };
      if (l[i] == "oven") {
        smoke(q.a > 1.42 ? 9 : heat > 0 ? 1.4 : 0, q.a > 1.42 ? 0x3a3532 : 0xf4f0ea, q.a > 1.42 ? .5 : .22);
        continue;
      }
      if (l[i] == "pot") {
        const double k = s.d->as == "stove" || s.d->as == "brazier" || s.d->as == "kakkel" ? .72
                         : s.d->as == "campstove"                                          ? .5
                         : s.d->as == "hearth"                                             ? .86
                                                                                           : 1;
        if (s.d->as == "campfire") pools.once(A.model("ck_tripod"), M4::trs({s.x, s.y, s.z}, axis({0, 1, 0}, t), V3(1)));
        if (s.d->as == "campfire" || s.d->as == "hearth" || s.d->as == "longfire") {
          const V3 h = p + V3(0, .49 * k, 0);
          r.under.line(h, V3(p.x, s.y + (s.d->as == "hearth" || s.d->as == "longfire" ? 1.25 : 1.42), p.z), .012, hexc(0x3a3f46), 1, eye);
        }
        const double sway = open ? std::sin(time * 1.3 + s.id) * .02 : 0;
        const Qt qt = mul(axis({0, 1, 0}, t + .5), axis({1, 0, 0}, sway));
        pools.once(A.model("ck_pot"), M4::trs(p, qt, V3(k)));
        const bool boil = q.a > .9;
        const double level = rc.look == "water" || rc.look == "tea" || rc.look == "dark" ? lrp(.17, .05, clamp((q.a - 1.4) / 1.8)) : .19;
        if (rc.look == "water" && q.a < .5) {
          const double e = 1 - q.a * 2;
          pools.once(A.model("i_snowball"), M4::trs(p + V3(0, (.17 + .06 * e) * k, 0), axis({0, 1, 0}, 1),
                                                    V3(k * (.5 + 1.1 * e), k * (.3 + .7 * e), k * (.5 + 1.1 * e))));
        }
        pools.once(A.model("ck_liq_" + rc.look), M4::trs(p + V3(0, (level + (boil ? std::sin(time * 19 + s.id) * .003 : 0)) * k, 0),
                                                         axis({0, 1, 0}, t + stirs[key]), V3(k)));
        double& w = stirs[key];
        double& v = stirV[key];
        w += v * dt;
        v *= std::exp(-dt * 2.2);
        if (rc.look != "water" && rc.look != "tea" && rc.look != "dark")
          pools.once(A.model("ck_ladle"), M4::trs(p + V3(std::sin(w * 1.6) * .07 * k, level * k, std::cos(w * 1.6) * .07 * k),
                                                  mul(axis({0, 1, 0}, w * 1.6), axis({1, 0, 0}, .25)), V3(k)));
        if (heat > 0 && q.a > .35 && R() < dt * (boil ? 26 : 7) && (close || dist(s.x, s.z, g.x, g.z) < 9)) {
          const double a = R() * 6.283, u = std::sqrt(R()) * .16 * k;
          fx.emit(Fx3::Chip, p.x + std::sin(a) * u, p.y + level * k + .01, p.z + std::cos(a) * u,
                  {.05, .35, .018, .01, .28, rc.look == "stew" ? 0xc08a50u : 0xe8f4fcu, .8, 3});
        }
        smoke(q.w > 1.35 ? 14 : boil ? 11 : heat > 0 ? 3 : 0, q.w > 1.35 ? 0x35302c : 0xffffff, q.w > 1.35 ? .55 : .3);
        continue;
      }
      // two halves of one piece, each as brown as its side is; the one toward the fire is the one that cooks
      double& f = flips.try_emplace(key, q.s ? PI : 0).first->second;
      const double to = q.s ? PI : 0, was = f;
      f = lrp(f, to, 1 - std::exp(-dt * 11));
      const double hop = std::sin(f) * .16;
      const bool pan = !open || q.pan;
      const Str lk = rc.look.empty() ? Str("meat") : rc.look;
      const int ba = browned(q.a, q.pan), bb = browned(q.b, q.pan);
      const double size = pan ? (s.d->as == "campstove"                                              ? .5
                                 : s.d->as == "stove" || s.d->as == "brazier" || s.d->as == "kakkel" ? .62
                                                                                                     : .9)
                              : .86;
      V3 at = p;
      Qt base;
      if (pan) {
        if (s.d->as == "campfire" || s.d->as == "hearth")
          pools.once(A.model(q.pan ? "ck_pan" : "ck_slab"),
                     M4::trs(p - V3(0, .06, 0), axis({0, 1, 0}, t + (s.d->as == "campfire" ? ((int)i - 1) * .92 : 0)), V3(size)));
        else pools.once(A.model("ck_pan"), M4::trs(p, axis({0, 1, 0}, t + ((int)i % 2 ? .5 : -.5)), V3(size)));
        at = p + V3(0, (s.d->as == "campfire" || s.d->as == "hearth" ? 0 : .06) * size + hop, 0);
        base = mul(axis({0, 1, 0}, t + i * .7), axis({1, 0, 0}, PI / 2));
      } else {
        const double a = s.d->as == "campfire" ? t + ((int)i - 1) * .92 : t;
        const V3 out(std::sin(a), 0, std::cos(a));
        const V3 foot = V3(p.x, s.y, p.z) + out * (s.d->as == "campfire" ? .5f : .42f);
        const V3 d = norm(p - foot);
        const V3 ax = norm(cross(V3(0, 1, 0), d));
        const Qt lean = axis(ax, std::acos(clamp(d.y, -1, 1)));
        pools.once(A.model("ck_stick"), M4::trs(p, mul(lean, axis({0, 1, 0}, a)), V3(1)));
        at = p + out * (float)(hop * .5);
        base = mul(lean, axis({0, 1, 0}, a + PI));
      } // side A looks into the flames
      const Qt turn = pan ? axis({1, 0, 0}, f) : axis({0, 1, 0}, f);
      const double glow = close && hearth.hov == (int)i ? .16 : 0;
      pools.once(A.model("ck_" + lk + std::to_string(ba)), M4::trs(at, mul(base, turn), V3(size)), glow);
      pools.once(A.model("ck_" + lk + std::to_string(bb)),
                 M4::trs(at, mul(base, mul(turn, pan ? axis({1, 0, 0}, PI) : axis({0, 1, 0}, PI))), V3(size)), glow);
      if (heat > 0) {
        const int face = q.s ? bb : ba;
        if (R() < dt * (face > 1 ? 9 : 4))
          fx.emit(Fx3::Glow, at.x + (R() - .5) * .16, at.y - .06, at.z + (R() - .5) * .16, {.25, .7, .018, .006, .35, 0xffc060, 1, 5});
        smoke(std::max(ba, bb) > 3   ? 13
              : std::max(ba, bb) > 2 ? 6
                                     : 1.8,
              std::max(ba, bb) > 3   ? 0x2c2826
              : std::max(ba, bb) > 2 ? 0x8a837c
                                     : 0xf6f2ec,
              std::max(ba, bb) > 3   ? .6
              : std::max(ba, bb) > 2 ? .35
                                     : .22);
      }
      if (std::fabs(f - was) > .02 && R() < dt * 60) fx.emit(Fx3::Glow, at.x, at.y, at.z, {.7, 1, .022, .006, .5, 0xffb050, 1, 5});
    }
  });
  for (size_t i = 0; i < tosses.size();) {
    Toss& q = tosses[i];
    q.t += dt;
    const double k = clamp(q.t / q.T);
    if (k >= 1) {
      fx.burst(Fx3::Glow, 26, q.b.x, q.b.y + .1, q.b.z, {1.1, 2.6, .07, .01, 1, 0xffb050, 1, 0, .6});
      fx.burst(Fx3::Soft, 5, q.b.x, q.b.y + .3, q.b.z, {.3, 1, .15, .8, 1.4, 0x6a6460, .35});
      surges_[q.id] = 1;
      if (onWork) onWork("woodin", q.b.x, q.b.z);
      tosses.erase(tosses.begin() + i);
      continue;
    }
    const V3 p = mix(q.a, q.b, k) + V3(0, std::sin(k * PI) * .55, 0);
    pools.once(q.model, M4::trs(p, mul(axis({0, 1, 0}, q.spin), axis({1, 0, 0}, q.t * 9)), V3(.62)), 0);
    i++;
  }
  for (auto i = surges_.begin(); i != surges_.end();)
    if ((i->second -= dt * .9) <= 0) i = surges_.erase(i);
    else ++i;
  hearth.in = lrp(hearth.in, hearth.on ? 1 : 0, 1 - std::exp(-dt * 6));
  if (hearth.on)
    if (const Struct* s = g.st->get(hearth.id)) {
      const double y = !s->d->dish.empty() && s->d->dish.count("pot")         ? s->d->dish.at("pot")[0][1] + .1
                       : s->d->as == "stove"                                  ? 1.32
                       : s->d->as == "kakkel"                                 ? .95
                       : s->d->as == "hearth"                                 ? .78
                       : s->d->as == "brazier" || s->d->as == "bronzebrazier" ? 1.05
                                                                              : .72;
      hearth.at = {s->x + std::sin(frontOf(*s)) * (s->d->as == "hearth" ? .35 : 0), s->y + y,
                   s->z + std::cos(frontOf(*s)) * (s->d->as == "hearth" ? .35 : 0)};
      if (night > .2 || inside > .5) {
        const double q = yaw - .7;
        lamps.push_back(
            {hearth.at.x + std::sin(q) * 1.6, hearth.at.y + 1.5, hearth.at.z + std::cos(q) * 1.6, 0xffd9b0, 5 * hearth.in, 5, 0});
      }
    }
}
/** chests: the lid follows whoever looks inside */
void View::lidsMove(double dt) {
  for (auto i = lids.begin(); i != lids.end();) {
    Lid& l = i->second;
    if (!sv.count(i->first)) {
      i = lids.erase(i);
      continue;
    }
    const double to = openBox == i->first ? 1.9 : 0, h = std::min(dt, .03);
    if (std::fabs(to - l.now) < .002 && std::fabs(l.v) < .01) {
      ++i;
      continue;
    }
    l.v += ((to - l.now) * 60 - l.v * (to ? 11 : 9)) * h;
    l.now += l.v * h;
    if (!to && l.now < 0) {
      l.now = 0;
      l.v *= -.22;
      if (std::fabs(l.v) < .4) l.v = 0;
      else if (onWork) onWork("lidshut", l.x, l.z);
    }
    Look3 o = l.o;
    o.rx = -l.now;
    pools.put(l.h, l.x, l.y, l.z, l.a, 1, o);
    ++i;
  }
}
