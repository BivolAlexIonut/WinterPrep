/** Birds. They come gliding in, settle where their kind finds food, peck and walk about, flutter a few metres, and go up when somebody
 *  comes too near: not away for good, but low over the land to another place, twice or so, before they have had enough.
 *  None ever appears or is gone while somebody can see it. */
#include "sim.h"
enum { Startled = 0, Settling = 1, Passing = 2, Leaving = 3 };
/** how high each kind likes to fly when it is going somewhere */
static double cruise(const Str& k) {
  static const std::map<Str, double> H{{"eagle", 8.5},  {"crane", 7.5},     {"raven", 6.5},  {"swan", 6},    {"duck", 5.5},
                                       {"snowyowl", 5}, {"ptarmigan", 3.6}, {"grouse", 4.2}, {"puffin", 4.6}};
  const auto i = H.find(k);
  return i == H.end() ? 5 : i->second;
}
/** how near this person may come before it goes up */
double Wild::shyness(const Mob& m, const Player& p) const {
  return std::max(2.2, m.d->sight * .6 * s.noise(p) * (1 - std::min(.8, s.worn(p, &Gear::sneak))));
}
/** a place to come down: free, without branches over it, not at anybody's feet; `own`: where this kind finds its food */
bool Wild::perch(const Mob& m, double x, double z, double lo, double hi, bool own, Vec2d& at) const {
  Rng& R = s.R;
  const Str& like = where(m.k);
  for (int i = 0; i < 26; i++) {
    const double a = R() * 2 * PI, q = lo + (hi - lo) * std::sqrt(R()), u = x + m::sin(a) * q, v = z + m::cos(a) * q;
    if (std::fabs(u) > 350 || std::fabs(v) > 350 || !free(u, v, std::max(.3, m.d->r), m.d->feet())) continue;
    if (own ? !suits(like, u, v) : s.world->slope(u, v) > .8 || (s.world->open(u, v) && m.d->feet() < 2)) continue;
    if (s.st.roofAt(u, v) || s.st.floorAt(u, v)) continue;
    bool bad = false;
    for (const Player* p : s.online()) bad |= !p->dead && dist(p->x, p->z, u, v) < std::max(6.5, m.d->sight * .6) + .8;
    if (bad) continue;
    s.world->near(u, v, 2.4,
                  [&](const Node& n) { bad |= !s.st.gone(n.id) && dist(n.x, n.z, u, v) < (n.d->tree ? 1.9 : .5 + n.d->r * n.s); });
    if (bad) continue;
    at = {u, v};
    return true;
  }
  return false;
}
/** everybody of a flock who is in the air or about to be gets a place round the same spot */
void Wild::guide(Mob& lead, int to, Vec2d at, double high) {
  int i = 0;
  for (auto& [id, q] : s.mobs) {
    Mob& m = *q;
    if (&m != &lead && (!lead.pack || m.pack != lead.pack || m.k != lead.k || m.st == "dead")) continue;
    if (&m != &lead && m.st == "fly" && m.inbound != lead.inbound && m.inbound != Startled) continue;
    const double b = i * 2.4 + lead.id, e = i ? .7 + i * (m.d->r + .32) : 0;
    Vec2d t{at.x + m::sin(b) * e, at.z + m::cos(b) * e};
    if (to == Settling && i && !free(t.x, t.z, m.d->r, m.d->feet()) && !perch(m, at.x, at.z, .5, 3.5, false, t)) t = at;
    if (m.st != "fly") m.rise = 1.6 + s.R();
    m.st = m.an = "fly";
    m.inbound = to;
    m.tx = t.x;
    m.tz = t.z;
    m.high = high * (.9 + s.R() * .2);
    m.tm = 34;
    i++;
  }
}
/** away, over the nearest edge of what people can see */
void Wild::depart(Mob& m, const Player& p) {
  const double a = m::atan2(m.x - p.x, m.z - p.z) + (s.R() - .5) * .9;
  guide(m, Leaving, {clamp(m.x + m::sin(a) * 90, -368, 368), clamp(m.z + m::cos(a) * 90, -368, 368)}, cruise(m.k));
}
void Wild::bird(Mob& m, double dt, Player& p) {
  if (m.st == "fly") return wing(m, dt, p);
  const MobDef& d = *m.d;
  const double c = s.clock, l = dist(p.x, p.z, m.x, m.z), fr = shyness(m, p);
  if (m.stay <= 0) m.stay = c + 75 + s.R() * 80;
  if (m.alt > 0) m.alt = 0;
  const bool fresh = m.calm > c; // just down, and busy looking for the first bite
  if (l < fr * (fresh ? .55 : 1)) return flush(m, p);
  if (c > m.stay && !fresh) {
    for (auto& [id, q] : s.mobs)
      if (q->pack && q->pack == m.pack) q->stay = c + 60;
    return depart(m, p);
  }
  if (!fresh && l < fr * 1.45) { // a long look, and then food is after all more interesting
    m.aw += dt;
    if (std::fmod(m.aw, 3.2) < 1.7) return hold(m, dt, "look", p.x, p.z);
  } else m.aw = std::max(0., m.aw - dt * .3);
  if (d.raid && raid(m, dt)) return;
  if (m.tm < 0) {
    Rng& R = s.R;
    const double k = R();
    if (m.st == "walk" || k < .55) {
      m.st = R() < .78 ? "eat" : "idle";
      m.tm = m.st == "eat" ? 1.6 + R() * 3.4 : .7 + R() * 1.4;
    } else if (k > .94 && !fresh) { // a few metres on the wing, because something better lies over there
      Vec2d at;
      if (perch(m, m.hx, m.hz, 2, 6, false, at)) {
        m.st = m.an = "fly";
        m.inbound = Settling;
        m.tx = at.x;
        m.tz = at.z;
        m.high = .7 + R() * .6;
        m.rise = 1.3;
        m.tm = 9;
        return;
      }
      m.tm = 1;
    } else {
      m.st = "walk";
      const double a = R() * 2 * PI, q = .8 + R() * 2.6;
      m.tx = lrp(m.x, m.hx, .35) + m::sin(a) * q;
      m.tz = lrp(m.z, m.hz, .35) + m::cos(a) * q;
      m.tm = 5;
    }
  }
  if (m.st == "walk") {
    drive(m, m.tx, m.tz, d.walk, dt);
    if (dist(m.x, m.z, m.tx, m.tz) < .45 || m.stuck > 0) m.tm = -1;
  } else hold(m, dt, m.st == "eat" ? "eat" : "idle");
}
void Wild::wing(Mob& m, double dt, Player& p) {
  const MobDef& d = *m.d;
  Rng& R = s.R;
  Player* q = s.player(m.tgt);
  const Player& who = q && q->on && dist(q->x, q->z, m.x, m.z) < 40 ? *q : p;
  if (m.aw >= 1.2) { // struck, or the whole flock has been frightened
    m.aw = 0;
    m.inbound = m.alt > .5 ? Leaving : Startled;
    if (m.inbound == Leaving) depart(m, who);
  }
  if (m.inbound == Startled) {
    const double a = m::atan2(m.x - who.x, m.z - who.z) + (R() - .5) * .8;
    Vec2d at;
    const bool again = m.hops < 2 && R() < .85 && perch(m, m.x + m::sin(a) * 15, m.z + m::cos(a) * 15, 0, 7, false, at);
    for (auto& [id, o] : s.mobs)
      if (o.get() == &m || (m.pack && o->pack == m.pack && o->k == m.k)) o->hops++;
    if (again) guide(m, Settling, at, 1.8 + R() * 1.6);
    else depart(m, who);
  }
  double l = dist(m.tx, m.tz, m.x, m.z), me = 1e9, foot = 1e9;
  for (const Player* o : s.online()) {
    me = std::min(me, dist(o->x, o->z, m.x, m.z));
    if (!o->dead) foot = std::min(foot, dist(o->x, o->z, m.tx, m.tz) - shyness(m, *o));
  }
  const bool land = m.inbound == Settling;
  if (land && foot < 0 && l > 2) { // somebody walked to where it meant to come down: then a little further on
    Vec2d at;
    if (perch(m, m.tx, m.tz, 3, 13, false, at)) {
      m.tx = at.x;
      m.tz = at.z;
      l = dist(at.x, at.z, m.x, m.z);
    } else depart(m, p);
  }
  if (land && m.tm < 0) { // it has been long enough in the air
    Vec2d at;
    if (m.tm > -12 && perch(m, m.x, m.z, 0, 9, false, at)) {
      m.tx = at.x;
      m.tz = at.z;
      m.tm = 12;
    } else depart(m, p);
  }
  const double want = m::atan2(m.tx - m.x, m.tz - m.z), v0 = d.run * .72,
               goal = land ? clamp(1.1 + l * .8, 1.1, m.high < 1.6 ? 3.4 : v0) : v0;
  m.r = turn(m.r, want, (land && l < 7 ? 4.5 : 1.9) * dt);
  const double off = std::fabs(wrapPi(want - m.r));
  m.v += clamp(goal * (land && off > 1 ? .55 : 1) - m.v, -5.5 * dt, 5 * dt);
  const double y0 = s.st.ground(m.x, m.z);
  m.x = clamp(m.x + m::sin(m.r) * m.v * dt, -372, 372);
  m.z = clamp(m.z + m::cos(m.r) * m.v * dt, -372, 372);
  m.alt += y0 - s.st.ground(m.x, m.z); // it keeps its height when the land falls away below it
  const double up = land ? std::min(m.high, std::max(0., (l - .5) * .46)) : m.high;
  m.rise += clamp((up - m.alt) * 2.4 - m.rise, -7 * dt, 7 * dt);
  m.rise = clamp(m.rise, -3., 3.2);
  m.alt = std::max(land && l < 1.6 ? 0. : .35, m.alt + m.rise * dt);
  m.an = "fly";
  if (!land) {
    if (me > 52 || (m.tm < -60 && me > 46)) s.mobs.erase(m.id);
    return;
  }
  if (l > .9 || m.alt > .16) return;
  m.alt = m.rise = 0;
  m.v = std::min(m.v, .6);
  m.inbound = Startled;
  m.st = m.an = "eat";
  m.tm = 1.4 + R() * 2;
  m.hx = m.x;
  m.hz = m.z;
  m.aw = 0;
  m.calm = s.clock + 2.5;
}
/** a few times an hour a flock that belongs in this kind of land flies in, or only passes over. They have their own count, so they never stand
 *  in the way of other game */
