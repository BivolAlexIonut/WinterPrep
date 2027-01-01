/** Animals.
 *  Populations: every kind has home ranges placed from the seed, each with a few animals. They come to life only
 *  when someone is near, never more than a handful at once, and a hunted-out range stays quiet until it recovers.
 *  Scent: the wind carries your smell, and you leave a trail that packs follow until it ages or snow covers it.
 *  Movement: heading, turning and pace change gradually, feelers bend the path, and the gait follows real speed. */
#include "sim.h"
static bool raw(const Str& i) { return i == "meat" || i == "fish" || i == "blubber" || i == "bird"; }
static bool loco(const Str& a) {
  for (const char* q : {"idle", "walk", "trot", "run", "look", "sit", "sniff", "eat"})
    if (a == q) return true;
  return false;
}
template <class F> static bool some(const Players& l, F f) {
  for (Player* p : l)
    if (f(*p)) return true;
  return false;
}
static double orv(double v, double e) { return v ? v : e; }

// ---------------------------------------------------------------- populations
bool Wild::suits(const Str& h, double x, double z) const {
  const World& w = *s.world;
  const double y = w.height(x, z), f = w.forest(x, z), cd = w.sea(x, z), on = w.gen == 3 ? w.field(w.openF, x, z) : 99;
  if (h == "water") return on < -3 && w.pool(x, z) < -3;
  if (h == "ice") return cd < -14 && cd > -40 && std::fabs(z) < 300 && w.ice(x, z, 6) > .75;
  if (y < .8 || w.slope(x, z) > .7) return false;
  if (h == "pond") return on > 1 && on < 7 && w.pool(x, z) < 9;
  if (h == "meadow") return w.soil(x, z).meadow > .5;
  if (h == "burnt") return w.soil(x, z).burn > .5;
  if (on < 2) return false;
  return h == "edge"     ? f > .12 && f < .6 && y < 18 && cd > 20
         : h == "forest" ? f > .45 && y < 16
         : h == "deep"   ? f > .62
         : h == "open"   ? f < .3 && cd > 26
         : h == "fell"   ? y > 16
         : h == "plain"  ? dist(x, z, w.plain.x, w.plain.z) < w.plain.r
         : h == "shore"  ? cd > 3 && cd < 16
                         : y < 20 && cd > 18;
}
const Str& Wild::where(const Str& k) const {
  static const Str open = "open";
  for (const Habitat& h : D.habitats)
    if (h.k == k) return h.where;
  return open;
}
double Wild::longed(const Str& k) const {
  const auto i = s.flags.find("met_" + k);
  const double ago = i == s.flags.end() ? 9 : s.t - i->second;
  return .25 + std::min(5., ago * 2.5);
}
/** Birds come to people, not the other way round: a few times an hour a flock that belongs in this kind of land flies in and settles,
 *  or only passes over. They have their own count, so they never stand in the way of other game. */
