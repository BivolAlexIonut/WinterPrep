/** What the winter does to people and animals: snow that has to be moved, ice that gives way, wounds that do not close,
 *  and who comes when it smells of blood or supper. */
#include "sim.h"
static bool one(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}

// ---------------------------------------------------------------- snow
void Sim::stepSnow(double g) {
  SnowField& F = st.snow;
  F.step(g / day, w.snow > .06 ? w.snow : 0, w.wind, w.kind == Sky::Blizzard, thawAt(seed, t));
  // fires and warm walls keep their surroundings clear
  meltT -= g;
  if (meltT < 0) {
    const double T = 1.5;
    meltT = T;
    const double sp = std::min(20., (double)speed);
    for (const auto& [id, q] : st.structs) {
      const Struct& s = *q;
      if (!s.lit || s.l) continue;
      const bool in = s.d->as == "hearth" || s.d->as == "stove" || s.d->as == "kakkel" || s.d->as == "saunastove";
      const double r = s.d->seat.sauna && !s.d->seat.low ? 2.1
                       : in                              ? 4.2
                       : s.t == "varde"                  ? 9
                       : s.t == "flarefire"              ? 5
                       : s.d->hasFire                    ? 1.1 + s.d->fire.r * .42
                                                         : 0;
      if (r <= 0 || s.d->as == "campstove") continue;
      bool by = false;
      for (Player* p : online())
        if (dist(p->x, p->z, s.x, s.z) < 90) by = true;
      if (!by) continue;
      for (double v = -r; v <= r; v += .5)
        for (double u = -r; u <= r; u += .5) {
          const double d = m::hypot(u, v);
          if (d > r) continue;
          const int k = SnowField::key(s.x + u, s.z + v);
          const double c = F.cell(st, k);
          if (c > .015) F.press(st, k, std::max(0., c - T * sp * .05 * (1 - d / (r + .6))));
        }
    }
  }
  if (tick % 5 == 0 && !F.changed.empty()) {
    J d = J::arr();
    size_t n = 0;
    for (auto i = F.changed.begin(); i != F.changed.end() && n < 900; n++) {
      d.push(i->first);
      d.push((int)m::round(F.cell(st, i->first) * 100));
      i = F.changed.erase(i);
    }
    send(J::obj({{"m", "snow"}, {"c", d}}));
  }
  if (tick % 600 == 0) F.prune(st);
}
/** a shovel, or bare hands in need. `a` is where one faces */
bool Sim::dig(Player& p, double a) {
  if (st.decked(p.x, p.z, p.y) || p.swim || p.sunk) return false;
  const ItemDef* q = held(p);
  const bool tool = q && q->tool == "shovel", empty = !p.inv[p.h];
  if (!tool && !empty) return false;
  SnowField& F = st.snow;
  const double x = p.x + m::sin(a) * (tool ? 1.05 : .8), z = p.z + m::cos(a) * (tool ? 1.05 : .8),
               here = std::max(st.drift(x, z), F.cell(st, SnowField::key(x, z)));
  if (here < (tool ? .04 : .08)) return false;
  const double pw = tool ? .42 * (gear(p.inv[p.h]).power ? gear(p.inv[p.h]).power / 10 : 1) : .17;
  const double n = F.dig(st, x, z, tool ? .95 : .6, pw * (1 + fxOf(p, Fx::mine) * .5));
  if (n <= 0) return false;
  F.dig(st, p.x, p.z, .5, pw * .5, .05);
  p.stam = std::max(0., p.stam - (tool ? 1.5 : 1));
  fx("shovel", x, z, J::obj({{"a", r2(a)}, {"n", r2(n)}, {"y", r2(here)}}));
  if (tool) wear(p);
  else { p.warm = std::max(0., p.warm - .35); }
  bump("dug");
  if (tick % 3 == 0) xp(p, .3);
  return true;
}
/** snow against a door: every push packs it a little, so nobody is ever locked in for good */
bool Sim::snowedIn(Player& p, Struct& s) {
  if (s.open) return false;
  const double a = yawOf(s), nx = m::sin(a), nz = m::cos(a), tx = m::cos(a), tz = -m::sin(a);
  SnowField& F = st.snow;
  double deepest = 0, side = 1;
  for (double q : {1., -1.}) {
    const double d = st.drift(s.x + nx * .75 * q, s.z + nz * .75 * q);
    if (d > deepest) {
      deepest = d;
      side = q;
    }
  }
  if (deepest < .5) return false;
  {
    const int k0 = SnowField::key(s.x, s.z), R = 4;
    for (int j = -R; j <= R; j++)
      for (int i = -R; i <= R; i++) {
        const int k = k0 + j * SnowField::N + i;
        if (k < 0 || k >= SnowField::N * SnowField::N) continue;
        const double dx = SnowField::cx(k) - s.x, dz = SnowField::cz(k) - s.z, u = dx * tx + dz * tz, v = (dx * nx + dz * nz) * side;
        if (std::fabs(u) > 1.05 || v < 0 || v > 1.8) continue;
        const double c = F.cell(st, k);
        F.press(st, k, std::max(.1, c - .24));
      }
  }
  p.stam = std::max(0., p.stam - 6);
  fx("shove", s.x, s.z);
  if (deepest - .24 < .5) return false;
  double& w = p.warned["door"];
  if (clock > w) {
    w = clock + 6;
    toast("Snow holds the door. Push again, or dig from the other side", p.id, "warn");
  }
  return true;
}
/** wading: legs slow down in deep snow, and leave a trench */
void Sim::wade(Player& p, double far) {
  if (st.decked(p.x, p.z, p.y) || p.swim || p.sunk || far > 3) return;
  const double d = st.drift(p.x, p.z);
  if (d < .13) return;
  const bool ski = p.f & F_SKI, shoes = p.eq[FEET] && p.eq[FEET].i == "snowshoes";
  if (p.f & F_RIDE) return;
  st.snow.tread(st, p.x, p.z, ski ? .35 : .48,
                clamp(far * (ski     ? .5
                             : shoes ? .35
                                     : 1.05),
                      0, .6),
                ski     ? std::max(.1, st.snow.fresh(st, p.x, p.z) - .09)
                : shoes ? .22
                        : .1);
  if (d > .55 && !ski && !shoes) {
    p.stam = std::max(0., p.stam - far * 1.6 * (d - .4));
    if (!p.warned["wade"]) {
      p.warned["wade"] = 1;
      toast("The snow goes to your hips. Dig with bare hands or a shovel, or put on skis or snowshoes", p.id, "warn");
    }
  }
}

