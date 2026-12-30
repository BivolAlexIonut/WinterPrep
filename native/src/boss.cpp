#include "sim.h"
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
static double face(double x0, double z0, double x, double z) { return m::atan2(x - x0, z - z0); }
/** beasts that fight from the air until they tire */ static bool soars(const Str& id) { return id == "nattravn" || id == "hraesvelg"; }
constexpr double SEG = .92;
constexpr int SEGS = 12;

// ---------------------------------------------------------------- the ritual
Str riteWhy(const BossDef& b, const World& w, const WorldState& st, double t, double x, double z) {
  if (t < b.from) return fmt("The stone is silent. Try again from day %d", dayOf(b.from + .49));
  if (b.when == "night" && !isNight(t)) return "It only answers at night";
  bool home = false;
  st.structsNear(x, z, 13, [&](const Struct& s) {
    if (!s.ever && (s.d->kind == Kind::Edge || s.d->kind == Kind::Cell)) home = true;
  });
  if (home) return "Too close to a house. Carry the stone further out";
  if (b.place == "forest" && w.forest(x, z) < .4) return "The stone must stand in thick forest";
  if (b.place == "high" && w.height(x, z) < 11) return "The stone must stand high on the fell";
  if (b.place == "shore") {
    bool wet = std::fabs(w.sea(x, z)) < 20;
    for (int i = 0; i < 16 && !wet; i++)
      wet = w.isWater(x + m::sin(i * .7854) * (i > 7 ? 9 : 17), z + m::cos(i * .7854) * (i > 7 ? 9 : 17));
    if (!wet) return "The stone must stand close to the water";
  }
  return "";
}
void Court::call(Player& p, const J& c) {
  Struct* q = s.st.get(c["id"].i());
  const BossDef* b = ::D.bosses.get(c["b"].str());
  auto no = [&](const Str& x) { s.toast(x, p.id, "warn"); };
  if (!q || q->t != "ritestone" || !b || dist(q->x, q->z, p.x, p.z) > 6) return;
  if (rite.d || busy()) return no("One at a time");
  const Str why = riteWhy(*b, *s.world, s.st, s.t, q->x, q->z);
  if (!why.empty()) return no(why);
  if (!b->side)
    for (const auto& [k, d] : ::D.bosses.list) {
      if (k == b->id) break;
      if (!d.side && !kills(k)) return no("Something else stands before this one: " + MOB(k).name);
    }
  if (!s.owns(p, b->offer)) return no("The offering is not complete");
  s.spend(p, b->offer);
  rite = {b, q->x, q->z, s.clock + 6.5, p.id, q->id};
  s.fx("rite", q->x, q->z, J::obj({{"b", b->id}, {"t", 6.5}, {"id", q->id}}));
  s.toast("The bowl fills with light. " + MOB(b->id).name + " has heard you", "", "rune");
  s.bump("rites");
  s.xp(p, 10);
}
Mob* Court::summon(const Str& k, double x, double z) {
  const BossDef* b = ::D.bosses.get(k);
  if (!b) return nullptr;
  double bx = x, bz = z;
  bool ok = false;
  Player* p = nullptr;
  for (Player* q : s.online())
    if (!q->dead && (!p || dist(q->x, q->z, x, z) < dist(p->x, p->z, x, z))) p = q;
  const double a0 = p ? face(p->x, p->z, x, z) : 0, R = b->body == "kraken" ? 4.5 : 6;
  for (int i = 0; i < 40 && !ok; i++) {
    const double a = a0 + (i % 2 ? -1 : 1) * (i / 2) * .32, d = R + i * .1, u = x + m::sin(a) * d, v = z + m::cos(a) * d;
    if (clear(u, v, std::min(1.2, MOB(k).r))) {
      bx = u;
      bz = v;
      ok = true;
    }
  }
  Mob& m = s.spawn(k, bx, bz);
  m.keep = true;
  m.hx = x;
  m.hz = z;
  m.an = "idle";
  if (p) m.r = face(bx, bz, p->x, p->z);
  auto f = std::make_unique<Fight>();
  f->mob = m.id;
  f->d = b;
  f->hx = x;
  f->hz = z;
  f->t = 2.4;
  f->woke = true;
  f->air = soars(k);
  f->hp = m.hp;
  if (b->body == "lindorm" || b->body == "kraken") m.alt = -4;
  fights.push_back(std::move(f));
  s.send(J::obj({{"m", "boss"}, {"on", 1}, {"id", m.id}, {"k", k}, {"name", m.d->name}, {"title", b->title}, {"side", b->side}}));
  s.fx("roar", bx, bz, J::obj({{"k", k}, {"big", 1}}));
  s.fx("arrive", bx, bz, J::obj({{"b", k}}));
  s.flags["bs_" + k] = 1;
  tell();
  return &m;
}
int Court::kills(const Str& k) const {
  auto i = s.flags.find("bk_" + k);
  return i == s.flags.end() ? 0 : (int)i->second;
}
bool Court::busy() const {
  for (const auto& f : fights)
    if (!f->d->side) return true;
  return false;
}
Court::Fight* Court::of(int id) const {
  for (const auto& f : fights)
    if (f->mob == id) return f.get();
  return nullptr;
}
bool Court::clear(double x, double z, double r) const {
  const World& w = *s.world;
  if (std::fabs(x) > 350 || std::fabs(z) > 350 || (w.isWater(x, z) && w.ice(x, z, s.t) < .7) || w.slope(x, z) > 1.1) return false;
  const Vec2d c = s.st.collide(x, z, r);
  return dist(c.x, c.z, x, z) < .05;
}
int Court::alive(const Fight& f) const {
  int n = 0;
  for (int id : f.crew)
    if (const Mob* m = s.mob(id); m && m->st != "dead") n++;
  return n;
}