void Wild::flocks(const Players& on) {
  if (s.clock < wing || s.speed != 1 || (s.w.kind == Sky::Blizzard && s.w.wind > .55)) return;
  Rng& R = s.R;
  wing = s.clock + 6;
  int n = 0;
  for (const auto& [id, m] : s.mobs)
    if (m->d->brain == "bird" && some(on, [&](Player& p) { return dist(p.x, p.z, m->x, m->z) < 70; })) n++;
  if (n > 4) return;
  Player& p = *on[ifloor(R() * on.size())];
  if (s.st.roofAt(p.x, p.z, p.y) && R() < .6) return;
  struct Way {
    Range* r;
    Vec2d at;
    double k;
  };
  std::vector<Way> l;
  for (const Habitat& h : D.habitats) {
    if (MOB(h.k).brain != "bird") continue;
    Range* r = nullptr;
    for (Range& q : ranges)
      if (q.k == h.k && q.n > 0 && q.live.empty() && s.clock > q.wait && s.t >= q.from &&
          (!r || dist(q.x, q.z, p.x, p.z) < dist(r->x, r->z, p.x, p.z)))
        r = &q;
    if (!r || !about(*r)) continue;
    for (int i = 0; i < 14; i++) {
      const double a = R() * 2 * PI, q = std::max(10.2, MOB(h.k).sight * .9) + R() * 4.5, x = p.x + m::sin(a) * q, z = p.z + m::cos(a) * q;
      if (!suits(h.where, x, z) || !free(x, z, .3, MOB(h.k).feet()) || some(on, [&](Player& o) { return dist(o.x, o.z, x, z) < 10; }))
        continue;
      l.push_back({r, {x, z}, longed(h.k)});
      break;
    }
  }
  const bool pass = l.empty() || R() < .22;
  if (pass) { // high over the land it does not matter what lies below
    l.clear();
    for (const char* k : {"raven", "eagle", "crane", "swan", "duck", "raven"})
      for (Range& q : ranges)
        if (q.k == k && q.n > 0 && q.live.empty() && about(q)) {
          l.push_back({&q, {}, longed(k)});
          break;
        }
  }
  if (l.empty()) return;
  double sum = 0;
  for (const Way& q : l) sum += q.k;
  double c = R() * sum;
  const Way* y = &l.back();
  for (const Way& q : l)
    if ((c -= q.k) <= 0) {
      y = &q;
      break;
    }
  const double a = R() * 2 * PI, off = (R() - .5) * 16, far = 44;
  const Vec2d to = pass ? Vec2d{p.x - m::sin(a) * 52 + m::cos(a) * off, p.z - m::cos(a) * 52 - m::sin(a) * off} : y->at;
  const int pack = s.next;
  const MobDef& d = MOB(y->r->k);
  for (int i = 0; i < std::min(y->r->n, 6); i++) {
    const double b = i * 2.4, e = i ? .8 + i * (d.r + .35) : 0;
    Mob& m = s.spawn(y->r->k, clamp(p.x + m::sin(a) * far + m::sin(b) * e * 1.6, -364, 364),
                     clamp(p.z + m::cos(a) * far + m::cos(b) * e * 1.6, -364, 364));
    m.pack = d.herd ? pack : 0;
    m.range = y->r->id;
    m.st = m.an = "fly";
    m.inbound = pass ? 2 : 1;
    m.alt = 8 + R() * 2;
    m.tx = to.x + m::sin(b) * e;
    m.tz = to.z + m::cos(b) * e;
    m.r = m::atan2(m.tx - m.x, m.tz - m.z);
    m.v = d.run * .7;
    m.tm = 40;
    y->r->live.push_back(m.id);
  }
  s.fx("flap", p.x + m::sin(a) * 26, p.z + m::cos(a) * 26);
  wing = s.clock + (58 + R() * 75) / s.D->wild;
}
/** in over the trees, down in a long glide, a few steps and then food */
void Wild::arrive(Mob& m, double dt, Player& near) {
  const MobDef& d = *m.d;
  const double l = dist(m.tx, m.tz, m.x, m.z), me = dist(near.x, near.z, m.x, m.z);
  const bool pass = m.inbound == 2;
  m.r = turn(m.r, m::atan2(m.tx - m.x, m.tz - m.z), (l < 6 ? 5 : 2.2) * dt);
  const double high = pass ? 8.5 + m::sin(s.clock * .5 + m.id) * .8 : clamp((l - .8) * .36, 0, 9),
               want = d.run * (pass ? .75 : clamp(.28 + l * .05, .28, .72));
  m.v += clamp(want - m.v, -6 * dt, 4 * dt);
  m.alt += clamp(high - m.alt, -3.6 * dt, 3.2 * dt);
  m.x += m::sin(m.r) * m.v * dt;
  m.z += m::cos(m.r) * m.v * dt;
  m.an = "fly";
  if (!pass && me < 6.5 && m.alt < 5) { // somebody came too close to where it meant to settle
    m.inbound = 0;
    return flush(m, near);
  }
  if (m.tm < 0 || (pass && l < 5)) {
    s.mobs.erase(m.id);
    return;
  }
  if (pass || l > 1.1 || m.alt > .35) return;
  if (!free(m.x, m.z, d.r, d.feet())) {
    m.inbound = 0;
    return flush(m, near);
  }
  m.inbound = 0;
  m.alt = 0;
  m.v = .4;
  m.st = "idle";
  m.an = "idle";
  m.tm = 1 + s.R() * 2;
  m.hx = m.x;
  m.hz = m.z;
}
void Wild::settle() {
  const World& w = *s.world;
  Rng R(w.seed ^ 0x3a7f);
  const Vec2d S = w.start;
  const Round P = w.plain;
  int id = 1;
  ranges.clear();
  auto good = [&](const Str& h, double x, double z) {
    if (std::fabs(x) > 345 || std::fabs(z) > 345) return false;
    if (h != "water" && h != "ice")
      for (const Poi& p : w.pois)
        if (p.flat && dist(p.x, p.z, x, z) < p.flat + 12) return false;
    return suits(h, x, z);
  };
  auto put = [&](const Str& k, double x, double z, double r, int n, double from, const Str& hours) {
    Range q;
    q.id = id++;
    q.k = k;
    q.x = x;
    q.z = z;
    q.r = r;
    q.n = q.max = n;
    q.from = from;
    q.hours = hours;
    ranges.push_back(q);
  };
  for (const Habitat& h : D.habitats)
    for (int i = 0; i < h.count; i++)
      for (int q = 0, m = h.where == "grave"                                                                     ? 0
                          : h.where == "ice" || h.where == "shore" || h.where == "fell"                          ? 900
                          : h.where == "water" || h.where == "pond" || h.where == "burnt" || h.where == "meadow" ? (w.gen == 3 ? 9000 : 0)
                                                                                                                 : 260;
           q < m; q++) {
        const double x = -330 + R() * 660, z = -330 + R() * 660;
        const bool wild = MOB(h.k).dmg > 0;
        if (!good(h.where, x, z) || dist(x, z, S.x, S.z) < (wild ? 85 : 34)) continue;
        if (q < 160 || (m > 1000 && q < 6000)) {
          bool no = false;
          for (const Range& o : ranges)
            if (dist(o.x, o.z, x, z) < (o.k == h.k ? 70 : 20)) {
              no = true;
              break;
            }
          if (no) continue;
        }
        put(h.k, x, z, h.r, h.n, h.from, h.hours);
        break;
      }
  for (const Habitat& h : D.habitats)
    if (h.where == "grave")
      for (const char* g : {"mound", "church", "circle", "rune3"}) {
        const Poi& p = w.poi(g);
        const double a = R() * 6.283;
        put(h.k, p.x + m::sin(a) * (p.flat + 9), p.z + m::cos(a) * (p.flat + 9), h.r, h.n, h.from, h.hours);
      }
  put("reindeer", P.x + 45, P.z + 10, 16, 5, 0, "any");
  put("reindeer", P.x - 40, P.z + 30, 16, 5, 0, "any");
  put("reindeer", P.x + 5, P.z - 48, 16, 5, 0, "any");
}
void Wild::second(const Players& on) {
  const double c = s.clock;
  Rng& R = s.R;
  for (Range& r : ranges)
    if (!r.live.empty()) {
      r.live.erase(std::remove_if(r.live.begin(), r.live.end(), [&](int id) { return !s.mob(id); }), r.live.end());
      if (r.live.empty()) r.wait = c + 45 + R() * 70;
    }
  int near = 0;
  bool wolves = false, troll = false;
  for (const auto& [id, m] : s.mobs) {
    if (!m->keep && !m->d->brain.empty() && some(on, [&](Player& p) { return dist(p.x, p.z, m->x, m->z) < 30; }))
      s.flags["met_" + m->k] = s.t;
    if (!m->keep && !m->d->brain.empty() && m->k != "dog" && m->k != "cat" && m->d->brain != "bird" &&
        some(on, [&](Player& p) { return dist(p.x, p.z, m->x, m->z) < 95; }))
      near++;
    if (m->k == "wolf") wolves = true;
    if (m->k == "troll") troll = true;
  }
  if (c > quiet && near < 13 && s.speed == 1) {
    std::vector<Range*> l;
    for (Range& r : ranges)
      if (r.n > 0 && r.live.empty() && c > r.wait && s.t >= r.from && r.k != "wolf" && about(r) &&
          some(on, [&](Player& p) { return dist(p.x, p.z, r.x, r.z) < 104; }) &&
          !some(on, [&](Player& p) { return dist(p.x, p.z, r.x, r.z) < 24; }))
        l.push_back(&r);
    double sum = 0;
    for (Range* q : l) sum += longed(q->k);
    double c0 = R() * sum;
    Range* pick = l.empty() ? nullptr : l.back();
    for (Range* q : l)
      if ((c0 -= longed(q->k)) <= 0) {
        pick = q;
        break;
      }
    if (pick && wake(*pick, on)) quiet = c + (7 + R() * 15) / s.D->wild;
  }
  // herds move: after a long quiet spell one of the shyer ranges drifts to where people are
  int close = 0;
  for (const auto& [id, m] : s.mobs)
    if (!m->keep && !m->d->brain.empty() && m->k != "dog" && m->k != "cat" && m->d->brain != "bird" &&
        some(on, [&](Player& p) { return dist(p.x, p.z, m->x, m->z) < 34; }))
      close++;
  if (close || s.court.busy()) lull = c;
  else if (c - lull > 42 / s.D->wild && near < 15 && s.speed == 1) {
    Player& p = *on[ifloor(R() * on.size())];
    lull = c - 30 / s.D->wild;
    for (int i = 0; i < 24; i++) {
      const double a = R() * 6.283, q = 31 + R() * 13, x = p.x + m::sin(a) * q, z = p.z + m::cos(a) * q;
      if (std::fabs(x) > 345 || std::fabs(z) > 345 || some(on, [&](Player& k) { return dist(k.x, k.z, x, z) < 30; })) continue;
      // whoever belongs in this kind of land may turn up, first of all what nobody has met yet. What bites does so more seldom
      std::vector<std::pair<Range*, double>> l;
      double sum = 0;
      std::map<Str, bool> fit;
      for (Range& r : ranges) {
        const MobDef& d = MOB(r.k);
        if (r.n <= 0 || !r.live.empty() || c < r.wait || s.t < r.from || r.k == "wolf" || d.brain == "bird" || !about(r) ||
            some(on, [&](Player& q) { return dist(q.x, q.z, r.x, r.z) < 45; }))
          continue;
        const auto [k, fresh] = fit.try_emplace(r.k);
        if (fresh) k->second = suits(where(r.k), x, z) && free(x, z, d.r + .2, d.feet());
        if (!k->second) continue;
        const double w = longed(r.k) / (1 + dist(r.x, r.z, p.x, p.z) / 160) * (d.dmg >= 12 ? .16 : d.dmg > 0 ? .3 : 1);
        l.push_back({&r, w});
        sum += w;
      }
      if (l.empty()) continue;
      double c0 = R() * sum;
      Range* r = l.back().first;
      for (const auto& [u, w] : l)
        if ((c0 -= w) <= 0) {
          r = u;
          break;
        }
      const double ox = r->x, oz = r->z;
      r->x = x;
      r->z = z;
      if (wake(*r, on, MOB(r->k).dmg > 0 ? nullptr : &p, true)) {
        lull = c;
        quiet = std::max(quiet, c + 8);
      } else {
        r->x = ox;
        r->z = oz;
      }
      break;
    }
  }
  flocks(on);
  const double day = s.t;
  if (isNight(day) && day > s.D->wolfFrom && ifloor(day) != JUL && s.speed == 1 && !wolves && !troll && !s.court.busy() &&
      day > s.flags["wolf"] && R() < (.014 + std::min(.022, day * .0018)) * s.D->wolfKeen) {
    Players prey;
    for (Player* p : on)
      if (!s.kin(*p)) prey.push_back(p);
    if (!prey.empty()) hunt(*prey[ifloor(R() * prey.size())], on);
  }
  if (dayLight(s.t) > .4)
    for (auto& [id, m] : s.mobs)
      if (m->k == "gjenganger" && m->st != "dead" && !m->keep) {
        s.fx("vanish", m->x, m->z, J::obj({{"id", 0}, {"k", m->k}}));
        m->st = "dead";
        m->tm = 0;
        m->an = "die";
      }
  for (auto i = packs.begin(); i != packs.end();)
    if (crew(i->first).empty()) i = packs.erase(i);
    else ++i;
}
bool Wild::about(const Range& r) const {
  const double l = dayLight(s.t);
  if (MOB(r.k).sea && s.world->ice(r.x, r.z, s.t) < .55) return false;
  if (s.w.kind == Sky::Blizzard && s.w.wind > .7) return false;
  // in the dark time noon is no more than a dusk, and for what lives by day that has to do
  const double noon = dayLight(std::floor(s.t) + .5), up = std::min(.25, noon * .3);
  return r.hours == "any" || (r.hours == "day" ? l > up : r.hours == "dusk" ? l < .75 : l < .3);
}
/** `past` is someone the animals happen to walk by, not knowing it */
bool Wild::wake(Range& r, const Players& on, const Player* past, bool here) {
  Rng& R = s.R;
  const MobDef& d = MOB(r.k);
  bool ok = false;
  Vec2d o;
  for (int i = 0; i < 14 && !ok; i++) {
    const double a = R() * 6.283, q = std::sqrt(R()) * (here ? 3. : r.r), x = r.x + m::sin(a) * q, z = r.z + m::cos(a) * q;
    if (!some(on, [&](Player& p) { return dist(p.x, p.z, x, z) < (here ? 27 : 36); }) && free(x, z, d.r + .2, d.feet())) {
      o = {x, z};
      ok = true;
    }
  }
  if (!ok) return false;
  const int id = d.herd || r.k == "polarbear" ? s.next : 0;
  for (int i = 0; i < r.n; i++) {
    const double a = i * 2.4, q = i ? 1.8 + i * (d.r + .5) : 0, x = o.x + m::sin(a) * q, z = o.z + m::cos(a) * q;
    if (i && !free(x, z, d.r, d.feet())) continue;
    Mob& m = s.spawn(r.k, x, z);
    m.pack = id;
    m.hx = o.x;
    m.hz = o.z;
    m.range = r.id;
    r.live.push_back(m.id);
    if (d.brain == "seal") {
      m.hx = x;
      m.hz = z;
      if (d.sea) {
        Struct h;
        h.die = s.t + .7;
        h.n = 2;
        s.addStruct("icehole", x + 1.1, z + .4, 0, h);
      }
    }
  }
  if (past) {
    const double a = m::atan2(past->x - o.x, past->z - o.z), side = R() < .5 ? 1 : -1, l = dist(past->x, past->z, o.x, o.z) + 9,
                 off = d.sight * .8 + 5;
    const double tx = o.x + m::sin(a) * l + m::cos(a) * off * side, tz = o.z + m::cos(a) * l - m::sin(a) * off * side;
    for (int q : r.live)
      if (Mob* m = s.mob(q)) {
        m->st = "roam";
        m->tx = tx + (m->x - o.x);
        m->tz = tz + (m->z - o.z);
        m->tm = 40;
      }
  }
  if (d.brain != "bird" && !d.sea && !d.swims && r.k != "frostspider" &&
      r.k != "gjenganger") { // where they came from is written in the snow
    const Player* p = nullptr;
    double bd = 1e9;
    for (const Player* q : on)
      if (const double e = dist(q->x, q->z, o.x, o.z); e < bd) {
        bd = e;
        p = q;
      }
    J l = J::arr();
    const double a0 = p ? m::atan2(p->x - o.x, p->z - o.z) + (R() < .5 ? .5 : -.5) : R() * 6.283;
    double x = o.x, z = o.z, a = a0;
    for (int i = 0; i < 26; i++) {
      l.push(J::arr({r1(x), r1(z)}));
      a += (R() - .5) * .5 + wrapPi(a0 - a) * .12;
      const double nx = x + m::sin(a) * 2.6, nz = z + m::cos(a) * 2.6;
      if (!free(nx, nz, .2)) {
        a += 1.2;
        continue;
      }
      x = nx;
      z = nz;
    }
    s.send(J::obj({{"m", "spoor"}, {"k", r.k}, {"n", std::min(3, r.n)}, {"p", l}}));
  }
  if (r.k == "polarbear") {
    Pack& p = pack(id, "polarbear");
    p.st = "roam";
    p.hx = r.x;
    p.hz = r.z;
    p.range = r.id;
  }
  return true;
}
/** a wolf pack has caught someone's scent on the wind and comes up it */
void Wild::hunt(Player& p, const Players& on) {
  Range* r = nullptr;
  for (Range& q : ranges)
    if (q.k == "wolf" && q.n > 1 && (!r || dist(q.x, q.z, p.x, p.z) < dist(r->x, r->z, p.x, p.z))) r = &q;
  if (!r) return;
  Vec2d o;
  bool ok = false;
  for (int i = 0; i < 16 && !ok; i++) {
    const double a = s.w.windDir + (s.R() - .5) * (1 + i * .3), q = 56 + s.R() * 14, x = p.x + m::sin(a) * q, z = p.z + m::cos(a) * q;
    if (free(x, z, .6) && !some(on, [&](Player& k) { return dist(k.x, k.z, x, z) < 50; })) {
      o = {x, z};
      ok = true;
    }
  }
  if (!ok) return;
  const int n = std::min(r->n + 1, 2 + (s.t > 2 ? 1 : 0) + ifloor(s.t / 5) + (on.size() > 1 ? 1 : 0)), id = s.next;
  for (int i = 0; i < n; i++) {
    Mob& m = s.spawn("wolf", o.x + m::sin(i * 2) * i * .9, o.z + m::cos(i * 2) * i * .9);
    m.pack = id;
    m.tgt = p.id;
    m.st = i ? "pack" : "howl";
    m.tm = 2.4;
    m.range = r->id;
    r->live.push_back(m.id);
  }
  Pack& q = pack(id, "wolf");
  q.st = "track";
  q.tgt = p.id;
  q.n0 = n;
  q.hx = r->x;
  q.hz = r->z;
  q.range = r->id;
  s.flags["wolf"] = s.t + .34;
  s.fx("howl", o.x, o.z);
  s.toast("Wolves, downwind. They have your scent", p.id, "warn");
}
void Wild::newDay() {
  for (Range& r : ranges)
    if (r.n < r.max && s.R() < (r.max > 2 ? .9 : .65)) r.n++;
}
void Wild::died(Mob& m) {
  for (Range& r : ranges)
    if (r.id == m.range) {
      r.n = std::max(0, r.n - 1);
      return;
    }
}

