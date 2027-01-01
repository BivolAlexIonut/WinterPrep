/** What hands do in the world: strike, fell, shoot, use, fish, and the orders that come from players. */
#include "sim_in.h"
// ---------------------------------------------------------------- commands
/** words from a player: no marks, no spaces round them, and never half a letter at the end */
static Str tidy(const Str& in, size_t most) {
  Str x;
  for (size_t i = 0; i < in.size();) {
    const unsigned char c = in[i];
    const size_t n = c < 0x80 ? 1 : c < 0xc0 ? 0 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : c < 0xf8 ? 4 : 0;
    if (!n || i + n > in.size()) {
      i++;
      continue;
    }
    if (x.size() + n > most) break;
    if (c >= 0x20 && c != '<' && c != '>' && c != 0x7f && !(c == ' ' && x.empty())) x.append(in, i, n);
    i += n;
  }
  while (!x.empty() && x.back() == ' ') x.pop_back();
  return x;
}
void Sim::cmd(const Str& id, const J& c) {
  Player* q = player(id);
  if (!q) return;
  Player& p = *q;
  const Str& k = c["c"].str();
  if (k == "chat") {
    Str x = c["x"].str().substr(0, 160);
    while (!x.empty() && x.back() == ' ') x.pop_back();
    if (!x.empty()) send(J::obj({{"m", "chat"}, {"id", id}, {"name", p.name}, {"x", x}}));
    return;
  }
  if (k == "ping") return send(J::obj({{"m", "ping"}, {"id", id}, {"x", c["x"].num()}, {"z", c["z"].num()}}));
  if (k == "respawn") return respawn(p);
  if (p.sunk > 0 && !p.dead) {
    if (k == "climb") struggle(p);
    return;
  }
  if (p.dead || p.down || (p.sleep && k != "wake" && k != "until")) return;
  if (k == "until") return sleepUntil(p, c["k"].str());
  if (k == "ammo") return chooseShot(p, c["i"].str());
  if (k == "sauna") return sauna(p, c);
  using Fn = void (Sim::*)(Player&, const J&);
  static const std::unordered_map<Str, Fn> F{
      {"swing", &Sim::swing},  {"shoot", &Sim::shoot},       {"use", &Sim::use},         {"fish", &Sim::fishCmd}, {"craft", &Sim::craft},
      {"build", &Sim::build},  {"demolish", &Sim::demolish}, {"upgrade", &Sim::upgrade}, {"paint", &Sim::paint},  {"mend", &Sim::mend},
      {"mod", &Sim::mod},      {"whet", &Sim::whet},         {"move", &Sim::moveSlot},   {"quick", &Sim::quick},  {"stash", &Sim::stash},
      {"loot", &Sim::lootAll}, {"drop", &Sim::dropCmd},      {"item", &Sim::item},       {"trade", &Sim::trade},  {"cook", &Sim::cook},
      {"renew", &Sim::renew}};
  if (k == "rite") return court.call(p, c);
  if (k == "bigger") return bigger(p);
  if (k == "grow") return growHouse(p, c);
  if (k == "recast") return recastPiece(p, c);
  if (k == "horn") {
    const ItemDef* q = held(p);
    if (q && q->tool == "horn") horn(p);
    return;
  }
  if (k == "unset") return unset(p, c);
  if (k == "talk") return camp.answer(p, c);
  if (k == "errand") return camp.errand(p, c);
  if (auto f = F.find(k); f != F.end()) return (this->*f->second)(p, c);
  if (k == "wake") return wake(p);
  if (k == "name") { // what is written on a chest
    Struct* s = st.get(c["id"].i());
    if (!s || !canName(*s) || !c["x"].isStr() || dist(s->x, s->z, p.x, p.z) > 6 || st.apart(p.x, p.z, p.y, *s)) return;
    s->name = tidy(c["x"].str(), 40);
    return upd(*s);
  }
  if (k == "stop") {
    p.hasJob = p.fishing = false;
    return send(J::obj({{"m", "job"}, {"j", J()}}), p.id);
  }
  if (k == "learn") {
    const Str &i = c["i"].str(), why = canLearn(p.perks, p.xp, i);
    if (!why.empty()) return toast(why, p.id, "warn");
    const double was = top(p);
    p.perks[i]++;
    relearn(p);
    p.hp += std::max(0., top(p) - was);
    tell(p);
    dirty.insert(p.id);
    fx("level", p.x, p.z, J::obj({{"p", p.id}}));
    const Perk& q = ::D.perks[i];
    toast(q.name + ". " + q.text, p.id, "good");
    return bump("learned");
  }
  if (k == "forget") {
    if (!spent(p.perks)) return;
    const int d = ifloor(t) + 1;
    if (p.stats["forgot"] == d) return toast("You have started over once today already", p.id, "warn");
    p.stats["forgot"] = d;
    p.perks.clear();
    relearn(p);
    p.hp = std::min(p.hp, top(p));
    tell(p);
    dirty.insert(p.id);
    return toast("All your skill points are yours to spend again", p.id, "good");
  }
  if (k == "dye") {
    int e = -1;
    for (int i = 0; i < WORN; i++)
      if (c["e"].str() == WARDROBE[i]) e = i;
    if (e < 0) return;
    const Dye v = cleanDye(c["v"]);
    if (const int q = WEARS[e]; q >= 0 && p.eq[q]) {
      p.eq[q].c = v;
      dirty.insert(p.id);
    } else p.own[e] = v;
    bump("dyed");
    return send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
  }
  if (k == "hair") {
    p.hair = (int)clamp(c["v"].i(), 0, p.ch.empty() ? 9 : (double)::D.hairs.size() - 1);
    return send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
  }
  if (k == "rest") {
    auto i = st.items.find(c["i"].i());
    if (i == st.items.end()) return;
    Ground& g = i->second;
    const double x = c["x"].num(), z = c["z"].num(), y = c["y"].num();
    if (!std::isfinite(x + z + y) || dist(x, z, g.x, g.z) > 9 || dist(x, z, p.x, p.z) > 60 || std::fabs(x) > HALF - 2 ||
        std::fabs(z) > HALF - 2)
      return;
    g.x = r2(x);
    g.z = r2(z);
    const double s = st.stand(x, z, y);
    g.high = s > st.ground(x, z) + .5;
    g.y = g.high ? r2(s) : 0;
    return send(J::obj({{"m", "im"}, {"id", g.id}, {"x", g.x}, {"z", g.z}, {"y", g.y}}));
  }
  if (k == "dig") {
    if (clock >= p.cd - .08) {
      p.cd = clock + .3;
      dig(p, c["a"].num());
    }
    return;
  }
  if (k == "snow") {
    if (st.floorAt(p.x, p.z)) return;
    p.water = std::min(100., p.water + 7);
    p.warm = std::max(0., p.warm - 5);
    return fx("snow", p.x, p.z);
  }
  if (k == "unequip") {
    const int e = slotOf(c["e"].str());
    if (e < 0 || !p.eq[e]) return;
    if (stow(p.inv, p.eq[e])) return toast("No room in your pack", p.id, "warn");
    p.eq[e].clear();
    dirty.insert(p.id);
    send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
  }
}
void Sim::swing(Player& p, const J& c) {
  if (clock < p.cd - .08) return;
  const Stack& hs = p.inv[p.h];
  const Gear G = gear(hs);
  const ItemDef* def = held(p);
  const Str tool = def ? def->tool : "";
  const double a = c["a"].num(),
               reach = (tool == "spear"   ? 3.1
                        : tool == "sword" ? 2.35
                                          : 2.15) +
                       (G.reach ? (def && def->reach ? G.reach - 2.15 : G.reach) : 0),
               arc = tool == "spear"     ? .5
                     : def && def->sweep ? 1.35
                                         : 1.15;
  p.cd = clock + (G ? G.spd : .48);
  const double cost = (tool == "axe" || tool == "pick" ? 4.2 : 5) * (def && def->spd > .7 ? 1.7 : 1) * (G ? G.stam : 1);
  const bool tired = p.stam < cost;
  p.stam = std::max(0., p.stam - cost);
  std::vector<std::pair<double, Mob*>> hits;
  for (auto& [id, m] : mobs) {
    if (m->st == "dead" || m->d->mood == "none" || m->st == "fly" || std::fabs(st.ground(m->x, m->z) - p.y) > 1.7) continue;
    if (court.hidden(*m) || m->alt > 2) continue;
    double hx, hz;
    const double d = court.gap(*m, p.x, p.z, hx, hz);
    if (d < reach && std::fabs(wrapPi(m::atan2(hx - p.x, hz - p.z) - a)) < arc + (d < .5 ? .6 : 0)) hits.push_back({d, m.get()});
  }
  std::stable_sort(hits.begin(), hits.end(), [](auto& x, auto& y) { return x.first < y.first; });
  if (!hits.empty()) {
    const int n = std::min((int)hits.size(), def && def->sweep ? (int)def->sweep : 1);
    for (int i = 0; i < n; i++) {
      Mob& m = *hits[i].second;
      double dm = (G && G.dmg ? G.dmg : 4) * (1.06 + fxOf(p, Fx::melee) + charm(p, &ItemDef::might)) * (tired ? .5 : 1) * (.9 + R() * .2) *
                  (rune("uruz") ? 1.1 : 1) * (i ? .7 : 1);
      if (m.k == "troll") dm *= tool == "torch" ? 4 : G ? G.troll : 1;
      else if (G && uncanny(m)) dm *= 1 + (G.troll - 1) * .7;
      if (def && def->sea && m.d->sea) dm *= def->sea;
      if (m.is({"idle", "eat", "walk"}) && m.aw < .5 && m.d->brain != "pack") dm *= 1.7;
      if (G) sting(p, m, dm, G);
      else hurtMob(m, dm, &p, a, 0);
      if (tool == "torch" && m.k != "troll" && m.k != "polarbear" && m.d->mood != "boss") {
        m.st = "flee";
        m.tm = 2.5;
        if (m.k == "wolf") {
          m.st = "pack";
          m.cd = 5;
          wild.shaken(m, .12);
        }
      }
    }
    if (def && def->dur) wear(p);
    return;
  }
  if (c["sid"]) {
    Struct* s = st.get(c["sid"].i());
    if (s && near(p, s->x, s->z, 4) && tool == "hammer") {
      const double mx = sturdy(p, *s);
      if (s->hp < mx) {
        s->hp = std::min(mx, s->hp + 45);
        fx("hammer", s->x, s->z);
        upd(*s);
        wear(p);
        xp(p, .5);
      }
    }
    return;
  }
  const int id = c["id"].i(-1);
  if (tool == "shovel" || id < 0) {
    if (dig(p, a)) return;
  }
  if (id < 0 || id >= (int)world->nodes.size() || st.gone(id)) return;
  const Node& n = world->nodes[id];
  const NodeDef& d = *n.d;
  if (!near(p, n.x, n.z, 2.9 + d.r)) return;
  if (!d.tool.empty() && tool != d.tool) {
    fx("thud", n.x, n.z);
    double& w = p.warned["tool" + d.tool];
    if (!w || clock - w > 6) {
      w = clock;
      toast(d.tool == "axe" ? "You need an axe for this" : "You need a pick for this", p.id, "warn");
    }
    return;
  }
  double power = (G && G.power ? G.power : 5) * (1.06 + fxOf(p, d.tool == "pick" ? Fx::mine : Fx::chop)) * (tired ? .55 : 1) *
                 (rune("uruz") ? 1.1 : 1);
  NodeState& e = st.nodes[id];
  if (d.tree && !e.last.empty() && e.last != p.id && clock - e.lt < 3) {
    power *= 1.6;
    fx("rhythm", n.x, n.z);
  }
  e.last = p.id;
  e.lt = clock;
  e.hp = (e.hp >= 0 ? e.hp : d.hp * n.s) - power;
  if (d.tree && e.hp > 0 && can(p, Flag::fell) && R() < .125) {
    e.hp = 0;
    fx("rhythm", n.x, n.z);
  }
  const double left = e.hp;
  wear(p);
  fx(d.tree ? "chop" : "mine", n.x, n.z, J::obj({{"id", id}, {"a", a}, {"k", n.name()}}));
  xp(p, .6);
  if (left <= 0) breakNode(n, p);
  else send(J::obj({{"m", "node"}, {"id", id}, {"d", J::obj({{"hp", r1(left)}})}}));
}
/** a blow with everything the weapon adds: luck, need, fire, frost, poison, and what it gives back */
void Sim::sting(Player& p, Mob& m, double dm, const Gear& G) {
  const bool great = m.d->mood == "boss" || m.d->legend;
  if (great) dm *= G.dawn;
  if (G.want) dm *= 1 + G.want * (1 - clamp(p.hp / top(p)));
  const bool crit = G.crit && R() < G.crit;
  if (crit) {
    dm *= 2;
    fx("crit", m.x, m.z, J::obj({{"id", m.id}}));
  }
  if (G.bleed && m.k != "troll") {
    m.bleed = std::max(m.bleed, G.bleed);
    m.bleedD = std::max(m.bleedD, dm * .07);
  }
  if (G.sear) {
    m.sear = 3;
    m.searD = std::max(3., dm * G.sear * .012);
  }
  if (G.chill) m.chill = 3;
  if (G.leech && m.d->mood != "none") {
    const double h = std::min(7., dm * G.leech);
    p.hp = std::min(top(p), p.hp + h);
  }
  const double a = m::atan2(m.x - p.x, m.z - p.z);
  hurtMob(m, dm, &p, a, G.knock);
  if (m.st != "dead" && !(G.def && (one(G.def->tool, {"maul", "club", "hammer", "torch", "rod", "shovel"}) || p.inv[p.h].i == "sling")))
    wild.wound(m, dm);
}
/** bring a tree down in a given direction, whoever did it */
void Sim::fell(int id, double a, const Str& by) {
  const Node& n = world->nodes[id];
  if (st.gone(id)) return;
  NodeState g;
  g.gone = t + n.d->respawn;
  st.nodes[id] = g;
  send(J::obj({{"m", "node"}, {"id", id}, {"d", g.json()}}));
  send(J::obj({{"m", "fall"}, {"id", id}, {"a", r2(a)}}));
  falling.push_back({id, a, clock + 1.95, n.x, n.z, by});
}
/** where something that breaks loose comes to lie: near, on land, and not down a cliff from whoever worked for it */
Vec2d Sim::handy(double x, double z, double r, const Player* p) {
  const bool by = p && dist(p->x, p->z, x, z) < 6;
  const double y = by ? p->y : st.ground(x, z);
  Vec2d best{x, z};
  double bs = 1e9;
  for (int i = 0; i < 9; i++) {
    const double a = R() * 2 * PI, q = std::sqrt(R()) * r, u = x + m::sin(a) * q, v = z + m::cos(a) * q;
    const Vec2d c = st.collide(u, v, .15, false, st.ground(u, v));
    const double s = std::fabs(st.ground(u, v) - y) + world->slope(u, v) * .8 + (world->open(u, v) && !st.floorAt(u, v) ? 9 : 0) +
                     (dist(c.x, c.z, u, v) > .05 ? 2 : 0) + (by ? dist(u, v, p->x, p->z) * .12 : 0);
    if (s < bs) {
      bs = s;
      best = {u, v};
    }
    if (i > 1 && bs < .9) break;
  }
  return best;
}
void Sim::breakNode(const Node& n, Player& p) {
  const NodeDef& d = *n.d;
  NodeState g;
  g.gone = t + d.respawn;
  st.nodes[n.id] = g;
  send(J::obj({{"m", "node"}, {"id", n.id}, {"d", g.json()}}));
  xp(p, d.tree ? 6 : 4);
  bump("n_" + n.name());
  if (d.tree) bump("trees");
  if (d.tree) {
    const double a = m::atan2(n.x - p.x, n.z - p.z) + (R() - .5) * .5;
    send(J::obj({{"m", "fall"}, {"id", n.id}, {"a", r2(a)}}));
    falling.push_back({n.id, a, clock + 1.95, n.x, n.z, p.id});
    return;
  }
  for (const Drop& q : d.drops)
    if (R() < q.ch) {
      int c = q.lo + ifloor(R() * (q.hi - q.lo + 1));
      if (!d.tool.empty() && R() < gear(p.inv[p.h]).loot) c += std::max(1, c / 3);
      if (d.tool == "pick") c += more(p, Fx::ore);
      if (!d.tool.empty())
        for (; c > 0; c -= 4) {
          const Vec2d v = handy(n.x, n.z, 1.2, &p);
          dropItem(q.i, std::min(4, c), v.x, v.z);
        }
      else {
        if (d.skill == "fish") c += more(p, Fx::extra);
        if (R() < charm(p, &ItemDef::luck)) c++;
        give(p, q.i, c);
      }
    }
}
void Sim::land(const Falling& f) {
  const Node& n = world->nodes[f.id];
  const NodeDef& d = *n.d;
  const double L = 5.5 * n.s, sx = m::sin(f.a), sz = m::cos(f.a);
  Player* by = player(f.by);
  fx("crash", f.x + sx * L * .6, f.z + sz * L * .6, J::obj({{"a", f.a}}));
  for (auto& [id, m] : mobs)
    if (m->st != "dead" && m->st != "fly" && m->d->mood != "none" && segDist(m->x, m->z, f.x, f.z, f.x + sx * L, f.z + sz * L).d < 1)
      hurtMob(*m, m->d->mood == "boss" ? 45 + m->d->hp * .012 : 70, by, f.a);
  for (Player* p : online())
    if (!p->dead && segDist(p->x, p->z, f.x + sx, f.z + sz, f.x + sx * L, f.z + sz * L).d < .75) hurt(*p, 28, "a falling tree");
  for (int i = 0; i < d.logs + (d.logs && by ? more(*by, Fx::log) + (R() < gear(by->inv[by->h]).loot * 1.5 ? 1 : 0) : 0); i++) {
    const double k = 1.4 + i * 1.7;
    dropItem("log", 1, f.x + sx * k, f.z + sz * k);
  }
  for (const Drop& q : d.drops)
    if (R() < q.ch) {
      const double k = 1 + R() * L * .8;
      const int c = q.lo + ifloor(R() * (q.hi - q.lo + 1));
      const double x = f.x + sx * k + (R() - .5) * 1.6, z = f.z + sz * k + (R() - .5) * 1.6;
      dropItem(q.i, c, x, z);
    }
}
void Sim::shoot(Player& p, const J& c) {
  Stack& s = p.inv[p.h];
  const Gear G = gear(s);
  const Str t = G ? G.def->tool : "";
  if (G && G.def->home) return hurl(p, c);
  if (!s || !one(t, {"bow", "crossbow", "throw"}) || clock < p.cd - .1) return;
  if (broken(s)) {
    p.cd = clock + .6;
    return toast(s.i == "bow" || t == "bow" ? "The string is gone. A forge can make it new" : "It is broken. A forge can make it new", p.id,
                 "warn");
  }
  const double a = c["a"].num();
  Str ammo;
  const Str weapon = s.i;
  if (t == "throw") ammo = s.i;
  else ammo = loadWith(*G.def, p.am[t == "bow" ? 0 : 1], [&](const Str& i) { return shafts(p, i); });
  if (ammo.empty()) return toast(t == "crossbow" ? "No bolts" : s.i == "sling" ? "No stones" : "No arrows", p.id, "warn");
  const double pow = t == "bow" ? clamp(c["pow"].num(), .25, 1) : 1;
  const ItemDef& A = ITEM(ammo);
  loose(p, ammo);
  p.cd = clock + (t == "crossbow" ? G.spd * G.draw * (1 - std::min(.6, fxOf(p, Fx::load))) : t == "throw" ? .55 : .4);
  p.stam = std::max(0., p.stam - 5 * G.stam);
  const double v = weapon == "javelin"      ? 21
                   : weapon == "throwknife" ? 19
                   : ammo == "flare"        ? 22
                   : t == "throw"           ? 15
                   : t == "crossbow"        ? 40
                                            : 14 + 18 * pow + (weapon == "longbow" ? 5 : 0),
               far = v * (ammo == "flare" ? 1.3
                          : t == "throw"  ? .8
                                          : .4 + .7 * pow),
               oy = std::max(p.y, st.ground(p.x, p.z)) + 1.3;
  double dir = a, D = far * .6, ty = NAN;
  // what it is meant for: a beast, led by how fast it runs, or a spot on the ground. Without either, along the slope
  const Mob* q = c["id"] ? mob(c["id"].i()) : nullptr;
  if (q && (q->st == "dead" || dist(q->x, q->z, p.x, p.z) > 60)) q = nullptr;
  if (q) {
    double tx = q->x, tz = q->z;
    for (int i = 0; i < 2; i++) {
      const double T = dist(tx, tz, p.x, p.z) / v, u = q->move || q->v > .4 ? std::min(q->v, 9.) : 0;
      tx = q->x + m::sin(q->r) * u * T;
      tz = q->z + m::cos(q->r) * u * T;
    }
    const double b = m::atan2(tx - p.x, tz - p.z);
    if (std::fabs(wrapPi(b - a)) < .7) {
      dir = b;
      D = dist(tx, tz, p.x, p.z);
      ty = st.ground(q->x, q->z) + q->alt + std::min(3.4, q->d->r * 1.15) + .12;
      if (q->st == "fly") ty += q->rise * D / v; // where it will be, not where it is
      else ty += st.ground(tx, tz) - st.ground(q->x, q->z);
    }
  } else if (c["y"].isNum()) {
    const double tx = c["x"].num(), tz = c["z"].num();
    if (std::isfinite(tx + tz + c["y"].num()) && dist(tx, tz, p.x, p.z) < 90) {
      D = std::max(1.2, dist(tx, tz, p.x, p.z));
      ty = c["y"].num() + .1;
    }
  }
  D = std::min(D, far);
  if (!std::isfinite(ty)) ty = st.ground(p.x + m::sin(dir) * D, p.z + m::cos(dir) * D) + .9;
  dir += (R() - .5) * 2 * ((1 - pow) * .09 + (p.f & F_RUN ? .05 : 0));
  const double T = std::max(.04, D / v), vy = clamp((ty - oy) / T + .5 * FALL * T, -v * 1.6, v), sn = m::sin(dir), cs = m::cos(dir),
               life = ammo == "flare" ? 1.3 : 3;
  arrows.push_back({p.x + sn * .5, p.z + cs * .5, sn * v, cs * v, life,
                    G.dmg * (A.mul ? A.mul : 1) * (.35 + .65 * pow) * (1.06 + fxOf(p, Fx::bow) + charm(p, &ItemDef::might)), p.y, oy, vy,
                    p.id, ammo, A.burn, G.troll * (A.troll ? A.troll : 1), G.bleed, G});
  arrows.back().g.troll = arrows.back().troll;
  fx("arrow", p.x, p.z,
     J::obj(
         {{"a", r2(dir)}, {"v", v}, {"l", life}, {"i", ammo}, {"y", r2(p.y)}, {"h", r2(oy)}, {"vy", r2(vy)}, {"p", p.id}, {"w", weapon}}));
  if (t != "throw") wear(p);
}
void Sim::use(Player& p, const J& c) {
  const Str& k = c["k"].str();
  const int id = c["id"].i(-1);
  if (k == "node") {
    if (id < 0 || id >= (int)world->nodes.size() || st.gone(id)) return;
    const Node& n = world->nodes[id];
    if (!near(p, n.x, n.z) || !n.d->tool.empty()) return;
    fx("pick", n.x, n.z, J::obj({{"k", n.name()}}));
    return breakNode(n, p);
  }
  if (k == "item") {
    auto i = st.items.find(id);
    if (i != st.items.end()) {
      const Ground& g = i->second;
      if (near(p, g.x, g.z) && !st.apart(p.x, p.z, p.y, g.x, g.z, g.high ? g.y : st.ground(g.x, g.z)) &&
          std::fabs((g.high ? g.y : st.ground(g.x, g.z)) - p.y) < (g.high ? 1.8 : 2.5)) {
        const Str kind = g.i;
        const double gx = g.x, gz = g.z;
        pickup(p, id);
        std::vector<int> more; // one bends down once for all of a kind that lies together
        for (const auto& [j, q] : st.items)
          if (j != id && q.i == kind && !q.high && dist(q.x, q.z, gx, gz) < 2.4 && near(p, q.x, q.z) &&
              std::fabs(st.ground(q.x, q.z) - p.y) < 2.5 && !st.apart(p.x, p.z, p.y, q.x, q.z, st.ground(q.x, q.z)))
            more.push_back(j);
        for (int j : more) {
          Inv room = p.inv;
          if (weight(p.inv) + ITEM(kind).kg <= cap(p) * 1.5 && !addItem(room, kind, 1)) pickup(p, j);
        }
      }
    }
    return;
  }
  if (k == "mob") {
    Mob* m = mob(id);
    if (!m || !near(p, m->x, m->z, 4)) return;
    const bool alt = (bool)c["alt"];
    if (m->k == "sled") {
      if (alt) send(J::obj({{"m", "open"}, {"id", "e" + std::to_string(m->id)}, {"inv", invJson(m->inv)}, {"name", "Pulk sled"}}), p.id);
      else if (m->own == p.id) {
        m->own.clear();
        fx("drop", m->x, m->z);
      } else if (m->own.empty()) {
        for (auto& [i, q] : mobs)
          if (q->k == "sled" && q->own == p.id) q->own.clear();
        m->own = p.id;
        fx("drop", m->x, m->z);
      }
    }
    if (m->k == "dogsled") {
      if (alt) send(J::obj({{"m", "open"}, {"id", "e" + std::to_string(m->id)}, {"inv", invJson(m->inv)}, {"name", "Dog sled"}}), p.id);
      else mount(p, *m);
      return;
    }
    if (m->k == "elkhound" || m->k == "forestcat") return befriend(p, *m);
    if ((m->k == "dog" || m->k == "cat") && (m->own == p.id || m->own.empty())) {
      m->own = p.id;
      m->n = hashId(p.id);
      if (alt) {
        m->st = m->st == "stay" ? "follow" : "stay";
        const Str nm = m->k == "cat" ? "Your cat" : "Your husky";
        toast(nm + (m->st == "stay" ? " will wait here" : " comes along"), p.id, "info");
      } else befriend(p, *m);
      return;
    }
    if (m->k == "crew" || m->k == "pedlar") {
      if (m->k == "pedlar") bump("pedlar");
      return camp.talk(p, *m);
    }
    if (m->k == "sami") {
      bump("ailu");
      send(J::obj({{"m", "trade"}, {"line", ailu()}}), p.id);
      m->an = "wave";
      m->tm = 1.4;
    }
    return;
  }
  if (k == "player") {
    Player* q = player(c["id"].str());
    if (q && q->down && near(p, q->x, q->z)) {
      q->down = 0;
      q->hp = 30;
      q->warm = std::max(q->warm, 30.);
      toast(p.name + " pulled " + q->name + " back to their feet");
      fx("revive", q->x, q->z);
      xp(p, 15);
    }
    return;
  }
  if (k == "ice" && c["id"].i() == 1) return drink(p, c["x"].num(), c["z"].num());
  if (k == "ice" && c["id"].i() == 2) return cast(p, c["x"].num(), c["z"].num());
  if (k == "ice") return cutHole(p, c["x"].num(), c["z"].num());
  Struct* sp = st.get(id);
  if (!sp || !near(p, sp->x, sp->z, sp->t == "whale" ? 6 : 4) || std::fabs(sp->y - p.y) > 2) return;
  if (st.apart(p.x, p.z, p.y, *sp)) return toast("There is a wall between you and that", p.id, "warn");
  Struct& s = *sp;
  const BuildDef& d = *s.d;
  if (c["alt"] && d.cat == "Camp" && !s.ever && !(d.hasFire && s.lit)) {
    J q = J::obj({{"id", s.id}});
    return demolish(p, q);
  }
  if (s.t == "ritestone") return send(J::obj({{"m", "rite"}, {"id", s.id}}), p.id);
  if (s.t == "forge") return send(J::obj({{"m", "forge"}, {"id", s.id}}), p.id);
  if (camp.use(p, s)) return;
  if (d.beds_ || d.herd.most || d.work.days > 0 || s.t == "well" || s.t == "sink" || s.t == "shower" || s.t == "clothesline" ||
      s.t == "watchbell")
    return homeUse(p, s, (bool)c["alt"]);
  if (d.hasFire) return useFire(p, s, c);
  if (isDoor(s.t)) {
    if (snowedIn(p, s)) return;
    s.open = !s.open;
    fx("door", s.x, s.z, J::obj({{"n", s.open ? 1 : 0}}));
    return upd(s);
  }
  if (!d.beds.empty()) return sleepIn(p, s);
  if (d.rack) return useRack(p, s);
  if (s.t == "sign") {
    if (c["x"].isStr()) {
      s.text = tidy(c["x"].str(), 40);
      upd(s);
    }
  } else if (s.t == "fishtrap") {
    if (s.n > 0) {
      const int n = s.n + more(p, Fx::trap);
      give(p, "fish", n);
      s.n = 0;
      bump("game");
      xp(p, 6);
      upd(s);
    } else toast("Nothing yet. Fish find it in their own time", p.id);
  } else if (s.t == "icehole") startFish(p, s);
  else if (s.t == "runestone") {
    if (!::has(runes, s.rune)) {
      runes.push_back(s.rune);
      const RuneDef* r = nullptr;
      for (const RuneDef& q : ::D.runes)
        if (q.id == s.rune) r = &q;
      send(J::obj({{"m", "rune"}, {"id", r->id}}));
      toast(r->name + ". " + r->fx, "", "rune");
      fx("rune", s.x, s.z);
      dirty.insert(p.id);
      for (Player* q : online()) xp(*q, 20);
    }
  } else if (s.t == "page") {
    if (!::has(lore, s.n)) lore.push_back(s.n);
    send(J::obj({{"m", "lore"}, {"n", s.n}}));
    removeStruct(s.id);
  } else if (s.t == "gift") {
    const double x = s.x, z = s.z;
    for (const Stack& q : loot("gift", 8))
      if (q) give(p, q.i, q.n, q.d);
    fx("gift", x, z);
    removeStruct(s.id);
  } else if (s.t == "varde") useVarde(p, s);
  else if (s.t == "snare") {
    if (s.full) {
      s.full = false;
      s.at = this->t;
      const int n = 1 + more(p, Fx::trap);
      give(p, "meat", n);
      give(p, "hide", 1);
      bump("game");
      xp(p, 8);
      upd(s);
    } else toast("Empty. Hares move at night, far from noise", p.id);
  } else if (s.t == "barometer") {
    const double h = stormIn(seed, this->t);
    toast(h < 0    ? "High pressure. No storm within the day."
          : h == 0 ? "The needle lies on the floor. This is the storm."
                   : fmt("Falling. Storm in about %d hours.", (int)std::max(1., m::round(h))),
          p.id, "info");
  } else if (s.t == "fiddle") {
    fx("music", s.x, s.z, J::obj({{"p", p.id}}));
    for (Player* q : online())
      if (near(*q, s.x, s.z, 10)) q->kos = std::min(100., q->kos + 12);
  } else if (s.hasInv)
    send(J::obj({{"m", "open"}, {"id", "s" + std::to_string(s.id)}, {"inv", invJson(s.inv)}, {"name", d.name}, {"only", d.acceptName}}),
         p.id);
}
Str Sim::ailu() const {
  if (int n = 0; [&] {
        for (const auto& a : camp.mates)
          if (!a.state && !a.known) n++;
        return n;
      }() && dayOf(t) % 2 == 0)
    return "I have seen smoke where no one lives. People from the black ship. They will not see the sun without help.";
  const double h = stormIn(seed, t);
  const int d = dayOf(t);
  static const char* const L[7] = {"Come in from the wind. Sit. What have you to trade?",
                                   "The herd knows before we do. When they turn their tails to the west, find a roof.",
                                   "Skis, friend. A man on foot in deep snow is a man standing still.",
                                   "Do not cross new ice on foot. Dark ice is thin ice.",
                                   "There are four varder on the heights. My grandfather saw them all burning, once.",
                                   "The big one in the hills walks when there is no sun. Stone and fire, that is what it understands.",
                                   "You smell of smoke. Good. That means you are alive."};
  if (h > 0 && h < 14) return fmt("Weather is coming. %d hours, no more. Be under a roof.", (int)m::round(h));
  for (int n : TROLL_NIGHTS)
    if (n == d - 1) return "Stay near a big fire tonight. The ground has been talking.";
  if (d == JUL + 1) return "Good yule. Tonight even the wolves keep the peace.";
  return L[d % 7];
}
void Sim::useFire(Player& p, Struct& s, const J& c) {
  if (s.ever) return;
  const double mx = s.d->fire.max * upMul(s, &Upg::max);
  if (c["kettle"]) {
    if (!s.has("kettle") || !s.lit) return;
    const int n = std::min(4, ifloor((t - (s.ket >= 0 ? s.ket : t - .2)) * 24));
    if (n < 1) return toast("The kettle is still melting snow", p.id);
    s.ket = t;
    give(p, "water", n);
    fx("sip", s.x, s.z);
    return upd(s);
  }
  const auto l = stores(p);
  auto have = [&](const Str& i) {
    int n = 0;
    for (const Store& q : l) n += countItem(*q.inv, i);
    return n;
  };
  Str item = c["item"].str();
  if (item.empty())
    for (const char* i : {"firewood", "stick", "log", "peat", "coal", "blubber", "plank", "resin", "tallow"})
      if (have(i)) {
        item = i;
        break;
      }
  auto lit = [&] {
    if (s.lit) return;
    if (s.emb > 0) {
      s.lit = true;
      s.emb = 0;
      fx("ignite", s.x, s.z);
      return;
    }
    if (s.fuel <= 0) return;
    Stack* flint = nullptr;
    for (Stack& q : p.inv)
      if (q && q.i == "striker") flint = &q;
    const Stack& hs = p.inv[p.h];
    if (!(hs && hs.i == "torch") && !can(p, Flag::notinder) && flint) {
      flint->d = (flint->worn() ? flint->d : 40) - 1;
      if (flint->d <= 0) {
        flint->clear();
        toast("Flint striker worn out", p.id, "warn");
      }
      dirty.insert(p.id);
    } else if (!(hs && hs.i == "torch") && !can(p, Flag::notinder)) {
      const char* tinder = nullptr;
      for (const char* i : {"bark", "resin", "tallow"})
        if (have(i)) {
          tinder = i;
          break;
        }
      if (!tinder) return toast("You need tinder: birch bark or resin, or a burning torch", p.id, "warn");
      pay(p, {{tinder, 1}});
    }
    s.lit = true;
    s.ket = t;
    fx("ignite", s.x, s.z);
    bump("fires");
    if (s.d->as == "campfire") bump("campfire");
  };
  if (!s.lit && s.fuel > 0 && !c["item"]) {
    lit();
    return upd(s);
  }
  const double fuel = item.empty() ? 0 : ITEM(item).fuel;
  if (!fuel) return toast("Nothing to burn. Sticks, firewood, logs or coal", p.id, "warn");
  if (s.fuel + fuel * .4 > mx) return toast("It cannot take more", p.id);
  const int n = std::max(1, std::min({c["many"] ? 99 : (int)clamp(c["n"].i(1), 1, 20), ifloor((mx - s.fuel) / fuel + .6), have(item)}));
  if (!has(p, {{item, n}})) return;
  pay(p, {{item, n}});
  {
    const double add = fuel * n;
    s.hot = lrp(s.fuel > 0 ? s.hot : 1, fierce(item), s.fuel > 0 ? add / (add + s.fuel) : 1);
  }
  s.fuel = std::min(mx, s.fuel + fuel * n * (1 + fxOf(p, Fx::fuel)));
  fx("fuel", s.x, s.z, J::obj({{"i", item}, {"p", p.id}, {"y", r2(s.y)}, {"id", s.id}, {"n", n}}));
  if (!s.lit) lit();
  upd(s);
}
void Sim::useVarde(Player& p, Struct& s) {
  if (s.lit) return toast("It burns for all the coast to see", p.id);
  const int nl = 8 - (int)s.wood, nr = 2 - (int)s.resin;
  bool did = false;
  auto c = [&](const char* i) {
    int n = 0;
    for (const Store& q : stores(p)) n += countItem(*q.inv, i);
    return n;
  };
  if (nl > 0)
    if (const int n = std::min(nl, c("log"))) {
      pay(p, {{"log", n}});
      s.wood += n;
      did = true;
    }
  if (nr > 0)
    if (const int n = std::min(nr, c("resin"))) {
      pay(p, {{"resin", n}});
      s.resin += n;
      did = true;
    }
  if (s.wood >= 8 && s.resin >= 2) {
    s.lit = true;
    upd(s);
    fx("varde", s.x, s.z, J::obj({{"n", s.n}}));
    const int n = vardes();
    toast(n == 4 ? "All four varder burn. The whole coast knows someone lived."
                 : fmt("The varde burns. %d of 4. The winter draws back a little.", n),
          "", "rune");
    for (Player* q : online()) xp(*q, 40);
    return;
  }
  if (did) {
    fx("fuel", s.x, s.z);
    upd(s);
  }
  toast(fmt("Varde: %d/8 logs, %d/2 resin", (int)s.wood, (int)s.resin), p.id, "info");
}
void Sim::useRack(Player& p, Struct& s) {
  std::vector<Hang> done, rest;
  for (const Hang& q : s.h) (t >= q.t ? done : rest).push_back(q);
  if (!done.empty()) {
    for (const Hang& q : done) {
      const int n = 1 + more(p, Fx::extra);
      give(p, q.i == "fish" ? "dfish" : "dmeat", n);
    }
    s.h = rest;
    xp(p, 3. * done.size());
    return upd(s);
  }
  int n = 0;
  const int big = s.d->rack ? s.d->rack : 8;
  const double sp = upMul(s, &Upg::speed) * (s.t == "smokehouse" ? 2 : 1);
  while ((int)s.h.size() < big) {
    const char* i = countItem(p.inv, "fish") ? "fish" : countItem(p.inv, "meat") ? "meat" : nullptr;
    if (!i) break;
    take(p.inv, i, 1);
    s.h.push_back({i, t + .47 / sp});
    n++;
  }
  if (n) {
    dirty.insert(p.id);
    fx("drop", s.x, s.z);
    upd(s);
  } else
    toast(!s.h.empty() ? fmt("Drying. Ready in %d hours", (int)std::max(1., m::round((s.h[0].t - t) * 24))) : "Bring raw meat or fish",
          p.id);
}
void Sim::cutHole(Player& p, double x, double z) {
  const ItemDef* q = held(p);
  if (!near(p, x, z, 3) || !q || (q->tool != "axe" && q->tool != "pick") || !st.onIce(x, z)) return;
  if (world->ice(x, z, t) < .7) return toast("Too thin here to stand and cut", p.id, "warn");
  bool by = false;
  st.structsNear(x, z, 3, [&](const Struct& s) {
    if (s.t == "icehole") by = true;
  });
  if (by) return;
  Struct s;
  s.die = t + 1.2;
  s.n = 4 + ifloor(R() * 4);
  addStruct("icehole", x, z, 0, s);
  fx("mine", x, z, J::obj({{"k", "ice"}}));
  wear(p, 3);
}
void Sim::startFish(Player& p, Struct& s) {
  const ItemDef* q = held(p);
  if (!q || q->tool != "rod") return toast("Hold an ice-fishing rod", p.id, "warn");
  if (broken(p.inv[p.h])) return toast("The line is gone. A forge can make the rod new", p.id, "warn");
  if (s.n <= 0) return toast("Nothing left down there. Cut another hole", p.id);
  p.fishing = true;
  p.fish = {s.id, clock + (3 + R() * 9) * (1 - std::min(.6, fxOf(p, Fx::fish) + q->luck)), 0};
  send(J::obj({{"m", "fish"}, {"st", "wait"}, {"x", s.x}, {"z", s.z}}), p.id);
}
void Sim::fishCmd(Player& p, const J& c) {
  if (!p.fishing) return;
  Struct pond;
  pond.x = p.fish.x;
  pond.z = p.fish.z;
  Struct* s = p.fish.id < 0 ? &pond : st.get(p.fish.id);
  const Str& k = c["st"].str();
  if (k == "stop" || !s) {
    p.fishing = false;
    return;
  }
  if (k == "lost") {
    toast("It got away", p.id);
    wear(p, 1);
    p.fishing = false;
    return;
  }
  if (k == "land" && p.fish.t) {
    const bool sea = world->onFjord(s->x, s->z), big = R() < .18 + fxOf(p, Fx::fish) * .6 + (held(p) ? held(p)->luck : 0);
    const int n = (big ? 3 : 1) + more(p, Fx::extra);
    s->n--;
    give(p, "fish", n);
    toast(big ? (sea ? "A great skrei cod!" : "A lake trout as long as your arm!") : sea ? "Cod" : "Arctic char", p.id, "good");
    bump("game");
    bump("fish");
    xp(p, big ? 18 : 9);
    wear(p, 2);
    p.fishing = false;
  }
}
bool uncanny(const Mob& m) {
  return m.k != "troll" && (m.d->rig == "troll" || one(m.k, {"hrimgrim", "eldgrim", "gjenganger", "ghostwolf", "warg", "draugen", "haugbui",
                                                             "helhest", "nattravn", "garm"}));
}
void Sim::stepArrows(double dt) {
  auto touches = [&](const Mob& m, double x0, double z0, double x1, double z1) {
    if (segDist(m.x, m.z, x0, z0, x1, z1).d < m.d->r + (m.d->brain == "bird" ? .4 : .28)) return true;
    {
      const BossDef* b = ::D.bosses.get(m.k);
      if (!b || b->body != "lindorm") return false;
    }
    double hx, hz;
    return court.gap(m, (x0 + x1) / 2, (z0 + z1) / 2, hx, hz) < .35 + dist(x0, z0, x1, z1) * .3;
  };
  for (size_t i = 0; i < arrows.size();) {
    bool wood = false, flesh = false;
    Arrow& a = arrows[i];
    const double nx = a.x + a.vx * dt, nz = a.z + a.vz * dt, h0 = a.h, h1 = a.h + a.vy * dt - .5 * FALL * dt * dt,
                 L2 = std::max(1e-6, (nx - a.x) * (nx - a.x) + (nz - a.z) * (nz - a.z));
    bool end = false;
    double hx = nx, hz = nz;
    auto when = [&](double x, double z) { return clamp(((x - a.x) * (nx - a.x) + (z - a.z) * (nz - a.z)) / L2); };
    Player* by = player(a.by);
    double keep = a.i == "snowball" || a.burn ? 0
                  : ITEM(a.i).tool == "throw" ? 1
                                              : std::min(.95, .75 + (by ? fxOf(*by, Fx::keep) + charm(*by, &ItemDef::quick) * .6 : 0));
    double ku = 1;
    for (int q = 1; q <= 5 && !end; q++) {
      const double u = q / 5., x = lrp(a.x, nx, u), z = lrp(a.z, nz, u);
      if (st.ground(x, z) > lrp(h0, h1, u) + .02) {
        end = true;
        ku = u;
        hx = x;
        hz = z;
      }
    } // where it meets the ground, if nothing stands in between
    const bool sod = end;
    for (auto& [id, m] : mobs)
      if (m->st != "dead" && m->alt > -.9 && m->d->mood != "none" && touches(*m, a.x, a.z, nx, nz)) {
        const double u = when(m->x, m->z);
        if (u > ku + .12) continue;
        const double h = lrp(h0, h1, u), base = st.ground(m->x, m->z) + m->alt,
                     top = base + (m->d->mood == "boss" || m->d->r > 1.1 ? m->d->r * 4 + 1.6 : m->d->r * 2.4 + 1);
        const double wings = m->d->brain == "bird" && m->alt > .3 ? .3 : 0;
        if (h < base - .5 - wings || h > top + wings) continue;
        double n = a.dmg * (m->is({"idle", "eat", "walk", "sleep"}) ? 1.6 : 1);
        if (m->k == "troll") n = n * a.troll + a.burn * 2;
        else n += a.burn;
        if (by && a.g) {
          Gear G = a.g;
          G.knock = 0;
          if (uncanny(*m)) n *= 1 + (G.troll - 1) * .7;
          sting(*by, *m, n, G);
        } else hurtMob(*m, n, by, m::atan2(a.vx, a.vz));
        if (a.burn) fx("ignite", m->x, m->z);
        end = flesh = true;
        hx = m->x;
        hz = m->z;
        if (keep < 1) keep *= .65;
        break;
      }
    if (!flesh && a.i == "snowball")
      for (Player* q : online())
        if (q->id != a.by && segDist(q->x, q->z, a.x, a.z, nx, nz).d < .5) {
          const double h = lrp(h0, h1, when(q->x, q->z));
          if (h < q->y - .2 || h > q->y + 2) continue;
          fx("poofsnow", q->x, q->z);
          q->kos = std::min(100., q->kos + 2);
          end = flesh = true;
          hx = q->x;
          hz = q->z;
          break;
        }
    if (!flesh)
      world->near((a.x + nx) / 2, (a.z + nz) / 2, 3.2, [&](const Node& n) {
        if (!n.d->block || st.gone(n.id) || segDist(n.x, n.z, a.x, a.z, nx, nz).d >= n.d->r * n.s) return;
        const double u = when(n.x, n.z);
        if (u > ku || (!n.d->tree && lrp(h0, h1, u) > n.y + 1.5 * n.s)) return;
        end = wood = true;
        hx = n.x - m::sign(a.vx) * .6;
        hz = n.z - m::sign(a.vz) * .6;
      });
    if (!end && !st.sight(a.x, a.z, nx, nz, (h0 + h1) / 2 - 1.1)) {
      end = wood = true;
      hx = a.x;
      hz = a.z;
    }
    a.life -= dt;
    if (a.life <= 0) end = true;
    a.x = nx;
    a.z = nz;
    a.h = h1;
    a.vy -= FALL * dt;
    if (end && !flesh && !wood && sod && world->open(hx, hz) && !st.floorAt(hx, hz)) {
      fx("ripple", hx, hz);
      keep = ITEM(a.i).tool == "throw" ? .7 : .3;
    }
    if (end) {
      const Str k = a.i;
      const double way = r2(m::atan2(a.vx, a.vz));
      arrows.erase(arrows.begin() + i);
      const bool lost = R() >= keep;
      {
        if (k == "snowball") fx("poofsnow", hx, hz);
        else fx("arrowend", hx, hz, J::obj({{"a", way}, {"w", wood ? 1 : 0}, {"f", flesh ? 1 : 0}}));
      }
      if (!lost) dropItem(k, 1, hx, hz);
      if (k == "firepot" || k == "flare") blaze(hx, hz, by, k == "flare");
    } else i++;
  }
}
/** a pot of burning resin, or a flare: light, fear, and for the pot a good deal of harm */
void Sim::blaze(double x, double z, Player* by, bool flare) {
  Struct f;
  f.lit = true;
  f.die = t + (flare ? 75 : 9) / day;
  f.n = flare ? 1 : 2;
  addStruct("flarefire", x, z, 0, f);
  fx("ignite", x, z);
  if (!flare) fx("smash", x, z);
  for (auto& [id, m] : mobs) {
    if (m->st == "dead" || m->d->mood == "none" || m->st == "fly") continue;
    const double d = dist(m->x, m->z, x, z);
    if (!flare && d < 2.6 + m->d->r) {
      m->bleed = std::max(m->bleed, 5.);
      hurtMob(*m, (m->k == "troll" ? 95 : m->k == "hrimgrim" ? 160 : 44) * (1.2 - d / 5), by, m::atan2(m->x - x, m->z - z), .8);
    } else if (d < (flare ? 24 : 11) && !m->d->legend && m->d->mood != "boss" && m->k != "troll" && m->st != "sleep") {
      if (m->k == "wolf") wild.shaken(*m, .55);
      if (m->st != "pack") {
        m->st = m->d->brain == "bird" ? "fly" : "flee";
        m->tm = 5;
      }
    }
  }
}
/** steel edges at speed: whoever stands beside the line of a jump is cut */
void Sim::slice(Player& p) {
  const Gear g = gear(untag(p.skis));
  if (g.carve < .9) return;
  std::vector<Mob*> l;
  for (auto& [id, m] : mobs)
    if (m->d->hp > 0 && m->st != "dead" && m->d->mood != "none" && m->own.empty() && m->alt < 1 && !p.sliced.count(id) &&
        dist(m->x, m->z, p.x, p.z) < 1.25 + m->d->r)
      l.push_back(m.get());
  for (Mob* m : l) {
    p.sliced.insert(m->id);
    m->bleed = std::max(m->bleed, 4.);
    hurtMob(*m, 16 + 12 * g.carve, &p, m::atan2(m->x - p.x, m->z - p.z), .5);
    bump("sliced");
  }
}
bool Sim::fierce_(const Player& p) const {
  if (p.f & F_SKI && gear(untag(p.skis)).scare > 0) return true;
  for (const auto& [i, m] : mobs)
    if ((m->k == "sled" || m->k == "dogsled") && m->own == p.id && ::has(m->up, "sledprow")) return true;
  return false;
}