// ---------------------------------------------------------------- telling people, then doing it
void Court::sign(const char* sh, double x, double z, double a, double r, double len, double t, const Str& k) {
  s.send(
      J::obj({{"m", "tele"}, {"s", sh}, {"x", r2(x)}, {"z", r2(z)}, {"a", r2(a)}, {"r", r2(r)}, {"l", r2(len)}, {"t", r2(t)}, {"k", k}}));
}
/** start a move that lands after t seconds */
void Court::pose(Mob& m, const Str& an, double t) {
  m.an = "act";
  m.since = s.clock;
  s.send(J::obj({{"m", "pose"}, {"id", m.id}, {"an", an}, {"t", r2(t)}}));
}
void Court::blow(double wait, double x, double z, double r, double dmg, int by, const Str& k, const Str& zn) {
  blows.push_back({s.clock + wait, x, z, r, dmg, k, zn, by});
}
void Court::bolt(double x, double z, double a, const BossMove& v, int by) {
  Bolt b;
  b.id = nid++;
  b.x = x;
  b.z = z;
  b.vx = m::sin(a) * v.v;
  b.vz = m::cos(a) * v.v;
  b.life = v.life;
  b.dmg = v.dmg;
  b.i = v.i;
  b.zone = v.zone;
  b.by = by;
  bolts.push_back(b);
  s.send(
      J::obj({{"m", "bolt"}, {"id", b.id}, {"x", r2(x)}, {"z", r2(z)}, {"vx", r2(b.vx)}, {"vz", r2(b.vz)}, {"l", r2(b.life)}, {"i", b.i}}));
}
void Court::zone(double x, double z, double r, const Str& k, double dmg, int by) {
  if (zones.size() > 26) return;
  for (const Zone& q : zones)
    if (dist(q.x, q.z, x, z) < r * .6) return;
  Zone q;
  q.id = nid++;
  q.x = x;
  q.z = z;
  q.r = r;
  q.k = k;
  q.dmg = dmg;
  q.by = by;
  q.until = s.clock + (k == "fire" ? 7 : k == "ink" ? 6 : 8);
  zones.push_back(q);
  s.send(J::obj({{"m", "zone"}, {"id", q.id}, {"x", r2(x)}, {"z", r2(z)}, {"r", r2(r)}, {"t", q.until - s.clock}, {"k", k}}));
}
void Court::shove(Player& p, double x, double z, double v) {
  if (p.f & F_DODGE || p.sleep) return;
  const double a = face(x, z, p.x, p.z);
  s.send(J::obj({{"m", "shove"}, {"x", r2(m::sin(a) * v)}, {"z", r2(m::cos(a) * v)}}), p.id);
}
void Court::strike(Mob& m, double x, double z, double r, double dmg, const Str&) {
  for (Player* p : s.online())
    if (!p->dead && !p->down && dist(p->x, p->z, x, z) < r + .25 && p->y < s.st.ground(x, z) + 2.6) {
      s.hurt(*p, dmg, m.d->name, false, &m);
      if (r > 1.6) shove(*p, x, z, 6);
    }
  wreck(m, x, z, r, dmg * (of(m.id) && of(m.id)->d->wreck ? 3 : 1.4));
}
void Court::wreck(Mob& m, double x, double z, double r, double n) {
  std::vector<int> l;
  s.st.structsNear(x, z, r + .8, [&](const Struct& q) {
    if (!q.ever && !q.d->hidden && !q.d->noburn && !q.l &&
        (q.d->kind == Kind::Edge || (q.d->kind == Kind::Free && q.d->hasBox && q.d->box[0] > .2 && q.d->cat != "Camp")) && l.size() < 3)
      l.push_back(q.id);
  });
  const double hp = m.hp;
  for (int id : l)
    if (s.st.get(id)) s.batter(id, n, m);
  if (m.st != "dead") m.hp = std::max(m.hp, hp - 20);
}
/** push forward; false when something solid is in the way. Big ones go through trees */
bool Court::barge(Fight& f, Mob& m, double a, double l) {
  const double sx = m::sin(a), sz = m::cos(a), r = m.d->r;
  if (r > 1 || f.d->wreck) {
    int hit = -1;
    s.world->near(m.x + sx * (r + .4), m.z + sz * (r + .4), r + .9, [&](const Node& n) {
      if (n.d->tree && !s.st.gone(n.id) && dist(n.x, n.z, m.x + sx * r * .6, m.z + sz * r * .6) < r + n.d->r * n.s + .3) hit = n.id;
    });
    if (hit >= 0) {
      s.fell(hit, a);
      f.hits++;
      if (f.d->id == "brakar" || f.d->id == "fenrir" || f.d->id == "marebukk") return false;
    }
  }
  const double nx = m.x + sx * l, nz = m.z + sz * l;
  if (s.world->isWater(nx, nz) && s.world->ice(nx, nz, s.t) < .5) return false;
  const Pos q = s.st.moveMob(m.x, m.z, sx * l, sz * l, std::min(.9, r));
  const double went = (q.x - m.x) * sx + (q.z - m.z) * sz;
  m.x = q.x;
  m.z = q.z;
  return went > l * .35;
}

// ---------------------------------------------------------------- what a hit does to them
double Court::soften(Mob& m, double n, double knock) {
  if (m.d->brain == "minion" || m.d->brain == "arm" || m.d->brain == "shade") return n;
  Fight* f = of(m.id);
  if (!f) return n;
  if (f->st == "come" || f->st == "shift" || hidden(m)) return 0;
  if (f->st == "prowl") {
    f->st = "come";
    f->t = 1.2;
    f->woke = true;
    s.send(J::obj({{"m", "boss"}, {"on", 1}, {"id", m.id}, {"k", m.k}, {"name", m.d->name}, {"title", f->d->title}, {"side", true}}));
    s.flags["bs_" + m.k] = 1;
    tell();
    s.fx("roar", m.x, m.z, J::obj({{"k", m.k}, {"big", 1}}));
  }
  const int on = (int)s.online().size();
  n /= 1 + .6 * std::max(0, on - 1);
  if (f->st == "stun") return n * (m.k == "jutul" ? 2.1 : 1.35);
  f->poise += n * (1 + knock * .8);
  if (f->poise > m.d->hp * .16) {
    f->poise = 0;
    f->st = "stun";
    f->t = m.k == "jutul" ? 6.5 : 2.6;
    f->mv = -1;
    m.an = "stagger";
    m.v = 0;
    if (m.alt > 0) m.alt = 0;
    if (f->air) f->air = 0, f->shots = 0;
    s.fx("stagger", m.x, m.z, J::obj({{"id", m.id}}));
  }
  return n;
}
bool Court::hidden(const Mob& m) const { return m.alt < -.9; }
double Court::gap(const Mob& m, double x, double z, double& hx, double& hz) const {
  hx = m.x;
  hz = m.z;
  double b = dist(x, z, m.x, m.z) - m.d->r;
  if (m.d->brain != "boss") return b;
  const Fight* f = of(m.id);
  if (!f || f->d->body != "lindorm") return b;
  for (size_t i = 2; i < f->trail.size(); i++) {
    const double d = dist(x, z, f->trail[i].x, f->trail[i].z) - .62 * f->d->scale;
    if (d < b) {
      b = d;
      hx = f->trail[i].x;
      hz = f->trail[i].z;
    }
  }
  return b;
}