// ---------------------------------------------------------------- senses
double Wild::scent(const Player& p) {
  double k = 1;
  for (const Stack& q : p.inv)
    if (q && raw(q.i)) {
      k += .4;
      break;
    }
  if (p.hp < 55) k += .35;
  if (p.balm > s.clock) k *= .35;
  const Room* r = s.st.roomAt(p.x, p.z, p.y);
  if (r && r->closed) k *= .35;
  return k * std::max(.25, 1 + s.fxOf(p, Fx::scent)) * (s.camp.boon[0] ? .8 : 1);
}
/** 0 nothing .. 1 right here; the wind decides most of it */
double Wild::smells(const Mob& m, double x, double z, double k) const {
  const Weather& w = s.w;
  const double vx = m.x - x, vz = m.z - z;
  double d = m::hypot(vx, vz);
  if (!d) d = 1e-3;
  const double c = (vx * m::sin(w.windDir) + vz * m::cos(w.windDir)) / d,
               R = m.d->nose * k * (.2 + .8 * std::max(0., c)) * (.6 + .8 * w.wind) * (1 - w.snow * .45);
  return d < R ? 1 - d / R : 0;
}
void Wild::trail() {
  const double c = s.clock;
  for (const auto& [id, p] : s.players) {
    if (!p->on || p->dead) continue;
    auto& l = trails[id];
    if (l.empty() || dist(l.back().x, l.back().z, p->x, p->z) > 3.2) l.push_back({p->x, p->z, c});
    const double age = 210 * (1 - s.w.snow * .75) * (p->balm > c ? .3 : 1);
    size_t k = 0;
    while (k < l.size() && (c - l[k].t > age || l.size() - k > 160)) k++;
    if (k) l.erase(l.begin(), l.begin() + k);
  }
}
/** raw meat on the ground and open drying racks */
void Wild::larder() {
  foods.clear();
  for (const auto& [id, g] : s.st.items)
    if (raw(g.i) && !g.high) foods.push_back({g.x, g.z, id});
  for (const auto& [id, q] : s.st.structs)
    if (q->t == "dryingrack" && !q->h.empty() && !q->has("smoker")) foods.push_back({q->x, q->z, -id});
}
const Wild::Food* Wild::sniffFood(const Mob& m) const {
  const Food* b = nullptr;
  double bs = .02;
  for (const Food& f : foods) {
    const double k = smells(m, f.x, f.z, .75);
    if (k > bs && !feared(f.x, f.z)) {
      const Room* r = s.st.roomAt(f.x, f.z);
      if (r && r->closed) continue;
      bs = k;
      b = &f;
    }
  }
  return b;
}
/** take one bite; false when nothing is left */
bool Wild::bite(int id) {
  if (id > 0) {
    auto i = s.st.items.find(id);
    if (i == s.st.items.end()) return false;
    Ground& g = i->second;
    s.fx("eat", g.x, g.z);
    if (--g.n <= 0) {
      s.st.items.erase(i);
      s.emit(J::obj({{"m", "ix"}, {"id", id}}));
    } else s.emit(J::obj({{"m", "it"}, {"g", g.json()}}));
    return true;
  }
  Struct* q = s.st.get(-id);
  if (!q || q->h.empty()) return false;
  q->h.erase(q->h.begin());
  s.fx("eat", q->x, q->z);
  s.upd(*q);
  for (Player* p : s.online())
    if (dist(p->x, p->z, q->x, q->z) < 70) s.toast("Something is stealing from your drying rack", p->id, "warn");
  return true;
}
/** how much this animal has noticed someone: sight, noise and wind together */
double Wild::notice(Mob& m, const Player& p, double dt) {
  const double l = dist(p.x, p.z, m.x, m.z), a = std::fabs(wrapPi(m::atan2(p.x - m.x, p.z - m.z) - m.r)),
               see = m.d->sight * s.noise(p) * (1 - std::min(.8, s.worn(p, &Gear::sneak))) * (s.fierce_(p) ? .67 : 1) * (a < 2.1 ? 1 : .5);
  double k = 0;
  if (l < see) k += .5 + 1.3 * (1 - l / see);
  const double n = smells(m, p.x, p.z, scent(p) * .8);
  if (n > 0) k += .25 + n * 1.4;
  m.aw = clamp(m.aw + (k > 0 ? k : -.22) * dt * 1.3, 0, 1.2);
  if (l < 2.8) m.aw = 1.2;
  return l;
}
bool Wild::feared(double x, double z) const {
  bool r = false;
  s.st.structsNear(x, z, 9, [&](const Struct& q) {
    if (q.lit && (q.t == "varde" || q.t == "flarefire" || (q.d->hasFire && dist(q.x, q.z, x, z) < q.d->fire.r + .8))) {
      if (q.d->as == "hearth" || q.d->as == "stove" || q.d->as == "kakkel" || q.d->as == "saunastove")
        if (const Room* in = s.st.roomAt(q.x, q.z, q.y); in && in->closed) return; /* nobody outside sees it */
      r = true;
    }
  });
  return r;
}

