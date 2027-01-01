#include "actor.h"
#include "sim.h"
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
static bool gait(const Str& n) { return in(n, {"walk", "wade", "trot", "run", "sneak"}); }
static bool once(const Str& n) {
  return in(
      n, {"pick", "fall", "attack", "die", "roar", "smash", "reel", "roll", "plunge", "climbout", "shake", "scratch", "stretch", "slump"});
}
static Qt conj(Qt q) { return {-q.x, -q.y, -q.z, q.w}; }
static V3 turn(Qt q, V3 v) {
  const V3 u(q.x, q.y, q.z), t = cross(u, v) * 2.f;
  return v + t * q.w + cross(u, t);
}
static Qt unit(Qt q) {
  const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  return l > 1e-9f ? Qt{q.x / l, q.y / l, q.z / l, q.w / l} : Qt{};
}
/** the shortest turn from one direction to another */
static Qt between(V3 a, V3 b) {
  const float d = dot(a, b);
  if (d < -.9999f) return axis(norm(std::fabs(a.x) < .8f ? cross(a, {1, 0, 0}) : cross(a, {0, 1, 0})), PI);
  const V3 c = cross(a, b);
  return unit({c.x, c.y, c.z, 1 + d});
}
static Qt nlerp(Qt a, Qt b, float t) {
  const float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, r = 1 - t;
  return unit({a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s});
}
static double ease(double have, double want, double k, double dt) { return have + (want - have) * (1 - std::exp(-dt * k)); }

