/** The host's world: beginnings, messages, one step, one second, goals, what everyone sees and what is kept. */
#include "sim_in.h"
/** a short stable number for a player id, so a dog knows its owner after a save */
double hashId(const Str& id) {
  int32_t h = 7;
  for (unsigned char c : id) h = (int32_t)(uint32_t)((int64_t)h * 31 + c);
  return h;
}
// ---------------------------------------------------------------- packs and boxes
int addItem(Inv& v, const Str& i, int n, double d, const std::vector<Str>& u) {
  const ItemDef* q = D.items.get(i);
  if (!q) return n;
  if (q->stack > 1)
    for (Stack& s : v)
      if (s && s.i == i && s.n < q->stack) {
        const int k = std::min(n, q->stack - s.n);
        s.n += k;
        n -= k;
        if (!n) return 0;
      }
  for (Stack& s : v) {
    if (n <= 0) break;
    if (s) continue;
    const int k = std::min(n, q->stack);
    s = Stack{};
    s.i = i;
    s.n = k;
    if (q->dur) s.d = d >= 0 ? d : q->dur;
    s.u = u;
    n -= k;
  }
  return n;
}
/** move a whole slot: one-of-a-kind things keep their wear, improvements and dyes. Returns how many did not fit */
int stow(Inv& v, const Stack& s) {
  if (ITEM(s.i).stack > 1) return addItem(v, s.i, s.n, s.d, s.u);
  for (Stack& q : v)
    if (!q) {
      q = s;
      return 0;
    }
  return s.n;
}
int countItem(const Inv& v, const Str& i) {
  int n = 0;
  for (const Stack& s : v)
    if (s && s.i == i) n += s.n;
  return n;
}
int take(Inv& v, const Str& i, int n) {
  for (size_t j = v.size(); j-- > 0 && n > 0;) {
    Stack& s = v[j];
    if (s && s.i == i) {
      const int k = std::min(n, s.n);
      s.n -= k;
      n -= k;
      if (!s.n) s.clear();
    }
  }
  return n;
}
double weight(const Inv& v) {
  double w = 0;
  for (const Stack& s : v)
    if (s) w += ITEM(s.i).kg * s.n;
  return w;
}
uint32_t simSalt = 0;
static const Diff DIFFS[3] = {
    {"cosy", .6, .55, .7, false, 1, 1.6, .8}, {"normal", 1, 1, 1, false, 1.25, .6, 1.25}, {"fimbul", 1.3, 1.45, 1.2, true, 1.5, .4, 2}};