// ---------------------------------------------------------------- movement
bool Wild::free(double x, double z, double r, int feet) const {
  const World& w = *s.world;
  const bool sea = feet == 1;
  if (feet > 1) {
    if (w.open(x, z)) return true;
    if (feet == 3) return false;
  }
  if (w.isWater(x, z)) {
    if (w.ice(x, z, s.t) < (sea ? .3 : .72)) return false;
  } else if (sea && w.height(x, z) > 1.2) return false;
  if (std::fabs(x) >= 366 || std::fabs(z) >= 366) return false;
  const Vec2d q = s.st.collide(x, z, r, true, s.st.ground(x, z));
  return dist(q.x, q.z, x, z) < .05;
}
/** head for a point: smooth turning and pace, feelers round obstacles */
void Wild::drive(Mob& m, double tx, double tz, double sp, double dt, bool arrive) {
  const MobDef& d = *m.d;
  const bool big = m.k == "troll";
  if (m.chill > 0 && d.mood != "boss") sp *= .6;
  if (d.mood != "boss") {
    sp *= vigour(m);
    if (!big && d.r > .28 && !m.alt) {
      const double sn = s.st.drift(m.x, m.z);
      if (sn > .1) {
        sp *= std::max(.58, 1 / (1 + std::max(0., sn - d.r * .5) * 1.1));
        if (d.r > .52 && m.v > .3) s.st.snow.tread(s.st, m.x, m.z, d.r * .75, clamp(m.v * dt * .5, 0, .5), .12);
      }
    }
  }
  const double l = dist(tx, tz, m.x, m.z);
  double a = m::atan2(tx - m.x, tz - m.z);
  if (arrive && l < 1.8) sp *= clamp(l / 1.8, .25, 1);
  m.probe -= dt;
  if (m.probe <= 0) {
    m.probe = .12 + (m.id % 5) * .012;
    const double look = .75 + m.v * .34;
    if (!m.side) m.side = m.id % 2 ? 1 : -1;
    const double side = m.side;
    double pick = 2.6 * side;
    for (double k : {0., .42, -.42, .85, -.85, 1.35, -1.35, 2., -2.}) {
      const double o = k * side, b = a + o, sn = m::sin(b), cs = m::cos(b);
      if (free(m.x + sn * look * .55, m.z + cs * look * .55, d.r, d.feet()) &&
          (l < look || free(m.x + sn * look, m.z + cs * look, d.r * .9, d.feet()))) {
        pick = o;
        break;
      }
    }
    m.bend = pick;
    if (std::fabs(pick) > .1) m.side = m::sign(pick);
  }
  if (m.stuck > 0) {
    m.stuck -= dt;
    a += orv(m.side, 1) * 1.7;
  } else a += m.bend;
  const double err = wrapPi(a - m.r), rate = big ? 1.7 : m.v > 4.2 ? 3.3 : 5.2, want = clamp(err * 5, -rate, rate);
  m.w += clamp(want - m.w, -rate * 7 * dt, rate * 7 * dt);
  m.r += m.w * dt;
  const double goal = sp * (1 - .72 * clamp((std::fabs(err) - .25) / 1.5));
  m.v += clamp(goal - m.v, -15 * dt, (big ? 4 : 8.5) * dt);
  const double st = m.v * dt, ox = m.x, oz = m.z, sn = m::sin(m.r), cs = m::cos(m.r), nx = m.x + sn * st, nz = m.z + cs * st;
  if (d.feet() > 1 && s.world->open(nx, nz)) {
    m.x = nx;
    m.z = nz;
  } else if (d.water || (s.world->isWater(nx, nz) && s.world->ice(nx, nz, s.t) < (d.sea ? .2 : .66))) {
    m.stuck = .7;
    m.v *= .4;
  } else {
    const Pos q = s.st.moveMob(m.x, m.z, sn * st, cs * st, d.r);
    m.x = q.x;
    m.z = q.z;
  }
  if (st > .02 && dist(ox, oz, m.x, m.z) < st * .35 && !(m.stuck > 0)) {
    m.stuck = .45 + s.R() * .35;
    m.side = -orv(m.side, 1);
    m.v *= .5;
    m.hits += 1;
  } else if (st > .02) m.hits = std::max(0., m.hits - dt * .8);
  gait(m);
}
/** change clip, but let each one play for a moment first */
void Wild::clip(Mob& m, const char* an) {
  if (m.an == an) return;
  const double c = s.clock;
  if (loco(m.an) && loco(an) && c - m.since < .34) return;
  m.an = an;
  m.since = c;
}
/** the clip that matches the real speed, with a margin so it never flickers */
void Wild::gait(Mob& m) {
  const MobDef& d = *m.d;
  const double v = m.v, t = orv(d.trot, (d.walk + d.run) / 2), A = (d.walk + t) / 2, B = (t + d.run * .8) / 2;
  auto k = [](bool on) { return on ? .88 : 1.1; };
  if (m.k == "troll") return clip(m, v > .25 ? "walk" : "idle");
  if (m.wound > .12 && v > .18 && v < B && m.hp < d.hp * .62) return clip(m, "limp");
  clip(m, v < .18 ? "idle" : v < A * k(m.an == "trot" || m.an == "run") ? "walk" : v < B * k(m.an == "run") ? "trot" : "run");
}
void Wild::hold(Mob& m, double dt, const char* an) { settleDown(m, dt, an, false, 0, 0); }
void Wild::hold(Mob& m, double dt, const char* an, double fx, double fz) { settleDown(m, dt, an, true, fx, fz); }
/** come to rest, optionally turning to face a point */
void Wild::settleDown(Mob& m, double dt, const char* an, bool face, double fx, double fz) {
  m.v = std::max(0., m.v - 9 * dt);
  if (m.v > .5) {
    const double st = m.v * dt;
    const Pos q = s.st.moveMob(m.x, m.z, m::sin(m.r) * st, m::cos(m.r) * st, m.d->r);
    m.x = q.x;
    m.z = q.z;
    gait(m);
    return;
  }
  double w = 0;
  if (face) {
    const double e = wrapPi(m::atan2(fx - m.x, fz - m.z) - m.r);
    if (std::fabs(e) > (std::fabs(m.w) > .1 ? .08 : .4)) w = clamp(e * 4, -3, 3);
  }
  m.w += clamp(w - m.w, -14 * dt, 14 * dt);
  m.r += m.w * dt;
  clip(m, std::fabs(m.w) > .9 ? "walk" : an);
}
void Wild::away(Mob& m, double x, double z, double sp, double dt) {
  const double a = m::atan2(m.x - x, m.z - z) + m::sin(s.clock * .7 + m.id * 1.7) * .35;
  drive(m, m.x + m::sin(a) * 12, m.z + m::cos(a) * 12, sp, dt, false);
}
void Wild::wander(Mob& m, double dt, double r) {
  if (m.tm < 0) {
    if (m.st == "walk" || s.R() < .5) {
      m.st = s.R() < .6 ? "eat" : "idle";
      m.tm = 3 + s.R() * 7;
    } else {
      m.st = "walk";
      const double a = s.R() * 6.3, q = 2 + s.R() * r;
      m.tx = m.hx + m::sin(a) * q;
      m.tz = m.hz + m::cos(a) * q;
      m.tm = 9;
    }
  }
  if (m.st == "walk") {
    drive(m, m.tx, m.tz, m.d->walk, dt);
    if (dist(m.x, m.z, m.tx, m.tz) < .9) m.tm = -1;
  } else hold(m, dt, m.st == "eat" ? "eat" : "idle");
}