Actor::Actor(const Str& k, const Str& npc)
    : rig(A.rig(k)), kind(k), parts(rig.parts.size()), bones(rig.joints.size()), node(rig.nodes.size()) {
  const int n = (int)rig.nodes.size();
  auto N = [&](const char* q) { return rig.node(q); };
  nRoot = N("root");
  nHips = N("hips") >= 0 ? N("hips") : N("body");
  nSpine = N("spine");
  nChest = N("chest");
  nHead = N("head");
  nHandL = N("handL");
  nHandR = N("handR");
  nForeL = N("foreL");
  cDraw = rig.clip("draw");
  cShield = rig.clip("h_shield");
  for (size_t i = 0; i < parts.size(); i++) {
    parts[i].on = k != "human" || rig.parts[i].name == npc;
    parts[i].furry = rig.parts[i].furCount > 0;
  }
  P.t.resize(n);
  P.q.resize(n);
  X = P;
  Q.resize(n);
  T.resize(n);
  upper.assign(n, 0);
  left.assign(n, 0);
  right.assign(n, 0);
  for (int i = 0; i < n; i++)
    for (int p = i; p >= 0; p = rig.nodes[p].parent) {
      if (p == N("armL")) {
        upper[i] = 1;
        left[i] = 1;
      }
      if (p == N("armR")) {
        upper[i] = 1;
        right[i] = 1;
      }
    }
  if (nChest >= 0) upper[nChest] = .8f;
  if (nSpine >= 0) upper[nSpine] = .5f;
  auto s = [&](const char* b, V3 d, double len, double stiff, double damp, double sag) {
    if (const int q = N(b); q >= 0) soft.push_back({q, norm(d), len, stiff, damp, sag, {}, {}, false});
  };
  if (k == "human") {
    s("pack", {0, -.55, -1}, .2, 520, 17, 0);
    s("hair", {0, -1, -.2}, .3, 70, 5, .3);
    s("cape", {0, -1, -.12}, .45, 46, 5, .5);
    s("scarfA", {.12, -.75, .3}, .13, 90, 6, .4);
    s("scarfB", {.05, -1, .08}, .14, 50, 4.5, .5);
  } else if (const int a = N("tail"), b = N("tail2"); b >= 0) {
    const V3 d = rig.nodes[b].t;
    soft.push_back({a, norm(d), len(d), 130, 8, 0, {}, {}, false});
    soft.push_back({b, norm(d), len(d), 80, 6, 0, {}, {}, false});
  }
  auto leg = [&](const char* a, const char* b, const char* c) {
    const int i = N(a), j = N(b), q = N(c);
    if (i >= 0 && j >= 0 && q >= 0) legs.push_back({i, j, q, 0, len(rig.nodes[j].t), len(rig.nodes[q].t)});
  };
  leg("legL", "shinL", "footL");
  leg("legR", "shinR", "footR");
  leg("fL", "FL", "pfL");
  leg("fR", "FR", "pfR");
  leg("bL", "HL", "pbL");
  leg("bR", "HR", "pbR");
  static const std::unordered_map<Str, std::array<double, 3>> OLD{
      {"troll", {2.4, 2.6, 3}},   {"draugen", {2.4, 2.6, 3}},  {"myrdraug", {2.4, 2.6, 3}}, {"duck", {.7, 1.3, 2}},
      {"swan", {.7, 1.3, 2}},     {"grouse", {.7, 1.3, 2}},    {"eagle", {.8, 1.4, 2.2}},   {"seal", {.9, 1.4, 2.4}},
      {"walrus", {.9, 1.4, 2.4}}, {"ptarmigan", {.7, 1.3, 2}}, {"raven", {.8, 1.4, 2.2}}};
  const char* const G[5] = {"walk", k == "human" ? "jog" : "trot", "run", "wade", "sneak"};
  for (int i = 0; i < 5; i++) {
    gaitC[i] = rig.clip(G[i]);
    gaitV[i] = A.gait(kind, G[i]);
    if (!gaitV[i]) {
      auto o = OLD.find(k);
      gaitV[i] = o != OLD.end() && i < 3 ? o->second[i] : 1.5 + i;
    }
  }
  play("idle", 0);
  update(0);
}
void Actor::play(const Str& n, double fade, double sp0, bool restart) {
  rate = 1 / std::max(fade, 1e-3);
  if (gait(n)) {
    cur = n;
    return;
  }
  int c = rig.clip(n);
  if (c < 0) {
    static const std::unordered_map<Str, std::vector<const char*>> ELSE{
        {"weak", {"idle"}}, {"down", {"sleep", "die", "idle"}}, {"limp", {"walk"}}, {"look", {"idle"}}, {"sniff", {"look", "eat", "idle"}}};
    if (auto e = ELSE.find(n); e != ELSE.end())
      for (const char* q : e->second) {
        if (gait(q)) {
          cur = q;
          return;
        }
        if ((c = rig.clip(q)) >= 0) break;
      }
    if (c < 0) return;
  }
  Act* a = act(c);
  if (cur == n && !restart) {
    if (a) a->speed = sp0;
    return;
  }
  if (!a) {
    live.push_back({c});
    a = &live.back();
  } else if (restart || once(n)) a->t = 0;
  a->speed = sp0;
  a->once = once(n);
  cur = n;
  if (fade <= 0)
    for (Act& q : live) q.w = q.clip == c ? 1 : 0;
}
void Actor::carry(const Str& n, bool shield) {
  const int c = n.empty() ? -1 : rig.clip(n);
  shieldOn = shield;
  armed = c >= 0;
  if (c < 0) return;
  bool found = false;
  for (Act& a : arms) {
    a.to = a.clip == c;
    found |= a.clip == c;
  }
  if (!found) {
    Act a{c};
    a.to = 1;
    arms.push_back(a);
  }
}
void Actor::strike(const Str& n, double secs) {
  const int c = rig.clip(n);
  if (c < 0) return;
  sk.on = true;
  sk.clip = c;
  sk.t = 0;
  sk.d = std::max(.1, secs);
  drawK = -1;
}
void Actor::drawTo(double k) {
  if (k < 0) {
    if (drawK > 0) strike("loose", .34);
    drawK = -1;
  } else drawK = clamp(k);
}
void Actor::moved(double x, double z, double dt) {
  if (dt < 1e-4) return;
  const double k = 1 - std::exp(-dt * 10), ax = (x - vx) * k / dt, az = (z - vz) * k / dt;
  vx += (x - vx) * k;
  vz += (z - vz) * k;
  const double s = std::sin(yaw), c = std::cos(yaw);
  leanV = ease(leanV, clamp((ax * s + az * c) * .011, -.16, .16), 7, dt);
  bankV = ease(bankV, clamp((ax * c - az * s) * .012, -.17, .17), 7, dt);
  speed = std::hypot(vx, vz);
  double w = 0;
  if (speed > .6) {
    w = wrapPi(std::atan2(vx, vz) - yaw);
    back = std::fabs(w) > (back > 0 ? 1.7 : 2.0) ? 1 : 0;
    if (back > 0) w = wrapPi(w + PI);
  }
  twist = ease(twist, kind == "human" ? clamp(w, -1.35, 1.35) : 0, 9, dt);
}
double Actor::pace(double m, double dt) {
  if (dt > 1e-3) sp += (std::min(14., m / dt) - sp) * (1 - std::exp(-dt * 9));
  return sp;
}
void Actor::sample(int ci, double t, double w0, Pose& o) const {
  const Clip& c = rig.clips[ci];
  const int nn = (int)rig.nodes.size();
  const float w = (float)w0;
  const double f = clamp(t / c.dur) * (c.frames - 1);
  const int f0 = std::min((int)f, c.frames - 1), f1 = std::min(f0 + 1, c.frames - 1);
  const float u = (float)(f - f0);
  const int16_t *p0 = &rig.pos[(size_t)(c.first + f0) * nn * 3], *p1 = &rig.pos[(size_t)(c.first + f1) * nn * 3],
                *r0 = &rig.rot[(size_t)(c.first + f0) * nn * 4], *r1 = &rig.rot[(size_t)(c.first + f1) * nn * 4];
  const float k0 = (1 - u) * w / 8000.f, k1 = u * w / 8000.f;
  for (int i = 0; i < nn; i++, p0 += 3, p1 += 3, r0 += 4, r1 += 4) {
    o.t[i] += V3(p0[0] * k0 + p1[0] * k1, p0[1] * k0 + p1[1] * k1, p0[2] * k0 + p1[2] * k1);
    const float s = (float)r0[0] * r1[0] + (float)r0[1] * r1[1] + (float)r0[2] * r1[2] + (float)r0[3] * r1[3] < 0 ? -u : u;
    Qt e = unit({r0[0] * (1 - u) + r1[0] * s, r0[1] * (1 - u) + r1[1] * s, r0[2] * (1 - u) + r1[2] * s, r0[3] * (1 - u) + r1[3] * s});
    Qt& q = o.q[i];
    const float g = q.x * e.x + q.y * e.y + q.z * e.z + q.w * e.w < 0 ? -w : w;
    q.x += e.x * g;
    q.y += e.y * g;
    q.z += e.z * g;
    q.w += e.w * g;
  }
}
void Actor::put(Pose& b, const Pose& o, double w, const std::vector<float>* m, double lower) const {
  for (size_t i = 0; i < b.q.size(); i++) {
    const float k = (float)(w * (m ? (*m)[i] + (1 - (*m)[i]) * lower : 1));
    if (k <= .001f) continue;
    b.q[i] = nlerp(b.q[i], unit(o.q[i]), k);
    b.t[i] = mix(b.t[i], o.t[i], k);
  }
}
void Actor::globals() {
  for (size_t i = 0; i < node.size(); i++) {
    const RigNode& N = rig.nodes[i];
    const V3 s = (int)i == nHead ? N.s * headScale : N.s;
    const M4 L = M4::trs(P.t[i], P.q[i], s);
    if (N.parent < 0) {
      node[i] = L;
      Q[i] = P.q[i];
    } else {
      node[i] = node[N.parent] * L;
      Q[i] = mul(Q[N.parent], P.q[i]);
    }
  }
}
void Actor::turnNode(int n, Qt g) {
  const int p = rig.nodes[n].parent;
  P.q[n] = unit(p < 0 ? g : mul(conj(Q[p]), g));
}
static V3 place(const M4& m) { return {m.m[12], m.m[13], m.m[14]}; }
/** set every foot down on the ground that is really under it */
void Actor::feet(double dt) {
  const bool on = ground && !in(cur, {"sit", "sitback", "sitlow", "sleep", "downed", "fall", "die", "roll", "swim"});
  const double s = scale * tall;
  if (legs.empty() || (!on && std::fabs(drop) < 1e-3)) {
    drop = 0;
    for (Leg& l : legs) l.off = 0;
    return;
  }
  const M4 W = world();
  double low = 0, sum = 0;
  for (Leg& l : legs) {
    const V3 c = place(node[l.c]), w = W.at(c);
    const double want = on ? clamp(ground(w.x, w.z) + c.y * s - w.y, -.55, .55) : 0;
    l.off = ease(l.off, want, 22, dt);
    low = std::min(low, l.off);
    sum += l.off;
  }
  const bool man = legs.size() == 2;
  drop = man ? std::max(-.42, low) : clamp(sum / legs.size() * .6 + low * .4, -.4, .4);
  const Qt face = yxz(pitch, yaw, roll), home = conj(face);
  if (nHips >= 0) {
    P.t[nHips] += turn(home, V3(0, drop / s, 0));
    globals();
  }
  for (Leg& l : legs) {
    const V3 a = place(node[l.a]), b = place(node[l.b]), c = place(node[l.c]), to = c + turn(home, V3(0, (l.off - drop) / s, 0)),
             ab = b - a, bc = c - b, ac = c - a;
    if (len(to - c) > 2e-3f) {
      const double la = len(ab), lb = len(bc), l0 = len(ac), d = clamp((double)len(to - a), std::fabs(la - lb) + .01, (la + lb) * .998);
      V3 n = cross(ab, bc);
      const bool hind = !man && place(node[l.b]).z > b.z - 1 && len(n) < 1e-5f;
      n = len(n) > 1e-5f ? norm(n) : V3(hind ? -1 : 1, 0, 0);
      auto ang = [](double x, double y, double z) { return std::acos(clamp((x * x + y * y - z * z) / (2 * x * y), -1, 1)); };
      const Qt r1 = axis(n, ang(la, l0, lb) - ang(la, d, lb)), r2 = between(norm(ac), norm(to - a)), A1 = mul(mul(r2, r1), Q[l.a]);
      const V3 b2 = a + turn(mul(r2, r1), ab), c2 = a + norm(to - a) * (float)d;
      const Qt low1 = mul(between(turn(mul(r2, r1), norm(bc)), norm(c2 - b2)), mul(mul(r2, r1), Q[l.b])), sole = Q[l.c];
      turnNode(l.a, A1);
      Q[l.a] = A1;
      turnNode(l.b, low1);
      Q[l.b] = low1;
      turnNode(l.c, sole);
    }
    if (on) {
      const V3 w = W.at(to), f = turn(face, turn(Q[l.c], V3(0, 0, 1)));
      const double e = man ? .13 : .1 * s, L = std::hypot(f.x, f.z), ux = L > .2 ? f.x / L * e : 0, uz = L > .2 ? f.z / L * e : 0,
                   sl = std::atan2(ground(w.x + ux, w.z + uz) - ground(w.x - ux, w.z - uz), 2 * e),
                   near0 = clamp(1.25 - (c.y - rig.nodes[l.c].t.y * 0 - (man ? .1 : 0)) * 6);
      if (std::fabs(sl) > .02 && L > .2) {
        const V3 side = turn(home, V3(f.z / L, 0, -f.x / L));
        turnNode(l.c, mul(axis(norm(side), -clamp(sl, -.6, .6) * near0), Q[l.c]));
      }
    }
  }
  globals();
}
/** hair, scarf ends, capes, packs and tails: weights on springs */
void Actor::trail(double dt) {
  if (soft.empty()) return;
  const M4 W = world();
  const Qt face = yxz(pitch, yaw, roll), home = conj(face);
  const int steps = std::max(1, std::min(6, iceil(dt * 90)));
  const float h = (float)(dt / steps);
  for (Soft& s : soft) {
    const V3 o = W.at(place(node[s.n]));
    const Qt g = mul(face, Q[s.n]);
    const V3 d = turn(g, s.dir), rest = o + d * (float)s.len;
    if (!s.set || len(s.p - rest) > s.len * 4 + .6) {
      s.p = rest;
      s.v = {};
      s.set = true;
    }
    for (int i = 0; i < steps; i++) {
      s.v += ((rest - s.p) * (float)s.stiff - s.v * (float)s.damp - V3(0, 9.8 * s.sag, 0)) * h;
      s.p += s.v * h;
    }
    V3 e = norm(s.p - o);
    const float c = dot(e, d);
    if (c < .45f) {
      V3 q = e - d * c;
      q = len(q) > 1e-4f ? norm(q) : V3(1, 0, 0);
      e = d * .45f + q * .893f;
    }
    const V3 was = s.p;
    s.p = o + e * (float)s.len;
    s.v += (s.p - was) * (.3f / std::max(h, .002f)) * .1f;
    turnNode(s.n, mul(home, mul(between(d, e), g)));
    globals();
  }
}
void Actor::update(double dt) {
  if (limp) return;
  const bool g = gait(cur);
  const double v = speed / std::max(.3, tall * scale), top = kind == "human" ? 1 : 1;
  legsW = ease(legsW, g && v > .3 ? 1 : 0, 12, dt);
  (void)top;
  double want[5] = {};
  if (g) {
    if (cur == "wade" && gaitC[3] >= 0) want[3] = 1;
    else if (cur == "sneak" && gaitC[4] >= 0) want[4] = 1;
    else if (v <= gaitV[0]) want[0] = 1;
    else if (v <= gaitV[1]) {
      const double k = smooth(.25, .85, (v - gaitV[0]) / (gaitV[1] - gaitV[0]));
      want[0] = 1 - k;
      want[1] = k;
    } else {
      const double k = smooth(.15, .85, (v - gaitV[1]) / std::max(.1, gaitV[2] - gaitV[1]));
      want[1] = 1 - k;
      want[2] = k;
    }
  }
  for (int i = 0; i < 5; i++)
    if (want[i] > 0 && gaitC[i] >= 0 && !act(gaitC[i])) {
      Act a{gaitC[i]};
      a.gait = true;
      live.push_back(a);
    }
  const int c0 = g ? -1 : rig.clip(cur);
  double sum = 0, L = 0, lw = 0, fastest = .1;
  for (Act& a : live) {
    a.to = a.clip == c0 ? 1 : 0;
    a.gait = false;
    for (int i = 0; i < 5; i++)
      if (a.clip == gaitC[i]) {
        a.gait = true;
        a.to = want[i];
      }
    a.w = a.to > a.w ? std::min(a.to, a.w + dt * rate) : std::max(a.to, a.w - dt * rate);
    sum += a.w;
    if (a.gait)
      for (int i = 0; i < 5; i++)
        if (a.clip == gaitC[i]) {
          const double d = rig.clips[a.clip].dur;
          L += a.w * gaitV[i] * d;
          lw += a.w;
          fastest = std::max(fastest, a.w > .3 ? 1.75 / d : 0);
        }
  }
  if (lw > 0) {
    const double r = std::min(fastest, v / std::max(.05, L / lw));
    phase = std::fmod(phase + r * (1 - .3 * burden) * dt * (back > 0 ? -1 : 1) + 1, 1);
  }
  for (size_t i = 0; i < live.size();) {
    Act& a = live[i];
    const double d = rig.clips[a.clip].dur;
    if (a.gait) a.t = phase * d;
    else if (glide && a.clip == c0 && cur == "fly") { // the stroke is finished, and then the wings stay spread
      const double flat = .05 * d, to = a.t + dt * a.speed;
      a.t = (a.t <= flat && to >= flat) || to >= d + flat ? flat : std::fmod(to, d);
    } else {
      a.t += dt * a.speed;
      a.t = a.once ? std::min(a.t, d) : std::fmod(a.t, d);
    }
    if (a.w <= 0 && a.to <= 0 && live.size() > 1) live.erase(live.begin() + i);
    else i++;
  }
  auto clear = [&](Pose& p) {
    std::fill(p.t.begin(), p.t.end(), V3(0));
    std::fill(p.q.begin(), p.q.end(), Qt{0, 0, 0, 0});
  };
  clear(P);
  for (const Act& a : live)
    if (a.w > 0 || sum <= 0) sample(a.clip, a.t, sum > 0 ? a.w / sum : 1. / live.size(), P);
  for (size_t i = 0; i < P.q.size(); i++) { P.q[i] = unit(P.q[i]); }
  // arms: what is carried, the shield, a drawn bow, a blow
  double aw = 0;
  for (size_t i = 0; i < arms.size();) {
    Act& a = arms[i];
    const double to = armed ? a.to : 0;
    a.w = to > a.w ? std::min(to, a.w + dt * 7) : std::max(to, a.w - dt * 7);
    a.t = std::fmod(a.t + dt, rig.clips[a.clip].dur);
    if (a.w <= 0 && to <= 0) arms.erase(arms.begin() + i);
    else {
      aw += a.w;
      i++;
    }
  }
  if (aw > 0) {
    clear(X);
    for (const Act& a : arms) sample(a.clip, a.t, a.w / aw, X);
    const Str& cn = arms.empty() ? Str() : rig.clips[arms.back().clip].name;
    const std::vector<float>& m = in(cn, {"h_torch", "h_lamp", "h_tool", "h_item"}) ? right : in(cn, {"h_bow"}) ? left : upper;
    put(P, X, std::min(1., aw), &m, &m == &upper ? (1 - legsW) * (cur == "idle" ? 1 : 0) : 0);
  }
  shieldW = ease(shieldW, shieldOn ? 1 : 0, 9, dt);
  if (shieldW > .01 && cShield >= 0) {
    clear(X);
    sample(cShield, 0, 1, X);
    put(P, X, shieldW, &left, 0);
  }
  const double low = seated ? 0 : 1 - legsW;
  if (drawK >= 0 && cDraw >= 0) {
    clear(X);
    sample(cDraw, drawK * rig.clips[cDraw].dur, 1, X);
    sk.w = std::min(1., sk.w + dt * 9);
    put(P, X, sk.w, &upper, low);
  } else if (sk.on || sk.w > 0) {
    sk.t += dt;
    if (sk.t >= sk.d) sk.on = false;
    sk.w = sk.on ? std::min(1., sk.w + dt * 16) : std::max(0., sk.w - dt * 8);
    if (sk.w > 0 && sk.clip >= 0) {
      clear(X);
      sample(sk.clip, clamp(sk.t / sk.d) * rig.clips[sk.clip].dur, 1, X);
      put(P, X, sk.w, &upper, low);
    }
  }
  // the body answers: leaning into a start, banking in a turn, hips toward where the feet go, a look aside, a shove
  const V3 UP(0, 1, 0), SIDE(1, 0, 0), FWD(0, 0, 1);
  auto pre = [&](int n, Qt q) {
    if (n >= 0) P.q[n] = unit(mul(q, P.q[n]));
  };
  const double tw = twist * legsW;
  hy = ease(hy, clamp(lkY, -1.15, 1.15), 7, dt);
  hp = ease(hp, clamp(lkP, -.5, .5), 7, dt);
  const double h = std::min(dt, .03);
  fvx += (-190 * fx - 15 * fvx) * h;
  fvz += (-190 * fz - 15 * fvz) * h;
  fx += fvx * h;
  fz += fvz * h;
  const double s = std::sin(yaw), c = std::cos(yaw), shF = clamp(fx * s + fz * c, -.6, .6), shS = clamp(fx * c - fz * s, -.6, .6);
  if (kind == "human") {
    if (nHips >= 0) pre(nHips, mul(axis(UP, tw), mul(axis(SIDE, leanV * .5), axis(FWD, -bankV * .6))));
    pre(nSpine, mul(axis(UP, -tw * .5), mul(axis(SIDE, leanV * .5 + shF * .5), axis(FWD, -bankV * .4 - shS * .5))));
    pre(nChest, mul(axis(UP, -tw * .5 + hy * .22), mul(axis(SIDE, shF * .6), axis(FWD, -shS * .6))));
    pre(nHead, mul(axis(UP, hy * .75), axis(SIDE, hp - leanV * .6 + shF * .4)));
  } else if (tuck > .01) {
    for (const char* q : {"legL", "legR"})
      if (const int i = rig.node(q); i >= 0) pre(i, axis(SIDE, tuck * .62));
  } else if (nChest >= 0) {
    const double b = clamp(bankV * 2.4, -.34, .34) * legsW;
    if (nRoot >= 0) pre(nRoot, axis(FWD, -bankV * .5 - shS * .25));
    pre(nChest, mul(axis(UP, b), axis(SIDE, shF * .3)));
    pre(rig.node("neck"), axis(UP, b * .8 + hy * .45));
    pre(nHead, mul(axis(UP, b * .5 + hy * .5), axis(SIDE, hp)));
    pre(rig.node("tail"), axis(UP, -b * 1.2));
  }
  globals();
  feet(dt);
  trail(dt);
  for (size_t j = 0; j < bones.size(); j++) bones[j] = node[rig.joints[j]] * rig.nodes[rig.joints[j]].unrest;
}
/** joints given by the physics, in the world; whatever hangs on them follows */
void Actor::rag(const std::vector<std::pair<int, M4>>& at) {
  limp = true;
  std::vector<char> set(node.size());
  const double s = scale;
  const M4 S = M4::trs({}, {}, {wide * s, tall * s, wide * s});
  for (const auto& [n, m] : at) {
    node[n] = m * S;
    set[n] = 1;
  }
  for (size_t i = 0; i < node.size(); i++)
    if (!set[i]) {
      const RigNode& N = rig.nodes[i];
      node[i] = N.parent < 0 ? S : node[N.parent] * M4::trs(P.t[i], P.q[i], (int)i == nHead ? N.s * headScale : N.s);
    }
  for (size_t j = 0; j < bones.size(); j++) bones[j] = node[rig.joints[j]] * rig.nodes[rig.joints[j]].unrest;
}