// ---------------------------------------------------------------- through the ice
void Sim::plunge(Player& p) {
  p.crack = 0;
  p.sunk = .01;
  p.grip = p.climb = 0;
  p.hx = p.x;
  p.hz = p.z;
  p.wet = 100;
  p.warm = std::max(6., p.warm - 26 * (1 - std::min(.7, worn(p, &Gear::swim)))); /* it takes the breath and the heat together */
  p.hasJob = p.fishing = false;
  double best = -9;
  for (int i = 0; i < 16; i++) {
    const double a = i * PI / 8, x = p.x + m::sin(a) * 1.75, z = p.z + m::cos(a) * 1.75;
    if (world->open(x, z)) continue;
    const double v = (world->isWater(x, z) ? std::min(1.6, world->ice(x, z, t)) : 2) - .12 * dist(x, z, p.safe.x, p.safe.z) +
                     .12 * dist(p.x, p.z, p.safe.x, p.safe.z);
    if (v > best) {
      best = v;
      p.ex = x;
      p.ez = z;
    }
  }
  Struct h;
  h.die = t + .8;
  bool by = false;
  st.structsNear(p.x, p.z, 1, [&](const Struct& s) {
    if (s.t == "icebreak") by = true;
  });
  if (!by) addStruct("icebreak", p.x, p.z, R() * 6.283, h);
  for (auto& [id, m] : mobs)
    if (m->own == p.id && m->k == "sled") m->own.clear();
  fx("plunge", p.x, p.z, J::obj({{"p", p.id}}));
  send(J::obj({{"m", "sunk"}, {"on", 1}, {"x", p.hx}, {"z", p.hz}, {"ex", r2(p.ex)}, {"ez", r2(p.ez)}}), p.id);
  hurt(p, 6, "the ice", true);
  toast("Through the ice! Get your arms over the edge: press E again and again", p.id, "warn");
  bump("plunged");
}
void Sim::stepSunk(Player& p, double dt) {
  p.sunk += dt;
  p.wet = 100;
  p.x = p.hx;
  p.z = p.hz;
  p.y = 0;
  const double last = 34 * std::max(.45, 1 + fxOf(p, Fx::swim) + worn(p, &Gear::swim)) * (p.grease > clock ? 1.6 : 1);
  p.dip = std::min(1.3, p.dip + dt / last);
  p.warm = std::max(0., p.warm - dt * 62 / last);
  if (p.dip > 1) hurt(p, 6 * dt, "the ice", true);
  if (p.dead || p.down) {
    p.sunk = 0;
    return send(J::obj({{"m", "sunk"}, {"on", 0}}), p.id);
  }
  if (tick % 7 == 0) fx("ripple", p.x, p.z, J::obj({{"g", 1}}));
  if (p.climb > 0) {
    p.climb += dt;
    if (p.climb > 1.7) {
      p.sunk = p.climb = 0;
      p.x = p.ex;
      p.z = p.ez;
      p.y = st.stand(p.x, p.z, .4);
      p.firm = clock + 9;
      p.plunge = p.dip > .22 ? clock + 240 : 0;
      send(J::obj({{"m", "sunk"}, {"on", 0}}), p.id);
      send(J::obj({{"m", "warp"}, {"x", p.x}, {"z", p.z}, {"y", p.y}}), p.id);
      toast("Out! Spread your weight, get off the ice, and find a fire", p.id, "warn");
    }
    return;
  }
  if (p.sunk < .9) return;
  p.grip = clamp(p.grip + dt * (.085 - (weight(p.inv) > cap(p) ? .05 : 0)), 0, 1);
  if (p.grip >= 1) {
    p.climb = .01;
    fx("climb", p.x, p.z, J::obj({{"p", p.id}}));
  }
}
void Sim::struggle(Player& p) {
  if (!p.sunk || p.sunk < .8 || p.climb > 0 || clock < p.tug) return;
  p.tug = clock + .16;
  const double k = p.stam > 4 ? 1 : .45;
  p.stam = std::max(0., p.stam - 3.2);
  p.grip = std::min(
      1., p.grip + .135 * k * (countItem(p.inv, "iceaxe") ? 2 : 1) * (1 - .35 * std::min(1., p.dip)) * (weight(p.inv) > cap(p) ? .7 : 1));
  fx("tug", p.x, p.z, J::obj({{"p", p.id}}));
}

