/** A body in winter: warmth, wet, hunger, sleep, water, ice, wounds and death. */
#include "sim_in.h"
double Sim::cap(const Player& p) const {
  return 60 + packKg(p.pack) + (rune("uruz") ? 15 : 0) + worn(p, &Gear::carry) + fxOf(p, Fx::carry) + (camp.boon[1] ? 10 : 0);
}
double Sim::worn(const Player& p, double Gear::* k) const {
  double v = 0;
  for (const Stack& s : p.eq)
    if (s) v += gear(s).*k;
  return v;
}
double Sim::charm(const Player& p, double ItemDef::* k) const { return p.eq[NECK] ? ITEM(p.eq[NECK].i).*k : 0; }
double Sim::maxStam(const Player& p) const {
  return (72 + 8 * afterglow(p) + p.kos * .35 + fxOf(p, Fx::stam)) * (p.rest < 20 ? .5 : p.rest < 45 ? .8 : 1) + (p.food > 50 ? 20 : 0);
}
// ---------------------------------------------------------------- sleep
void Sim::sleepIn(Player& p, Struct& s) {
  if (court.busy()) return toast("Not with that thing out there", p.id, "warn");
  const BuildDef& d = *s.d;
  int n = -1;
  for (int i = 0; i < (int)d.beds.size() && n < 0; i++) {
    bool used = false;
    for (auto& [id, q] : players)
      if (q.get() != &p && q->sleep == s.id && q->lie == i) used = true;
    if (!used) n = i;
  }
  if (n < 0) return toast("Someone sleeps here", p.id);
  camp.makeRoom(s.id);
  if (p.warm < 12) return toast("You are too cold to sleep. Get warm first", p.id, "warn");
  for (auto& [id, m] : mobs)
    if (m->tgt == p.id && m->d->dmg && !m->is({"dead", "idle", "eat", "walk"}) && dist(m->x, m->z, p.x, p.z) < 18)
      return toast("Not while something hunts you", p.id, "warn");
  const auto& b = d.beds[n];
  const double c = m::cos(s.r), q = m::sin(s.r), x = s.x + b[0] * c + b[1] * q, z = s.z - b[0] * q + b[1] * c;
  p.sleep = s.id;
  p.lie = n;
  p.hasBed = true;
  p.bed = {p.x, p.z, p.y};
  p.slept = t;
  p.hasJob = false;
  p.x = x;
  p.z = z;
  p.y = s.y;
  send(J::obj({{"m", "sleep"}, {"on", 1}, {"x", x}, {"z", z}, {"r", s.r}, {"y", r2(s.y + d.lie + b[2])}}), p.id);
  p.until = 0;
  if (p.rest > 82 && !isNight(t)) {
    sleepUntil(p, "night");
    toast("You are not tired, but you close your eyes until it gets dark", p.id, "info");
  }
  sleepers();
}
/** asleep on purpose: the great ones only answer at night, and a night can be long to wait for */
void Sim::sleepUntil(Player& p, const Str& k) {
  if (!p.sleep) return;
  auto at = [&](double h) {
    double q = std::floor(t) + h / 24;
    while (q < t + .012) q += 1;
    return q;
  };
  if (k == "morning") p.until = at(7);
  else if (k == "noon") p.until = at(12);
  else if (k == "midnight") p.until = at(0);
  else if (k == "night") {
    double q = t;
    if (isNight(q))
      while (isNight(q) && q < t + 1.5) q += .005;
    while (!isNight(q) && q < t + 2.5) q += .005;
    p.until = q + .004;
  } else p.until = 0;
  send(J::obj({{"m", "until"}, {"t", r3(p.until)}, {"k", k}}), p.id);
}
void Sim::wake(Player& p) {
  if (!p.sleep) return;
  const Struct* s = st.get(p.sleep);
  p.sleep = 0;
  p.until = 0;
  if (t - p.slept > .16) {
    bump("slept");
    if (st.tentAt(p.x, p.z)) bump("camped");
  }
  if (s) { // up on the side one lay down from: there was a way there, so there is a way back
    const bool same = p.hasBed && dist(p.bed.x, p.bed.z, s->x, s->z) < 4.5 && std::fabs(p.bed.y - s->y) < 1.2;
    if (same && st.roomy(p.bed.x, p.bed.z, p.bed.y)) {
      p.x = p.bed.x;
      p.z = p.bed.z;
      p.y = st.stand(p.x, p.z, p.bed.y);
    } else settle(p, same ? p.bed.x : s->x, same ? p.bed.z : s->z, same ? p.bed.y : s->y);
  } else settle(p, p.hasBed ? p.bed.x : p.x, p.hasBed ? p.bed.z : p.z, p.hasBed ? p.bed.y : p.y);
  send(J::obj({{"m", "sleep"}, {"on", 0}, {"x", p.x}, {"z", p.z}, {"y", p.y}}), p.id);
  sleepers();
}
void Sim::settle(Player& p, double x, double z, double y) {
  const Vec2d v = st.freeSpot(x, z, y);
  p.x = v.x;
  p.z = v.z;
  p.y = st.stand(v.x, v.z, y);
}
void Sim::sleepers() {
  int n = 0, of = 0;
  for (Player* p : online())
    if (!p->dead) {
      of++;
      if (p->sleep) n++;
    }
  speed = n && n == of ? std::max(6, (int)m::round(day / 60)) : 1;
  send(J::obj({{"m", "sleepers"}, {"n", n}, {"of", of}}));
}
// ---------------------------------------------------------------- damage
void Sim::hurt(Player& p, double n, const Str& why, bool quiet, const Mob* m) {
  if (p.dead || p.down || !p.on) return;
  if (!quiet && p.f & F_DODGE) return fx("dodge", p.x, p.z);
  n *= (one(why, {"cold", "hunger", "thirst"}) ? 1 : D->dmg) * (rune("algiz") && !quiet ? .8 : 1) *
       (m ? 1 - std::min(.6, fxOf(p, Fx::guard)) : 1);
  if (!quiet) {
    n *= 1 - std::min(.5, worn(p, &Gear::armor));
    Stack& sh = p.eq[OFF];
    const Gear g = gear(sh);
    if (g && g.guard && m && (std::fabs(wrapPi(m::atan2(m->x - p.x, m->z - p.z) - p.r)) < 1.25) != slung(p.inv[p.h].i)) {
      n *= 1 - std::min(.75, g.guard);
      sh.d = (sh.worn() ? sh.d : g.dur) - 6;
      fx("block", p.x, p.z);
      if (sh.d <= 0) {
        spoil(p, sh);
        send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
      }
      dirty.insert(p.id);
    }
  }
  p.hp -= n;
  if (p.hp <= 0 && can(p, Flag::wind) && p.windDay != ifloor(t)) {
    p.windDay = ifloor(t);
    p.hp = 25;
    p.warm = std::max(p.warm, 25.);
    toast("Second wind. Not today", p.id, "good");
    fx("revive", p.x, p.z);
  }
  if (!quiet) {
    p.hurt = clock;
    {
      J e = J::obj({{"p", p.id}, {"n", m::round(n)}});
      if (m) e.set("a", r2(m::atan2(p.x - m->x, p.z - m->z)));
      fx("hurt", p.x, p.z, e);
    }
    if (p.sleep) wake(p);
    if (p.hasJob) {
      p.hasJob = false;
      send(J::obj({{"m", "job"}, {"j", J()}}), p.id);
    }
  }
  if (p.hp <= 0) {
    p.hp = 0;
    p.sleep = 0;
    p.away = p.bath = 0;
    p.hasJob = p.fishing = false;
    bool mates = false;
    for (Player* q : online())
      if (q != &p && !q->dead && !q->down) mates = true;
    if (mates) {
      p.down = 60;
      toast(p.name + " is down! Reach them within a minute", "", "warn");
      send(J::obj({{"m", "down"}, {"why", why}}), p.id);
    } else die(p, why);
    sleepers();
  }
}
void Sim::die(Player& p, const Str& why) {
  p.dead = true;
  p.down = 0;
  bump("deaths");
  if (anyIn(p.inv)) {
    Struct s;
    s.hasInv = true;
    for (const Stack& q : p.inv)
      if (q) s.inv.push_back(q);
    s.inv.resize(std::max(32, packSlots(p.pack)));
    s.name = p.name;
    double x = p.x, z = p.z;
    if (st.onIce(x, z) && world->ice(x, z, t) < .5) {
      x = p.safe.x;
      z = p.safe.z;
    }
    const Bed at{0, 0, st.stand(x, z, p.y)};
    addStruct("backpack", x, z, p.r, std::move(s), false, &at, st.level(x, z, at.y));
  }
  p.inv.assign(packSlots(p.pack), Stack{});
  dirty.insert(p.id);
  bool perma = D->perma;
  for (Player* q : online())
    if (!q->dead) perma = false;
  if (perma) over = true;
  J k = J::obj();
  for (const auto& [i, n] : stats) k.set(i, n);
  send(J::obj({{"m", "dead"}, {"why", why}, {"day", dayOf(t)}, {"perma", perma}, {"stats", k}}), p.id);
  toast(p.name + " was lost to " + why, "", "warn");
  for (auto& [id, m] : mobs)
    if (m->own == p.id && m->k != "dog" && m->k != "cat") m->own.clear();
  sleepers();
}
void Sim::respawn(Player& p) {
  if (!p.dead || over) return;
  const Bed b = p.hasBed ? p.bed : Bed{world->start.x, world->start.z, 0};
  p.dead = false;
  p.x = b.x;
  p.z = b.z;
  p.y = st.stand(b.x, b.z, b.y);
  if (!st.roomy(b.x, b.z, p.y)) settle(p, b.x, b.z, p.y);
  p.hp = top(p) * .65;
  p.warm = 70;
  p.food = std::max(45., p.food);
  p.water = std::max(45., p.water);
  p.rest = std::max(50., p.rest);
  p.wet = 0;
  p.crack = 0;
  p.heat = 60;
  addItem(p.inv, "torch", 1);
  addItem(p.inv, "bark", 1);
  dirty.insert(p.id);
  send(J::obj({{"m", "warp"}, {"x", p.x}, {"z", p.z}, {"y", p.y}, {"alive", 1}}), p.id);
  sleepers();
}
void Sim::stepFires(double g) {
  const double frost = 1 + std::max(0., -airTemp(seed, t, w, vardes()) - 6) / 26;
  for (auto& [id, p] : st.structs) {
    Struct& s = *p;
    const BuildDef& d = *s.d;
    if (!d.hasFire || s.ever) continue;
    stepCook(s, g);
    if (d.steam.quick) stepStones(s, g);
    if (s.lit) {
      const bool open = s.d->as == "campfire" || s.d->as == "torchpost";
      const double sh = open ? st.shelter(s.x, s.z, s.y) : 1, calm = upMul(s, &Upg::calm),
                   ex = open ? (w.snow * .9 + w.wind * .7) * (1 - sh) * calm : 0;
      s.fuel -= g * slowly() * d.fire.burn * upMul(s, &Upg::burn) * (1 + ex) * frost * (rune("kenaz") ? .8 : 1);
      if (open && w.kind == Sky::Blizzard && w.wind > .7 && sh < .25 && calm > .5 && R() < g / 90) s.fuel = std::min(s.fuel, 1.);
      if (s.fuel <= 0) {
        s.fuel = 0;
        s.lit = false;
        s.emb = 100;
        if (s.d->as == "kakkel") s.res = 1500;
        else if (s.has("soapstone")) s.res = 420;
        upd(s);
        fx("out", s.x, s.z);
      }
    } else {
      if (s.res > 0 && !d.steam.quick) s.res -= g;
      if (s.emb > 0) {
        s.emb -= g;
        if (s.emb <= 0) {
          s.emb = 0;
          upd(s);
        }
      }
    }
  }
}
/** how strongly a fire gives heat right now, 0 when cold */
double Sim::glow(const Struct& s, double half) const {
  const double h = s.d->fire.heat;
  if (s.d->steam.quick) return h * std::min(1., s.res * 1.1 + (s.lit ? .15 : 0));
  return s.lit       ? h * lrp(1, s.hot, .3) * upMul(s, &Upg::heat) * std::min(1., .45 + s.fuel / half)
         : s.res > 0 ? h * .5 * std::min(1., s.res / (s.d->as == "kakkel" ? 500. : 160.))
                     : 0;
}
double Sim::heatAt(double x, double z, double y) {
  double h = 0;
  const Room* room = st.roomAt(x, z, y);
  if (room && room->closed) {
    double s = 0;
    for (const Struct* f : room->fires) s += glow(*f, 220);
    h = std::min(56., s * 1.25 * (1 + room->ins * .7) / (1 + room->cells.size() / 16.)) * (room->openDoor ? .6 : 1);
  }
  if (const Struct* c = st.tentAt(x, z)) {
    double q = 0;
    st.structsNear(c->x, c->z, c->d->tent + (c->d->shell ? .2 : 1.6), [&](const Struct& f) {
      if (f.d->hasFire) q += glow(f, 120);
    });
    h = std::max(h, std::min(48., q * 1.05));
  }
  st.structsNear(x, z, 12, [&](const Struct& s) {
    const bool fire = s.d->hasFire;
    if ((!fire && !(s.t == "varde" && s.lit)) || std::fabs(s.y - y) > 2) return;
    const double r = fire ? s.d->fire.r * upMul(s, &Upg::r) * 1.5 : 9, q = fire ? glow(s, 120) : 44, k = 1 - dist(s.x, s.z, x, z) / r;
    if (k > 0 && q) h = std::max(h, q * m::pow(k, .7));
  });
  const Poi& sp = world->poi("spring");
  const double ds = dist(sp.x, sp.z, x, z);
  if (ds < 9) h = std::max(h, 40 * (1 - ds / 9) + 14);
  return h;
}
/** what a pile of clothes is worth: full value for the first layers, less and less for the rest */
static double thick(double k) { return k < 13 ? k : 13 + 27 * (1 - std::exp(-(k - 13) / 40)); }
void Sim::stepPlayer(Player& p, double dt, double g) {
  const bool run = p.f & F_RUN && p.a != "idle";
  const World& W = *world;
  const double warm0 = p.warm;
  if (p.down) {
    p.down -= dt;
    if (p.down <= 0) die(p, "their wounds");
    return;
  }
  if (p.sunk > 0) {
    stepSunk(p, dt);
    if (p.dead) return;
  } else if (W.open(p.x, p.z) && !st.floorAt(p.x, p.z)) stepWater(p, dt);
  else if (p.swim || p.dip > 0) stepWater(p, dt);
  if (p.dead) return;
  if (p.sunk > 0 || W.open(p.x, p.z)) p.crack = 0;
  else if (st.onIce(p.x, p.z)) stepIce(p, dt, run);
  else {
    p.crack = std::max(0., p.crack - dt);
    if (W.height(p.x, p.z) > .1) p.safe = {p.x, p.z};
  }
  if (p.dead) return;
  if (tick % 5 == 0 || !p.fit) refit(p);
  // environment
  const double sh = st.shelter(p.x, p.z, p.y);
  const Room* room = st.roomAt(p.x, p.z, p.y);
  const Struct* cloth = st.tentAt(p.x, p.z);
  const bool in = (room && room->closed) || cloth;
  const double ins = room && room->closed ? room->ins : cloth ? cloth->d->ins : 0;
  const double alt = std::max(0., st.ground(p.x, p.z) - 4), air = airTemp(seed, t, w, vardes()) - alt * .12, heat = heatAt(p.x, p.z, p.y),
               wet = p.wet / 100;
  const Struct* seat = p.sitting() ? seatOf(p) : nullptr;
  const bool bath = seat && seat->d->seat.bath && heat > 10, warmb = seat && seat->t == "warmbench" && heat > 10;
  // clothes keep warmth in, they do not make it: the second fur helps half as much as the first, and wet ones hardly at all
  const double dry = std::min(.9, worn(p, &Gear::dry)), soak = wet * (1 - .55 * dry);
  const double kept = worn(p, &Gear::warm) - (p.eq[BODY] ? 3 : 0) + p.kos * .045 + fxOf(p, Fx::cold);
  const double cl = (14.7 + thick(kept)) * (1 - soak * .64);
  const Str hi = p.inv[p.h] ? p.inv[p.h].i : "";
  double x = cl + heat + (in ? fxOf(p, Fx::room) : 0) + (rune("isaz") ? 4 : 0) + (p.heat > 0 ? 8 : 0) + 1.6 * afterglow(p) +
             (run                                ? 7
              : p.a == "idle" || p.sleep || seat ? 0
                                                 : 3) +
             (hi == "torch"       ? 4
              : hi == "heartlamp" ? 18
                                  : 0) +
             (in ? 6 + ins * 16 : 0) + (camp.boon[2] ? 2 : 0) - soak * 15 + (bath ? 24 : 0) + (warmb ? 16 : 0);
  const Struct* lair = p.sleep ? st.get(p.sleep) : nullptr;
  const bool soft = lair && lair->t != "bedroll" && lair->t != "tent";
  if (lair) x += (lair->t == "sleepbag" ? 15 : lair->t == "tent" ? 12 : soft ? 10 : 7) + (lair->has("furs") ? ::D.upg["furs"].heat : 0);
  for (Player* q : online())
    if (q != &p && !q->dead && dist(q->x, q->z, p.x, p.z) < 2.6) {
      x += 3;
      break;
    }
  if (fxOf(p, Fx::camp)) {
    bool own = false;
    st.structsNear(p.x, p.z, 5, [&](const Struct& q) {
      if (q.d->cat == "Camp" && !q.ever) own = true;
    });
    if (own) x += fxOf(p, Fx::camp);
  }
  double shield = 1;
  if (p.f & F_RIDE)
    for (const auto& [i, m] : mobs)
      if (m->k == "dogsled" && m->own == p.id && ::has(m->up, "sledfurs")) shield = .5;
  const double chill = shield * w.wind * 10 * (1 - sh) * (can(p, Flag::star) ? .5 : 1) * (1 + soak * .8) *
                       (1 - .5 * std::min(1., worn(p, &Gear::wind))),
               felt = air - chill + x;
  p.felt = lrp(p.felt, felt, std::min(1., g * .8));
  p.air = air;
  p.shel = sh;
  { // what a thermometer beside you would say, wind included. Clothes and food are your own business
    double T = air - chill + (in ? 6 + ins * 16 : heat * .6);
    if (in) T = std::min(T, 20.);
    if (in && heat > 0) T = lrp(T, 21.5, 1 - std::exp(-heat * (.6 + ins) / 7)) + std::min(3., heat * .06);
    if (!in && T > 15) T = 15 + 9 * (1 - std::exp(-(T - 15) / 20));
    if (bath) T = 39;
    if (p.swim) T = 1;
    p.show = lrp(p.show, T, std::min(1., g * .8));
  }
  const double d = p.felt - 8;
  /* under the open sky nobody gets warmer than the day allows: the bar settles where cold and clothes meet */
  const double most = in || heat > 6 || bath || p.heat > 0 ? 100 : clamp(46 + d * 2.1, 0, 96);
  const double by = d > 0 ? std::min(warmb ? 4.6 : 2.4, d * .06) : d * .0165 * D->cold * (1 + soak * .6);
  if (d > 0 && p.warm > most) p.warm = std::max(most, p.warm - (.05 + (p.warm - most) * .004) * D->cold * g);
  else p.warm = clamp(p.warm + by * g, 0, std::max(p.warm, most));
  if (soak > .4 && air < -8 && !heat && !in && !p.swim && !(p.warned["stiff"] > clock)) {
    p.warned["stiff"] = clock + 150;
    toast("Your clothes are freezing stiff on you. Fire, or dry ones, now", p.id, "warn");
  }
  p.trend = lrp(p.trend, (p.warm - warm0) / std::max(g, 1e-6) * 60, 1 - std::exp(-g / 1.5));
  p.heat = std::max(0., p.heat - g);
  p.wet = clamp(p.wet -
                    g * (bath        ? 20
                         : warmb     ? 6
                         : heat > 12 ? 1.6
                                     : .1) +
                    (w.snow > .3 && sh < .3 && !heat ? w.snow * .07 * g * (1 - std::min(.9, worn(p, &Gear::dry))) : 0),
                0, 100);
  if (bath) {
    p.balm = std::max(p.balm, clock + 120);
    p.kos = std::min(100., p.kos + .5 * g);
  }
  const double z = p.sleep ? .38 : 1, act = (run ? 1.5 : 1) * std::max(.4, 1 + fxOf(p, Fx::hunger));
  const double sl = slowly();
  p.food = clamp(p.food - .092 * sl * g * z * act * D->drain * (p.warm < 35 ? 1.3 : 1), 0, 100);
  p.water = clamp(p.water - .115 * sl * g * z * act * D->drain, 0, 100);
  const double kt = room && room->closed && room->warm() ? room->kos : cloth ? cloth->d->kos + (heat > 8 ? 14 : 0) : 0;
  if (lair) {
    p.rest = std::min(100., p.rest + (lair->t == "doublebed" ? .84
                                      : soft                 ? .72
                                                             : .5) *
                                         upMul(*lair, &Upg::speed) * (soft && lair->d->cat != "Camp" ? 1 : 1 + fxOf(p, Fx::rough)) * 600 /
                                         day * g);
    p.hp = std::min(top(p), p.hp + .06 * g);
    const double h = hourOf(t);
    if ((p.until ? t >= p.until : p.rest >= 99 && h > 6.8 && h < 21) || p.warm < 10 || p.food <= 0 || p.water <= 0) {
      toast(p.warm < 10    ? "You wake shaking. The fire is out"
            : p.food <= 0  ? "Hunger wakes you"
            : p.water <= 0 ? "Thirst wakes you"
            : p.until      ? isNight(t) ? "You wake in the dark, as you meant to" : "You wake when you meant to"
                           : "You wake rested",
            p.id);
      wake(p);
    }
  } else if (warmb) p.rest = std::min(100., p.rest + .22 * 600 / day * g);
  else
    p.rest = clamp(p.rest - .083 * sl * (1 - .08 * afterglow(p)) * (1 + fxOf(p, Fx::tired)) * g * D->drain *
                                (run    ? 1.3
                                 : seat ? .35
                                        : 1),
                   0, 100);
  p.kos = clamp(p.kos + (kt > p.kos ? 1.1 * (1 + fxOf(p, Fx::kos)) : -.035) * g, 0, 100);
  const double ms = maxStam(p);
  const bool heavy = weight(p.inv) > cap(p);
  if (run) {
    p.stam = std::max(
        0., p.stam - dt * (p.f & F_SKI ? 4.5 * poled(gear(untag(p.skis)).push) : 8.5) * (rune("raidho") ? .8 : 1) * (heavy ? 1.8 : 1));
    xpAcc += dt;
    if (xpAcc > 6) {
      xpAcc = 0;
      xp(p, 1.2);
    }
  } else if (p.puff < clock)
    p.stam = std::min(ms, p.stam + dt * (p.a == "idle" || seat ? 15 : 9) * (heavy ? .6 : 1) * (.55 + .45 * smooth(12, 38, p.warm)));
  p.stam = std::min(p.stam, ms);
  if (const double rg = worn(p, &Gear::regen); rg && p.hp > 0 && p.warm > 5) p.hp = std::min(top(p), p.hp + rg * g);
  if (p.warm <= 0) hurt(p, 1.0 * g, "the cold", true);
  if (p.food <= 0) hurt(p, .28 * g, "hunger", true);
  if (p.water <= 0) hurt(p, .38 * g, "thirst", true);
  if (p.hp > 0 && p.warm > 30 && p.food > 25 && p.water > 20 && clock - p.hurt > 5)
    p.hp = std::min(top(p), p.hp + (.2 + .12 * afterglow(p) + worn(p, &Gear::regen)) * (1 + p.kos / 45) * (1 + fxOf(p, Fx::heal)) *
                                       (camp.doctor ? 1.5 : 1) * g);
  if (p.dead) return;
  stepBath(p, dt, g);
  if (p.dead) return;
  if (hi == "torch") {
    Stack& s = p.inv[p.h];
    s.d = (s.worn() ? s.d : 240) - g * slowly() * (1 + w.snow * (1 - sh));
    if (s.d <= 0) {
      s.d = 0;
      wear(p, 1);
    }
  }
  if (p.hasJob) {
    const Recipe& r = *::D.recipe(p.job.r);
    p.job.t += dt * p.job.sp * (1.05 + fxOf(p, Fx::craft)) * (p.warm < 28 ? .7 : 1); /* numb fingers */
    if (p.job.t >= r.t) finishCraft(p);
  }
  if (p.fishing && !p.fish.t && clock >= p.fish.at) {
    p.fish.t = clock;
    send(J::obj({{"m", "fish"}, {"st", "bite"}}), p.id);
  }
  if (tick % 2 == 0 && !p.sleep) {
    std::vector<int> l;
    for (const auto& [id, i] : st.items)
      if (std::fabs(i.x - p.x) < 1.15 && std::fabs(i.z - p.z) < 1.15 && (!i.high || std::fabs(i.y - p.y) < 1) &&
          !(i.by == p.id && clock - i.at < 4))
        l.push_back(id);
    for (int id : l) {
      const Str& i = st.items[id].i;
      bool fit = missile(i) && quivered(p);
      if (!fit)
        for (const Stack& s : p.inv)
          if (!s || s.i == i) {
            fit = true;
            break;
          }
      if (fit && ((missile(i) && quivered(p)) || weight(p.inv) + ITEM(i).kg <= cap(p))) pickup(p, id);
    }
    fletch(p);
  }
  warn(p);
}
Struct* Sim::seatOf(const Player& p) const {
  Struct* b = nullptr;
  double bd = 1.1;
  st.structsNear(p.x, p.z, 1.2, [&](Struct& s) {
    if (!s.d->hasSeat || std::fabs(s.y - p.y) > .8) return;
    const double d = dist(s.x, s.z, p.x, p.z);
    if (d < bd) {
      bd = d;
      b = &s;
    }
  });
  return b;
}
void Sim::warn(Player& p) {
  const struct {
    const char* k;
    bool on, ok;
    const char* x;
  } W[5] = {{"cold", p.warm < 28, p.warm > 45, "You are freezing. Find fire or shelter"},
            {"food", p.food < 22, p.food > 45, "You are starving"},
            {"water", p.water < 22, p.water > 45, "Your mouth is dry. Melt snow at a fire"},
            {"rest", p.rest < 16, p.rest > 45, "You can barely stand. Sleep soon"},
            {"wet", p.wet > 60 && !p.swim && p.dip < .02, p.wet < 20, "Soaked through. Dry off by a fire, now"}};
  for (const auto& q : W) {
    double& w = p.warned[q.k];
    if (q.on && !(w > clock)) {
      w = clock + 70;
      toast(q.x, p.id, "warn");
    }
    if (!q.on && w > clock + 2 && q.ok) w = 0;
  }
}
/** open water: how long someone lasts in it is their own business, mostly */
void Sim::stepWater(Player& p, double dt) {
  const double depth = world->open(p.x, p.z) ? -world->height(p.x, p.z) : 0, g = dt * speed;
  const bool was = p.swim;
  p.swim = depth > .95;
  if (depth > .15) {
    p.wet = std::min(100., p.wet + (p.swim ? 200 : depth * 40) * dt);
    if (!p.swim) p.warm = std::max(0., p.warm - g * depth * .9 * (1 - std::min(.8, worn(p, &Gear::swim))));
    p.fishing = p.swim ? false : p.fishing;
  }
  if (!p.swim) {
    if (was && p.dip > .22) p.plunge = clock + 240;
    if (depth <= .05) {
      p.dip = std::max(0., p.dip - g / (p.felt > 14 ? 16 : 60));
      if (p.plunge > clock && p.warm > 72 && p.wet < 40) {
        p.plunge = 0;
        if (p.stats["iced"] < 10) p.stats["iced"]++;
        p.heat = std::max(p.heat, 120.);
        p.kos = std::min(100., p.kos + 18);
        xp(p, 14);
        toast("Your blood sings. The next swim will be longer", p.id, "good");
      }
    }
    return;
  }
  if (!was) {
    fx("splash", p.x, p.z);
    p.warm = std::max(4., p.warm - 14 * (1 - std::min(.8, worn(p, &Gear::swim)))); /* the first breath */
    if (p.hasJob) {
      p.hasJob = false;
      send(J::obj({{"m", "job"}, {"j", J()}}), p.id);
    }
    if (!p.warned["swum"]) {
      p.warned["swum"] = 1;
      toast("Cold! The ring round your heart shows how long you can take it", p.id, "warn");
    }
    if (std::find(goals.begin(), goals.end(), "swim") == goals.end()) bump("swim");
  }
  const double last = 52 * std::max(.35, 1 + fxOf(p, Fx::swim) + worn(p, &Gear::swim)) * (p.grease > clock ? 1.7 : 1) *
                      (1 + p.stats["iced"] * .04),
               before = p.dip;
  p.dip += g / last;
  p.warm = std::max(0., p.warm - g * 78 / last);
  const bool heavy = weight(p.inv) > cap(p), go = p.a == "swim";
  p.stam = std::max(0., p.stam - dt * ((go ? p.f & F_RUN ? 9 : 2.6 : 1.1) * (heavy ? 2.6 : 1) * (p.dip > .7 ? 1.6 : 1)));
  if (before < .5 && p.dip >= .5) toast("The cold has your hands. Turn back", p.id, "warn");
  if (before < .85 && p.dip >= .85) toast("You cannot feel your legs. Out, now", p.id, "warn");
  if (heavy && !(p.warned["sink"] > clock)) {
    p.warned["sink"] = clock + 25;
    toast("The pack drags you down", p.id, "warn");
  }
  if (p.dip > 1) hurt(p, 5.5 * g, "the cold water", true);
  if (p.stam <= 0) hurt(p, 8 * g, "the deep water", true);
  if (Stack& q = p.inv[p.h]; q.i == "torch") {
    q.d = (q.worn() ? q.d : 240) - 40 * g;
    if (q.d <= 0) wear(p, 999);
  }
  if (tick % 9 == 0) fx("ripple", p.x, p.z, J::obj({{"g", go ? 1 : 0}}));
}
void Sim::cast(Player& p, double x, double z) {
  const ItemDef* q = held(p);
  if (!q || q->tool != "rod" || broken(p.inv[p.h]) || p.swim || !world->open(x, z) || !near(p, x, z, 5.5)) return;
  p.fishing = true;
  p.fish = {-1, clock + (4 + R() * 12) * (1 - std::min(.6, fxOf(p, Fx::fish))), 0, x, z};
  send(J::obj({{"m", "fish"}, {"st", "wait"}, {"x", x}, {"z", z}}), p.id);
}
void Sim::drink(Player& p, double x, double z) {
  if (!world->open(x, z) || !near(p, x, z, 3.2) || p.warned["drank"] > clock) return;
  p.warned["drank"] = clock + 1.2;
  if (world->onFjord(x, z)) return toast("Salt. That would only make it worse", p.id, "warn");
  p.water = std::min(100., p.water + 26);
  p.warm = std::max(5., p.warm - 3);
  fx("sip", p.x, p.z, J::obj({{"p", p.id}}));
}
void Sim::stepIce(Player& p, double dt, bool run) {
  const double th = world->ice(p.x, p.z, t);
  bool hole = false;
  st.structsNear(p.x, p.z, .35, [&](const Struct& s) {
    if (s.t == "icehole") hole = true;
  });
  if (p.firm > clock) {
    p.crack = 0;
    return;
  }
  st.structsNear(p.x, p.z, .8, [&](const Struct& s) {
    if (s.t == "icebreak") {
      hole = true;
      p.crack = std::max(p.crack, .97);
    }
  });
  const double load = (p.f & F_SKI ? .42 : 1) * (run ? 1.12 : 1) * (.82 + std::min(.5, weight(p.inv) / 160)) * (1 + fxOf(p, Fx::heavy));
  if (th > load && !hole) {
    p.crack = std::max(0., p.crack - dt * .7);
    return;
  }
  const double was = p.crack;
  p.crack += dt * clamp((load - th) * 1.5 + .25, .25, 3) + (th < .12 ? 1 : 0);
  for (double c : {.15, .5, .8})
    if (was < c && p.crack >= c) {
      fx("crack", p.x, p.z, J::obj({{"n", c}}));
      if (c == .15) toast("The ice groans under you", p.id, "warn");
    }
  if (p.crack >= 1) plunge(p);
}