static V4 dyeOf(int i) {
  if (i <= 0 || i >= (int)D.dyes.size() || D.dyes[i].hex.empty()) return {1, 1, 1, 0};
  return V4(hexc(D.dyes[i].hex), 1);
}
void Actor::dress(const Outfit& o, int logs, bool skis, int bare) {
  shield = bare ? "" : o.eq[OFF];
  if (wl == logs && ws == skis && wb == bare && worn == o) return;
  worn = o;
  wl = logs;
  ws = skis;
  wb = bare;
  const Hero& H = heroOf(o.ch);
  const Look& L = H.look;
  tall = H.h;
  wide = H.w;
  headScale = {H.head * std::sqrt(H.h / H.w), H.head * std::sqrt(H.w / H.h), H.head * std::sqrt(H.h / H.w)};
  const bool own = !o.ch.empty();
  std::unordered_map<Str, Dye> on;
  auto put = [&](const Str& n, Dye d = {}) {
    if (!n.empty()) on[n] = d;
  };
  auto at = [&](int i, const Str& d) {
    const ItemDef* q = o.eq[i].empty() ? nullptr : D.items.get(o.eq[i]);
    return q && !q->look.empty() ? q->look : d;
  };
  put(L.face);
  put(L.tail);
  if (!L.beard.empty()) put(L.beard);
  else if (!own && o.hair % 2) put("beard");
  const Str hat = bare > 1 ? "" : at(HEAD, L.hat);
  if (!hat.empty()) {
    put(hat, o.dy[W_HEAD]);
    if (L.tail.empty() || o.ch == "halvard") put("hairlow");
  } else put(L.hair);
  put(at(BODY, L.coat), o.dy[W_BODY]);
  put(at(HANDS, L.mitt.empty() ? "mitt_bare" : L.mitt), o.dy[W_HANDS]);
  put(at(FEET, L.boot.empty() ? "boot_leather" : L.boot), o.dy[W_FEET]);
  if (!o.eq[LEGS].empty()) put(at(LEGS, ""), o.dy[W_LEGS]);
  const bool cloak = bare < 2 && !o.eq[CLOAK].empty(), mask = bare < 2 && !o.eq[FACE].empty();
  if (cloak) put(at(CLOAK, ""), o.dy[W_CLOAK]);
  if (mask) {
    put(at(FACE, ""), o.dy[W_FACE]);
    if (in(o.eq[FACE], {"facescarf", "furmask"})) { /* a beard goes inside */
      on.erase("beard");
      on.erase(L.beard);
    }
  }
  if (bare < 2 && !cloak && o.eq[FACE] != "facescarf" &&
      !in(o.eq[BODY], {"bearcloak", "polarcoat", "sealcoat", "downparka", "wolfcoat", "gabardine"}) &&
      (L.scarf || !o.eq[BODY].empty() || o.dy[W_SCARF].any()))
    put("scarf", o.dy[W_SCARF]);
  if (!bare) put("pack", o.dy[W_PACK]);
  for (int i = 1; i <= logs; i++) put("logs" + std::to_string(i));
  const V4 c(hexc(D.colors[o.color % D.colors.size()]), 1);
  static const uint32_t HC[5] = {0x6b4630, 0xc99a55, 0x3a2c26, 0xa34a2a, 0xb9b4ab};
  const V3 hc = own ? (o.hair > 0 && o.hair < (int)D.hairs.size() && !D.hairs[o.hair].hex.empty() ? hexc(D.hairs[o.hair].hex) : hexc(H.hc))
                    : hexc(HC[o.hair / 2 % 5]);
  for (size_t i = 0; i < parts.size(); i++) {
    const Str& n = rig.parts[i].name;
    auto d = on.find(n);
    Wear& w = parts[i];
    w = {};
    w.furry = rig.parts[i].furCount > 0;
    w.on = d != on.end();
    if (!w.on) continue;
    if (starts(n, "hair") || starts(n, "beard") || starts(n, "tail")) {
      w.tint = hc;
      continue;
    }
    w.d1 = dyeOf(d->second.main);
    w.d2 = dyeOf(d->second.trim);
    w.pat = d->second.pat;
    if (!w.d1.w && (n == "coat_anorak" || n == "hat_wool" || n == "scarf"))
      w.d1 = n == "scarf" && o.eq[BODY].empty() ? V4(hexc(0xf1e6d2), 1) : own && n == "scarf" ? V4(hexc(0xb8483c), 1) : c;
  }
}
void Actor::hold(Str id) {
  gearS = untag(id);
  id = gearS.i;
  const ItemDef* d = id.empty() ? nullptr : D.items.get(id);
  if (!d || d->wear >= 0 || d->mul || id == "log" || d->cls == "skis" || A.model(d->icon) < 0) id = "";
  held = id;
}
/** a fist closes on the shaft the same way always; the arms do the rest */
M4 Actor::grab() const {
  const ItemDef& d = ITEM(held);
  const Str& t = d.tool;
  static const Qt R = unit({-.5f, -.5f, .5f, .5f});
  V3 p(0, -.042, .012);
  double s = 1;
  Qt q = [] {
    M4 m;
    m.m[0] = 0;
    m.m[1] = -1;
    m.m[2] = 0;
    m.m[4] = 0;
    m.m[5] = 0;
    m.m[6] = 1;
    m.m[8] = -1;
    m.m[9] = 0;
    m.m[10] = 0;
    return fromM(m);
  }();
  (void)R;
  const bool bow = t == "bow" && held != "sling";
  if (bow || t == "crossbow") {
    M4 m;
    m.m[0] = -1;
    m.m[1] = 0;
    m.m[2] = 0;
    m.m[4] = 0;
    m.m[5] = 0;
    m.m[6] = 1;
    m.m[8] = 0;
    m.m[9] = 1;
    m.m[10] = 0;
    q = fromM(m);
  } else if (t.empty() || held == "snowball") {
    q = {};
    p = {0, -.12, .03};
    s = held == "snowball" ? .5 : .5;
  }
  return world() * node[bow ? nHandL : nHandR] * M4::trs(p, q, V3(s));
}
V3 Actor::tip(double y) const { return held.empty() || nHandR < 0 ? pos : grab().at({0, y, 0}); }
M4 Actor::skin(const char* n) const {
  const int i = rig.node(n);
  return i < 0 ? world() : world() * node[i] * rig.nodes[i].unrest;
}
V3 Actor::at(const char* n) const {
  const int i = rig.node(n);
  return i < 0 ? pos : world().at(place(node[i]));
}
M4 Actor::world() const {
  if (limp) return M4::move({0, -sink, 0});
  const double s = scale * (1 + flash * .04);
  return M4::trs(pos - V3(0, (float)sink, 0), yxz(pitch, yaw, roll), {wide * s, tall * s, wide * s});
}
void Actor::submit(Pools& p) const {
  if (!visible) return;
  if (!wb && worn.pack && nChest >= 0) {
    static const int PK[4] = {A.model("pk_1"), A.model("pk_2"), A.model("pk_3"), A.model("pk_4")};
    const M4 at = skin("pack");
    for (int i = 0; i < worn.pack && i < 4; i++)
      if (PK[i] >= 0) p.once(PK[i], at);
  }
  if (ws) {
    const Stack q = untag(worn.skis);
    const Str base = "sk_" + (q.i.empty() ? Str("skis") : q.i);
    for (int side = 0; side < 2; side++) {
      const double x = side ? -.12 : .12;
      const M4 at = skin(side ? "shinR" : "shinL") * M4::move({x, 0, 0});
      if (const int b = A.model(base); b >= 0) p.once(b, at);
      for (const Str& u : q.u) {
        const Mod& m = D.mods[u];
        const int i = A.model("sk_" + u);
        if (i < 0) continue;
        if (m.slot != "pole") p.once(i, at);
        else if (side ? held.empty() : !wb && !slung(held)) { // a pole in every hand that is free
          const int h = side ? nHandR : nHandL;
          if (h >= 0) {
            const V3 g = world().at(place(node[h]));
            p.once(i, M4::trs(g + V3(0, -.02f, 0), yxz(.32 + .22 * std::sin(slide * 2.4 + (side ? PI : 0)), yaw, 0),
                              V3((float)std::max(.9, tall * scale))));
          }
        }
      }
    }
  }
  if (!held.empty() && nHandR >= 0) { showGear(p, gearS, grab(), 0, 0, "", 0, true); }
  if (!shield.empty()) {
    const int m = A.model(ITEM(shield).icon);
    if (m >= 0 && slung(held) && nChest >= 0) {
      const Model& M = A.models[m];
      const V3 mid = (M.lo + M.hi) * .5f;
      p.once(m, world() * node[nChest] * M4::trs({0, .06, -.40}, mul(axis({0, 1, 0}, PI), axis({0, 0, 1}, .35)), V3(.94)) *
                    M4::move(V3(0) - mid));
    } else if (m >= 0) p.once(m, world() * node[nForeL] * M4::trs({.1, -.12, .02}, axis({0, 1, 0}, 1.25), V3(1)));
  }
}