void Wild::flocks(const Players& on) {
  if (s.clock < next || s.speed != 1 || (s.w.kind == Sky::Blizzard && s.w.wind > .55)) return;
  Rng& R = s.R;
  next = s.clock + 6;
  int n = 0;
  for (const auto& [id, m] : s.mobs)
    if (m->d->brain == "bird")
      for (const Player* p : on)
        if (dist(p->x, p->z, m->x, m->z) < 70) {
          n++;
          break;
        }
  if (n > 5) return;
  Player& p = *on[ifloor(R() * on.size())];
  if (s.st.roofAt(p.x, p.z, p.y) && R() < .6) return;
  struct Way {
    Range* r;
    Vec2d at;
    double k;
  };
  std::vector<Way> l;
  auto quiet_ = [&](const Str& k) {
    Range* r = nullptr;
    for (Range& q : ranges)
      if (q.k == k && q.n > 0 && q.live.empty() && s.clock > q.wait && s.t >= q.from &&
          (!r || dist(q.x, q.z, p.x, p.z) < dist(r->x, r->z, p.x, p.z)))
        r = &q;
    return r && about(*r) ? r : nullptr;
  };
  for (const Habitat& h : D.habitats) {
    if (MOB(h.k).brain != "bird") continue;
    Range* r = quiet_(h.k);
    if (!r) continue;
    Mob m; // not yet of this world, only to ask for a place
    m.k = h.k;
    m.d = &MOB(h.k);
    Vec2d at;
    const double lo = std::max(8.2, m.d->sight * .6 + 1.2);
    if (perch(m, p.x, p.z, lo, lo + 5.5, true, at)) l.push_back({r, at, longed(h.k)});
  }
  if (l.empty()) // no land of theirs close by: these are content anywhere
    for (const char* k : {"raven", "ptarmigan", "snowyowl", "grouse"})
      if (Range* r = quiet_(k)) {
        Mob m;
        m.k = k;
        m.d = &MOB(k);
        Vec2d at;
        if (perch(m, p.x, p.z, 8.2, 14, false, at)) l.push_back({r, at, longed(k)});
      }
  const bool pass = l.empty() || R() < .1;
  if (pass) { // high over the land it does not matter what lies below
    l.clear();
    for (const char* k : {"raven", "eagle", "crane", "swan", "duck"})
      if (Range* r = quiet_(k)) l.push_back({r, {}, longed(k)});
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
  const double a = R() * 2 * PI, off = (R() - .5) * 14, far = 46;
  const Vec2d to = pass ? Vec2d{p.x - m::sin(a) * 70 + m::cos(a) * off, p.z - m::cos(a) * 70 - m::sin(a) * off} : y->at;
  const MobDef& d = MOB(y->r->k);
  const int pack = d.herd || y->r->n > 1 ? s.next : 0;
  const double high = cruise(y->r->k);
  Mob* lead = nullptr;
  for (int i = 0; i < std::min(y->r->n, 6); i++) {
    const double b = i * 2.4, e = i ? .9 + i * (d.r + .4) : 0;
    Mob& m = s.spawn(y->r->k, clamp(p.x + m::sin(a) * far + m::sin(b) * e * 1.5, -368, 368),
                     clamp(p.z + m::cos(a) * far + m::cos(b) * e * 1.5, -368, 368));
    m.pack = pack;
    m.range = y->r->id;
    m.st = m.an = "fly";
    m.inbound = pass ? Passing : Settling;
    m.alt = high * (.9 + R() * .2);
    m.v = d.run * .7;
    y->r->live.push_back(m.id);
    if (!lead) lead = &m;
  }
  guide(*lead, pass ? Passing : Settling, to, high);
  for (int id : y->r->live)
    if (Mob* m = s.mob(id)) m->r = m::atan2(m->tx - m->x, m->tz - m->z);
  next = s.clock + (55 + R() * 70) / s.D->wild;
}