// ---------------------------------------------------------------- one step for one creature. It may be gone afterwards
void Wild::step(Mob& m, double dt) {
  const MobDef& d = *m.d;
  if (m.st == "dead") {
    if (m.tm < 0) s.mobs.erase(m.id);
    return;
  }
  if (ooze(m, dt)) return;
  if (m.bleed > 0) {
    m.bleed -= dt;
    m.hp -= m.bleedD * dt;
    if (m.bleed <= 0) m.bleedD = 2.2;
    if (s.tick % 8 == 0) s.fx("blood", m.x, m.z);
    if (m.hp <= 0) {
      m.hp = .5;
      s.hurtMob(m, 1, s.player(m.tgt));
      if (m.st == "dead") return;
    }
  }
  if (m.chill > 0) m.chill -= dt;
  if (m.sear > 0) {
    m.sear -= dt;
    m.hp -= m.searD * dt;
    if (s.tick % 4 == 0) s.fx("searing", m.x, m.z, J::obj({{"id", m.id}}));
    if (m.hp <= 0) {
      m.hp = .5;
      s.hurtMob(m, 1, s.player(m.tgt));
      if (m.st == "dead") return;
    }
  }
  if (d.mood == "boss") return s.court.mind(m, dt);
  if (d.brain == "dog") return dog(m, dt);
  Player* pl = s.target(m, m.wound > 0 || m.quarry ? 190 : 95);
  if (!pl) {
    if (!m.keep) s.mobs.erase(m.id);
    return;
  }
  if (m.st == "sleep") {
    m.an = "sleep";
    m.v = 0;
    if (dist(pl->x, pl->z, m.x, m.z) < (pl->f & 1 ? 9 : 4.5) || smells(m, pl->x, pl->z, .12) > .3) {
      m.st = "warn";
      m.tm = 1.3;
      m.tgt = pl->id;
      s.fx("roar", m.x, m.z, J::obj({{"k", m.k}}));
    }
    return;
  }
  if (faint(m, dt)) return;
  if (m.st == "come" || m.st == "leave") { // sent for by a smell, not by you
    const bool pk = d.brain == "pack" || d.brain == "hunter";
    auto P = packs.find(m.pack);
    if (pk && P != packs.end() && P->second.st != "come") m.st = "pack";
    else if (m.st == "leave" ? !pk && depart(m, dt, *pl) : seek(m, dt, *pl)) return;
    else if (pk && P != packs.end()) {
      if (m.st == "leave") quit(P->second);
      else {
        P->second.st = "harass";
        P->second.t = 0;
        P->second.atk = s.clock + 1;
        P->second.tgt = pl->id;
      }
      m.st = "pack";
    }
    if (!s.mob(m.id)) return;
  }
  if ((m.k == "elkhound" || m.k == "forestcat") && dist(pl->x, pl->z, m.x, m.z) < 15) {
    const Str h = pl->inv[pl->h] ? pl->inv[pl->h].i : Str();
    const bool food = m.k == "forestcat" ? h == "fish" || h == "cfish"
                                         : !h.empty() && (h == "meat" || h == "fish" || h == "bone" || h == "dfish" || h == "dmeat" ||
                                                          h == "bird" || h == "cmeat" || h == "cfish");
    if (m.tm > 0 && m.n > 0 && m.st == "idle") return hold(m, dt, "sit", pl->x, pl->z);
    if (food && !(pl->f & F_RUN)) {
      m.st = "idle";
      m.aw = 0;
      const double e = dist(pl->x, pl->z, m.x, m.z);
      if (e > 3.2) return drive(m, pl->x, pl->z, d.walk, dt);
      return hold(m, dt, "look", pl->x, pl->z);
    }
  }
  if (d.brain == "troll") return troll(m, dt);
  if (d.brain == "pack" || d.brain == "hunter") return member(m, dt);
  if (d.brain == "guard" || d.brain == "raider" || d.brain == "shy") return guard(m, dt, *pl);
  prey(m, dt, *pl);
}
void Wild::tick(double dt) {
  trail();
  foodT -= dt;
  if (foodT < 0) {
    foodT = 1.1;
    larder();
  }
  for (auto& [id, p] : packs) think(p, dt);
}

// ---- prey, birds and seals
void Wild::flush(Mob& m, const Player& p) {
  const MobDef& d = *m.d;
  const bool bird = d.brain == "bird";
  m.st = bird ? "fly" : "flee";
  m.inbound = 0;
  m.tm = bird ? 5 + s.R() : 4 + s.R() * 3;
  m.tgt = p.id;
  m.aw = 1.2;
  if (bird) s.fx("flap", m.x, m.z);
  if (d.herd)
    for (auto& [id, q] : s.mobs)
      if (q.get() != &m && q->pack == m.pack && q->k == m.k && calm(*q) && dist(q->x, q->z, m.x, m.z) < 26) {
        q->st = m.st;
        q->tm = m.tm + s.R();
        q->tgt = m.tgt;
        q->aw = 1.2;
      }
}
void Wild::prey(Mob& m, double dt, Player& p) {
  const MobDef& d = *m.d;
  Player* q = s.player(m.tgt);
  if (!q) q = &p;
  if (m.st == "fly" && m.inbound) return arrive(m, dt, p);
  if (m.st == "fly") {
    const double a = m::atan2(m.x - q->x, m.z - q->z) + m::sin(m.id) * .6;
    m.r = turn(m.r, a, 3 * dt);
    m.v = lrp(orv(m.v, 2), d.run, dt * 2);
    m.alt = std::min(14., m.alt + dt * 3.4);
    m.x += m::sin(m.r) * m.v * dt;
    m.z += m::cos(m.r) * m.v * dt;
    m.an = "fly";
    if (m.tm < 0) s.mobs.erase(m.id);
    return;
  }
  if (m.st == "flee") {
    if (d.brain == "seal") {
      drive(m, m.hx + 1.1, m.hz + .4, d.run, dt, false);
      if (dist(m.x, m.z, m.hx + 1.1, m.hz + .4) < .7 || m.tm < -4) {
        s.fx("splash", m.x, m.z, J::obj({{"k2", "seal"}}));
        s.mobs.erase(m.id);
      }
      return;
    }
    away(m, q->x, q->z, d.run, dt);
    if (m.tm < 0) {
      if (dist(q->x, q->z, m.x, m.z) < d.sight * 2.1) m.tm = 1.4;
      else {
        m.st = "idle";
        m.tm = 2 + s.R() * 2;
        m.aw = .3;
        if (d.herd) {
          m.hx = lrp(m.x, m.hx, .5);
          m.hz = lrp(m.z, m.hz, .5);
        } else {
          m.hx = m.x;
          m.hz = m.z;
        }
      }
    }
    return;
  }
  if (m.st == "roam") {
    const double l = notice(m, p, dt);
    if (m.aw >= 1 || l < d.sight * .5) return flush(m, p);
    if (m.aw > .5) return hold(m, dt, "look", p.x, p.z);
    if (m.tm < 0 || dist(m.x, m.z, m.tx, m.tz) < 2.5) {
      m.hx = m.x;
      m.hz = m.z;
      m.st = "idle";
      m.tm = 3;
      return;
    }
    return drive(m, m.tx, m.tz, (d.walk + orv(d.trot, 2)) * .5, dt);
  }
  const double l = notice(m, p, dt);
  if (m.aw >= 1 || (l < d.sight * 1.2 && p.f & 1)) return flush(m, p);
  if (m.aw > .34) {
    m.st = "alert";
    m.tm = 1.2;
    return hold(m, dt, "look", p.x, p.z);
  }
  if (m.st == "alert" && m.tm > 0) return hold(m, dt, "look", p.x, p.z);
  if (d.raid && raid(m, dt)) return;
  if (m.st == "alert") m.st = "idle";
  if (d.brain == "seal" && m.st == "walk") m.st = "idle";
  wander(m, dt, d.brain == "seal" ? 1 : m.k == "reindeer" || m.k == "reddeer" ? 15 : d.water ? 5 : 9);
}
/** follow the smell of unguarded food and eat it */
bool Wild::raid(Mob& m, double dt) {
  if (m.st == "gorge") {
    hold(m, dt, "eat");
    if (m.tm < 0) {
      bite(m.food);
      m.full += 1;
      m.st = "idle";
      m.tm = 1;
      if (m.full >= 3) m.food = 0;
    }
    return true;
  }
  if (m.full >= 3) return false;
  m.nt -= dt;
  if (m.nt < 0) {
    m.nt = 1.5;
    const Food* f = sniffFood(m);
    m.food = f ? f->id : 0;
    if (f) {
      m.tx = f->x;
      m.tz = f->z;
    }
  }
  if (!m.food) return false;
  if (dist(m.x, m.z, m.tx, m.tz) < 1.1 + m.d->r) {
    m.st = "gorge";
    m.tm = 2.6;
  } else {
    m.st = "raid";
    drive(m, m.tx, m.tz, orv(m.d->trot, 2.4), dt);
  }
  return true;
}
// ---- those that stand their ground: moose, musk ox, bear, walrus, wolverine, lynx
void Wild::guard(Mob& m, double dt, Player& near) {
  const MobDef& d = *m.d;
  const bool shy = d.brain == "shy" || d.brain == "raider";
  if (m.st == "flee") return prey(m, dt, near);
  Player* p = s.player(m.tgt);
  if (m.st == "warn") {
    if (p) hold(m, dt, "howl", p->x, p->z);
    else hold(m, dt, "howl");
    if (m.tm < 0) {
      m.st = "chase";
      m.tm = shy ? 6 : 14;
    }
    return;
  }
  if (strike(m, dt, p)) return;
  auto closed = [&](const Player& q) {
    const Room* r = s.st.roomAt(q.x, q.z, q.y);
    return r && r->closed;
  };
  if (m.st == "chase") {
    if (!p || p->dead || p->down || !p->on) {
      m.st = "idle";
      m.tm = 2;
      m.tgt = "";
      return;
    }
    const double home = d.sea ? 9 : 34, l = dist(p->x, p->z, m.x, m.z);
    if (shy && m.tm < 0) return flush(m, *p);
    if (l > 28 || dist(m.x, m.z, m.hx, m.hz) > home || (m.tm < 0 && l > 9) || s.world->open(p->x, p->z) ||
        (feared(p->x, p->z) && m.k != "bear") || closed(*p)) {
      m.st = "idle";
      m.tm = 3;
      m.tgt = "";
      m.aw = 0;
      if (!d.sea) {
        m.hx = lrp(m.hx, m.x, .5);
        m.hz = lrp(m.hz, m.z, .5);
      }
      return;
    }
    if (l < d.reach + 1.3 && m.cd < 0 && std::fabs(wrapPi(m::atan2(p->x - m.x, p->z - m.z) - m.r)) < .9) {
      m.st = "wind";
      m.tm = d.wind;
      s.fx("growl", m.x, m.z, J::obj({{"k", m.k}}));
      return;
    }
    if (m.cd > 0 && l < 3.6) return hold(m, dt, "look", p->x, p->z);
    drive(m, p->x, p->z, d.run, dt, false);
    return;
  }
  if (m.st == "roam") {
    if (m.tm < 0 || dist(m.x, m.z, m.tx, m.tz) < 2.5 || m.aw > .4) {
      m.hx = m.x;
      m.hz = m.z;
      m.st = "idle";
      m.tm = 3;
    } else {
      notice(m, near, dt);
      return drive(m, m.tx, m.tz, (d.walk + orv(d.trot, 2)) * .5, dt);
    }
  }
  const double l = notice(m, near, dt);
  if (d.brain == "shy") {
    if (m.aw >= 1) {
      if (l < 3.4 && s.R() < .5) {
        m.st = "warn";
        m.tm = .5;
        m.tgt = near.id;
      } else flush(m, near);
      return;
    }
  } else if (m.aw >= 1 && l < d.sight * 1.05 && !closed(near)) {
    m.st = "warn";
    m.tm = m.k == "bear" ? 1.1 : 1.5;
    m.tgt = near.id;
    s.fx("roar", m.x, m.z, J::obj({{"k", m.k}}));
    if (d.herd)
      for (auto& [id, q] : s.mobs)
        if (q->pack == m.pack && q.get() != &m && q->k == m.k && q->st != "dead") q->aw = std::max(q->aw, .6);
    return;
  }
  if (m.aw > .4 && l < d.sight * 1.7) return hold(m, dt, "look", near.x, near.z);
  if (d.raid && raid(m, dt)) return;
  wander(m, dt, d.sea ? 3 : 12);
}
/** shared wind-up and lunge. true while busy */
bool Wild::strike(Mob& m, double dt, Player* p) {
  const MobDef& d = *m.d;
  const bool big = m.k == "troll", wolf = m.k == "wolf";
  if (m.st == "wind") {
    m.v = std::max(0., m.v - 18 * dt);
    m.an = "attack";
    m.w = 0;
    if (p) m.r = turn(m.r, m::atan2(p->x - m.x, p->z - m.z), dt * (big ? 1.4 : 4));
    if (m.tm < 0) {
      m.st = "strike";
      m.tm = big ? .15 : .32;
      m.hit = m.bit = false;
      if (big) {
        s.smash(m);
        m.tx = .1;
      }
    }
    return true;
  }
  if (m.st == "strike") {
    if (!big) {
      const double v = wolf ? 8.5 : d.sea ? 6 : 9.5, q0 = v * dt;
      m.v = v * .8;
      const Pos o = s.st.moveMob(m.x, m.z, m::sin(m.r) * q0, m::cos(m.r) * q0, d.r);
      m.x = o.x;
      m.z = o.z;
      if (!m.bit)
        for (auto& [id, q] : s.players)
          if (q->on && !q->dead && !q->down && std::fabs(q->y - s.st.ground(m.x, m.z)) < 1.3) {
            const double l = dist(q->x, q->z, m.x, m.z);
            if (l < d.reach * .72 + .3 && std::fabs(wrapPi(m::atan2(q->x - m.x, q->z - m.z) - m.r)) < 1.2 &&
                s.st.sight(m.x, m.z, q->x, q->z)) {
              m.bit = true;
              s.hurt(*q, d.dmg * (.85 + s.R() * .3), wolf ? "wolves" : "a " + lower(d.name), false, &m);
              auto P = packs.find(m.pack);
              if (P != packs.end()) P->second.nerve = std::min(1.3, P->second.nerve + .08);
            }
          }
    }
    if (m.tm < 0) {
      m.st = "recover";
      m.tm = big ? .8 : wolf ? .95 : .55;
      m.cd = d.cd * (.8 + s.R() * .6);
    }
    return true;
  }
  if (m.st == "recover") {
    if (big) m.an = "attack";
    else if (wolf || m.k == "lynx") {
      const double a = m.r + orv(m.side, 1) * .7;
      drive(m, m.x + m::sin(a) * 6, m.z + m::cos(a) * 6, d.run * .8, dt, false);
    } else if (p) hold(m, dt, "idle", p->x, p->z);
    else hold(m, dt, "idle");
    if (m.tm < 0) m.st = d.brain == "pack" || d.brain == "hunter" ? "pack" : "chase";
    return true;
  }
  return false;
}