// ---------------------------------------------------------------- blood
bool Wild::flesh(const Mob& m) {
  return m.d->mood != "boss" && m.d->mood != "none" && m.k != "troll" &&
         !one(m.k, {"gjenganger", "frostspider", "krabbunge", "drowned", "haugling", "huldraskygge", "tusse", "ulvunge", "krakenarm", "dog",
                    "cat", "ghostwolf", "nisse", "sled", "dogsled"});
}
/** how much of its strength a bleeding animal has left, 1 .. .3 */
double Wild::vigour(const Mob& m) {
  if (m.wound <= 0) return 1;
  const double f = clamp(m.hp / std::max(1., m.d->hp));
  return lrp(.3, 1, smooth(.08, .92, f));
}
void Wild::wound(Mob& m, double n) {
  if (!flesh(m) || m.st == "dead") return;
  m.wound = std::min(1.3, m.wound + .10 + n / m.d->hp * 1.1);
}
/** true when it bled to death in this step */
bool Wild::ooze(Mob& m, double dt) {
  if (m.wound <= 0) return false;
  const MobDef& d = *m.d;
  const bool fierce = d.dmg > 0;
  m.hp -= d.hp * (.0032 + .015 * m.wound) * dt;
  if (fierce) {
    if (m.wound < .35) m.wound -= dt * .02;
  } else if (m.wound < .2) m.wound -= dt * .004;
  if (m.wound <= 0) {
    m.wound = 0;
    return false;
  }
  m.drip -= dt * (.6 + m.v * .35) * (.5 + m.wound);
  if (m.drip < 0) {
    m.drip = .5 + s.R() * .3;
    s.fx("blood", m.x, m.z, J::obj({{"n", r2(m.wound)}, {"s", 1}}));
    if (bloods.empty() || dist(bloods.back().x, bloods.back().z, m.x, m.z) > 2.2 || bloods.back().t < s.clock - 8) {
      bloods.push_back({m.x, m.z, s.clock});
      if (bloods.size() > 140) bloods.erase(bloods.begin());
    }
  }
  if (m.hp <= 0) {
    m.hp = .5;
    s.hurtMob(m, 1, s.player(m.tgt));
    return m.st == "dead";
  }
  return false;
}
/** an animal that has lost too much: stumbles, rests, lies down. true when that is all it does */
bool Wild::faint(Mob& m, double dt) {
  if (m.wound <= .12 || m.d->brain == "bird") return false;
  const double f = m.hp / m.d->hp;
  if (f < .17) {
    if (m.st != "down") {
      m.st = "down";
      s.fx("collapse", m.x, m.z, J::obj({{"id", m.id}}));
    }
    m.v = std::max(0., m.v - 6 * dt);
    m.w = 0;
    m.an = "down";
    return true;
  }
  if (f < .52 && m.st == "flee" && !m.d->dmg) {
    m.rst -= dt;
    if (m.rst < -3.4 - f * 4) m.rst = 1.5 + (1 - f) * 2.2;
    if (m.rst > 0) {
      hold(m, dt, "weak");
      return true;
    }
  }
  return false;
}
/** who comes to the smell. `x`,`z` is what it smells of, `prey` the one that bleeds, if it still does */
bool Wild::lure(double x, double z, int prey, const Players& on, bool home) {
  struct W {
    const char* k;
    double from, w;
    bool night, day;
    int n;
  };
  static const W L[] = {{"fox", 0, 3, true, true, 1},       {"wolf", 1.1, 4, true, false, 2},       {"wolverine", .8, 3, true, true, 1},
                        {"lynx", .6, 2.4, true, true, 1},   {"slagbjorn", 2.6, 2.2, true, true, 1}, {"boar", .8, 1, true, true, 2},
                        {"arcticfox", 0, 1, true, true, 1}, {"polarbear", 6, .8, true, false, 1}};
  const bool dark = dayLight(s.t) < .4;
  double sum = 0;
  for (const W& q : L)
    if (s.t >= q.from && (dark ? q.night : q.day) && D.mobs.has(q.k) && Str(q.k) != lastCame)
      sum += q.w * (home && one(q.k, {"fox", "arcticfox"}) ? .5 : 1);
  if (sum <= 0) return false;
  double r = s.R() * sum;
  const W* k = nullptr;
  for (const W& q : L)
    if (s.t >= q.from && (dark ? q.night : q.day) && D.mobs.has(q.k) && Str(q.k) != lastCame) {
      r -= q.w * (home && one(q.k, {"fox", "arcticfox"}) ? .5 : 1);
      if (r <= 0) {
        k = &q;
        break;
      }
    }
  if (!k) return false;
  const MobDef& d = MOB(k->k);
  Vec2d o;
  bool ok = false;
  for (int i = 0; i < 30 && !ok; i++) {
    const double a = i < 14 ? s.w.windDir + (s.R() - .5) * (1 + i * .3) : s.R() * 6.283, q = 40 + s.R() * 16, u = x + m::sin(a) * q,
                 v = z + m::cos(a) * q;
    bool near = false;
    for (Player* p : on)
      if (dist(p->x, p->z, u, v) < 34) near = true;
    if (!near && free(u, v, d.r + .2) && std::fabs(s.world->height(u, v) - s.world->height(x, z)) < 14) {
      o = {u, v};
      ok = true;
    }
  }
  if (!ok) return false;
  lastCame = k->k;
  lastPred = s.clock;
  const int n = k->n + (Str(k->k) == "wolf" ? (s.t > 4 ? 1 : 0) + (s.t > 9 ? 1 : 0) : 0), id = s.next;
  for (int i = 0; i < n; i++) {
    Mob& m = s.spawn(k->k, o.x + m::sin(i * 2.) * i * .9, o.z + m::cos(i * 2.) * i * .9);
    m.pack = n > 1 || d.brain == "pack" || d.brain == "hunter" ? id : 0;
    m.st = "come";
    m.sx = x;
    m.sz = z;
    m.quarry = prey;
    m.home = home;
    m.tm = home ? 95 : 70;
    m.hx = x;
    m.hz = z;
  }
  if (d.brain == "pack" || d.brain == "hunter") {
    Pack& p = pack(id, k->k);
    p.st = "come";
    p.n0 = n;
    p.hx = o.x;
    p.hz = o.z;
    p.tx = x;
    p.tz = z;
    p.quarry = prey;
    if (home) p.home = true;
  }
  return true;
}
/** the way of a predator that has something other than you in mind. true while busy with it */
bool Wild::seek(Mob& m, double dt, Player& near) {
  if (m.st != "come") return false;
  const MobDef& d = *m.d;
  const double l = dist(near.x, near.z, m.x, m.z);
  const bool brave = d.dmg >= 15 && m.k != "lynx";
  if (m.hit || (l < (brave ? 7.5 : 5) && !(near.f & F_SNEAK))) {
    m.quarry = 0;
    m.st = brave || m.hit ? "chase" : "idle";
    if (brave && !m.hit) {
      m.st = "warn";
      m.tm = 1.1;
      s.fx("roar", m.x, m.z, J::obj({{"k", m.k}}));
    }
    m.tgt = near.id;
    m.hx = m.x;
    m.hz = m.z;
    if (!d.dmg) { flush(m, near); }
    return false;
  }
  Mob* q = m.quarry ? s.mob(m.quarry) : nullptr;
  if (q && q->st == "dead") {
    m.sx = q->x;
    m.sz = q->z;
    q = nullptr;
  }
  if (!q && m.quarry) {
    m.quarry = 0;
    m.nt = 0;
    m.tm = 40;
  }
  if (q) {
    const double e = dist(q->x, q->z, m.x, m.z);
    m.sx = q->x;
    m.sz = q->z;
    if (e < d.r + q->d->r + .75) {
      hold(m, dt, m.cd > d.cd * .5 ? "attack" : "look", q->x, q->z);
      if (m.cd < 0) {
        m.cd = std::max(1., d.cd * .7);
        s.fx("growl", m.x, m.z, J::obj({{"k", m.k}}));
        s.hurtMob(*q, std::max(7., d.dmg * 1.3), nullptr, m.r);
        if (Mob* v = s.mob(m.quarry)) wound(*v, 12);
      }
      return true;
    }
    drive(m, q->x, q->z, e > 24 ? std::max(d.trot, d.run * .75) : d.run * 1.02, dt, false);
    return true;
  }
  // the freshest blood within reach leads on
  if (!m.home) {
    const Crumb* c = nullptr;
    for (const Crumb& b : bloods)
      if (b.t > m.nose && dist(b.x, b.z, m.x, m.z) < 13 && (!c || b.t < c->t)) c = &b;
    if (c) {
      m.sx = c->x;
      m.sz = c->z;
      if (dist(c->x, c->z, m.x, m.z) < 1.8) {
        m.nose = c->t;
        for (auto& [id, v] : s.mobs)
          if (v->wound > 0 && v->st != "dead" && v.get() != &m && dist(v->x, v->z, m.x, m.z) < 34) m.quarry = id;
      }
    }
  }
  const double e = dist(m.sx, m.sz, m.x, m.z);
  if (const Food* f = nullptr; (d.raid || d.dmg > 0) && e < 26) {
    double bd = 14;
    for (const Food& u : foods)
      if (const double k = dist(u.x, u.z, m.x, m.z); k < bd && !feared(u.x, u.z)) {
        const Room* r = s.st.roomAt(u.x, u.z);
        if (r && r->closed) continue;
        bd = k;
        f = &u;
      }
    if (f) {
      if (bd > 1.1 + d.r) {
        drive(m, f->x, f->z, d.trot > 0 ? d.trot : 2.4, dt);
        return true;
      }
      hold(m, dt, "eat", f->x, f->z);
      m.full += dt;
      if (m.full > 3) {
        m.full = 0;
        bite(f->id);
        m.ate++;
        if (m.ate == 1) lastPred = s.clock;
      }
      if (m.ate >= (d.r > .7 ? 4 : 2)) {
        m.st = "leave";
        m.tm = 40;
      }
      return true;
    }
  }
  if (m.tm < 0) {
    m.st = "leave";
    m.tm = 40;
    return true;
  }
  if (e > (m.home ? 5.5 : 2)) {
    drive(m, m.sx, m.sz, e > 20 ? (d.trot > 0 ? d.trot : 2.4) : d.walk * 1.3, dt);
    if (m.stuck > 0) m.tm -= dt * 3;
    return true;
  }
  if (m.home) {
    m.nt -= dt;
    if (m.nt < 0) {
      m.nt = 4 + s.R() * 4;
      if (++m.laps > 4) {
        m.tm = -1;
        return true;
      }
      const double a = m::atan2(m.x - m.hx, m.z - m.hz) + 1.1 + s.R() * .7;
      m.sx = m.hx + m::sin(a) * 6;
      m.sz = m.hz + m::cos(a) * 6;
      s.fx("sniffing", m.x, m.z, J::obj({{"k", m.k}}));
      Struct* w = nullptr;
      double bd = 3;
      s.st.structsNear(m.x, m.z, 3, [&](Struct& b) {
        if (isDoor(b.t) || isWall(b.t))
          if (const double k = dist(b.x, b.z, m.x, m.z) - (isDoor(b.t) ? 1 : 0); k < bd) {
            bd = k;
            w = &b;
          }
      });
      if (w && d.r > .6) {
        s.fx("scratch", w->x, w->z, J::obj({{"k", m.k}}));
        s.batter(w->id, 6, m);
      }
    }
    hold(m, dt, "sniff");
    return true;
  }
  hold(m, dt, "sniff");
  return true;
}
/** walks off and is gone when nobody looks */
bool Wild::depart(Mob& m, double dt, Player& near) {
  if (m.st != "leave") return false;
  if (m.hit && m.d->dmg > 0) {
    m.st = "chase";
    m.tm = 9;
    m.tgt = near.id;
    return false;
  }
  away(m, near.x, near.z, m.d->trot > 0 ? m.d->trot : m.d->run * .6, dt);
  bool seen = false;
  for (Player* p : s.online())
    if (dist(p->x, p->z, m.x, m.z) < 52) seen = true;
  if (!seen) s.mobs.erase(m.id);
  return true;
}
/** somewhere that smells of people: drying racks first, then hearths and beds */
bool Wild::homestead(const Players& on, Vec2d& at, bool& food) {
  food = false;
  double best = 0;
  for (const auto& [id, q] : s.st.structs) {
    double v = 0;
    const bool rack = q->d->rack && !q->h.empty();
    if (rack) v = 3 + s.R();
    else if (!q->ever && (q->d->as == "hearth" || q->d->as == "stove" || q->t == "bed" || q->t == "chest" || q->t == "dryingrack"))
      v = 1 + s.R();
    if (v <= best) continue;
    bool by = false;
    for (Player* p : on)
      if (dist(p->x, p->z, q->x, q->z) < 62) by = true;
    if (!by) continue;
    best = v;
    at = {q->x, q->z};
    food = rack;
  }
  return best > 0;
}
void Wild::callers(const Players& on) {
  const double c = s.clock;
  Rng& R = s.R;
  if (s.court.busy()) {
    lastPred = c;
    return;
  }
  int fierce = 0;
  bool troll = false;
  for (const auto& [id, m] : s.mobs) {
    if (m->k == "troll") troll = true;
    if (m->st != "dead" && m->st != "sleep" && !m->keep && m->d->dmg >= 9)
      for (Player* p : on)
        if (dist(p->x, p->z, m->x, m->z) < 58) {
          fierce++;
          lastPred = c;
          break;
        }
  }
  if (troll) return;
  while (!bloods.empty() && c - bloods.front().t > 150) bloods.erase(bloods.begin());
  // blood in the snow is an invitation
  if (!bloods.empty() && c > bloodT && fierce < 2 && c - bloods.back().t < 80 && R() < .07 * s.D->wild) {
    int prey = 0;
    double bd = 40;
    for (const auto& [id, m] : s.mobs)
      if (m->wound > 0 && m->st != "dead" && !m->d->dmg)
        if (const double d = dist(m->x, m->z, bloods.back().x, bloods.back().z); d < bd) {
          bd = d;
          prey = id;
        }
    if (lure(bloods.back().x, bloods.back().z, prey, on, false)) {
      bloodT = c + 90 + R() * 90;
      for (Player* p : on)
        if (dist(p->x, p->z, bloods.back().x, bloods.back().z) < 60 && !(p->warned["blood"] > c)) {
          p->warned["blood"] = c + 400;
          s.toast("Blood carries far on this wind. Something else has smelt it", p->id, "warn");
        }
    }
  }
  // callers at the house: sooner when food hangs outside
  double& next = s.flags["visit"];
  if (!next) next = 1.05 + R() * .35;
  if (s.t > next && ifloor(s.t) != JUL) {
    Vec2d at;
    bool food;
    if (fierce || !homestead(on, at, food)) next = std::max(next, s.t + .02);
    else if (!food && R() < .45) next = s.t + .25;
    else if (lure(at.x, at.z, 0, on, true)) {
      next = s.t + (food ? .75 : 1.1) + R() * .55 / std::max(.4, s.D->wild);
      for (Player* p : on)
        if (dist(p->x, p->z, at.x, at.z) < 60) {
          if (p->sleep) s.wake(*p);
          s.toast(food ? "Something has come for what hangs on your rack" : "Something is walking round the house, nose to the wall", p->id,
                  "warn");
        }
    } else next = s.t + .04;
  }
  // never whole days without seeing one: a hunter crosses the valley, minding its own business
  if (!lastPred) lastPred = c;
  if (c - lastPred > 560 / s.D->wild && s.t > .9 && s.speed == 1 && !fierce) {
    Player& p = *on[ifloor(R() * on.size())];
    if (s.st.roomAt(p.x, p.z, p.y)) {
      lastPred += 20;
      return;
    }
    int prey = 0;
    double bd = 46;
    for (const auto& [id, m] : s.mobs)
      if (!m->keep && !m->d->dmg && m->d->r > .35 && m->d->brain == "prey" && m->st != "dead" && !m->d->sea)
        if (const double d = dist(m->x, m->z, p.x, p.z); d < bd) {
          bd = d;
          prey = id;
        }
    const double a = R() * 6.283;
    const Mob* q = prey ? s.mob(prey) : nullptr;
    if (!lure(q ? q->x : p.x + m::sin(a) * 15, q ? q->z : p.z + m::cos(a) * 15, prey, on, false)) lastPred += 15;
  }
}