// ---------------------------------------------------------------- one mind
Player* Court::prey(Fight& f, Mob& m) {
  Player* p = s.player(m.tgt);
  if (p && (!p->on || p->dead || p->down || dist(p->x, p->z, m.x, m.z) > 60)) p = nullptr;
  Player* n = s.target(m, 80);
  if (!p || (n && n != p && dist(n->x, n->z, m.x, m.z) < dist(p->x, p->z, m.x, m.z) * .55)) p = n;
  if (p) m.tgt = p->id;
  (void)f;
  return p;
}
int Court::pick(Fight& f, Mob& m, double l) {
  double sum = 0;
  std::vector<std::pair<int, double>> c;
  for (size_t i = 0; i < f.d->moves.size(); i++) {
    const BossMove& v = f.d->moves[i];
    if (v.p > f.phase) continue;
    auto r = f.cd.find((int)i);
    if (r != f.cd.end() && r->second > s.clock) continue;
    const bool close = in(v.k, {"melee", "combo"});
    if (l < v.near || l > (close ? v.r + 3.2 : v.far)) continue;
    if (soars(f.d->id) && (f.air ? !in(v.k, {"dive", "volley", "rain"}) : v.k == "dive")) continue;
    if (v.k == "arms" && (alive(f) || m.alt > -.9)) continue;
    if (f.d->body == "kraken" && v.k != "arms" && m.alt < -.9) continue;
    if ((v.k == "summon" || v.k == "clones") && alive(f) >= std::min(v.cap, v.n + 1)) continue;
    const double w = v.w * ((int)i == f.last ? .35 : 1);
    c.push_back({(int)i, w});
    sum += w;
  }
  double q = s.R() * sum;
  for (const auto& [i, w] : c)
    if ((q -= w) <= 0) return i;
  return c.empty() ? -1 : c.back().first;
}
void Court::rest(Fight& f, Mob& m, double k) {
  f.st = "hunt";
  f.mv = -1;
  f.rest = std::max(.25, (.85 - f.phase * .2 - f.d->from * .016)) * k * (.75 + s.R() * .5);
  f.t = 0;
  m.v = 0;
  if (soars(f.d->id) && f.air && ++f.shots >= 3) {
    f.air = 0;
    f.shots = 0;
    f.spin = 7.5;
  }
}
void Court::begin(Fight& f, Mob& m, int i, Player& p) {
  const BossMove& v = f.d->moves[i];
  f.mv = f.last = i;
  f.st = "wind";
  f.t = v.t;
  f.n = 0;
  f.bit = false;
  f.tick = 0;
  f.cd[i] = s.clock + v.cd * (1 - .15 * f.phase) + v.t;
  double x = p.x, z = p.z;
  if (v.lead || v.k == "charge") {
    x += p.vx * .25;
    z += p.vz * .25;
  }
  f.a = face(m.x, m.z, x, z);
  f.tx = x;
  f.tz = z;
  const double l = dist(x, z, m.x, m.z);
  pose(m, v.an.empty() ? Str("attack") : v.an == "roar" && m.d->rig == "wolf" ? Str("howl") : v.an, v.t);
  if (v.k != "volley" || v.spread < 5) m.r = turn(m.r, f.a, 1.1);
  if (v.k == "melee" || v.k == "combo") sign("cone", m.x, m.z, f.a, v.r, v.arc, v.t, "");
  else if (v.k == "charge" || v.k == "dive") {
    f.far = std::min(v.len, std::max(6., l + 4));
    sign("line", m.x, m.z, f.a, v.r, f.far, v.t, v.zone);
  } else if (v.k == "leap") sign("circle", x, z, 0, v.r, 0, v.t + .45, "");
  else if (v.k == "slam") {
    const double d = m.d->r + v.r * .55;
    f.tx = m.x + m::sin(f.a) * d;
    f.tz = m.z + m::cos(f.a) * d;
    sign("circle", f.tx, f.tz, 0, v.r, 0, v.t, v.zone);
  } else if (v.k == "breath") sign("cone", m.x, m.z, f.a, v.r, v.arc, v.t, v.i);
  else if (v.k == "ring" || v.k == "gust") sign("circle", m.x, m.z, 0, 1.6, 0, v.t, "ring");
  else if (v.k == "rain" || v.k == "zone") {
  } else if (v.k == "crack") sign("line", m.x, m.z, f.a, v.r * .5, 2 + v.n * v.r * 1.15, v.t, v.i);
  else if (v.k == "blink") s.fx("vanish", m.x, m.z, J::obj({{"id", m.id}, {"k", m.k}}));
  if (in(v.k, {"charge", "leap", "slam", "dive"})) s.fx("growl", m.x, m.z, J::obj({{"k", m.k}}));
  if (in(v.k, {"rain", "summon", "breath", "ring", "arms", "clones"}))
    s.fx(v.an == "play" ? "music" : "roar", m.x, m.z, J::obj({{"k", m.k}}));
}
void Court::act(Fight& f, Mob& m, Player* p, double dt) {
  const BossMove& v = f.d->moves[f.mv];
  const double dm = v.dmg;
  auto near = [&](double r, double arc, double a) {
    for (Player* q : s.online())
      if (!q->dead && !q->down && std::fabs(q->y - s.st.ground(m.x, m.z)) < 2.6) {
        const double d = dist(q->x, q->z, m.x, m.z);
        if (d < r + .2 && (d < m.d->r + .4 || std::fabs(wrapPi(face(m.x, m.z, q->x, q->z) - a)) < arc)) {
          s.hurt(*q, dm * (.92 + s.R() * .16), m.d->name, false, &m);
          if (r > 3) shove(*q, m.x, m.z, 5);
        }
      }
  };
  f.t -= dt;
  if (v.k == "melee" || v.k == "combo") {
    if (!f.bit) {
      f.bit = true;
      if (v.lunge) barge(f, m, f.a, .9);
      near(v.r, v.arc * .62 + .1, f.a);
      if (!v.zone.empty()) zone(m.x + m::sin(f.a) * v.r * .7, m.z + m::cos(f.a) * v.r * .7, 1.4, v.zone, dm * .1, m.id);
      if (v.r > 3.6) {
        s.fx("smash", m.x + m::sin(f.a) * v.r * .7, m.z + m::cos(f.a) * v.r * .7);
        wreck(m, m.x + m::sin(f.a) * v.r * .6, m.z + m::cos(f.a) * v.r * .6, 1.6, dm * 1.6);
      }
      f.t = .22;
    }
    if (f.t > 0) return;
    if (++f.n < v.n && p) {
      f.bit = false;
      f.st = "wind";
      f.t = v.t * .8;
      f.a = face(m.x, m.z, p->x, p->z);
      m.r = turn(m.r, f.a, 1.6);
      pose(m, v.an == "slash" ? (f.n % 2 ? "slash2" : "slash") : v.an, f.t);
      barge(f, m, f.a, .7);
      sign("cone", m.x, m.z, f.a, v.r, v.arc, f.t, "");
      return;
    }
    return rest(f, m, v.k == "combo" ? 1.5 : 1);
  }
  if (v.k == "charge" || v.k == "dive") {
    const bool fly = v.k == "dive";
    if (!f.bit) {
      f.bit = true;
      f.tick = 0;
      f.crew.erase(std::remove_if(f.crew.begin(), f.crew.end(), [&](int id) { return !s.mob(id); }), f.crew.end());
      m.an = fly ? "fly" : "run";
      f.hits = 0;
      f.high = false;
    }
    const double st = v.v * dt;
    m.r = f.a;
    m.v = v.v;
    bool ok = true;
    if (fly) {
      m.x += m::sin(f.a) * st;
      m.z += m::cos(f.a) * st;
      const double k = clamp((f.tick + st) / f.far);
      m.alt = 4.2 - 3.7 * m::sin(PI * std::min(1., k * 1.1));
    } else
      for (int i = 0; i < 2 && ok; i++) ok = barge(f, m, f.a, st / 2);
    f.tick += st;
    if (!v.zone.empty()) zone(m.x, m.z, 1.5, v.zone, dm * .1, m.id);
    for (Player* q : s.online())
      if (!q->dead && !q->down && dist(q->x, q->z, m.x, m.z) < v.r + m.d->r * .5 + .3 && !f.high && (!fly || m.alt < 2.6)) {
        f.high = true;
        s.hurt(*q, dm, m.d->name, false, &m);
        shove(*q, m.x - m::sin(f.a), m.z - m::cos(f.a), 8);
      }
    if (!ok) {
      s.fx("crash", m.x + m::sin(f.a) * m.d->r, m.z + m::cos(f.a) * m.d->r, J::obj({{"a", f.a}}));
      f.st = "stun";
      f.t = 2.2;
      m.an = "stagger";
      m.v = 0;
      s.fx("stagger", m.x, m.z, J::obj({{"id", m.id}}));
      return;
    }
    if (f.tick < f.far) return;
    m.v = 0;
    if (++f.n < v.n && p) {
      f.bit = false;
      f.st = "wind";
      f.t = v.t * .72;
      f.a = face(m.x, m.z, p->x + p->vx * .2, p->z + p->vz * .2);
      f.far = std::min(v.len, std::max(7., dist(p->x, p->z, m.x, m.z) + 5));
      sign("line", m.x, m.z, f.a, v.r, f.far, f.t, v.zone);
      return;
    }
    return rest(f, m, fly ? 1.1 : 1.3);
  }
  if (v.k == "leap") {
    constexpr double T = .45;
    if (!f.bit) {
      f.bit = true;
      f.tick = 0;
      f.far = dist(m.x, m.z, f.tx, f.tz);
    }
    f.tick += dt;
    const double k = std::min(1., f.tick / T);
    const double st = f.far / T * dt;
    if (dist(m.x, m.z, f.tx, f.tz) > st) {
      m.x += m::sin(f.a) * st;
      m.z += m::cos(f.a) * st;
    }
    m.alt = m::sin(PI * k) * (1.6 + m.d->r);
    m.r = f.a;
    if (k < 1) return;
    m.alt = 0;
    const Vec2d c = s.st.collide(m.x, m.z, std::min(.9, m.d->r));
    m.x = c.x;
    m.z = c.z;
    strike(m, m.x, m.z, v.r, dm, "");
    s.fx("smash", m.x, m.z);
    return rest(f, m, 1.1);
  }
  if (v.k == "slam") {
    if (!f.bit) {
      f.bit = true;
      strike(m, f.tx, f.tz, v.r, dm, "");
      s.fx("smash", f.tx, f.tz);
      if (v.wave) {
        Wave w;
        w.x = f.tx;
        w.z = f.tz;
        w.r = v.r * .6;
        w.end = 12;
        w.v = 8.5;
        w.dmg = dm * .55;
        w.by = m.id;
        waves.push_back(w);
        s.send(J::obj({{"m", "wave"}, {"x", r2(w.x)}, {"z", r2(w.z)}, {"r", r2(w.r)}, {"e", w.end}, {"v", w.v}}));
      }
      if (!v.zone.empty())
        for (int i = 0; i < 3; i++) zone(f.tx + m::sin(i * 2.1) * v.r * .5, f.tz + m::cos(i * 2.1) * v.r * .5, 1.5, v.zone, dm * .1, m.id);
      f.t = .4;
    }
    if (f.t > 0) return;
    if (++f.n < v.n && p) {
      f.bit = false;
      f.st = "wind";
      f.t = v.t * .85;
      f.a = face(m.x, m.z, p->x, p->z);
      m.r = turn(m.r, f.a, 1.2);
      const double d = m.d->r + v.r * .55;
      f.tx = m.x + m::sin(f.a) * d;
      f.tz = m.z + m::cos(f.a) * d;
      pose(m, v.an, f.t);
      sign("circle", f.tx, f.tz, 0, v.r, 0, f.t, v.zone);
      return;
    }
    return rest(f, m, v.n > 1 ? 2.6 : 1.2);
  }
  if (v.k == "ring" || v.k == "gust") {
    if (!f.bit) {
      f.bit = true;
      Wave w;
      w.x = m.x;
      w.z = m.z;
      w.r = .8;
      w.end = v.r;
      w.v = v.v;
      w.dmg = dm;
      w.by = m.id;
      waves.push_back(w);
      s.send(J::obj({{"m", "wave"}, {"x", r2(w.x)}, {"z", r2(w.z)}, {"r", w.r}, {"e", w.end}, {"v", w.v}}));
      s.fx("smash", m.x, m.z);
      f.t = .55;
    }
    if (f.t > 0) return;
    if (++f.n < v.n) {
      f.bit = false;
      return;
    }
    return rest(f, m);
  }
  if (v.k == "volley") {
    if (f.t > 0) return;
    if (p && v.spread < 5) {
      const double fl = dist(p->x, p->z, m.x, m.z) / v.v, k = v.lead ? std::min(.9, fl) : 0;
      f.a = face(m.x, m.z, p->x + p->vx * k, p->z + p->vz * k);
      m.r = turn(m.r, f.a, .8);
    }
    const double r0 = m.d->r + .4;
    for (int i = 0; i < v.n; i++) {
      const double a = f.a + (v.n > 1 ? (i / (double)(v.spread > 6.2 ? v.n : v.n - 1) - .5) * v.spread : 0) + f.n * v.turn +
                       (v.i == "note" && v.spread < 6 ? PI + (f.n % 2 ? .5 : -.4) : 0);
      bolt(m.x + m::sin(a) * r0, m.z + m::cos(a) * r0, a, v, m.id);
    }
    s.fx("loose", m.x, m.z, J::obj({{"i", v.i}}));
    if (v.dmg && f.d->id == "huldra")
      for (int id : f.crew)
        if (Mob* q = s.mob(id); q && q->d->brain == "shade" && p) {
          BossMove w = v;
          w.dmg = v.dmg * .4;
          for (int i = -1; i < 2; i++) {
            const double a = face(q->x, q->z, p->x, p->z) + i * .22;
            bolt(q->x, q->z, a, w, m.id);
          }
          q->an = "throw";
          q->since = s.clock;
        }
    if (++f.n < v.m) {
      f.t = v.gap;
      if (v.an == "bow") pose(m, "bow", v.gap);
      return;
    }
    return rest(f, m);
  }
  if (v.k == "rain" || v.k == "zone") {
    if (!p) return rest(f, m);
    for (int i = 0; i < v.n; i++) {
      const double w = i * (v.hunt ? .28 : .13);
      double x, z;
      if (i == 0 || (v.hunt && i < 3)) {
        x = p->x + p->vx * w * .8;
        z = p->z + p->vz * w * .8;
      } else {
        const double a = s.R() * 6.283, d = 1.6 + std::sqrt(s.R()) * (v.k == "zone" ? 5 : 8.5);
        x = p->x + m::sin(a) * d;
        z = p->z + m::cos(a) * d;
      }
      sign("circle", x, z, 0, v.r, 0, v.t + w, v.i);
      blow(v.t + w, x, z, v.r, dm, m.id, v.i, v.k == "zone" ? v.i : v.zone);
    }
    return rest(f, m, 1.35);
  }
  if (v.k == "crack") {
    if (!f.bit) {
      f.bit = true;
      f.n = 0;
      s.fx("smash", m.x + m::sin(f.a) * m.d->r, m.z + m::cos(f.a) * m.d->r);
    }
    for (int i = 0; i < v.n; i++) {
      const double d = m.d->r + 1 + i * v.r * 1.15;
      blow(.05 + i * .075, m.x + m::sin(f.a) * d, m.z + m::cos(f.a) * d, v.r, dm, m.id, v.i);
    }
    return rest(f, m, 1.2);
  }
  if (v.k == "summon" || v.k == "clones") {
    for (int i = 0; i < v.n && alive(f) < v.cap; i++) {
      for (int t = 0; t < 14; t++) {
        const double a = s.R() * 6.283, d = (v.k == "clones" ? 4 : m.d->r + 2.5) + s.R() * 3, x = m.x + m::sin(a) * d,
                     z = m.z + m::cos(a) * d;
        if (!clear(x, z, .5)) continue;
        if (Mob* q = helper(f, v.i, x, z)) {
          if (p) q->tgt = p->id;
          if (v.i == "wolf" || v.i == "wolverine") {
            q->st = "chase";
            q->tm = 30;
          }
        }
        break;
      }
    }
    if (v.k == "clones" && alive(f)) {
      const int id = f.crew[ifloor(s.R() * f.crew.size())];
      if (Mob* q = s.mob(id)) {
        std::swap(q->x, m.x);
        std::swap(q->z, m.z);
        s.fx("vanish", q->x, q->z, J::obj({{"id", 0}, {"k", m.k}}));
        s.fx("vanish", m.x, m.z, J::obj({{"id", 0}, {"k", m.k}}));
      }
    }
    return rest(f, m, 1.2);
  }
  if (v.k == "blink") {
    if (!f.bit) {
      f.bit = true;
      if (p)
        for (int t = 0; t < 24; t++) {
          const double a = v.away ? face(p->x, p->z, m.x, m.z) + (s.R() - .5) * 2.4 : p->r + PI + (s.R() - .5) * .9,
                       d = v.away ? 9 + s.R() * 4 : m.d->r + 1.6, x = p->x + m::sin(a) * d, z = p->z + m::cos(a) * d;
          if (!clear(x, z, std::min(.8, m.d->r)) && t < 23) continue;
          m.x = x;
          m.z = z;
          break;
        }
      m.v = 0;
      s.fx("vanish", m.x, m.z, J::obj({{"id", m.id}, {"k", m.k}, {"in", 1}}));
      if (!dm || !p) return rest(f, m, .5);
      f.a = face(m.x, m.z, p->x, p->z);
      m.r = f.a;
      pose(m, v.an, .55);
      sign("cone", m.x, m.z, f.a, v.r, 1.2, .55, "");
      f.t = .55;
      return;
    }
    if (f.t > 0) return;
    near(v.r, .8, f.a);
    return rest(f, m);
  }
  if (v.k == "breath") {
    if (!f.bit) {
      f.bit = true;
      f.t = v.d;
      f.tick = 0;
    }
    if (p) {
      const double e = wrapPi(face(m.x, m.z, p->x, p->z) - f.a);
      f.a += clamp(e, -.55 * dt, .55 * dt);
    }
    m.r = f.a;
    f.tick -= dt;
    if (f.tick <= 0) {
      f.tick = .3;
      near(v.r, v.arc, f.a);
      s.send(J::obj({{"m", "breath"},
                     {"x", r2(m.x)},
                     {"z", r2(m.z)},
                     {"a", r2(f.a)},
                     {"r", v.r},
                     {"w", v.arc},
                     {"k", v.i},
                     {"y", r2(m.d->r * 1.5)}}));
      if (v.i == "fire" && s.R() < .4) {
        const double d = 2 + s.R() * (v.r - 3);
        zone(m.x + m::sin(f.a) * d, m.z + m::cos(f.a) * d, 1.4, "fire", dm * .36, m.id);
      }
    }
    if (f.t > 0) return;
    return rest(f, m, 1.6);
  }
  if (v.k == "pull") {
    if (!f.bit) {
      f.bit = true;
      f.t = v.d;
      f.tick = 0;
    }
    f.tick -= dt;
    if (f.tick <= 0) {
      f.tick = .2;
      for (Player* q : s.online())
        if (!q->dead && !q->down && dist(q->x, q->z, m.x, m.z) < 24) { shove(*q, 2 * q->x - m.x, 2 * q->z - m.z, v.v * .5); }
      s.fx("charm", m.x, m.z, J::obj({{"k", m.k}}));
    }
    if (f.t > 0) return;
    near(3, 1.4, m.r);
    return rest(f, m, .4);
  }
  if (v.k == "burrow") {
    if (!f.bit) {
      f.bit = true;
      f.t = v.d;
      f.high = false;
      m.alt = -3;
      s.fx("dig", m.x, m.z);
    }
    if (!f.high) {
      if (p) {
        const double l = dist(p->x, p->z, m.x, m.z), st = std::min(l, 7.4 * dt);
        f.a = face(m.x, m.z, p->x, p->z);
        m.x += m::sin(f.a) * st;
        m.z += m::cos(f.a) * st;
        m.r = f.a;
      }
      if (s.tick % 3 == 0) s.fx("mole", m.x, m.z);
      if (f.t > 0) return;
      f.high = true;
      f.t = v.t;
      sign("circle", m.x, m.z, 0, v.r, 0, v.t, "dig");
      return;
    }
    if (f.t > 0) return;
    m.alt = 0;
    strike(m, m.x, m.z, v.r, dm, "");
    s.fx("smash", m.x, m.z);
    s.fx("dig", m.x, m.z);
    for (Vec2d& q : f.trail) q = {m.x, m.z};
    if (++f.n < v.n) {
      f.bit = false;
      return;
    }
    return rest(f, m, 1.5);
  }
  if (v.k == "arms") {
    f.crew.clear();
    const int n = v.n + f.phase;
    for (int i = 0; i < n && p; i++)
      for (int t = 0; t < 16; t++) {
        const double a = i * 6.283 / n + s.R() * .8, d = 4 + s.R() * 3.4, x = p->x + m::sin(a) * d, z = p->z + m::cos(a) * d;
        if (!clear(x, z, .5) && t < 15) continue;
        if (Mob* q = helper(f, v.i, x, z)) {
          q->st = "rise";
          q->tm = .9 + i * .15;
          q->an = "rise";
          sign("circle", x, z, 0, 1, 0, .8, "dig");
        }
        break;
      }
    return rest(f, m);
  }
  rest(f, m);
}
Mob* Court::helper(Fight& f, const Str& k, double x, double z) {
  Mob& m = s.spawn(k, x, z);
  m.keep = false;
  m.hx = x;
  m.hz = z;
  f.crew.push_back(m.id);
  if (k != "wolf" && k != "wolverine") m.own = "boss";
  s.fx(k == "krakenarm" ? "dig" : "poof", x, z);
  return &m;
}
void Court::mind(Mob& m, double dt) {
  const Str& br = m.d->brain;
  if (br == "minion") return minion(m, dt);
  if (br == "arm") return arm(m, dt);
  if (br == "shade") return shade(m, dt);
  Fight* fp = of(m.id);
  if (!fp) {
    s.mobs.erase(m.id);
    return;
  }
  Fight& f = *fp;
  const MobDef& d = *m.d;
  Player* p = prey(f, m);
  if (f.d->body == "lindorm") {
    if (f.trail.empty()) f.trail.assign(SEGS, {m.x, m.z});
    f.trail[0] = {m.x, m.z};
    for (int i = 1; i < SEGS; i++) {
      Vec2d &a = f.trail[i - 1], &b = f.trail[i];
      const double l = dist(a.x, a.z, b.x, b.z);
      if (const double L = SEG * f.d->scale; l > L) {
        b.x = a.x + (b.x - a.x) / l * L;
        b.z = a.z + (b.z - a.z) / l * L;
      }
    }
  }
  if (f.st == "prowl") { // not yet interested
    m.hp = std::min(d.hp, m.hp + d.hp * .02 * dt);
    Player* n = s.target(m, 14);
    if (n && !(n->f & F_SNEAK && dist(n->x, n->z, m.x, m.z) > 6)) {
      f.st = "come";
      f.t = 1.6;
      f.woke = true;
      f.hx = m.x;
      f.hz = m.z;
      m.tgt = n->id;
      s.send(J::obj({{"m", "boss"}, {"on", 1}, {"id", m.id}, {"k", m.k}, {"name", d.name}, {"title", f.d->title}, {"side", true}}));
      s.flags["bs_" + m.k] = 1;
      tell();
      s.fx("roar", m.x, m.z, J::obj({{"k", m.k}, {"big", 1}}));
      return;
    }
    if (m.tm < 0) {
      m.tm = 5 + s.R() * 6;
      const double a = s.R() * 6.283, q = s.R() * 13;
      m.tx = m.hx + m::sin(a) * q;
      m.tz = m.hz + m::cos(a) * q;
    }
    if (dist(m.x, m.z, m.tx, m.tz) > 1.2) s.wild.drive(m, m.tx, m.tz, d.walk, dt);
    else {
      m.v = 0;
      m.an = "idle";
    }
    return;
  }
  // nobody left, or everybody ran
  const bool any = p && dist(p->x, p->z, m.x, m.z) < (f.d->side ? 40 : 54);
  f.gone = any ? 0 : f.gone + dt;
  if (f.gone > (p ? 9 : 5)) return calm(f, m);
  int ph = 0;
  for (double q : f.d->phases)
    if (m.hp < d.hp * q) ph++;
  if (ph > f.phase && f.st != "come") {
    f.phase = ph;
    f.st = "shift";
    f.t = 1.8;
    f.mv = -1;
    f.poise = 0;
    m.v = 0;
    if (m.alt > 0 && !f.air) m.alt = 0;
    m.an = d.rig == "wolf" ? "howl" : "roar";
    s.fx("phase", m.x, m.z, J::obj({{"id", m.id}, {"n", ph}}));
    s.fx("roar", m.x, m.z, J::obj({{"k", m.k}, {"big", 1}}));
    for (Player* q : s.online())
      if (dist(q->x, q->z, m.x, m.z) < 5) shove(*q, m.x, m.z, 9);
    if (f.d->storm && !forced) {
      forced = true;
      s.force = Sky::Blizzard;
    }
    if (f.d->body == "kraken")
      for (int id : f.crew)
        if (Mob* q = s.mob(id)) q->hp = std::min(q->hp, 1.);
  }
  if (f.st == "come") {
    m.v = 0;
    if (f.t > 1 && f.d->body.empty())
      m.an = d.rig == "wolf" ? "howl"
             : d.rig == "lynx" || d.rig == "wolverine" || d.rig == "walrus" || d.rig == "muskox" || d.rig == "bear" || d.rig == "raven" ||
                     d.rig == "eagle" || d.rig == "boar" || d.rig == "nokk" || d.rig == "skogselg" || d.rig == "eldokse"
                 ? "look"
                 : "roar";
    else if (f.d->body.empty()) m.an = "idle";
    if (f.d->body == "lindorm" && m.alt < 0) m.alt = std::min(0., m.alt + dt * 3);
    if (f.air) m.alt = std::min(4.2, m.alt + dt * 2.6), m.an = "fly";
    if (p) m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 3);
    if ((f.t -= dt) < 0) {
      f.st = "hunt";
      f.rest = .4;
      if (!f.air && f.d->body != "kraken") m.alt = 0;
    }
    return;
  }
  if (f.st == "shift") {
    if ((f.t -= dt) < 0) rest(f, m, .4);
    return;
  }
  if (f.st == "stun") {
    m.v = 0;
    m.an = "stagger";
    if (f.d->body == "lindorm") m.alt = 0;
    if ((f.t -= dt) < 0) {
      m.an = "idle";
      rest(f, m, .7);
    }
    return;
  }
  if (!p) {
    m.v = 0;
    m.an = f.air ? "fly" : "idle";
    f.st = "hunt";
    f.mv = -1;
    if (m.alt > 0 && !f.air) m.alt = 0;
    return;
  }
  if (f.st == "wind") {
    const BossMove& v = f.d->moves[f.mv];
    m.v = 0;
    if (v.k != "volley" && v.k != "charge" && v.k != "dive") m.r = turn(m.r, f.a, dt * 6);
    else m.r = turn(m.r, f.a, dt * 9);
    if ((f.t -= dt) > 0) return;
    f.st = "act";
    f.t = 0;
  }
  if (f.st == "act") return act(f, m, p, dt);
  // between blows: keep close, or circle
  const double l = dist(p->x, p->z, m.x, m.z);
  f.rest -= dt;
  const double chill = m.chill > 0 ? .82 : 1;
  if (f.d->body == "kraken") {
    m.v = 0;
    m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 2);
    if (alive(f)) {
      m.alt = std::max(-4., m.alt - dt * 5);
      f.spin = 11 + f.phase * -1.5;
      f.rest = .3;
      return;
    }
    if (m.alt < -.9 && f.spin <= 0) {
      if (f.rest < 0) begin(f, m, 0, *p);
      return;
    }
    if (m.alt < 0) {
      if (m.alt < -3.9) {
        sign("circle", m.x, m.z, 0, 2.4, 0, .8, "dig");
        s.fx("dig", m.x, m.z);
        s.toast("The head is up", "", "good");
      }
      m.alt = std::min(0., m.alt + dt * 5);
      return;
    }
    m.an = "idle";
    f.spin -= dt;
    if (f.spin <= 0) {
      m.alt = -1;
      f.rest = 1;
      s.fx("dig", m.x, m.z);
      return;
    }
    if (f.rest < 0)
      if (const int i = pick(f, m, l); i >= 0) begin(f, m, i, *p);
    return;
  }
  if (f.air) {
    m.alt = lrp(m.alt, 4.2, dt * 3);
    m.an = "fly";
    const double a = face(p->x, p->z, m.x, m.z) + .5, tx = p->x + m::sin(a) * 9, tz = p->z + m::cos(a) * 9, q = face(m.x, m.z, tx, tz);
    m.r = turn(m.r, q, dt * 3);
    m.v = 6;
    m.x += m::sin(m.r) * 6 * dt;
    m.z += m::cos(m.r) * 6 * dt;
  } else if (soars(f.d->id)) {
    m.alt = std::max(0., m.alt - dt * 5);
    if ((f.spin -= dt) < 0) {
      f.air = 1;
      f.shots = 0;
      s.fx("flap", m.x, m.z);
    }
  }
  if (f.rest < 0)
    if (const int i = pick(f, m, l);
        i >= 0 && !(in(f.d->moves[i].k, {"melee", "combo"}) && l > f.d->moves[i].r + m.d->r * .3 + .3 && f.t < 2.2))
      return begin(f, m, i, *p);
  if (f.air) return;
  f.t += dt;
  const bool shy = in(f.d->id, {"skadi", "huldra", "fossegrim"});
  const double want = shy ? 7 : std::max(1.7, d.r + 1.1);
  if (shy && l < 4.5 && f.rest > 0) {
    s.wild.away(m, p->x, p->z, d.trot * chill, dt);
    return;
  }
  if (l > want) {
    const double ox = m.x, oz = m.z;
    s.wild.drive(m, p->x, p->z, (l > 9 || !shy ? (l > 7 ? d.run : d.trot) : d.walk) * chill, dt, false);
    if (f.d->wreck || d.r > 1) barge(f, m, m.r, .02);
    if (d.r > 1.1 && dist(ox, oz, m.x, m.z) > .1 && s.tick % (d.rig == "troll" ? 7 : 6) == 0) s.fx("stomp", m.x, m.z);
    if (m.stuck > 0 && s.tick % 10 == 0) wreck(m, m.x + m::sin(m.r) * d.r, m.z + m::cos(m.r) * d.r, 1.4, 60);
  } else {
    m.v = std::max(0., m.v - 14 * dt);
    m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 3.4);
    m.an = "idle";
  }
}
/** servants, sailors and small trolls: walk up, hit, step back */
void Court::minion(Mob& m, double dt) {
  const MobDef& d = *m.d;
  Player* p = s.target(m, 60);
  if (!p) {
    m.an = "idle";
    m.v = 0;
    if ((m.nt += dt) > 6) {
      s.fx("poof", m.x, m.z);
      s.mobs.erase(m.id);
    }
    return;
  }
  m.nt = 0;
  const bool man = d.rig == "human";
  const double l = dist(p->x, p->z, m.x, m.z);
  if (m.st == "wind") {
    m.v = 0;
    m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 3);
    if (m.tm < 0) {
      m.st = "after";
      m.tm = .5;
      if (l < d.reach + .4 && std::fabs(wrapPi(face(m.x, m.z, p->x, p->z) - m.r)) < .9) s.hurt(*p, d.dmg, "a " + lower(d.name), false, &m);
    }
    return;
  }
  if (m.st == "after") {
    m.v = 0;
    if (m.tm < 0) {
      m.st = "idle";
      m.an = "idle";
      m.cd = 1 + s.R();
    }
    return;
  }
  if (l < d.reach && m.cd < 0) {
    m.st = "wind";
    m.tm = .55;
    m.an = man ? "slash" : "attack";
    s.fx("growl", m.x, m.z, J::obj({{"k", m.k}}));
    return;
  }
  if (l > d.reach * .8) s.wild.drive(m, p->x, p->z, d.run * (l > 5 ? 1 : .8), dt, false);
  else {
    m.v = 0;
    m.an = "idle";
    m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 4);
  }
}
/** an arm of the kraken: waits, points, comes down */
void Court::arm(Mob& m, double dt) {
  const MobDef& d = *m.d;
  m.v = 0;
  Player* p = s.target(m, 40);
  if (m.st == "rise") {
    m.an = "rise";
    if (m.tm < 0) {
      m.st = "idle";
      m.cd = .4 + s.R() * 1.4;
    }
    return;
  }
  if (m.st == "wind") {
    m.an = "wind";
    if (m.tm < 0) {
      m.st = "after";
      m.tm = .9;
      m.an = "slam";
      for (Player* q : s.online())
        if (!q->dead && !q->down) {
          const double x = q->x - m.x, z = q->z - m.z, u = x * m::sin(m.r) + z * m::cos(m.r),
                       v = std::fabs(x * m::cos(m.r) - z * m::sin(m.r));
          if (u > -.3 && u < d.reach && v < 1) {
            s.hurt(*q, d.dmg, "the Kraken", false, &m);
            shove(*q, m.x, m.z, 5);
          }
        }
      for (int i = 1; i < 4; i++) s.fx("stomp", m.x + m::sin(m.r) * i * 1.9, m.z + m::cos(m.r) * i * 1.9);
      wreck(m, m.x + m::sin(m.r) * 3.5, m.z + m::cos(m.r) * 3.5, 2.4, 80);
    }
    return;
  }
  if (m.st == "after") {
    m.an = "slam";
    if (m.tm < 0) {
      m.st = "idle";
      m.cd = 1.1 + s.R() * 1.5;
    }
    return;
  }
  m.an = "idle";
  if (!p) return;
  const double l = dist(p->x, p->z, m.x, m.z);
  m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 2.4);
  if (l < d.reach + .4 && m.cd < 0) {
    m.st = "wind";
    m.tm = .95;
    m.r = face(m.x, m.z, p->x + p->vx * .3, p->z + p->vz * .3);
    sign("line", m.x, m.z, m.r, .95, d.reach, .95, "ink");
  } else if (l > d.reach + 1.5) {
    if ((m.nt += dt) > 3.2) {
      m.nt = 0;
      for (int t = 0; t < 12; t++) {
        const double a = s.R() * 6.283, q = 3.4 + s.R() * 2.4, x = p->x + m::sin(a) * q, z = p->z + m::cos(a) * q;
        if (!clear(x, z, .5)) continue;
        s.fx("dig", m.x, m.z);
        m.x = x;
        m.z = z;
        m.st = "rise";
        m.tm = .9;
        m.an = "rise";
        sign("circle", x, z, 0, 1, 0, .8, "dig");
        s.fx("dig", x, z);
        break;
      }
    }
  } else m.nt = 0;
}
void Court::shade(Mob& m, double dt) {
  Player* p = s.target(m, 40);
  if (!p) {
    s.mobs.erase(m.id);
    return;
  }
  m.r = turn(m.r, face(m.x, m.z, p->x, p->z), dt * 3);
  if (m.an == "throw" && s.clock - m.since < .6) return;
  m.nt -= dt;
  if (m.nt < 0) {
    m.nt = 2 + s.R() * 3;
    m.side = s.R() < .5 ? 1 : -1;
  }
  const double l = dist(p->x, p->z, m.x, m.z), a = face(p->x, p->z, m.x, m.z) + m.side * .4;
  s.wild.drive(m, p->x + m::sin(a) * std::max(5., l), p->z + m::cos(a) * std::max(5., l), 1.8, dt);
}
/** it loses interest */
void Court::calm(Fight& f, Mob& m) {
  if (f.d->side) {
    f.st = "prowl";
    f.gone = 0;
    f.phase = 0;
    f.mv = -1;
    m.alt = 0;
    m.v = 0;
    m.hx = m.x;
    m.hz = m.z;
    s.send(J::obj({{"m", "boss"}, {"on", 0}, {"id", m.id}, {"k", m.k}}));
    f.woke = false;
    return;
  }
  s.toast(m.d->name + " turns away. Half of what you gave lies by the stone", "", "info");
  for (const auto& [i, n] : f.d->offer)
    if (n > 1) s.dropItem(i, n / 2, f.hx + s.R() * 1.6 - .8, f.hz + s.R() * 1.6 - .8);
  s.fx("vanish", m.x, m.z, J::obj({{"id", 0}, {"k", m.k}}));
  const int id = m.id;
  end(f, false);
  s.mobs.erase(id);
}
/** helpers may stand in lists that are being walked through, so they fall with their master and are cleared away later */
void Court::end(Fight& f, bool won) {
  const int id = f.mob;
  const BossDef* d = f.d;
  for (int c : f.crew)
    if (Mob* q = s.mob(c); q && q->st != "dead" && q->own == "boss") {
      s.fx("poof", q->x, q->z);
      q->st = "dead";
      q->an = "die";
      q->tm = .8;
      q->v = 0;
    }
  s.send(J::obj({{"m", "boss"},
                 {"on", 0},
                 {"id", id},
                 {"k", d->id},
                 {"won", won},
                 {"name", MOB(d->id).name},
                 {"title", d->title},
                 {"side", d->side},
                 {"first", won && kills(d->id) == 1},
                 {"rune", d->rune}}));
  blows.erase(std::remove_if(blows.begin(), blows.end(), [&](const Blow& b) { return b.by == id; }), blows.end());
  if (forced && d->storm) {
    forced = false;
    s.force = Sky::None;
  }
  fights.erase(std::remove_if(fights.begin(), fights.end(), [&](const auto& q) { return q->mob == id; }), fights.end());
  tell();
}
void Court::killed(Mob& m, Player* p) {
  if (m.d->brain == "arm") {
    for (auto& f : fights)
      if (has(f->crew, m.id))
        if (Mob* k = s.mob(f->mob)) {
          k->hp = std::max(1., k->hp - k->d->hp * .025);
          f->hits++;
        }
    return;
  }
  Fight* f = of(m.id);
  if (!f) return;
  const BossDef& b = *f->d;
  const bool first = !kills(m.k);
  s.flags["bk_" + m.k] += 1;
  const Players on = s.online();
  const int n = std::max(1, (int)on.size());
  s.bump(b.side ? "sides" : first ? "bosses" : "again");
  (void)p;
  for (int i = 1; i < n; i++)
    for (const Drop& q : m.d->drops)
      if (q.i == "runesilver" || q.ch == 1) s.dropItem(q.i, iceil(q.lo * .6), m.x + s.R() * 2 - 1, m.z + s.R() * 2 - 1);
  if (!b.rune.empty()) {
    const Str r = "rune_" + b.rune;
    if (first)
      for (int i = 0; i < n; i++) s.dropItem(r, 1, m.x + s.R() * 2 - 1, m.z + s.R() * 2 - 1);
    else if (s.R() < .4) s.dropItem(r, 1, m.x, m.z);
  } else if (s.R() < .5) {
    std::vector<Str> l;
    for (const auto& [k, d] : ::D.bosses.list)
      if (!d.rune.empty() && kills(k)) l.push_back("rune_" + d.rune);
    for (const char* q : {"rune_mannaz", "rune_thurisaz", "rune_ansuz", "rune_ingwaz"}) l.push_back(q);
    s.dropItem(l[ifloor(s.R() * l.size())], 1, m.x, m.z);
  }
  for (Player* q : on)
    if (!q->dead) { q->kos = std::min(100., q->kos + 20); }
  s.fx("fallen", m.x, m.z, J::obj({{"b", m.k}}));
  if (b.side) nextSide = s.t + .5 + s.R() * .6;
  if (m.k == "vinterkongen" && first) s.toast("Somewhere far out on the ice, something large lets go. The wind drops", "", "rune");
  end(*f, true);
}