// ---- packs and lone hunters
Pack& Wild::pack(int id, const Str& k) {
  Pack p;
  p.id = id;
  p.k = k;
  p.atk = s.clock + 1.2;
  if (k == "polarbear") p.nerve = 1;
  return packs[id] = p;
}
std::vector<Mob*> Wild::crew(int id) const {
  std::vector<Mob*> l;
  for (const auto& [i, m] : s.mobs)
    if (m->pack == id && m->st != "dead") l.push_back(m.get());
  return l;
}
void Wild::lost(Mob& m) {
  auto i = packs.find(m.pack);
  if (i == packs.end()) return;
  Pack& p = i->second;
  if (p.k == "polarbear") return;
  const auto l = crew(m.pack);
  if (l.empty()) return;
  p.nerve -= .1;
  Mob* near = nullptr;
  Player* q = s.player(p.tgt);
  double bd = 1e9;
  for (Mob* o : l)
    if (q)
      if (const double d = dist(o->x, o->z, q->x, q->z); d < bd) {
        bd = d;
        near = o;
      }
  // the others do not simply leave. One goes for whoever did it; the last one makes up its mind
  if ((int)l.size() == 1 && p.n0 >= 3 && s.R() < .4) return quit(p);
  if (p.nerve < .1) return quit(p);
  if (p.st != "leave" && near) {
    p.st = "harass";
    near->st = "charge";
    near->tm = 5;
    near->cd = 0;
    p.atk = s.clock + 1.6;
    s.fx("growl", near->x, near->z, J::obj({{"k", near->k}}));
  }
}
void Wild::shaken(Mob& m, double k) {
  auto i = packs.find(m.pack);
  if (i == packs.end()) return;
  Pack& p = i->second;
  p.nerve -= k;
  if (p.st == "roam" || p.st == "track" || p.st == "stalk" || p.st == "feed" || p.st == "come") {
    p.st = "harass";
    p.t = 0;
    if (!m.tgt.empty()) p.tgt = m.tgt;
  }
}
void Wild::quit(Pack& p, bool run) {
  if (p.st == "leave") return;
  p.st = "leave";
  p.t = run ? -99 : 0;
  for (Mob* m : crew(p.id)) m->st = "pack";
}
/** the pack's shared mind: what are we doing, to whom, and is it worth it */
void Wild::think(Pack& P, double dt) {
  const auto L = crew(P.id);
  if (L.empty()) return;
  P.t += dt;
  if (P.st == "come") return;
  Mob& lead = *L[0];
  const bool solo = P.k == "polarbear", day = dayLight(s.t) > .5, yule = ifloor(s.t) == JUL;
  Player* p = s.player(P.tgt);
  if (p && (p->dead || p->down || !p->on)) p = nullptr;
  if (P.st == "leave") return;
  if (!solo && (yule || (day && P.t > 6))) return quit(P);
  if (P.st != "harass" || !p) {
    const Food* f = P.ate < (solo ? 4 : 3) ? sniffFood(lead) : nullptr;
    if (f && P.st != "stalk") {
      P.food = f->id;
      P.tx = f->x;
      P.tz = f->z;
      P.st = "feed";
    } else if (P.st == "feed") {
      P.st = P.ate ? "leave" : "roam";
      P.t = 0;
    }
  }
  if (P.st == "feed") return;
  if (P.st == "roam") {
    double b = 0;
    for (Player* q : s.online())
      if (!q->dead && !q->down && !(P.k == "wolf" && s.kin(*q))) {
        const double k =
            std::max(smells(lead, q->x, q->z, scent(*q)), dist(q->x, q->z, lead.x, lead.z) < MOB(P.k).sight * s.noise(*q) ? .5 : 0);
        if (k > b) {
          b = k;
          P.tgt = q->id;
        }
      }
    if (b > .06) {
      P.st = "track";
      P.t = 0;
      P.lost = 0;
    } else if (dist(lead.x, lead.z, P.tx, P.tz) < 3 || !P.tx || P.t > 25) {
      P.t = 0;
      for (int i = 0; i < 8; i++) {
        const double a = s.R() * 6.3, q = 12 + s.R() * 34;
        P.tx = P.hx + m::sin(a) * q;
        P.tz = P.hz + m::cos(a) * q;
        if (free(P.tx, P.tz, .6)) break;
      }
    }
    return;
  }
  if (!p) {
    if (Player* q = s.target(lead, 50)) P.tgt = q->id;
    else quit(P);
    return;
  }
  const double l = dist(p->x, p->z, lead.x, lead.z), air = smells(lead, p->x, p->z, scent(*p));
  if (P.st == "track") {
    if (l < 25 && (l < 13 || air > 0 || s.st.sight(lead.x, lead.z, p->x, p->z))) {
      P.st = "stalk";
      P.t = 0;
      return;
    }
    const Crumb* c = nullptr;
    for (const Crumb& q : trails[P.tgt])
      if (q.t > P.crumb && dist(q.x, q.z, lead.x, lead.z) < 11 && (!c || q.t < c->t)) c = &q;
    if (c && dist(c->x, c->z, lead.x, lead.z) < 2.4) P.crumb = c->t;
    if (c) {
      P.tx = c->x;
      P.tz = c->z;
      P.lost = 0;
    } else if (air > 0) {
      const double a = m::atan2(p->x - lead.x, p->z - lead.z) + m::sin(s.clock * .5) * .45;
      P.tx = lead.x + m::sin(a) * 9;
      P.tz = lead.z + m::cos(a) * 9;
      P.lost = 0;
    } else {
      P.lost += dt;
      if (P.lost > 11) {
        P.st = "roam";
        P.t = 0;
        P.tx = 0;
        P.hx = lrp(P.hx, lead.x, .7);
        P.hz = lrp(P.hz, lead.z, .7);
        if (l < 90 && !P.told) {
          P.told = true;
          s.toast("The wolves have lost your scent", p->id, "info");
        }
      }
    }
    if (P.t > 170) quit(P);
    return;
  }
  if (P.st == "stalk") {
    if (P.t > (solo ? 2.5 : 5) || l < 9 || p->f & 1) {
      P.st = "harass";
      P.t = 0;
      P.atk = s.clock + .8;
    }
    if (l > 40) P.st = "track";
    return;
  }
  // harass: courage runs out against fire, walls, torches and losses, and grows with weakness
  const Room* r = s.st.roomAt(p->x, p->z, p->y);
  const bool room = r && r->closed, safe = (room || p->swim || feared(p->x, p->z)) && !(solo && !room),
             torch = p->inv[p->h].i == "torch" && p->inv[p->h];
  bool dog = false;
  for (const auto& [id, q] : s.mobs)
    if (q->k == "dog" && q->own == p->id && dist(q->x, q->z, p->x, p->z) < 9) dog = true;
  P.nerve += dt * (safe ? (solo ? -.02 : -.014) : torch ? -.006 : .003) + (p->hp < 35 ? dt * .004 : 0) - (dog ? dt * .006 : 0);
  if (P.nerve < .08) return quit(P);
  if (l > 46) {
    P.st = "track";
    P.t = 0;
    P.lost = 0;
    return;
  }
  if (safe && solo && room) {
    P.tx = 1;
    return;
  }
  P.tx = 0;
  if (!safe && s.clock > P.atk) {
    std::vector<Mob*> ready;
    int busy = 0;
    for (Mob* m : L) {
      if (m->st == "pack" && m->cd < 0 && dist(m->x, m->z, p->x, p->z) < 15) ready.push_back(m);
      if (m->is({"charge", "wind", "strike"})) busy++;
    }
    if (!ready.empty() && busy < (L.size() > 4 ? 3 : L.size() > 1 ? 2 : 1)) {
      Mob* b = nullptr;
      double bs = -1;
      for (Mob* m : ready) {
        const double k = std::fabs(wrapPi(m::atan2(m->x - p->x, m->z - p->z) - p->r)) + s.R();
        if (k > bs) {
          bs = k;
          b = m;
        }
      }
      b->st = "charge";
      b->tm = 3.2;
      P.atk = s.clock + (torch ? 3.6 : 1.7) * (.7 + s.R() * .6);
    }
  }
}
void Wild::member(Mob& m, double dt) {
  const MobDef& d = *m.d;
  auto pi = packs.find(m.pack);
  if (pi == packs.end()) {
    if (!m.pack) m.pack = m.id;
    Pack& q = pack(m.pack, m.k);
    q.tgt = m.tgt;
    q.n0 = std::max(1, (int)crew(m.pack).size());
    q.hx = m.x;
    q.hz = m.z;
    q.range = m.range;
    q.st = m.tgt.empty() ? "roam" : "harass";
    pi = packs.find(m.pack);
  }
  Pack& P = pi->second;
  if (m.st == "circle") m.st = "pack";
  const auto L = crew(m.pack);
  int i = 0;
  while (i < (int)L.size() && L[i] != &m) i++;
  const bool solo = m.k == "polarbear";
  if (m.st == "howl") {
    hold(m, dt, "howl");
    if (m.tm < 0) m.st = "pack";
    return;
  }
  Player* p = s.player(P.tgt);
  m.tgt = P.tgt;
  if (P.st == "leave") {
    m.st = "pack";
    Player* q = p && p->on ? p : s.target(m, 99);
    if (q) away(m, q->x, q->z, P.t < 0 && dist(q->x, q->z, m.x, m.z) < 16 ? d.run * .9 : orv(d.trot, 3), dt);
    if (!some(s.online(), [&](Player& k) { return dist(k.x, k.z, m.x, m.z) < 58; })) s.mobs.erase(m.id);
    return;
  }
  if (strike(m, dt, p)) return;
  if (m.st == "warn") m.st = "pack";
  if (P.st == "feed") {
    const double l = dist(m.x, m.z, P.tx, P.tz), ring = i ? 1.3 : .8;
    if (l > ring + d.r) drive(m, P.tx + m::sin(i * 2.1) * ring * .8, P.tz + m::cos(i * 2.1) * ring * .8, orv(d.trot, 3), dt);
    else {
      hold(m, dt, "eat", P.tx, P.tz);
      if (!i) {
        m.nt -= dt;
        if (m.nt < 0) {
          m.nt = 2.4;
          if (bite(P.food)) P.ate++;
        }
      }
    }
    return;
  }
  if (P.st == "roam" || P.st == "track") {
    if (i) {
      const Mob& q = *L[i - 1];
      const double x = q.x - m::sin(q.r) * 2.1, z = q.z - m::cos(q.r) * 2.1, l = dist(x, z, m.x, m.z);
      if (l < .7 && q.v < .3) return hold(m, dt, q.an == "sniff" ? "look" : "idle");
      return drive(m, x, z, l > 7 ? d.run : orv(q.v, 1) + (l - .4) * 1.6, dt);
    } // single file, in the leader's track
    if (P.st == "track") {
      m.nt -= dt;
      if (m.nt < -5) m.nt = 1.1;
      if (m.nt > 0) return hold(m, dt, "sniff");
    }
    return drive(m, P.tx, P.tz, P.st == "track" ? orv(d.trot, 3) : d.walk, dt);
  }
  if (!p) return hold(m, dt);
  const double l = dist(p->x, p->z, m.x, m.z);
  const Room* rm = s.st.roomAt(p->x, p->z, p->y);
  const bool room = rm && rm->closed, safe = room || feared(p->x, p->z);
  if (solo && P.st == "harass") { // a polar bear does not circle. It comes, and it tries the walls
    if (room) {
      Struct* w = nullptr;
      double bd = 60;
      for (const auto& [id, q] : s.st.structs)
        if (q->d->kind == Kind::Edge && !q->l && dist(q->x, q->z, p->x, p->z) < 9) {
          const double e = dist(q->x, q->z, m.x, m.z) - (isDoor(q->t) ? 3 : 0);
          if (e < bd) {
            bd = e;
            w = q.get();
          }
        }
      if (!w) return hold(m, dt, "look", p->x, p->z);
      if (dist(w->x, w->z, m.x, m.z) > 2.1) return drive(m, w->x, w->z, orv(d.trot, 3), dt);
      hold(m, dt, m.cd > d.cd - .7 ? "attack" : "idle", w->x, w->z);
      if (m.cd < 0) {
        m.cd = d.cd;
        s.fx("growl", m.x, m.z, J::obj({{"k", m.k}}));
        s.batter(w->id, 14, m);
      }
      return;
    }
    if (l < d.reach + 1.3 && m.cd < 0) {
      m.st = "wind";
      m.tm = d.wind;
      s.fx("growl", m.x, m.z, J::obj({{"k", m.k}}));
      return;
    }
    if (m.cd > 0 && l < 3.8) return hold(m, dt, "look", p->x, p->z);
    return drive(m, p->x, p->z, d.run, dt, false);
  }
  if (m.st == "charge") {
    if (safe || m.tm < 0) m.st = "pack";
    else {
      const double k = std::min(.45, l / 14);
      if (l < 3.5 && std::fabs(wrapPi(m::atan2(p->x - m.x, p->z - m.z) - m.r)) < .7 && s.st.sight(m.x, m.z, p->x, p->z)) {
        m.st = "wind";
        m.tm = d.wind * .8;
        s.fx("growl", m.x, m.z);
        return;
      }
      return drive(m, p->x + p->vx * k, p->z + p->vz * k, d.run, dt, false);
    }
  }
  // everyone else keeps a place on a loose ring, and only moves when it is really out of place
  const bool torch = p->inv[p->h] && p->inv[p->h].i == "torch";
  const double R = (P.st == "stalk" ? 14 : safe ? 11.5 : torch ? 9 : 7.6) + (m.id % 3) * 1.1, b = m::atan2(m.x - p->x, m.z - p->z);
  if (!m.slotted) {
    m.slotted = true;
    m.slot = b + (i - ((double)L.size() - 1) / 2) * .5;
  }
  for (const Mob* q : L)
    if (q != &m && q->slotted) {
      const double e = wrapPi(m.slot - q->slot), gap = 5.2 / L.size();
      if (std::fabs(e) < gap) m.slot += orv(m::sign(e), m.id % 2 ? 1 : -1) * (gap - std::fabs(e)) * dt * .8;
    }
  m.nt -= dt;
  if (m.nt < 0) {
    m.nt = 6 + s.R() * 7;
    m.slot += (s.R() - .5) * 1.1;
    m.rest = s.R() < .5;
  }
  const double e = wrapPi(m.slot - b), k = std::fabs(e) > .55 ? b + m::sign(e) * .55 : m.slot;
  double tx = p->x + m::sin(k) * R, tz = p->z + m::cos(k) * R;
  if (feared(tx, tz)) {
    tx = p->x + m::sin(k) * (R + 5);
    tz = p->z + m::cos(k) * (R + 5);
  }
  const double o = dist(tx, tz, m.x, m.z);
  if (feared(m.x, m.z)) return away(m, p->x, p->z, d.run * .8, dt);
  m.move = m.move ? o > .9 : o > 2.8;
  if (m.move) return drive(m, tx, tz, P.st == "stalk" ? 1.5 : l > R + 8 ? d.run * .9 : o > 3.4 ? orv(d.trot, 3.4) : d.walk, dt);
  if (safe && m.rest && P.t > 14) {
    if (!i && s.R() < dt * .03) {
      m.st = "howl";
      m.tm = 2.4;
      s.fx("howl", m.x, m.z);
      return;
    }
    return hold(m, dt, "sit", p->x, p->z);
  }
  hold(m, dt, "look", p->x, p->z);
}