const Diff& diffOf(const Str& id) {
  for (const Diff& d : DIFFS)
    if (id == d.id) return d;
  return DIFFS[1];
}
static uint32_t salt() {
  return simSalt
             ? simSalt
             : (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}
// ---------------------------------------------------------------- saving people and creatures
J Player::json() const {
  J e = J::obj(), o = J::obj(), k = J::obj(), s = J::obj();
  for (int q = 0; q < SLOTS; q++)
    if (eq[q]) e.set(EQUIP[q], eq[q].json());
  for (int q = 0; q < WORN; q++)
    if (own[q].any()) o.set(WARDROBE[q], own[q].json());
  for (const auto& [i, n] : perks) k.set(i, n);
  for (const auto& [i, n] : stats) s.set(i, n);
  J j = J::obj({{"id", id},
                {"name", name},
                {"color", color},
                {"hair", hair},
                {"x", x},
                {"z", z},
                {"y", y},
                {"r", r},
                {"h", h},
                {"hp", hp},
                {"warm", warm},
                {"food", food},
                {"water", water},
                {"rest", rest},
                {"stam", stam},
                {"wet", wet},
                {"kos", kos},
                {"heat", heat},
                {"inv", invJson(inv)},
                {"eq", e},
                {"xp", xp},
                {"perks", k},
                {"own", o},
                {"windDay", windDay},
                {"dead", dead},
                {"down", down},
                {"pack", pack},
                {"sx", safe.x},
                {"sz", safe.z},
                {"slept", slept},
                {"stats", s}});
  if (!ch.empty()) j.set("ch", ch);
  if (hasBed) j.set("bed", J::arr({bed.x, bed.z, bed.y}));
  if (anyIn(qv)) j.set("qv", invJson(qv));
  if (!am[0].empty() || !am[1].empty()) j.set("am", J::arr({am[0], am[1]}));
  if (bliss) {
    j.set("bliss", bliss);
    j.set("blissT", blissT);
  }
  return j;
}
Player Player::from(const J& j) {
  Player p;
  p.id = j["id"].str();
  p.name = j["name"].str();
  p.color = j["color"].i();
  p.hair = j["hair"].i();
  p.x = j["x"].num();
  p.z = j["z"].num();
  p.y = j["y"].num();
  p.r = j["r"].num();
  p.h = (int)clamp(j["h"].i(), 0, HOT - 1);
  p.hp = j["hp"].num(100);
  p.warm = j["warm"].num(88);
  p.food = j["food"].num(78);
  p.water = j["water"].num(72);
  p.rest = j["rest"].num(96);
  p.stam = j["stam"].num(100);
  p.wet = j["wet"].num();
  p.kos = j["kos"].num();
  p.heat = j["heat"].num();
  p.inv = invFrom(j["inv"]);
  p.pack = (int)clamp(j["pack"].i(), 0, (double)D.packs.size());
  p.inv.resize(packSlots(p.pack));
  for (int q = 0; q < SLOTS; q++) p.eq[q] = Stack::from(j["eq"][EQUIP[q]]);
  for (int q = 0; q < WORN; q++) p.own[q] = cleanDye(j["own"][WARDROBE[q]]);
  p.ch = j["ch"].str();
  p.xp = j["xp"].num();
  for (const auto& [i, n] : j["perks"].fields())
    if (D.perks.has(i) && n.i() > 0) p.perks[i] = n.i();
  p.windDay = j["windDay"].i(-1);
  p.dead = (bool)j["dead"];
  p.safe = {j["sx"].num(), j["sz"].num()};
  p.slept = j["slept"].num();
  for (const auto& [i, n] : j["stats"].fields()) p.stats[i] = n.num();
  if (j["bed"].isArr()) {
    p.hasBed = true;
    p.bed = {j["bed"].at(0).num(), j["bed"].at(1).num(), j["bed"].at(2).num()};
  }
  if (j["down"].num()) p.hp = std::max(p.hp, 20.);
  for (const Stack& q : invFrom(j["qv"]))
    if (q && missile(q.i)) stuff(p.qv, q.i, q.n);
  for (int q = 0; q < 2; q++)
    if (missile(j["am"].at(q).str())) p.am[q] = j["am"].at(q).str();
  p.bliss = clamp(j["bliss"].num(), 0, 5);
  p.blissT = j["blissT"].num();
  p.on = false;
  return p;
}
J Mob::json() const {
  J j = J::obj({{"id", id},
                {"k", k},
                {"x", x},
                {"z", z},
                {"r", r},
                {"hp", hp},
                {"st", st == "sleep" || st == "stay" ? st
                       : k == "dog"                  ? Str("follow")
                                                     : Str("idle")},
                {"hx", hx},
                {"hz", hz},
                {"n", n},
                {"pack", pack},
                {"range", range}});
  if (fed > -9) j.set("fed", r3(fed));
  if (hasInv) j.set("inv", invJson(inv));
  if (!up.empty()) j.set("up", J::list(up));
  return j;
}
Mob Mob::from(const J& j) {
  Mob m;
  m.id = j["id"].i();
  m.k = j["k"].str();
  m.d = D.mobs.get(m.k);
  m.x = j["x"].num();
  m.z = j["z"].num();
  m.r = j["r"].num();
  m.hp = j["hp"].num(1);
  m.st = j["st"].str();
  m.hx = j["hx"].num();
  m.hz = j["hz"].num();
  m.n = j["n"].num();
  m.pack = j["pack"].i();
  m.range = j["range"].i();
  m.fed = j["fed"].num(-9);
  m.hasInv = j["inv"].isArr();
  m.inv = invFrom(j["inv"]);
  for (const J& u : j["up"].items())
    if (D.upg.has(u.str())) m.up.push_back(u.str());
  m.keep = true;
  return m;
}
// ---------------------------------------------------------------- beginnings
/** the land a save was made on. The old one keeps its shape and gets a little more iron */
static int genOf(const J& s) {
  const int g = s["gen"].i(2);
  return g < 3 ? 25 : g >= 25 ? 25 : g;
}
Sim::Sim(int seed_, const Str& diff, std::shared_ptr<World> w0)
    : seed(seed_),
      D(&diffOf(diff)),
      world(w0 && w0->seed == seed_ && w0->gen == 3 ? w0 : std::make_shared<World>(seed_, 3)),
      st(world.get()),
      R((uint32_t)seed_ ^ salt()),
      wild(*this) {
  populate();
  w = weatherAt(seed, t);
}
Sim::Sim(const J& s, std::shared_ptr<World> w0)
    : seed(s["seed"].i()),
      D(&diffOf(s["diff"].str())),
      world(w0 && w0->seed == seed && w0->gen == genOf(s) ? w0 : std::make_shared<World>(seed, genOf(s))),
      st(world.get()),
      R((uint32_t)seed ^ salt()),
      wild(*this) {
  load(s);
  w = weatherAt(seed, t);
}
int Sim::vardes() const {
  int n = 0;
  for (const auto& [id, s] : st.structs)
    if (s->t == "varde" && s->lit) n++;
  return n;
}
void Sim::populate() {
  World& W = *world;
  auto P = [&](const Str& id) -> const Poi& { return W.poi(id.c_str()); };
  auto put = [&](const char* t, double x, double z, double r = 0, Struct s = {}) { return addStruct(t, x, z, r, std::move(s), true); };
  auto crate = [&](const Str& id, double ox, double oz, const char* table) {
    const Poi& p = P(id);
    const double c = m::cos(p.rot), q = m::sin(p.rot), a = R() * 3;
    Struct s;
    s.hasInv = true;
    s.inv = loot(table, 10);
    put("crate", p.x + ox * c + oz * q, p.z - ox * q + oz * c, a, std::move(s));
  };
  auto page = [&](const char* id, double ox, double oz, int n) {
    const Poi& p = P(id);
    Struct s;
    s.n = n;
    const double a = R() * 6;
    put("page", p.x + ox, p.z + oz, a, std::move(s));
  };
  crate("start", 2.5, 2, "start");
  crate("rorbu", 3.8, 1.5, "hut");
  crate("rorbu", -3.4, 3.4, "hut");
  crate("farm", -4.6, 2, "farm");
  crate("farm", 4.7, -1, "hut");
  crate("stabbur", 0, 3.3, "farm");
  crate("church", 5.6, 1, "church");
  crate("church", -5.6, 2, "church");
  crate("mine", 5, 3, "mine");
  crate("mine", -4.6, 4.2, "mine");
  crate("ship", 4.4, 3, "ship");
  crate("ship", -4.6, -2, "ship");
  crate("ship", 4.2, -6, "ship");
  page("rorbu", 2, 5.5, 0);
  page("farm", 2.2, 5.2, 1);
  page("stabbur", 4.4, 1, 2);
  page("church", -1, 6.5, 3);
  page("mine", 2.6, 5, 4);
  page("petrified", 2.2, 1.6, 5);
  page("lavvu", -4.6, 1.6, 6);
  page("ship", 3.6, .6, 7);
  crate("light", 3.4, 1.6, "hut");
  crate("seter", 3.4, 1.8, "farm");
  for (int i = 1; i <= 3; i++) crate("cave" + std::to_string(i), 1.5, -1.3, i == 2 ? "mine" : "hut");
  for (int i = 1; i <= 4; i++) {
    const Poi& p = P("varde" + std::to_string(i));
    Struct s;
    s.n = i;
    put("varde", p.x, p.z, 0, s);
  }
  int i = 0;
  for (const RuneDef& r : ::D.runes) {
    const Poi& p = P("rune" + std::to_string(++i));
    Struct s;
    s.rune = r.id;
    put("runestone", p.x, p.z, i - 1, s);
  }
  const Poi& l = P("lavvu");
  Struct f;
  f.fuel = 1e6;
  f.lit = f.ever = true;
  put("campfire", l.x + 4.2, l.z + 3.2, 0, f);
  put("bench", l.x + 5.8, l.z + 5, 2.2);
  Mob& a = spawn("sami", l.x + 3, l.z + 4.6);
  a.r = 2.2;
  a.keep = true;
  const Poi& den = P("den");
  Mob& b = spawn("bear", den.x + m::sin(den.rot) * 2.6, den.z + m::cos(den.rot) * 2.6);
  b.r = den.rot;
  b.st = "sleep";
  b.keep = true;
  wild.settle();
  camp.settle();
  // whoever rowed out to the islets never rowed back
  if (W.gen == 3)
    for (size_t k = 0; k < W.lay.ponds.size() && k < 2; k++)
      if (const Round& q = W.lay.ponds[k]; q.r > 18) {
        const double x = q.x * W.lay.flip, z = q.z;
        if (W.isWater(x, z)) continue;
        Struct c;
        c.hasInv = true;
        c.inv = loot(k ? "church" : "ship", 10);
        addItem(c.inv, "pearl", 2);
        addItem(c.inv, "runesilver", 3);
        addItem(c.inv, "runeblank", 1);
        put("crate", x, z, 1, std::move(c));
      }
}
Mob& Sim::spawn(const Str& k, double x, double z) {
  auto m = std::make_unique<Mob>();
  m->id = next++;
  m->k = k;
  m->d = ::D.mobs.get(k);
  m->x = m->tx = m->hx = x;
  m->z = m->tz = m->hz = z;
  m->r = R() * 6;
  m->hp = m->d->hp;
  m->tm = R() * 3;
  return *(mobs[m->id] = std::move(m));
}
Struct* Sim::addStruct(const Str& t, double x, double z, double r, Struct s, bool quiet, const Bed* at, int l) {
  s.d = ::D.build.get(t);
  const double y = at ? at->y : s.d->kind == Kind::Free ? st.ground(x, z) : 0;
  s.id = next++;
  s.t = t;
  s.x = r2(x);
  s.z = r2(z);
  s.y = r2(y);
  s.r = r;
  s.hp = s.d->hp;
  s.l = l;
  Struct* o = st.add(std::move(s));
  if (!quiet) send(J::obj({{"m", "st"}, {"s", o->json()}}));
  return o;
}
void Sim::removeStruct(int id) {
  st.remove(id);
  send(J::obj({{"m", "sx"}, {"id", id}}));
  for (auto& [i, p] : players)
    if (p->sleep == id) wake(*p);
}
// ---------------------------------------------------------------- messages
void Sim::send(J m, const Str& to) {
  if (!to.empty()) m.set("to", to);
  out.push_back(std::move(m));
}
std::vector<J> Sim::drain() {
  for (const Str& id : dirty)
    if (Player* p = player(id)) {
      J e = J::obj();
      for (int k = 0; k < SLOTS; k++) e.set(EQUIP[k], p->eq[k] ? p->eq[k].json() : J());
      send(J::obj({{"m", "inv"},
                   {"inv", invJson(p->inv)},
                   {"eq", e},
                   {"kg", r1(weight(p->inv))},
                   {"cap", cap(*p)},
                   {"pk", p->pack},
                   {"qv", invJson(p->qv)},
                   {"am", J::arr({p->am[0], p->am[1]})}}),
           id);
    }
  dirty.clear();
  return std::exchange(out, {});
}
void Sim::toast(const Str& x, const Str& to, const char* k) { send(J::obj({{"m", "toast"}, {"x", x}, {"k", k}}), to); }
void Sim::fx(const char* k, double x, double z, J e) {
  J m = J::obj({{"m", "fx"}, {"k", k}, {"x", r2(x)}, {"z", r2(z)}});
  for (const auto& [n, v] : e.fields()) m.set(n == "k" ? Str("k2") : n, v); /* k names the effect, k2 what it happened to */
  send(std::move(m));
}
void Sim::upd(Struct& s) {
  st.version++;
  send(J::obj({{"m", "st"}, {"s", s.json()}}));
}
void Sim::changed(Player& p) {
  dirty.insert(p.id);
  send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
}
J Sim::looks(const Player& p) const {
  J e = J::arr(), d = J::arr();
  for (const Stack& s : p.eq) e.push(s ? s.i : Str());
  for (int k = 0; k < WORN; k++) d.push(WEARS[k] >= 0 && p.eq[WEARS[k]] ? p.eq[WEARS[k]].c.json() : p.own[k].json());
  return J::obj({{"id", p.id},
                 {"name", p.name},
                 {"color", p.color},
                 {"hair", p.hair},
                 {"on", p.on},
                 {"ch", p.ch},
                 {"eq", e},
                 {"dy", d},
                 {"sk", p.skis},
                 {"pk", p.pack}});
}
Player& Sim::join(const Str& id, const Str& name, int color, int hair, const Str& ch) {
  Player* p = player(id);
  const Vec2d s = world->start;
  if (!p) {
    auto n = std::make_unique<Player>();
    p = n.get();
    const double a = players.size() * 1.3;
    p->id = id;
    p->x = s.x + m::cos(a) * 1.5;
    p->z = s.z + m::sin(a) * 1.5;
    p->r = PI / 2;
    p->inv.resize(INV);
    if (::D.heroes.has(ch)) p->ch = ch;
    p->safe = s;
    p->hair = hair;
    players[id] = std::move(n);
    order.push_back(id);
    Stack& t = p->inv[HOT - 1];
    t.i = "torch";
    t.n = 1;
    t.d = ITEM("torch").dur;
    p->inv[HOT].i = "bark";
    p->inv[HOT].n = 2;
    for (const auto& [i, n] : heroOf(p->ch).kit) addItem(p->inv, i, n);
    p->hp = top(*p);
    p->stam = maxStam(*p);
  }
  p->y = st.stand(p->x, p->z, p->y);
  if (const Vec2d v = st.collide(p->x, p->z, .3, false, p->y); dist(v.x, v.z, p->x, p->z) > .06 && !p->dead) settle(*p, p->x, p->z, p->y);
  p->on = true;
  p->name = name;
  p->color = color;
  if (p->ch.empty()) p->hair = hair;
  p->a = "idle";
  p->hasJob = p->fishing = false;
  J nodes = J::arr(), structs = J::arr(), items = J::arr(), ps = J::arr(), pk = J::obj();
  for (const auto& [i, n] : st.nodes) nodes.push(J::arr({i, n.json()}));
  for (const auto& [i, q] : st.structs) structs.push(q->json());
  for (const auto& [i, g] : st.items) items.push(g.json());
  for (const Str& i : order) ps.push(looks(*players[i]));
  for (const auto& [i, n] : p->perks) pk.set(i, n);
  send(J::obj({{"m", "init"},
               {"you", id},
               {"seed", seed},
               {"gen", world->gen},
               {"diff", D->id},
               {"day", day},
               {"t", t},
               {"force", force == Sky::None ? J() : J(skyName(force))},
               {"nodes", nodes},
               {"structs", structs},
               {"items", items},
               {"snow", st.snow.json(st, 9000)},
               {"players", ps},
               {"goals", J::list(goals)},
               {"lore", J::list(lore)},
               {"runes", J::list(runes)},
               {"skills", J::obj({{"xp", p->xp}, {"perks", pk}})},
               {"won", won},
               {"at", J::arr({p->x, p->z, p->y})},
               {"h", p->h},
               {"dead", p->dead}}),
       id);
  send(J::obj({{"m", "pl"}, {"p", looks(*p)}}));
  dirty.insert(id);
  for (auto& [i, m] : mobs)
    if ((m->k == "dog" || m->k == "cat") && m->n == hashId(id)) m->own = id;
  toast(name + " is here", "", "join");
  camp.tell(id);
  court.tell(id);
  pages(id);
  sleepers();
  return *p;
}
void Sim::leave(const Str& id) {
  Player* p = player(id);
  if (!p || !p->on) return;
  if (p->bath) riseFrom(*p);
  if (p->sleep) wake(*p); // or they would come back lying in the bed, and be pushed out of it through the wall
  p->on = false;
  p->sleep = 0;
  p->away = 0;
  p->hasJob = false;
  for (auto& [i, m] : mobs)
    if (m->own == id && m->k != "dog" && m->k != "cat") m->own.clear();
  send(J::obj({{"m", "pl"}, {"p", looks(*p)}}));
  toast(p->name + " left", "", "join");
  sleepers();
}
Players Sim::online() const {
  Players l;
  for (const Str& i : order)
    if (Player* p = player(i); p && p->on) l.push_back(p);
  return l;
}
/** a player's own report of how they moved */
void Sim::state(const Str& id, const Report& s) {
  Player* q = player(id);
  if (!q || q->dead || q->down || q->sleep || q->sunk > 0 || !std::isfinite(s.x) || !std::isfinite(s.z)) return;
  Player& p = *q;
  const double far = dist(p.x, p.z, s.x, s.z);
  // nobody leaps; but after a gap in the line a skier may honestly be a long way on
  if (far > 14 + 26 * std::max(0., clock - p.seen)) return;
  p.told = s.t;
  if (p.hasJob && far > .5) {
    p.hasJob = false;
    send(J::obj({{"m", "job"}, {"j", J()}}), id);
  }
  if (p.fishing && far > .6) {
    p.fishing = false;
    send(J::obj({{"m", "fish"}, {"st", "end"}}), id);
  }
  const double el = clock - p.seen;
  if (el > .05) {
    const double k = el < 1 ? 1 / el : 0;
    p.vx = clamp((s.x - p.x) * k, -15, 15);
    p.vz = clamp((s.z - p.z) * k, -15, 15);
    p.seen = clock;
  }
  const double from = std::isfinite(s.y) && std::fabs(s.y - p.y) < 3 ? s.y : p.y, was = p.y;
  p.y = st.stand(s.x, s.z, from);
  const double dy = was - p.y;
  if (dy > .05 && dy > far * 1.45 && far < 3) p.drop += dy;
  else if (p.drop && (far > .02 || dy <= .05)) {
    const double d = p.drop - (p.f & (F_SKI | F_RIDE) ? 7 : 4.5);
    p.drop = 0;
    if (d > 0) {
      fx("poofsnow", s.x, s.z);
      hurt(p, std::min(70., 4 + d * 5), "a fall", true);
      toast("You fell. Trails go around the cliffs", p.id, "warn");
    }
  }
  p.x = s.x;
  p.z = s.z;
  p.r = s.r;
  wade(p, far);
  if (s.f & F_DODGE && !(p.f & F_DODGE)) {
    const bool on = p.f & F_SKI && s.f & F_SKI;
    p.stam = std::max(0., p.stam - (on ? hopCost(fxOf(p, Fx::dodge), gear(untag(p.skis)).hop) : rollCost(fxOf(p, Fx::dodge))));
    p.puff = clock + .9;
    p.sliced.clear();
    if (on) bump("hopped");
  }
  if (s.f & F_DODGE && s.f & F_SKI) slice(p);
  p.a = s.a.substr(0, 10);
  p.h = (int)clamp(s.h, 0, HOT - 1);
  p.f = s.f;
}
// ---------------------------------------------------------------- what someone can do
const Powers& Sim::powers(const Player& p) const {
  auto i = pw.find(p.id);
  if (i != pw.end()) return i->second;
  Powers& q = pw[p.id] = ::powers(p.ch, p.perks);
  dressed(q, p.eq);
  return q;
}
/** clothes changed, or skis: work out again what they do, and let everybody see */
void Sim::refit(Player& p) {
  size_t k = 7;
  for (const Stack& s : p.eq) k = k * 131 + (s ? std::hash<Str>()(s.i) + (broken(s) ? 1 : 0) : 3);
  const Stack* q = skisOf(p.inv, p.h);
  const Str sk = q ? tag(*q) : Str();
  if (k != p.fit) {
    p.fit = k;
    int whole = 0;
    for (const Attire& a : ::D.kits)
      if (wornOf(a, p.eq) >= a.need) {
        whole++;
        double& w = p.warned["kit" + a.id];
        if (!w) toast(a.name + ": " + lower(a.text), p.id, "good");
        w = 1;
      }
    if (whole) bump("attire");
    pw.erase(p.id);
    p.hp = std::min(p.hp, top(p));
  }
  if (sk != p.skis) {
    p.skis = sk;
    send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
  }
}
/** doing things teaches; what it teaches is up to you */
void Sim::xp(Player& p, double n) {
  const int a = pointsAt(p.xp);
  p.xp += n * (1 + p.kos / 250) * (1 + .04 * afterglow(p)) * (1 + fxOf(p, Fx::learn) + worn(p, &Gear::learn) + gear(p.inv[p.h]).learn);
  const int b = pointsAt(p.xp);
  if (b > a) {
    toast(fmt("Skill point. %d to spend, press K", b - spent(p.perks)), p.id, "skill");
    fx("level", p.x, p.z, J::obj({{"p", p.id}}));
  }
  double& w = p.warned["xp"];
  if (b > a || clock - (w ? w : -9) > 1.5) {
    w = clock;
    tell(p);
  }
}
void Sim::tell(Player& p) {
  J k = J::obj();
  for (const auto& [i, n] : p.perks) k.set(i, n);
  send(J::obj({{"m", "skills"}, {"s", J::obj({{"xp", r1(p.xp)}, {"perks", k}})}}), p.id);
}
bool Sim::rune(const char* id) const { return ::has(runes, id); }
/** the pages of the field book that are written, and how well each animal is known */
void Sim::pages(const Str& to) {
  J k = J::obj();
  for (const Beast& b : ::D.beasts)
    if (const int n = (int)stat(("fb_" + b.k).c_str())) k.set(b.k, n);
  send(J::obj({{"m", "field"}, {"k", k}}), to);
}
void Sim::hurtMob(Mob& m, double n, Player* p, double a, double knock) {
  const MobDef& d = *m.d;
  if (m.st == "dead") return;
  const bool boss = d.mood == "boss";
  const int known = p && !boss ? (int)stat(("fb_" + m.k).c_str()) : 0;
  if (known >= KNOWN) n *= 1.1;
  if (boss) {
    n = court.soften(m, n, knock);
    if (n <= 0) return fx("block", m.x, m.z);
  }
  if (m.k == "dog" || m.k == "cat") {
    m.hp -= n;
    if (m.hp <= 0) {
      m.hp = 1;
      m.st = "hurt";
      m.tm = 45;
    }
    return;
  }
  m.hp -= n;
  m.hit = true;
  fx("hit", m.x, m.z,
     J::obj({{"id", m.id},
             {"k", m.k},
             {"b", boss ? 1 : 0},
             {"n", m::round(n)},
             {"a", r2(a)},
             {"y", m.alt > .5 ? r2(st.ground(m.x, m.z) + m.alt) : 0.}}));
  if (m.st == "sleep") {
    m.st = "warn";
    m.tm = 1;
    fx("roar", m.x, m.z, J::obj({{"k", m.k}}));
  }
  if (p) {
    m.tgt = p->id;
    if (m.k == "wolf") p->foe = clock + 420;
  }
  m.aw = 1.2;
  const bool pack = d.brain == "pack";
  if (pack && m.is({"wind", "strike", "recover", "charge"})) {
    m.st = "recover";
    m.tm = .75;
    m.bit = false;
    m.cd = std::max(m.cd, 1.6);
  }
  wild.shaken(m, pack ? p && can(*p, Flag::alpha) ? .15 : .045 : 0);
  if (!(boss && d.brain != "minion") && (m.k != "troll" || knock > 1)) {
    const double k = (.35 + knock) * std::min(1., .5 / d.r + .3);
    const Pos o = st.moveMob(m.x, m.z, m::sin(a) * k, m::cos(a) * k, d.r);
    m.x = o.x;
    m.z = o.z;
    m.v = 0;
  }
  if (d.mood == "flee") {
    m.st = d.brain == "bird" ? "fly" : "flee";
    m.tm = 6;
    alarm(m);
  } else if (d.mood == "charge" && !m.is({"warn", "wind", "strike", "recover"})) {
    m.st = "chase";
    m.tm = 9;
  }
  if (m.hp > 0) return;
  m.st = "dead";
  m.an = "die";
  m.tm = 1.5;
  fx("die", m.x, m.z, J::obj({{"k", m.k}}));
  bump("k_" + m.k);
  camp.killed(m, p);
  if (boss) court.killed(m, p);
  if (!pack && m.k != "troll") bump("game");
  wild.died(m);
  wild.lost(m);
  bool knife = false;
  if (p) {
    for (const Stack& s : p->inv)
      if (s && ITEM(s.i).tool == "knife") knife = true;
    xp(*p, d.xp);
  }
  for (const Drop& q : d.drops)
    if (R() < q.ch) {
      int c = q.lo + ifloor(R() * (q.hi - q.lo + 1));
      if (p && R() < gear(p->inv[p->h]).loot && !starts(q.i, "rune")) c += std::max(1, c / 3);
      if (knife && (q.i == "meat" || q.i == "hide")) c = iceil(c * 1.35);
      if (known >= BY_HEART && c && !starts(q.i, "rune") && !d.legend) c++;
      if (p && one(q.i, {"meat", "hide", "pelt", "blubber"})) {
        const double f = c * (1 + fxOf(*p, Fx::loot));
        c = ifloor(f) + (R() < std::fmod(f, 1) ? 1 : 0);
      }
      for (; c > 0; c -= 3) {
        const double x = m.x + (R() - .5) * 1.8, z = m.z + (R() - .5) * 1.8;
        dropItem(q.i, std::min(3, c), x, z);
      }
    }
  if (p && ::D.beast(m.k)) {
    bump("fb_" + m.k);
    const int c = known + 1;
    pages("");
    if (c == 1) {
      xp(*p, 8);
      fx("page", m.x, m.z, J::obj({{"k", m.k}, {"p", p->id}}));
    } else if (c == KNOWN || c == BY_HEART)
      toast(d.name.substr(0, d.name.find(',')) +
                (c == KNOWN ? ": you know its ways now. Your blows land a tenth harder" : ": known by heart. Nothing of it goes to waste"),
            "", "rune");
  }
  if (m.k == "troll") toast("The troll falls. The hills are quiet.", "", "rune");
}
void Sim::alarm(Mob& m) {
  if (m.pack)
    for (auto& [id, q] : mobs)
      if (q.get() != &m && q->pack == m.pack && q->k == m.k && q->st != "dead" && dist(q->x, q->z, m.x, m.z) < 26) {
        q->st = "flee";
        q->tm = 4 + R() * 2;
        q->tgt = m.tgt;
      }
}
// ---------------------------------------------------------------- one step
void Sim::step(double dt) {
  if (over) return;
  clock += dt;
  tick++;
  const double g = dt * speed, t0 = t;
  t += g / day;
  w = weatherAt(seed, t, force);
  for (size_t i = 0; i < falling.size();)
    if (clock >= falling[i].at) {
      const Falling f = falling[i];
      falling.erase(falling.begin() + i);
      land(f);
    } else i++;
  stepSnow(g);
  stepArrows(dt);
  stepHurls(dt);
  stepFires(g);
  for (const Str& i : order)
    if (Player& p = *players[i]; p.on && !p.dead) stepPlayer(p, dt, g);
  wild.tick(dt);
  camp.step(dt);
  court.step(dt);
  std::vector<int> ids;
  ids.reserve(mobs.size());
  for (const auto& [id, m] : mobs) ids.push_back(id);
  for (int id : ids) stepMob(id, dt);
  slow += dt;
  if (slow >= 1) {
    slow = 0;
    second(t0);
  }
}
// ---------------------------------------------------------------- creatures
Player* Sim::target(const Mob& m, double r) const {
  Player* b = nullptr;
  for (const Str& i : order) {
    Player* p = player(i);
    if (p->on && !p->dead && !p->down) {
      const double d = dist(p->x, p->z, m.x, m.z);
      if (d < r) {
        r = d;
        b = p;
      }
    }
  }
  return b;
}
double Sim::noise(const Player& p) const {
  return (p.f & F_RUN                    ? 1.45
          : p.f & F_SNEAK                ? .5
          : p.a == "idle" || p.sitting() ? .7
                                         : .95) *
         (isNight(t) ? .85 : 1) * (1 - w.snow * .35) * (1 - std::min(.7, fxOf(p, Fx::sneak)));
}
void Sim::stepMob(int id, double dt) {
  Mob* q = mob(id);
  if (!q) return;
  Mob& m = *q;
  m.tm -= dt;
  m.cd -= dt;
  if (m.k == "dogsled") return stepSled(m);
  if (m.k == "dog" && harness(m, dt)) return;
  if (m.k == "sled") {
    Player* p = m.own.empty() ? nullptr : player(m.own);
    if (p && !p->dead) {
      const double l = dist(p->x, p->z, m.x, m.z);
      if (l > 14) m.own.clear();
      else if (l > 1.9 && p->y < st.ground(p->x, p->z) + 1) {
        const double a = m::atan2(p->x - m.x, p->z - m.z), k = l - 1.9;
        m.r = a;
        const Pos o = st.moveMob(m.x, m.z, m::sin(a) * k, m::cos(a) * k, .28);
        m.x = o.x;
        m.z = o.z;
      }
    }
    return;
  }
  if (m.k == "crew") return;
  if (m.k == "sami" || m.k == "pedlar") {
    if (m.tm < 0) m.an = "idle";
    if (Player* p = target(m, 9)) m.r = turn(m.r, m::atan2(p->x - m.x, p->z - m.z), dt * 3);
    return;
  }
  if (m.k == "nisse") {
    Player* p = target(m, 95);
    if (!p || m.tm < 0 || dist(p->x, p->z, m.x, m.z) < m.d->sight) {
      fx("poof", m.x, m.z);
      mobs.erase(id);
      return;
    }
    wild.drive(m, m.tx, m.tz, m.d->walk, dt);
    m.an = "walk";
    return;
  }
  wild.step(m, dt);
}
void Sim::smash(Mob& m) {
  const double x = m.x + m::sin(m.r) * 2.2, z = m.z + m::cos(m.r) * 2.2;
  fx("smash", x, z);
  for (Player* q : online())
    if (!q->dead && q->y < st.ground(m.x, m.z) + 2.6 && dist(q->x, q->z, x, z) < 2) hurt(*q, m.d->dmg, "a troll", false, &m);
  std::vector<std::pair<double, int>> l;
  st.structsNear(x, z, 1.9, [&](const Struct& s) {
    const BuildDef& d = *s.d;
    if (!s.l && !d.noburn && !d.hidden && !s.ever && d.kind != Kind::Stair && !(d.kind == Kind::Cell && s.t != "roof"))
      l.push_back({dist(s.x, s.z, x, z), s.id});
  });
  std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first < b.first; });
  if (l.size() > 4) l.resize(4);
  for (const auto& [d, id] : l)
    if (st.get(id)) {
      m.n += .5;
      if (batter(id, 110, m)) m.n += .5;
      if (m.st == "dead") return;
    }
}
// ---------------------------------------------------------------- once a second
void Sim::second(double t0) {
  Players on;
  for (Player* p : online())
    if (!p->dead) on.push_back(p);
  if (on.empty()) return;
  Player& p = *on[ifloor(R() * on.size())];
  const double h = hourOf(t);
  if (tick % 60 < 10)
    for (const auto& [id, s] : st.structs)
      if (s->d->hasFire && s->lit && !s->ever) send(J::obj({{"m", "fuel"}, {"id", id}, {"f", m::round(s->fuel)}}));
  wild.second(on);
  for (int n : TROLL_NIGHTS) {
    const Str k = "troll" + std::to_string(n), o = "omen" + std::to_string(n);
    if (!flags[k] && t > n + .82 && t < n + 1.05) {
      flags[k] = 1;
      bool ok = false;
      Vec2d s;
      for (int i = 0; i < 12 && !ok; i++) {
        const double q = R() * 6.283, d = 55 + R() * 20, x = p.x + m::sin(q) * d, z = p.z + m::cos(q) * d;
        if (std::fabs(x) > 360 || std::fabs(z) > 360 || world->height(x, z) < .4 || world->slope(x, z) > .8 || st.floorAt(x, z)) continue;
        bool by = false;
        for (Player* e : on)
          if (dist(e->x, e->z, x, z) < 44) by = true;
        if (by) continue;
        s = st.collide(x, z, .6);
        ok = true;
      }
      if (ok) {
        Mob& m = spawn("troll", s.x, s.z);
        m.tgt = p.id;
        m.st = "warn";
        m.tm = 1.8;
        m.tx = 0;
        m.hp = m.d->hp + 170 * ((double)on.size() - 1);
        fx("roar", s.x, s.z, J::obj({{"k", "troll"}}));
        toast("Something vast is walking out there. It fears fire and morning.", "", "warn");
        for (Player* q : on)
          if (q->sleep) wake(*q);
      }
    }
    if (!flags[o] && t > n + .55 && t < n + .8) {
      flags[o] = 1;
      toast("The ground trembles. Gather wood tonight.", "", "warn");
      fx("rumble", p.x, p.z);
    }
  }
  const double storm = stormIn(seed, t);
  const int si = ifloor((t + std::max(0., storm) / 24) * 5);
  if (storm > 0 && storm < 4 && stormTold != si && force == Sky::None) {
    stormTold = si;
    toast("The wind is turning. A storm is close", "", "storm");
  }
  (void)t0;
  if (today < 0) today = ifloor(t);
  if (today != ifloor(t)) {
    today = ifloor(t);
    newDay();
  }
  if (h > 2 && h < 5 && !flags["nisse" + std::to_string(ifloor(t))]) nisse(ifloor(t));
  for (auto i = st.nodes.begin(); i != st.nodes.end();) {
    NodeState& n = i->second;
    const int id = i->first;
    if (n.gone < 0 || t <= n.gone) {
      ++i;
      continue;
    }
    const Node& q = world->nodes[id];
    bool by = st.floorAt(q.x, q.z);
    for (Player* o : on)
      if (dist(o->x, o->z, q.x, q.z) < 45) by = true;
    if (by) {
      ++i;
      continue;
    }
    bool built = false;
    st.structsNear(q.x, q.z, 3.5, [&](const Struct& s) {
      if (!s.d->hidden) built = true;
    });
    if (built) {
      n.gone = t + 3;
      ++i;
      continue;
    }
    i = st.nodes.erase(i);
    send(J::obj({{"m", "node"}, {"id", id}, {"d", J()}}));
  }
  std::vector<int> old;
  for (auto& [id, q] : st.structs) {
    Struct& s = *q;
    if ((s.t == "icehole" || s.t == "icebreak" || s.t == "flarefire") && t > s.die) old.push_back(id);
    else if (s.t == "fishtrap" && s.n < 3 && t - s.at > .18) {
      s.at = t + R() * .12;
      s.n++;
      upd(s);
    } else if (s.t == "snare" && !s.full && t - s.at > .15) {
      bool full = R() < .0022 * upMul(s, &Upg::speed);
      if (full)
        for (Player* o : on)
          if (dist(o->x, o->z, s.x, s.z) < 14) full = false;
      if (!full && speed > 1) full = R() < .03 * upMul(s, &Upg::speed);
      if (full) {
        s.full = true;
        s.at = t;
        upd(s);
      }
    }
  }
  for (int id : old) removeStruct(id);
  if (st.items.size() > 400) {
    const int k = st.items.begin()->first;
    st.items.erase(k);
    send(J::obj({{"m", "ix"}, {"id", k}}));
  }
  if (!won && t >= SUN_DAY) {
    won = true;
    force = Sky::None;
    J k = J::obj();
    for (const auto& [i, n] : stats) k.set(i, n);
    send(J::obj({{"m", "win"}, {"vardes", vardes()}, {"stats", k}, {"runes", (int)runes.size()}, {"lore", (int)lore.size()}}));
  }
  {
    const double was = homeT;
    homeT = t;
    if (was > 0 && t > was && t - was < .5) stepHome(t - was);
    if (tick % 100 < 10) troughs();
  }
  {
    const double th = thawAt(seed, t);
    if (th > .5 && !flags["thaw"]) {
      flags["thaw"] = 1;
      toast("A mild wind from the sea. The snow sinks, and water drips from every roof", "", "good");
    } else if (th < .1 && flags["thaw"]) {
      flags["thaw"] = 0;
      toast("The frost is back. What was wet is ice now", "", "storm");
    }
  }
  camp.second(on);
  court.second(on);
  wild.callers(on);
  checkGoals(on);
}
void Sim::newDay() {
  const int d = ifloor(t);
  send(J::obj({{"m", "day"}, {"d", d + 1}}));
  wild.newDay();
  camp.newDay();
  if (d == JUL) toast("Julaften. The wolves keep the peace tonight. Light a tree, set out porridge.", "", "rune");
}
void Sim::nisse(int d) {
  flags["nisse" + std::to_string(d)] = 1;
  const bool jul = (d == JUL + 1 || d == JUL) && !flags["jul"];
  bool trees = false;
  std::vector<Struct> l;
  for (const auto& [id, s] : st.structs)
    if (s->t == "yuletree" || s->t == "porridge") l.push_back(*s);
  for (const Struct& s : l) {
    if (s.t == "yuletree" && jul) {
      trees = true;
      const int n = std::max(1, (int)online().size());
      for (int i = 0; i < n; i++) addStruct("gift", s.x + m::sin(i * 2 + 1) * 1.1, s.z + m::cos(i * 2 + 1) * 1.1, i);
    }
    if (s.t == "porridge" && s.full) {
      bool seen = false;
      for (Player* p : online())
        if (!p->sleep && dist(p->x, p->z, s.x, s.z) < 7) seen = true;
      if (seen) continue;
      removeStruct(s.id);
      addStruct("gift", s.x, s.z, 0);
      const double a = R() * 6;
      Mob& m = spawn("nisse", s.x + 1, s.z + 1);
      m.tx = s.x + m::sin(a) * 40;
      m.tz = s.z + m::cos(a) * 40;
      m.tm = 14;
      fx("nisse", s.x, s.z);
      bump("nisse");
      if (stats["nisse"] < 9) toast("A small sound outside, like a chuckle", "", "info");
    }
  }
  if (trees) flags["jul"] = 1;
}
void Sim::checkGoals(const Players& on) {
  auto S = [&](const char* k) { return stat(k); };
  auto rooms = [&](auto f) {
    for (const auto& r : st.allRooms())
      if (r->closed && !r->doors.empty() && f(*r)) return true;
    return false;
  };
  auto met = [&](const Str& g) -> bool {
    if (g == "gather") return S("got_stick") >= 4 && S("got_stone") >= 4;
    if (g == "axe") return S("c_stoneaxe") || S("c_ironaxe");
    if (g == "fell") return S("trees");
    if (g == "fire") return S("campfire");
    if (g == "drink") return S("drank");
    if (g == "room") return rooms([](const Room&) { return true; });
    if (g == "sleep") return S("slept");
    if (g == "bench") return S("b_workbench");
    if (g == "hunt") return S("game");
    if (g == "clothes") {
      for (Player* p : on)
        if (worn(*p, &Gear::warm) >= 12) return true;
      return false;
    }
    if (g == "hearth")
      return rooms([](const Room& r) {
        for (const Struct* f : r.fires)
          if (f->d->as != "torchpost" && f->d->as != "campfire") return true;
        return false;
      });
    if (g == "kos") return rooms([](const Room& r) { return r.kos >= 40; });
    if (g == "ailu") return S("ailu");
    if (g == "varde") return vardes() >= 1;
    if (g == "iron") return S("irontool");
    if (g == "upgrade") return S("upgraded");
    if (g == "gear") return S("modded");
    if (g == "loft") {
      for (const auto& [k, f] : st.floors)
        if (f->l > 0) return true;
      return false;
    }
    if (g == "vardes") return vardes() >= 4;
    if (g == "board") return S("b_board");
    if (g == "errand") return S("errands");
    if (g == "camp") return S("camped");
    if (g == "crew") return S("crew");
    if (g == "home") return S("homed");
    if (g == "all") return camp.homed() >= (int)::D.crew.size();
    if (g == "rite") return S("b_ritestone");
    if (g == "swim") return S("swim");
    if (g == "dig") return S("dug") >= 6;
    if (g == "golden") return S("golden");
    if (g == "bag") return S("bag");
    if (g == "temper") return S("tempered");
    if (g == "runeset") return S("runeset");
    if (g == "boss1") return S("bosses") >= 1;
    if (g == "boss5") return S("bosses") >= 5;
    if (g == "boss10") return S("bosses") >= 10;
    if (g == "king") return court.kills("vinterkongen") > 0;
    if (g == "star") return S("star");
    if (g == "legend") return S("legend");
    if (g == "sun") return won;
    if (g == "garden") return S("sown");
    if (g == "sledge") return S("sledge");
    if (g == "coal") return S("made_coal");
    if (g == "bronze") return S("c_bronze");
    if (g == "table") {
      for (Player* p : on) {
        bool a = false, b = false;
        for (const Stack& q : p->inv)
          if (q) {
            a |= ITEM(q.i).cup > 0;
            b |= ITEM(q.i).bowl > 0;
          }
        if (a && b) return true;
      }
      return false;
    }
    if (g == "fieldbook") {
      int n = 0;
      for (const Beast& b : ::D.beasts) n += stat(("fb_" + b.k).c_str()) > 0;
      return n >= 10;
    }
    return false;
  };
  for (const Goal& g : ::D.goals)
    if (!::has(goals, g.id) && met(g.id)) {
      goals.push_back(g.id);
      send(J::obj({{"m", "goal"}, {"id", g.id}, {"done", J::list(goals)}}));
      for (Player* p : on) xp(*p, 6);
    }
}
// ---------------------------------------------------------------- what everyone sees, and what is kept
J Sim::snapshot() {
  const Players ps = online();
  J p = J::arr(), e = J::arr();
  auto R0 = [](double v) { return J(m::round(v)); };
  for (Player* q : ps)
    p.push(J::arr({q->id,
                   r2(q->x),
                   r2(q->z),
                   r2(q->r),
                   q->sleep      ? Str("sleep")
                   : q->down     ? Str("downed")
                   : q->sunk > 0 ? Str(q->climb > 0   ? "climbout"
                                       : q->sunk < .9 ? "plunge"
                                                      : "hang")
                   : q->dead     ? Str("dead")
                   : q->hasJob   ? Str("kneel")
                                 : q->a,
                   q->inv[q->h] && !(q->away && ITEM(q->inv[q->h].i).home) ? tag(q->inv[q->h]) : Str(),
                   q->f,
                   std::ceil(q->hp),
                   R0(q->warm),
                   R0(q->food),
                   R0(q->water),
                   R0(q->rest),
                   R0(q->stam),
                   R0(q->wet),
                   R0(q->kos),
                   R0(clamp(q->trend, -999, 999)),
                   R0(q->air),
                   r1(q->shel),
                   std::ceil(q->down),
                   std::min(3, countItem(q->inv, "log")),
                   q->heat > 0 ? 1 : 0,
                   R0(maxStam(*q)),
                   r2(q->sunk > 0 ? q->grip : q->crack),
                   r2(q->y + (q->sleep ? bedY(*q) : 0)),
                   r1(wild.scent(*q)),
                   q->balm > clock ? 1 : 0,
                   top(*q),
                   R0(q->show),
                   R0(std::min(1.2, q->dip) * 100),
                   afterglow(*q),
                   r2(std::max(0., q->blissT - t) * 24),
                   q->away ? 1 : 0,
                   q->bath,
                   r3(q->told)}));
  std::vector<std::pair<double, const Mob*>> l;
  for (const auto& [id, m] : mobs) {
    double d = 1e9;
    for (Player* q : ps) d = std::min(d, dist(q->x, q->z, m->x, m->z));
    if (d < 72) l.push_back({d, m.get()});
  }
  std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first < b.first; });
  if (l.size() > 34) l.resize(34);
  for (const auto& [d, m] : l) {
    J a = J::arr({m->id, m->k, r2(m->x), r2(m->z), r2(m->r), m->k == "sled" || m->k == "dogsled" ? m->own : m->an,
                  r2(std::max(0., m->hp / m->d->hp))});
    if (m->k == "crew") {
      a.push(0);
      a.push(std::to_string((int)m->n));
    }
    if (m->k == "sled") {
      a.push(0);
      a.push(0);
    }
    if (m->alt) a.push(r1(m->alt));
    else if (m->k == "dog" || m->k == "cat") {
      a.push(0);
      a.push(m->own);
      if (m->hitch) a.push(m->hitch);
    } else if (m->k == "dogsled") {
      a.push(0);
      a.push(std::to_string(r2(pull(*m))));
    }
    if (!m->up.empty()) {
      Str u;
      for (const Str& q : m->up) u += (u.empty() ? "" : ",") + q;
      a.push(u);
    }
    e.push(std::move(a));
  }
  return J::obj({{"t", m::round(t * 1e6) / 1e6},
                 {"v", speed},
                 {"k", force == Sky::None ? J() : J(skyName(force))},
                 {"p", p},
                 {"e", e},
                 {"c", r3(clock)},
                 {"s", J::arr({r3(st.snow.deep), r3(st.snow.fallen), r2(st.snow.gale)})}});
}
double Sim::bedY(const Player& p) const {
  const Struct* s = st.get(p.sleep);
  return s ? s->d->lie + (p.lie < (int)s->d->beds.size() ? s->d->beds[p.lie][2] : 0) : 0;
}
J Sim::save() const {
  J ra = J::arr(), no = J::arr(), ss = J::arr(), it = J::arr(), mo = J::arr(), pl = J::arr(), k = J::obj(), f = J::obj();
  for (const Range& r : wild.ranges) ra.push(J::arr({r.id, r.k, r.x, r.z, r.r, r.n, r.max, r.from, r.hours}));
  for (const auto& [i, n] : st.nodes) no.push(J::arr({i, n.json()}));
  for (const auto& [i, s] : st.structs) ss.push(s->json());
  for (const auto& [i, g] : st.items) it.push(g.json());
  for (const auto& [i, m] : mobs)
    if (m->keep && m->st != "dead" && m->d->mood != "boss") mo.push(m->json());
  for (const Str& i : order) pl.push(player(i)->json());
  for (const auto& [i, n] : stats) k.set(i, n);
  for (const auto& [i, n] : flags)
    if (n) f.set(i, n);
  return J::obj({{"v", 7},
                 {"snow", st.snow.json(st, 5000)},
                 {"day", day},
                 {"camp", camp.json()},
                 {"court", court.json()},
                 {"gen", world->gen},
                 {"seed", seed},
                 {"diff", D->id},
                 {"t", t},
                 {"next", next},
                 {"ranges", ra},
                 {"nodes", no},
                 {"structs", ss},
                 {"items", it},
                 {"mobs", mo},
                 {"players", pl},
                 {"goals", J::list(goals)},
                 {"stats", k},
                 {"lore", J::list(lore)},
                 {"runes", J::list(runes)},
                 {"won", won},
                 {"flags", f},
                 {"over", over}});
}
void Sim::load(const J& s) {
  t = s["t"].num(START_T);
  day = clamp(s["day"].num(DAY), 300, 7200);
  next = s["next"].i(1);
  for (const J& r : s["ranges"].items()) {
    Range q;
    q.id = r.at(0).i();
    q.k = r.at(1).str();
    q.x = r.at(2).num();
    q.z = r.at(3).num();
    q.r = r.at(4).num();
    q.n = r.at(5).i();
    q.max = r.at(6).i();
    q.from = r.at(7).num();
    q.hours = r.at(8).str();
    if (::D.mobs.has(q.k)) wild.ranges.push_back(q);
  }
  if (wild.ranges.empty() || s["v"].i() < 6) wild.settle();
  for (const J& n : s["nodes"].items())
    if (const int i = n.at(0).i(-1); i >= 0 && i < (int)world->nodes.size()) st.nodes[i] = NodeState::from(n.at(1));
  for (const J& q : s["structs"].items()) st.add(Struct::from(q));
  for (const J& g : s["items"].items())
    if (Ground q = Ground::from(g); ::D.items.has(q.i)) st.items[q.id] = q;
  if (s["snow"].isObj()) st.snow.load(s["snow"]);
  else { st.snow.deep = .16; }
  for (auto& [id, q] : st.structs)
    if (q->t == "watchbell" || (q->d && q->d->seat.sauna)) q->at = 0;
  for (int i = world->seam0; i < (int)world->nodes.size(); i++) {
    const Node& q = world->nodes[i];
    bool built = false;
    st.structsNear(q.x, q.z, 2.4, [&](const Struct& s) {
      if (!s.d->hidden) built = true;
    });
    if (built && !st.gone(i)) st.nodes[i].gone = 1e6;
  }
  for (const J& j : s["mobs"].items()) {
    Mob m = Mob::from(j);
    if (!m.d) continue;
    if (m.k == "dog" || m.k == "cat") m.st = m.st == "stay" ? "stay" : "follow";
    else if (m.st != "sleep") m.st = "idle";
    mobs[m.id] = std::make_unique<Mob>(m);
  }
  for (const J& j : s["players"].items()) {
    Player p = Player::from(j);
    order.push_back(p.id);
    players[p.id] = std::make_unique<Player>(p);
  }
  for (const J& g : s["goals"].items()) goals.push_back(g.str());
  for (const J& r : s["runes"].items()) runes.push_back(r.str());
  for (const J& n : s["lore"].items()) lore.push_back(n.i());
  for (const auto& [i, n] : s["stats"].fields()) stats[i] = n.num();
  {
    bool any = false;
    for (const auto& [i, n] : stats) any |= starts(i, "fb_");
    if (!any)
      for (const Beast& b : ::D.beasts)
        if (auto q = stats.find("k_" + b.k); q != stats.end() && q->second > 0)
          stats["fb_" + b.k] = q->second; /* an older winter: what was hunted before there was a book is in it */
  }
  for (const auto& [i, n] : s["flags"].fields()) flags[i] = n.num();
  won = (bool)s["won"];
  over = (bool)s["over"];
  if (s["v"].i() < 5)
    for (auto& [id, p] : players) {
      const double old = std::max(0., (-18 + std::sqrt(324 + 12 * p->xp)) / 6);
      p->xp = xpFor((int)old) + (old - std::floor(old)) * (xpFor((int)old + 1) - xpFor((int)old));
      int c = 0;
      for (const auto& [i, n] : p->perks) c += n * ::D.perks[i].cost;
      if (c > pointsAt(p->xp)) p->perks.clear();
    }
  camp.load(s["camp"]);
  court.load(s["court"]);
  if (world->gen == 25 && s["v"].i() < 6)
    for (size_t n = world->nodes.size() - std::min<size_t>(world->nodes.size(), 25); n < world->nodes.size(); n++) {
      const Node& q = world->nodes[n];
      bool built = false;
      st.structsNear(q.x, q.z, 3.2, [&](const Struct& o) {
        if (!o.d->hidden) built = true;
      });
      if (built) st.nodes[(int)n].gone = 1e9;
    }
}