// ---------------------------------------------------------------- time
void Court::step(double dt) {
  if (rite.d && s.clock >= rite.at) {
    const Rite r = rite;
    rite = {};
    if (r.d) {
      summon(r.d->id, r.x, r.z);
      if (r.d->body == "kraken") s.takeAway(r.sid), s.dropItem("ritestone", 1, r.x, r.z);
    }
  }
  for (size_t i = 0; i < blows.size();) {
    if (s.clock < blows[i].at) {
      i++;
      continue;
    }
    const Blow b = blows[i];
    blows.erase(blows.begin() + i);
    Mob* m = s.mob(b.by);
    if (!m) continue;
    strike(*m, b.x, b.z, b.r, b.dmg, b.kind);
    s.fx("land", b.x, b.z, J::obj({{"i", b.kind}, {"r", b.r}}));
    if (!b.zone.empty()) zone(b.x, b.z, b.r * .9, b.zone, b.dmg * .13, b.by);
  }
  for (size_t i = 0; i < bolts.size();) {
    Bolt& b = bolts[i];
    const double nx = b.x + b.vx * dt, nz = b.z + b.vz * dt;
    bool gone = (b.life -= dt) <= 0;
    Mob* m = s.mob(b.by);
    if (!m) gone = true;
    if (m)
      for (Player* p : s.online())
        if (!p->dead && !p->down && segDist(p->x, p->z, b.x, b.z, nx, nz).d < .55 && p->y < s.st.ground(b.x, b.z) + 2.4) {
          if (p->f & F_DODGE) continue;
          s.hurt(*p, b.dmg, m->d->name, false, m);
          gone = true;
          break;
        }
    if (!gone)
      s.world->near(nx, nz, 2, [&](const Node& n) {
        if (n.d->block && !s.st.gone(n.id) && dist(n.x, n.z, nx, nz) < n.d->r * n.s + .1) gone = true;
      });
    if (!gone && !s.st.sight(b.x, b.z, nx, nz, s.st.ground(b.x, b.z))) gone = true;
    b.x = nx;
    b.z = nz;
    if (gone) {
      s.send(J::obj({{"m", "boltx"}, {"id", b.id}, {"x", r2(nx)}, {"z", r2(nz)}}));
      if (!b.zone.empty()) zone(nx, nz, 1.5, b.zone, b.dmg * .16, b.by);
      bolts.erase(bolts.begin() + i);
    } else i++;
  }
  for (size_t i = 0; i < waves.size();) {
    Wave& w = waves[i];
    const double r0 = w.r;
    w.r += w.v * dt;
    Mob* m = s.mob(w.by);
    if (m)
      for (Player* p : s.online())
        if (!p->dead && !p->down && !w.hit.count(p->id)) {
          const double d = dist(p->x, p->z, w.x, w.z);
          if (d > r0 - .35 && d < w.r + .35) {
            w.hit.insert(p->id);
            if (p->y < s.st.ground(p->x, p->z) + 1.2) {
              s.hurt(*p, w.dmg, m->d->name, false, m);
              shove(*p, w.x, w.z, 5);
            }
          }
        }
    if (w.r > w.end || !m) waves.erase(waves.begin() + i);
    else i++;
  }
  if (s.tick % 4 == 0)
    for (size_t i = 0; i < zones.size();) {
      Zone& q = zones[i];
      if (s.clock > q.until) {
        zones.erase(zones.begin() + i);
        continue;
      }
      for (Player* p : s.online())
        if (!p->dead && !p->down && dist(p->x, p->z, q.x, q.z) < q.r && !(p->f & F_DODGE))
          s.hurt(*p, q.dmg, q.k == "fire" ? "the fire" : q.k == "poison" ? "poison" : "the cold ink", false);
      i++;
    }
  if ((told -= dt) < 0) {
    told = .25;
    for (const auto& f : fights)
      if (f->woke)
        if (const Mob* m = s.mob(f->mob))
          s.send(J::obj({{"m", "bossx"},
                         {"id", f->mob},
                         {"h", m::round(std::max(0., m->hp / m->d->hp) * 1000) / 1000},
                         {"p", f->phase},
                         {"s", r2(std::min(1., f->poise / (m->d->hp * .16)))},
                         {"st", f->st == "stun" ? 1 : 0},
                         {"arms", f->d->body == "kraken" ? alive(*f) : 0}}));
  }
}
void Court::second(const Players& on) {
  if (s.speed > 1 || on.empty()) return;
  Fight* side = nullptr;
  for (auto& f : fights)
    if (f->d->side) side = f.get();
  if (side) {
    if (Mob* m = s.mob(side->mob); m && !side->woke) {
      double d = 1e9;
      for (Player* p : on) d = std::min(d, dist(p->x, p->z, m->x, m->z));
      if (d > 170) {
        const int id = m->id;
        fights.erase(std::remove_if(fights.begin(), fights.end(), [&](const auto& q) { return q->mob == id; }), fights.end());
        s.mobs.erase(id);
        nextSide = s.t + .12;
      } else if (d < 34 && !side->high) {
        side->high = true;
        for (Player* p : on)
          if (dist(p->x, p->z, m->x, m->z) < 40) s.toast("You are being watched", p->id, "warn");
      }
    } else if (!m) {
      const int id = side->mob;
      fights.erase(std::remove_if(fights.begin(), fights.end(), [&](const auto& q) { return q->mob == id; }), fights.end());
    }
    return;
  }
  if (s.t < nextSide || busy() || rite.d) return;
  std::vector<const BossDef*> l;
  for (const auto& [k, d] : ::D.bosses.list)
    if (d.side && s.t >= d.from && (wish.empty() || wish == k)) {
      l.push_back(&d);
      if (!kills(k)) l.push_back(&d);
    }
  wish.clear();
  if (l.empty()) {
    nextSide = s.t + .1;
    return;
  }
  const BossDef& b = *l[ifloor(s.R() * l.size())];
  for (int i = 0; i < 160; i++) {
    const Player& p = *on[ifloor(s.R() * on.size())];
    const double a = s.R() * 6.283, d = 52 + s.R() * 70, x = p.x + m::sin(a) * d, z = p.z + m::cos(a) * d;
    if (!clear(x, z, MOB(b.id).r) || s.st.floorAt(x, z) || (b.place == "forest" && s.world->forest(x, z) < .4) ||
        (b.place == "high" && s.world->height(x, z) < 10) || (b.place == "shore" && std::fabs(s.world->sea(x, z)) > 20))
      continue;
    bool no = false;
    for (Player* q : on)
      if (dist(q->x, q->z, x, z) < 45) no = true;
    for (const Poi& q : s.world->pois)
      if (dist(q.x, q.z, x, z) < q.flat + 8) no = true;
    if (no) continue;
    Mob& m = s.spawn(b.id, x, z);
    m.keep = true;
    m.hx = x;
    m.hz = z;
    auto f = std::make_unique<Fight>();
    f->mob = m.id;
    f->d = &b;
    f->st = "prowl";
    f->hx = x;
    f->hz = z;
    fights.push_back(std::move(f));
    return;
  }
  nextSide = s.t + .06;
}
void Court::tell(const Str& to) {
  J k = J::obj();
  for (const auto& [i, d] : ::D.bosses.list) {
    auto q = s.flags.find("bs_" + i);
    if (kills(i) || (q != s.flags.end() && q->second)) k.set(i, kills(i));
  }
  s.send(J::obj({{"m", "saga"}, {"k", k}}), to);
  if (!to.empty())
    for (const auto& f : fights)
      if (f->woke)
        s.send(J::obj({{"m", "boss"},
                       {"on", 1},
                       {"id", f->mob},
                       {"k", f->d->id},
                       {"name", MOB(f->d->id).name},
                       {"title", f->d->title},
                       {"side", f->d->side},
                       {"quiet", 1}}),
               to);
}
J Court::json() const {
  J j = J::obj({{"side", nextSide}});
  const BossDef* d = rite.d;
  double x = rite.x, z = rite.z;
  for (const auto& f : fights)
    if (!f->d->side) {
      d = f->d;
      x = f->hx;
      z = f->hz;
    }
  if (d) {
    j.set("back", d->id);
    j.set("x", x);
    j.set("z", z);
  }
  if (forced) j.set("forced", 1);
  return j;
}
/** a fight does not survive a save; the offering does */
void Court::load(const J& j) {
  nextSide = j["side"].num(s.t + .3);
  if (const BossDef* d = ::D.bosses.get(j["back"].str()))
    for (const auto& [i, n] : d->offer) s.dropItem(i, n, j["x"].num() + s.R() * 1.6 - .8, j["z"].num() + s.R() * 1.6 - .8);
}