// ---- the troll
void Wild::troll(Mob& m, double dt) {
  const MobDef& d = *m.d;
  const double h = hourOf(s.t);
  if (h > 7.2 && h < 17) {
    s.fx("petrify", m.x, m.z);
    s.toast("Morning. The troll stops mid-stride and is stone.", "", "rune");
    s.addStruct("trollstone", m.x, m.z, m.r);
    s.dropItem("iron", 2, m.x + 1.5, m.z);
    s.mobs.erase(m.id);
    return;
  }
  Player* p = s.player(m.tgt);
  const J k = J::obj({{"k", "troll"}});
  if (m.st == "warn") {
    if (p) hold(m, dt, "roar", p->x, p->z);
    else hold(m, dt, "roar");
    if (m.tm < 0) m.st = "chase";
    return;
  }
  if (!p || p->dead || p->down || !p->on) {
    p = s.target(m, 80);
    m.tgt = p ? p->id : "";
    if (!p) return;
  }
  if (strike(m, dt, p)) return;
  const double l = dist(p->x, p->z, m.x, m.z);
  const bool fear = feared(m.x, m.z);
  const int T = s.tick;
  // firelight holds it at the edge until its courage builds for a single charge
  if (feared(p->x, p->z) && l < 16 && m.n <= D.trollRage) {
    m.tx = m.tx > 0 && m.tx < 60 ? m.tx + dt : .1;
    if (m.tx < 24) {
      const double a = m::atan2(m.x - p->x, m.z - p->z), b = a + .5;
      if (l < 9.5) drive(m, p->x + m::sin(a + .35) * 13, p->z + m::cos(a + .35) * 13, d.walk, dt, false);
      else if (l > 13.5) drive(m, p->x, p->z, d.walk, dt, false);
      else drive(m, p->x + m::sin(b) * 11.5, p->z + m::cos(b) * 11.5, d.walk * .7, dt, false);
      if (ifloor(m.tx) == 23 && ifloor(m.tx - dt) == 22) {
        m.st = "warn";
        m.tm = 1.6;
        s.fx("roar", m.x, m.z, k);
      }
      if (T % 9 == 0 && m.v > .4) s.fx("stomp", m.x, m.z);
      return;
    }
  } else if (l > 20) m.tx = 0;
  m.hx = m.hx > 1e5 ? m.hx + dt : 1e5;
  if (m.hx > 1e5 + 115 && m.n < 50) {
    m.n = 99;
    s.toast("The troll turns back toward the hills.", "", "info");
  }
  if (m.n > D.trollRage) {
    away(m, p->x, p->z, d.run, dt);
    if (l > 60) s.mobs.erase(m.id);
    return;
  }
  bool block = false;
  double bd = 2.6;
  s.st.structsNear(m.x + m::sin(m.r) * 1.6, m.z + m::cos(m.r) * 1.6, 2.6, [&](const Struct& q) {
    const BuildDef& b = *q.d;
    if (q.l || b.noburn || b.kind == Kind::Cell || b.kind == Kind::Stair || (b.kind == Kind::Free && (!b.hasBox || b.box[0] < .2))) return;
    const double e = dist(q.x, q.z, m.x, m.z);
    if (e < bd + .6 && e < 3) {
      bd = e;
      block = true;
    }
  });
  if (m.cd < 0 &&
      ((l < d.reach && std::fabs(p->y - s.st.ground(m.x, m.z)) < 2) || (block && (m.hits > .4 || m.stuck > 0 || std::fabs(m.bend) > .8)))) {
    m.st = "wind";
    m.tm = d.wind;
    m.hits = 0;
    s.fx("growl", m.x, m.z, k);
    return;
  }
  if (l > 2) drive(m, p->x, p->z, (l > 16 ? d.run : d.walk) * (fear ? .75 : 1), dt, false);
  else hold(m, dt, "idle", p->x, p->z);
  if (T % 7 == 0 && m.v > .4) s.fx("stomp", m.x, m.z);
}
// ---- a husky of your own
static Str small(Str s) {
  if (!s.empty()) s[0] = (char)std::tolower((unsigned char)s[0]);
  return s;
}
/** worth a growl: it hunts, or it has made up its mind about somebody. A moose at its breakfast is not */
bool Wild::menace(const Mob& q) const {
  if (!q.d->dmg || q.alt < -.5 || q.is({"dead", "sleep", "flee", "fly", "leave"})) return false;
  if (q.d->mood == "charge") return q.is({"warn", "charge", "wind", "chase", "harass", "strike"});
  return !q.tgt.empty() || q.d->mood == "boss" || q.is({"stalk", "track", "chase", "harass", "raid"});
}
void Wild::dog(Mob& m, double dt) {
  const MobDef& d = *m.d;
  m.hp = std::min(d.hp, m.hp + dt * .8);
  if (m.st == "hurt") {
    hold(m, dt, "sleep");
    if (m.tm < 0) {
      m.st = "follow";
      m.hp = 40;
    }
    return;
  }
  Player* p = m.own.empty() ? nullptr : s.player(m.own);
  if (!p || !p->on) return hold(m, dt, "sleep");
  const bool cat = m.k == "cat";
  Mob* f = nullptr;
  double fd = 46;
  if (!cat)
    for (const auto& [id, q] : s.mobs) {
      const double e = dist(q->x, q->z, m.x, m.z);
      if (e < fd && menace(*q) && (e < 22 || smells(m, q->x, q->z, 1) > 0)) {
        fd = e;
        f = q.get();
      }
    }
  // it speaks once for each new danger, and again only when that danger has come much closer
  m.nt -= dt;
  if (!f) {
    if (m.nt < -60) m.quarry = 0;
  } else if (const int near = fd < 13 ? 2 : 1; m.quarry != f->id * 4 + near && m.quarry != f->id * 4 + 2 && m.nt < 0) {
    const bool first = m.quarry / 4 != f->id;
    m.quarry = f->id * 4 + near;
    m.nt = 4;
    s.fx("bark", m.x, m.z);
    if (first && fd > 14) {
      static const char* const WAY[8] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
      const int way = ((int)std::lround(m::atan2(f->x - p->x, p->z - f->z) / (PI / 4)) + 8) % 8;
      s.toast("Your husky growls toward the " + Str(WAY[way]) + ": " + small(f->d->name), p->id, "warn");
    }
  }
  if (f && f->k != "troll" && fd < 11 && dist(p->x, p->z, f->x, f->z) < 13) {
    if (fd > 1.5) return drive(m, f->x, f->z, d.run, dt, false);
    hold(m, dt, m.cd > .7 ? "attack" : "look", f->x, f->z);
    if (m.cd < 0) {
      m.cd = 1.4;
      const Str own = f->tgt;
      s.hurtMob(*f, 9, nullptr, m.r);
      f->tgt = own.empty() ? p->id : own;
    }
    return;
  }
  if (m.st == "stay") {
    if (f) hold(m, dt, "sit", f->x, f->z);
    else hold(m, dt, "sit");
    return;
  }
  const double l = dist(p->x, p->z, m.x, m.z);
  if (l > 55) {
    m.x = p->x - m::sin(p->r) * 2;
    m.z = p->z - m::cos(p->r) * 2;
    return;
  }
  const double a = p->r + PI - (cat ? -.9 : .7) + .8 * (m.id % 3 - 1), tx = p->x + m::sin(a) * 1.9, tz = p->z + m::cos(a) * 1.9,
               o = dist(tx, tz, m.x, m.z);
  m.move = m.move ? o > .6 : o > 2.4;
  if (m.move) {
    m.tm = 3;
    return drive(m, tx, tz,
                 o > 7     ? d.run
                 : o > 2.5 ? std::max(orv(d.trot, 3), std::min(d.run, m::hypot(p->vx, p->vz) * 1.1))
                           : d.walk + 1,
                 dt);
  }
  hold(m, dt, f ? "look" : m.tm < 0 ? "sit" : "idle", f ? f->x : p->x, f ? f->z : p->z);
}
