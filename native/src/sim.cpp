#include "sim.h"
#include <chrono>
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
/** a short stable number for a player id, so a dog knows its owner after a save */
double hashId(const Str& id) {
  int32_t h = 7;
  for (unsigned char c : id) h = (int32_t)(uint32_t)((int64_t)h * 31 + c);
  return h;
}
static bool one(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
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
static int stow(Inv& v, const Stack& s) {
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
static bool anyIn(const Inv& v) {
  for (const Stack& s : v)
    if (s) return true;
  return false;
}
static Stack* slotAt(Inv& v, const J& k) {
  const int i = k.i();
  return i >= 0 && i < (int)v.size() && v[i] ? &v[i] : nullptr;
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
Inv Sim::loot(const Str& table, int slots) {
  Inv v(slots);
  for (const Drop& q : ::D.loot[table])
    if (R() < q.ch) addItem(v, q.i, q.lo + ifloor(R() * (q.hi - q.lo + 1)));
  return v;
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
void Sim::dropItem(const Str& i, int n, double x, double z, double d, const Str& by, const std::vector<Str>& u, const double* y, Dye c) {
  if (n <= 0) return;
  if (n > 1 && ITEM(i).stack < 2) {
    for (int k = 0; k < std::min(n, 12); k++) dropItem(i, 1, x + k * .12, z, d, by, u, y, c);
    return;
  }
  Ground g;
  if (y && *y > st.ground(x, z) + .5) {
    g.y = r2(st.stand(x, z, *y));
    g.high = g.y != 0;
  }
  g.id = next++;
  g.i = i;
  g.n = n;
  g.x = r2(x);
  g.z = r2(z);
  g.d = d;
  g.u = u;
  g.c = c;
  g.by = by;
  g.at = clock;
  send(J::obj({{"m", "it"}, {"g", g.json()}}));
  st.items[g.id] = std::move(g);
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
  for (int k = 0; k < WORN; k++) d.push(k < 4 && p.eq[k] ? p.eq[k].c.json() : p.own[k].json());
  return J::obj({{"id", p.id},
                 {"name", p.name},
                 {"color", p.color},
                 {"hair", p.hair},
                 {"on", p.on},
                 {"ch", p.ch},
                 {"eq", e},
                 {"dy", d},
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
  if (far > 14) return;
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
    p.stam = std::max(0., p.stam - rollCost(fxOf(p, Fx::dodge)));
    p.puff = clock + .9;
  }
  p.a = s.a.substr(0, 10);
  p.h = (int)clamp(s.h, 0, HOT - 1);
  p.f = s.f;
}

// ---------------------------------------------------------------- what someone can do
const Powers& Sim::powers(const Player& p) const {
  auto i = pw.find(p.id);
  return i != pw.end() ? i->second : pw[p.id] = ::powers(p.ch, p.perks);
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
void Sim::give(Player& p, const Str& i, int n, double d, bool force) {
  int left = n;
  if (missile(i) && quivered(p)) left = stuff(p.qv, i, n);
  if (left) left = !force && weight(p.inv) > cap(p) * 1.5 ? left : addItem(p.inv, i, left, d);
  if (left) {
    const double x = p.x + (R() - .5), z = p.z + (R() - .5);
    dropItem(i, left, x, z, d, p.id, {}, &p.y);
    toast("Your pack is full", p.id, "warn");
  }
  if (left < n) send(J::obj({{"m", "got"}, {"i", i}, {"n", n - left}}), p.id);
  dirty.insert(p.id);
  bump("got_" + i, n);
}
/** the last of its life is gone. Plain things made by hand fall apart; what somebody worked on is only broken */
void Sim::spoil(Player& p, Stack& s) {
  const Str nm = ITEM(s.i).name;
  if (keeps(s)) {
    s.d = 0;
    toast(nm + " is broken. At a forge it can be made new, improvements and all", p.id, "warn");
  } else {
    toast(nm + " broke", p.id, "warn");
    s.clear();
  }
  fx("break", p.x, p.z);
  dirty.insert(p.id);
}
void Sim::wear(Player& p, double n) {
  Stack& s = p.inv[p.h];
  if (!s || !s.worn() || broken(s)) return;
  if (n >= 1 && gear(s).mend) return;
  if (n >= 1 && s.i != "torch" && R() < std::min(.7, fxOf(p, Fx::wear))) return;
  s.d -= n;
  if (s.d <= 0 && wears(s)) return spoil(p, s);
  if (s.d <= 0) {
    const ItemDef& q = ITEM(s.i);
    toast(q.name + (s.i == "torch" ? " burned out" : " broke"), p.id, "warn");
    if (--s.n <= 0) s.clear();
    else {
      s.d = q.dur;
      s.u.clear();
    }
    fx("break", p.x, p.z);
    dirty.insert(p.id);
  } else if (n >= 1) dirty.insert(p.id);
}
/** the player's pack plus nearby storage */
std::vector<Sim::Store> Sim::stores(const Player& p) {
  std::vector<Store> l{{const_cast<Inv*>(&p.inv), nullptr, nullptr}};
  if (quivered(p)) l.push_back({const_cast<Inv*>(&p.qv), nullptr, nullptr});
  st.structsNear(p.x, p.z, 14, [&](Struct& s) {
    if (s.hasInv && s.t != "crate" && s.t != "backpack") l.push_back({&s.inv, &s, nullptr});
  });
  for (auto& [id, m] : mobs)
    if (m->hasInv && dist(m->x, m->z, p.x, p.z) < 14) l.push_back({&m->inv, nullptr, m.get()});
  return l;
}
bool Sim::has(const Player& p, const Cost& c) {
  const auto l = stores(p);
  for (const auto& [i, n] : c) {
    int a = 0;
    for (const Store& s : l) a += countItem(*s.inv, i);
    if (a < n) return false;
  }
  return true;
}
void Sim::pay(Player& p, const Cost& c) {
  const auto l = stores(p);
  for (const auto& [i, n0] : c) {
    int n = n0;
    for (const Store& s : l) {
      if (!n) break;
      const int b = n;
      n = take(*s.inv, i, n);
      if (n != b) {
        if (s.s) upd(*s.s);
        if (s.m) send(J::obj({{"m", "cont"}, {"id", "e" + std::to_string(s.m->id)}, {"inv", invJson(s.m->inv)}}));
      }
    }
  }
  dirty.insert(p.id);
}
static bool fine(const Struct& s) {
  for (const Str& u : s.up)
    if (D.upg[u].kind == "fine") return true;
  return false;
}
/** the best working station of this kind in reach; `up` asks for an improvement it must have */
Struct* Sim::bench(const Player& p, const Str& at, const Str& up) const {
  Struct* b = nullptr;
  double bs = 0;
  st.structsNear(p.x, p.z, 4.8, [&](Struct& s) {
    if (!serves(s.d->station, at) || (at == "fire" && !s.lit) || std::fabs(s.y - p.y) > 1.6 || (!up.empty() && !::has(s.up, up)) ||
        const_cast<WorldState&>(st).apart(p.x, p.z, p.y, s))
      return;
    const double k = upMul(s, &Upg::speed) + (fine(s) ? .1 : 0);
    if (k > bs) {
      bs = k;
      b = &s;
    }
  });
  return b;
}
bool Sim::station(const Player& p, const Str& at, const Str& up) const {
  if (at.empty() || bench(p, at, up)) return true;
  if (!up.empty()) return false;
  bool ok = false;
  if (at == "fire")
    st.structsNear(p.x, p.z, 7, [&](const Struct& s) {
      if (s.t == "varde" && s.lit) ok = true;
    });
  return ok;
}

// ---------------------------------------------------------------- commands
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
    if (e < 4 && p.eq[e]) {
      p.eq[e].c = v;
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
          const double x = n.x + (R() - .5) * 2.4, z = n.z + (R() - .5) * 2.4;
          dropItem(q.i, std::min(4, c), x, z);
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
      ty = st.ground(tx, tz) + q->alt + std::min(3.4, q->d->r * 1.15) + .12;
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
          std::fabs((g.high ? g.y : st.ground(g.x, g.z)) - p.y) < 1.8)
        pickup(p, id);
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
      Str x;
      for (char q : c["x"].str())
        if (q != '<' && q != '>' && x.size() < 40) x += q;
      while (!x.empty() && x.back() == ' ') x.pop_back();
      s.text = x;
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
static J jobJson(const Player& p, const Recipe& r) {
  return J::obj({{"m", "job"}, {"j", p.hasJob ? J::obj({{"r", r.id}, {"d", r.t / p.job.sp}, {"n", p.job.n}}) : J()}});
}
void Sim::craft(Player& p, const J& c) {
  const Recipe* r = ::D.recipe(c["r"].str());
  if (!r || !canCraft(p, *r, true)) return;
  const Struct* b = r->at.empty() ? nullptr : bench(p, r->at, r->up);
  p.hasJob = true;
  p.job = {r->id, 0, (int)clamp(c["n"].i(), 1, 20), b ? upMul(*b, &Upg::speed) : 1, b && fine(*b) ? 1.22 : 1};
  send(jobJson(p, *r), p.id);
}
bool Sim::canCraft(Player& p, const Recipe& r, bool say) {
  auto no = [&](const Str& x) {
    if (say) toast(x, p.id, "warn");
    return false;
  };
  if (!station(p, r.at))
    return no(r.at == "loom"   ? "You need a loom"
              : r.at == "fire" ? "You need a burning fire"
                               : "You need a " + (r.at == "chop"      ? "chopping block"
                                                  : r.at == "smelt"   ? "smelting pit or a forge"
                                                  : r.at == "wheel"   ? "potter’s wheel"
                                                  : r.at == "pitkiln" ? "pit kiln"
                                                                      : r.at));
  if (!r.up.empty() && !station(p, r.at, r.up)) return no("Needs the improvement: " + ::D.upg[r.up].name);
  if (!r.needTool.empty()) {
    bool ok = false;
    for (const Stack& s : p.inv)
      if (s && ITEM(s.i).tool == r.needTool) ok = true;
    if (!ok) return no("You need an " + r.needTool);
  }
  if (!r.keep.empty() && !has(p, {{r.keep, 1}})) return no("You need a " + lower(ITEM(r.keep).name) + " at hand. It is not used up");
  if (!has(p, r.in)) return no("Missing materials");
  Inv v = p.inv;
  for (const auto& [i, n] : r.in) take(v, i, n);
  if (addItem(v, r.out, r.n)) return no("No room in your pack");
  return true;
}
void Sim::finishCraft(Player& p) {
  const Recipe& r = *::D.recipe(p.job.r);
  if (!canCraft(p, r, true)) {
    p.hasJob = false;
    return send(jobJson(p, r), p.id);
  }
  pay(p, r.in);
  const bool food = r.cat == "Food";
  int n = r.n;
  if (food) n += more(p, Fx::portion);
  const double dur = ITEM(r.out).dur;
  give(p, r.out, n, dur ? m::round(dur * p.job.fine) : -1, true);
  bump("c_" + r.out, n);
  camp.made(r.out, n);
  xp(p, food ? 3 : 2.5);
  fx("craft", p.x, p.z, J::obj({{"i", r.out}}));
  if (r.at == "forge" && r.cat != "Materials" && r.out != "lantern") bump("irontool");
  p.job.n--;
  p.job.t = 0;
  if (p.job.n <= 0 || !canCraft(p, r)) p.hasJob = false;
  send(jobJson(p, r), p.id);
}
void Sim::build(Player& p, const J& c) {
  const Str& b = c["b"].str();
  const BuildDef* dp = ::D.build.get(b);
  if (!dp || dp->hidden || !near(p, c["x"].num(), c["z"].num(), 9)) return;
  const BuildDef& d = *dp;
  const Placed pl =
      st.place(b, c["x"].num(), c["z"].num(), m::round(std::fmod(std::fmod(c["r"].num(), 8) + 8, 8) * 3) / 3, (int)clamp(c["l"].i(), 0, 2));
  if (!pl.ok) return toast(pl.why.empty() ? "Cannot build here" : pl.why, p.id, "warn");
  const double less = d.cat == "Camp" ? 0 : std::min(.6, fxOf(p, Fx::cost));
  const Cost cost = cut(d.cost, less);
  if (!has(p, cost)) return toast("Missing materials", p.id, "warn");
  if (b == "snowcave") {
    bool sh = false;
    for (const Stack& q : p.inv)
      if (q && ITEM(q.i).tool == "shovel") sh = true;
    if (!sh) return toast("Digging a cave takes a shovel", p.id, "warn");
    p.stam = std::max(0., p.stam - 40);
  }
  if (d.kind == Kind::Free && d.box[0] > .1)
    for (Player* q : online())
      if (std::fabs(q->y - pl.y) < 1.5 && dist(q->x, q->z, pl.x, pl.z) < std::min(d.box[0], d.box[1]) * .8 + .1)
        return toast("Someone is standing there", p.id, "warn");
  pay(p, cost);
  bump("b_" + b);
  if (b == "snowcave")
    for (double e : {0., 1.9, 2.8}) st.snow.dig(st, pl.x + m::sin(pl.r) * e, pl.z + m::cos(pl.r) * e, e ? .75 : 1.2, 9, .05);
  else if (!pl.l && d.kind != Kind::Entity)
    st.snow.dig(st, pl.x, pl.z, d.kind == Kind::Free ? std::min(1.6, std::max(d.box[0], d.box[1]) + .35) : 1.1, 9, .02);
  xp(p, 3);
  fx("build", pl.x, pl.z, J::obj({{"b", b}, {"y", r2(pl.y)}}));
  for (int id : pl.rm) ruin(id, 1, &p, true);
  if (d.kind == Kind::Entity) {
    Mob& m = spawn(b, pl.x, pl.z);
    m.r = pl.r;
    m.hasInv = true;
    m.inv.resize(b == "dogsled" ? 40 : 20);
    m.keep = true;
    return;
  }
  Struct s;
  if (less > 0) s.cb = r2(less);
  if (d.inv) {
    s.hasInv = true;
    s.inv.resize(d.inv);
  }
  if (b == "porridge") s.full = true;
  if (b == "beartrap") s.full = true;
  if (b == "snare" || b == "fishtrap") s.at = t;
  const int c1 = c["p"].i(), c2 = c["p2"].i(), np = (int)::D.paints.size();
  if (d.paint && c1 > 0 && c1 < np) s.c = c1;
  if (!d.trim.empty() && c2 > 0 && c2 < np) s.c2 = c2;
  const Bed at{0, 0, pl.y};
  Struct* o = addStruct(b, pl.x, pl.z, pl.r, std::move(s), true, &at, pl.l);
  o->hp = sturdy(p, *o);
  upd(*o);
  if (d.kind == Kind::Edge || d.kind == Kind::Cell)
    for (Player* q : online()) {
      const Vec2d v = st.collide(q->x, q->z, .3, false, q->y);
      if (dist(v.x, v.z, q->x, q->z) > .05) {
        q->x = v.x;
        q->z = v.z;
        send(J::obj({{"m", "warp"}, {"x", v.x}, {"z", v.z}, {"soft", 1}}), q->id);
      }
    }
}
void Sim::demolish(Player& p, const J& c) {
  if (c["k"].str() == "mob") {
    Mob* m = mob(c["id"].i());
    if (m && (m->k == "sled" || m->k == "dogsled") && near(p, m->x, m->z, 5)) {
      if (m->k == "dogsled" && !m->own.empty()) return;
      if (anyIn(m->inv)) return toast("Empty it first", p.id, "warn");
      const bool big = m->k == "dogsled";
      mobs.erase(m->id);
      if (big) {
        give(p, "plank", 5);
        give(p, "leather", 2);
        give(p, "rope", 2);
      } else give(p, "log", 2);
    }
    return;
  }
  Struct* s = st.get(c["id"].i());
  if (!s || !near(p, s->x, s->z, 9)) return;
  if (s->d->hidden || s->ever) return toast("Leave it be", p.id);
  if (!s->empty()) return toast("Empty it first", p.id, "warn");
  for (int o : st.orphans(*s))
    if (st.get(o)->d->kind != Kind::Wall) return toast("Take down what stands on it first", p.id, "warn");
  spill(p, *s);
  const Str bt = s->t;
  const double x = s->x, z = s->z, y = r2(s->y);
  ruin(s->id, s->d->cat == "Camp" ? 1 : std::min(.9, .6 + fxOf(p, Fx::refund)), &p);
  fx("demolish", x, z, J::obj({{"y", y}, {"b", bt}}));
}
void Sim::refund(const Struct& s, double k, Player* p) {
  auto pay = [&](const Cost& cost, double k) {
    for (const auto& [i, n] : cost) {
      const int q = ifloor(n * k + (k < 1 ? .35 : 0));
      if (q <= 0) continue;
      if (p) give(*p, i, q);
      else {
        const double x = s.x + R() - .5, z = s.z + R() - .5;
        dropItem(i, q, x, z, -1, "", {}, &s.y);
      }
    }
  };
  pay(cut(s.d->cost, s.cb), k);
  for (const Str& u : s.up)
    if (const Upg* q = ::D.upg.get(u)) pay(q->cost, k * .6);
}
/** remove a piece, and let whatever it carried come down with it */
void Sim::ruin(int id, double back, Player* p, bool swap) {
  Struct* q = st.get(id);
  if (!q) return;
  const Struct s = *q;
  const std::vector<int> l = swap ? std::vector<int>{} : st.orphans(s);
  if (back) refund(s, back, p);
  for (const Spit& k : s.ck)
    if (k)
      if (const Recipe* q = ::D.recipe(k.r))
        for (const auto& [i, n] : q->in) {
          const double x = s.x + R() - .5, z = s.z + R() - .5;
          dropItem(i, n, x, z, -1, "", {}, &s.y);
        }
  for (const Stack& i : s.inv)
    if (i) {
      const double x = s.x + R() - .5, z = s.z + R() - .5;
      dropItem(i.i, i.n, x, z, i.d, "", i.u, &s.y, i.c);
    }
  removeStruct(id);
  for (int o : l) {
    const Struct* w = st.get(o);
    if (!w) continue;
    if (!p) fx("demolish", w->x, w->z, J::obj({{"y", r2(w->y)}, {"b", w->t}, {"f", 1}}));
    ruin(o, back, p);
  }
}
/** a beast or a troll hits a building; true when it falls */
bool Sim::batter(int sid, double n, Mob& m) {
  Struct* s = st.get(sid);
  if (!s) return false;
  if (s->has("spikes")) hurtMob(m, 26, nullptr, m.r + PI);
  s->hp -= n;
  fx("thud", s->x, s->z);
  if (s->hp <= 0) {
    fx("demolish", s->x, s->z, J::obj({{"y", r2(s->y)}, {"b", s->t}, {"f", 1}}));
    ruin(sid, .4);
    return true;
  }
  upd(*s);
  return false;
}

// ---------------------------------------------------------------- improving, painting, mending
/** the pieces an "everything in this house" order touches */
std::vector<int> Sim::alike(const Struct& s) {
  const Kind k = s.d->kind;
  if (k == Kind::Free || k == Kind::Wall) return {s.id};
  const Room* r = st.roomAt(s.x + .3, s.z + .3, s.y);
  if (!r) r = st.roomAt(s.x - .3, s.z - .3, s.y);
  std::vector<int> l;
  for (const auto& [id, q] : st.structs) {
    if (!(q->t == s.t || (isWall(q->t) && isWall(s.t))) || dist(q->x, q->z, s.x, s.z) >= 26) continue;
    bool in = !r;
    if (r)
      for (int c : r->cells) {
        const Cell u = unck(c);
        if (std::fabs(u.x + .5 - q->x / 2) <= .55 && std::fabs(u.z + .5 - q->z / 2) <= .55) {
          in = true;
          break;
        }
      }
    if (in) l.push_back(id);
  }
  return l;
}
Str Sim::improve(Player& p, Struct& s, const Str& u) {
  const Upg* U = ::D.upg.get(u);
  if (!U || !::has(U->fits, s.t)) return "That does not fit here";
  if (::has(s.up, u)) return "Already done";
  if (!U->need.empty() && !::has(s.up, U->need)) return "Needs " + lower(::D.upg[U->need].name) + " first";
  const Cost price = cut(U->cost, fxOf(p, Fx::upg));
  if (!has(p, price)) return "Missing materials";
  pay(p, price);
  const double was = maxHp(s);
  std::vector<Str> up;
  for (const Str& o : s.up)
    if (::D.upg[o].slot != U->slot || o == U->need) up.push_back(o);
  up.push_back(u);
  s.up = up;
  s.hp = s.hp * maxHp(s) / was;
  if (U->inv && s.hasInv) s.inv.resize(s.inv.size() + (int)U->inv);
  upd(s);
  return "";
}
void Sim::upgrade(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  const Str& u = c["u"].str();
  if (!s || !near(p, s->x, s->z, 9) || s->d->hidden) return;
  const Upg* U = ::D.upg.get(u);
  std::vector<int> l;
  if (c["all"]) {
    for (int id : alike(*s)) {
      const Struct& q = *st.get(id);
      if (U && ::has(U->fits, q.t) && !::has(q.up, u)) l.push_back(id);
    }
    std::stable_sort(l.begin(), l.end(), [&](int a, int b) {
      const Struct &A = *st.get(a), &B = *st.get(b);
      return dist(A.x, A.z, p.x, p.z) < dist(B.x, B.z, p.x, p.z);
    });
  } else l.push_back(s->id);
  int n = 0;
  Str why;
  for (int id : l) {
    why = improve(p, *st.get(id), u);
    if (!why.empty()) break;
    n++;
  }
  if (n) {
    fx("build", s->x, s->z, J::obj({{"b", s->t}, {"y", r2(s->y)}}));
    xp(p, 3 + n);
    bump("upgraded", n);
    if (n > 1) toast(fmt("%s: %d pieces", U->name.c_str(), n), p.id, "good");
  }
  if (!why.empty() && (!n || why != "Already done")) toast(n ? fmt("%d done. %s for the rest", n, why.c_str()) : why, p.id, "warn");
}
void Sim::paint(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  const int k = c["col"].i();
  if (!s || !near(p, s->x, s->z, 9) || !s->d->paint || k < 0 || k >= (int)::D.paints.size()) return;
  const bool trim = c["part"].i() == 2;
  for (int id : c["all"] ? alike(*s) : std::vector<int>{s->id}) {
    Struct& q = *st.get(id);
    int& f = trim ? q.c2 : q.c;
    if ((trim ? !q.d->trim.empty() : q.d->paint) && f != k) {
      f = k;
      upd(q);
    }
  }
  bump("painted");
  fx("paint", s->x, s->z, J::obj({{"c", k}, {"y", r2(s->y)}}));
}
void Sim::mend(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  if (!s || !near(p, s->x, s->z, 9)) return;
  std::vector<int> l;
  for (int id : c["all"] ? alike(*s) : std::vector<int>{s->id})
    if (const Struct& q = *st.get(id); q.hp < maxHp(q)) l.push_back(id);
  if (l.empty()) return toast("Nothing to mend", p.id);
  int n = 0;
  const bool free = can(p, Flag::mend);
  for (int id : l) {
    Struct& q = *st.get(id);
    const Cost cost{{q.t == "wall_stone" ? "stone" : "stick", 2}};
    if (!free && !has(p, cost)) {
      toast("Mending takes sticks, or stone for stone", p.id, "warn");
      break;
    }
    if (!free) pay(p, cost);
    q.hp = sturdy(p, q);
    upd(q);
    n++;
  }
  if (n) {
    fx("hammer", s->x, s->z);
    xp(p, n);
  }
}
static Stack* pick(Player& p, const J& c) {
  if (c["e"]) {
    const int e = slotOf(c["e"].str());
    return e >= 0 && p.eq[e] ? &p.eq[e] : nullptr;
  }
  return slotAt(p.inv, c["i"]);
}
/** fit an improvement to something you carry or wear */
void Sim::mod(Player& p, const J& c) {
  const Str& u = c["u"].str();
  const Mod* M = ::D.mods.get(u);
  Stack* s = pick(p, c);
  if (!M || !s || !::has(M->on, classOf(s->i)) || ITEM(s->i).stack != 1) return;
  const bool rn = M->slot == "rune";
  auto no = [&](const Str& x) { toast(x, p.id, "warn"); };
  if (!station(p, M->at)) return no("You need a " + M->at);
  if (!M->up.empty() && !station(p, M->at, M->up)) return no("Needs the improvement: " + ::D.upg[M->up].name);
  if (::has(s->u, u)) return no(rn ? "That rune is already set in it" : "Already done");
  if (!M->need.empty() && !::has(s->u, M->need)) return no("Needs " + lower(::D.mods[M->need].name) + " first");
  if (rn && runesIn(*s) >= sockets(*s)) return no("No free socket");
  if (!has(p, M->cost)) return no("Missing materials");
  pay(p, M->cost);
  const double was = gear(*s).dur;
  std::vector<Str> l;
  for (const Str& o : s->u)
    if (rn || ::D.mods[o].slot != M->slot) l.push_back(o);
  l.push_back(u);
  s->u = l;
  const double now = gear(*s).dur;
  if (s->worn() && now != was) s->d = std::max(1., s->d + now - was);
  dirty.insert(p.id);
  bump("modded");
  if (rn) bump("runeset");
  if (M->slot == "temper") bump("tempered");
  xp(p, M->slot == "temper" ? 14 : 6);
  fx(M->at == "forge" ? "forged" : "craft", p.x, p.z, J::obj({{"i", s->i}, {"p", p.id}, {"u", u}}));
  toast(ITEM(s->i).name + ": " + lower(M->name), p.id, "good");
}
/** take a rune out again, whole */
void Sim::unset(Player& p, const J& c) {
  const Str& u = c["u"].str();
  Stack* s = pick(p, c);
  if (!s || !::has(s->u, u) || ::D.mods[u].slot != "rune") return;
  if (!station(p, "forge")) return toast("You need a forge", p.id, "warn");
  s->u.erase(std::find(s->u.begin(), s->u.end(), u));
  give(p, "rune_" + ::D.mods[u].rune, 1, -1, true);
  dirty.insert(p.id);
  fx("grind", p.x, p.z);
}
/** a grindstone gives worn tools their life back */
void Sim::whet(Player& p, const J& c) {
  Stack* s = pick(p, c);
  if (!s || !s->worn() || s->i == "torch") return;
  const Gear g = gear(*s);
  if (!g.dur) return;
  if (!station(p, "grind")) return toast("You need a grindstone", p.id, "warn");
  if (broken(*s)) return toast("Broken through. Only a forge can make it new", p.id, "warn");
  if (s->d >= g.dur) return toast("Good as new already", p.id);
  const int n = std::max(1, iceil((1 - s->d / g.dur) * 4));
  if (!has(p, {{"stone", n}})) return toast(fmt("Takes %d stones", n), p.id, "warn");
  pay(p, {{"stone", n}});
  s->d = g.dur;
  dirty.insert(p.id);
  fx("grind", p.x, p.z);
}

/** a forge makes worn and broken things new. Runes, temper and grips stay where they are */
void Sim::renew(Player& p, const J& c) {
  if (!station(p, "forge")) return toast("You need a forge", p.id, "warn");
  std::vector<Stack*> l;
  if (c["all"]) {
    for (Stack& s : p.inv) l.push_back(&s);
    for (Stack& s : p.eq) l.push_back(&s);
  } else if (Stack* s = pick(p, c)) l.push_back(s);
  int n = 0;
  bool any = false;
  Str last;
  for (Stack* s : l) {
    if (!wears(*s) || !s->worn()) continue;
    const double top = gear(*s).dur;
    if (s->d >= top) continue;
    any = true;
    const Cost q = renewCost(*s);
    if (!has(p, q)) continue;
    pay(p, q);
    s->d = top;
    n++;
    last = ITEM(s->i).name;
  }
  if (!any) return toast("Good as new already", p.id);
  if (!n) return toast("Missing materials", p.id, "warn");
  dirty.insert(p.id);
  bump("renewed", n);
  xp(p, 2. * n);
  fx("forged", p.x, p.z, J::obj({{"p", p.id}}));
  toast(n == 1 ? last + ": as good as new" : fmt("%d things as good as new", n), p.id, "good");
}
/** more room on the back */
void Sim::bigger(Player& p) {
  if (p.pack >= (int)::D.packs.size()) return toast("No rucksack gets bigger than this", p.id);
  if (!station(p, "workbench")) return toast("You need a workbench", p.id, "warn");
  const PackDef& q = ::D.packs[p.pack];
  if (!has(p, q.cost)) return toast("Missing materials", p.id, "warn");
  pay(p, q.cost);
  p.pack++;
  p.inv.resize(packSlots(p.pack));
  dirty.insert(p.id);
  bump("bag");
  xp(p, 12);
  fx("craft", p.x, p.z, J::obj({{"i", "canvas"}}));
  send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
  toast(fmt("%s: %d more places, %d kg more", q.name.c_str(), q.slots, (int)q.kg), p.id, "good");
}

// ---------------------------------------------------------------- moving things about
bool Sim::container(Player& p, const Str& id, Store& o) {
  if (id == "i") {
    o = {&p.inv, nullptr, nullptr};
    return true;
  }
  if (id == "v") {
    if (!quivered(p)) return false;
    o = {&p.qv, nullptr, nullptr};
    return true;
  }
  if (id.size() < 2) return false;
  const int n = atoi(id.c_str() + 1);
  if (id[0] == 's') {
    Struct* s = st.get(n);
    if (!s || !s->hasInv || !near(p, s->x, s->z, 5)) return false;
    o = {&s->inv, s, nullptr};
    return true;
  }
  if (id[0] == 'e') {
    Mob* m = mob(n);
    if (!m || !m->hasInv || !near(p, m->x, m->z, 5)) return false;
    o = {&m->inv, nullptr, m};
    return true;
  }
  return false;
}
bool Sim::mayHold(Player& p, const Store& c, const Str& i) {
  if (c.inv == &p.qv && !missile(i)) return false;
  if (!c.s || fits(c.s->t, i)) return true;
  {
    const BuildDef& d = *c.s->d;
    toast(d.name + ": " + (d.acceptName.empty() ? Str("it does not belong there") : lower(d.acceptName) + " only") + ". Not for " +
              lower(ITEM(i).name),
          p.id, "warn");
  }
  return false;
}
void Sim::touched(Player& p, const Store& c) {
  if (c.s) {
    if (c.s->t == "backpack" && c.s->empty()) removeStruct(c.s->id);
    else upd(*c.s);
  } else if (c.m) send(J::obj({{"m", "cont"}, {"id", "e" + std::to_string(c.m->id)}, {"inv", invJson(c.m->inv)}}));
  dirty.insert(p.id);
}
/** drag one slot onto another */
void Sim::moveSlot(Player& p, const J& c) {
  Store A, B;
  if (!container(p, c["a"].str(), A) || !container(p, c["b"].str(), B)) return;
  const int i = c["i"].i(), j = c["j"].i();
  if (i < 0 || j < 0 || i >= (int)A.inv->size() || j >= (int)B.inv->size() || (A.inv == B.inv && i == j)) return;
  Stack &s = (*A.inv)[i], &d = (*B.inv)[j];
  if (!s || !mayHold(p, B, s.i) || (d && d.i != s.i && !mayHold(p, A, d.i))) return;
  const int n = (int)clamp(c["n"] ? c["n"].i() : s.n, 1, s.n), big = ITEM(s.i).stack;
  if (!d) {
    if (n == s.n) {
      d = s;
      s.clear();
    } else {
      d = s;
      d.n = n;
      s.n -= n;
    }
  } else if (d.i == s.i && big > 1) {
    const int k = std::min(n, big - d.n);
    d.n += k;
    s.n -= k;
    if (!s.n) s.clear();
  } else if (n == s.n) std::swap(s, d);
  const bool same = A.inv == B.inv;
  touched(p, A);
  if (!same) touched(p, B);
}
void Sim::quick(Player& p, const J& c) {
  Store A, B;
  if (!container(p, c["a"].str(), A) || !container(p, c["b"].str(), B)) return;
  Stack* s = slotAt(*A.inv, c["i"]);
  if (!s || !mayHold(p, B, s->i)) return;
  const int left = B.inv == &p.inv ? pocket(p, *s) : B.inv == &p.qv ? stuff(p.qv, s->i, s->n) : stow(*B.inv, *s);
  if (left) s->n = left;
  else s->clear();
  touched(p, A);
  touched(p, B);
}
void Sim::stash(Player& p, const J& c) {
  Store B;
  if (!container(p, c["b"].str(), B)) return;
  for (int i = HOT; i < (int)p.inv.size(); i++) {
    Stack& s = p.inv[i];
    if (!s || (c["same"] && !countItem(*B.inv, s.i)) || (B.s && !fits(B.s->t, s.i))) continue;
    const int l = stow(*B.inv, s);
    if (l) s.n = l;
    else s.clear();
  }
  touched(p, B);
}
void Sim::lootAll(Player& p, const J& c) {
  Store A;
  if (!container(p, c["a"].str(), A) || A.inv == &p.inv) return;
  for (Stack& s : *A.inv)
    if (s) {
      const int l = pocket(p, s);
      if (l) s.n = l;
      else s.clear();
    }
  touched(p, A);
}
void Sim::dropCmd(Player& p, const J& c) {
  Stack* s = slotAt(c["a"].str() == "v" && quivered(p) ? p.qv : p.inv, c["i"]);
  if (!s) return;
  const int n = (int)clamp(c["n"] ? c["n"].i() : s->n, 1, s->n);
  dropItem(s->i, n, p.x + m::sin(p.r) * 1.3, p.z + m::cos(p.r) * 1.3, s->d, p.id, s->u, &p.y, s->c);
  s->n -= n;
  if (!s->n) s->clear();
  dirty.insert(p.id);
  fx("drop", p.x, p.z);
}
/** eat, drink, wear */
void Sim::item(Player& p, const J& c) {
  Stack* s = slotAt(p.inv, c["i"]);
  if (!s) return;
  const ItemDef& d = ITEM(s->i);
  const Str id = s->i;
  auto one = [&] {
    if (!--s->n) s->clear();
    dirty.insert(p.id);
  };
  if (d.wear >= 0) {
    std::swap(*s, p.eq[d.wear]);
    dirty.insert(p.id);
    send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
    return fx("cloth", p.x, p.z);
  }
  if (d.sips) {
    const bool fire = station(p, "fire");
    if (!s->worn()) s->d = d.sips;
    if (fire && s->d < d.sips) {
      s->d = d.sips;
      dirty.insert(p.id);
      fx("sip", p.x, p.z);
      return toast(d.name + " filled", p.id, "good");
    }
    if (s->d < 1) return toast("Empty. Fill it by a burning fire", p.id, "warn");
    s->d = s->d < 1.5 ? 0 : s->d - 1;
    dirty.insert(p.id);
    p.water = std::min(100., p.water + d.water);
    p.heat = std::max(p.heat, d.heat);
    p.warm = std::min(100., p.warm + 7);
    p.rest = std::min(100., p.rest + d.rest);
    bump("drank");
    return fx("sip", p.x, p.z);
  }
  if (id == "whetstone") {
    Stack* w = nullptr;
    double bk = .999;
    for (Stack& q : p.inv)
      if (q && q.worn() && !broken(q) && ITEM(q.i).stack == 1 && !ITEM(q.i).tool.empty() && !::one(q.i, {"torch", "lantern", "heartlamp"}))
        if (const double u = gear(q).dur; u && q.d / u < bk) {
          bk = q.d / u;
          w = &q;
        }
    if (!w) return toast("Nothing you carry needs it", p.id);
    const double u = gear(*w).dur;
    w->d = std::min(u, w->d + u * .34);
    toast(ITEM(w->i).name + ": sharper", p.id, "good");
    one();
    return fx("grind", p.x, p.z);
  }
  if (d.grease) {
    p.grease = clock + 240;
    one();
    fx("cloth", p.x, p.z);
    return toast("You are greased like a loaf tin. Into the water with you", p.id, "good");
  }
  if (d.balm) {
    p.balm = clock + 260;
    one();
    fx("cloth", p.x, p.z);
    return toast("You smell of resin and moss. Noses will pass you by for a while", p.id, "good");
  }
  if (!d.food && !d.water && !d.hp && !d.rest && !d.heat) return;
  if (d.food && !d.water && !d.hp && !d.rest && p.food > 97) return toast("You are full", p.id);
  double cup = 0, bowl = 0;
  bool pure = false;
  for (const Stack& q : p.inv)
    if (q) {
      const ItemDef& v = ITEM(q.i);
      cup = std::max(cup, v.cup);
      bowl = std::max(bowl, v.bowl);
      pure |= v.pure;
    }
  const bool meal = d.food >= 12 || (d.heat && d.food);
  p.food = std::min(100., p.food + d.food * (1 + fxOf(p, Fx::food) + (meal ? bowl : 0)));
  p.water = std::min(100., p.water + d.water);
  p.hp = std::min(top(p), p.hp + d.hp);
  p.rest = std::min(100., p.rest + d.rest);
  p.heat = std::max(p.heat, d.heat * (1 + (d.water && d.heat ? std::max(cup, d.food ? bowl : 0) : 0)));
  p.kos = std::min(100., p.kos + d.cozy + (d.water && d.heat ? cup * 8 : 0));
  if (d.heat) p.warm = std::min(100., p.warm + 6);
  if (d.heat && d.food && can(p, Flag::feast))
    for (Player* q : online())
      if (!q->dead && dist(q->x, q->z, p.x, p.z) < 8) {
        q->warm = std::min(100., q->warm + 10);
        q->heat = std::max(q->heat, 60.);
        if (q == &p) q->hp = std::min(top(*q), q->hp + 8);
      }
  if (d.risk && !pure && !can(p, Flag::stomach) && R() < d.risk) {
    hurt(p, 9, "raw food", true);
    p.water = std::max(0., p.water - 14);
    toast("Your stomach turns. Cook it next time", p.id, "warn");
    if (p.dead) return;
  }
  one();
  if (id == "hotstone") {
    fx("cloth", p.x, p.z);
    return toast("Warm against your ribs", p.id, "good");
  }
  bump("ate_" + id);
  if (d.water && d.heat) bump("drank");
  fx(d.water && !d.food ? "sip" : "eat", p.x, p.z, J::obj({{"p", p.id}}));
}
void Sim::trade(Player& p, const J& c) {
  const auto& T = c["set"] ? ::D.wares : ::D.trades;
  const int i = c["i"].i(-1);
  if (i < 0 || i >= (int)T.size()) return;
  const Trade& q = T[i];
  bool ok = false;
  const bool far = (bool)c["set"];
  for (auto& [id, m] : mobs)
    if (m->k == (far ? "pedlar" : "sami") && near(p, m->x, m->z, 6)) ok = true;
  if (!ok) return;
  const int ask = iceil(q.ng * (1 + fxOf(p, Fx::trade)) - .01);
  if (countItem(p.inv, q.give) < ask) return toast("You do not have enough", p.id, "warn");
  take(p.inv, q.give, ask);
  if (q.get == "dog") {
    dirty.insert(p.id);
    Mob& m = spawn("dog", p.x + 1.5, p.z + 1);
    m.own = p.id;
    m.n = hashId(p.id);
    m.st = "follow";
    m.keep = true;
    m.fed = t;
    fx("bark", m.x, m.z);
    toast("A husky of your own. E to pet it, F to tell it to stay", p.id, "good");
  } else give(p, q.get, q.nt);
  bump("trades");
  fx("trade", p.x, p.z);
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
  if (s) {
    const double w = (s->d->hasBox && s->d->box[0] ? s->d->box[0] : .4) + .5, c = m::cos(s->r), q = m::sin(s->r);
    const double O[7][2] = {{w, 0}, {-w, 0}, {w, .7}, {-w, .7}, {0, 1.5}, {w, -.7}, {-w, -.7}};
    bool ok = false;
    for (const auto& o : O) {
      const double x = s->x + o[0] * c + o[1] * q, z = s->z - o[0] * q + o[1] * c;
      const Vec2d v = st.collide(x, z, .3, false, s->y);
      if (dist(v.x, v.z, x, z) < .06 && st.sight(s->x, s->z, x, z, s->y) && std::fabs(st.stand(x, z, s->y) - s->y) < .4) {
        p.x = x;
        p.z = z;
        ok = true;
        break;
      }
    }
    if (!ok && p.hasBed) {
      p.x = p.bed.x;
      p.z = p.bed.z;
    }
    p.y = st.stand(p.x, p.z, s->y);
  }
  send(J::obj({{"m", "sleep"}, {"on", 0}, {"x", p.x}, {"z", p.z}, {"y", p.y}}), p.id);
  sleepers();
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
void Sim::pickup(Player& p, int gid) {
  Ground& g = st.items[gid];
  if (weight(p.inv) > cap(p) * 1.5) return toast("You cannot carry more. Build a sled", p.id, "warn");
  const int left = pocket(p, g.stack());
  if (left == g.n) return toast("Your pack is full", p.id, "warn");
  send(J::obj({{"m", "got"}, {"i", g.i}, {"n", g.n - left}}), p.id);
  bump("got_" + g.i, g.n - left);
  dirty.insert(p.id);
  if (left) {
    g.n = left;
    send(J::obj({{"m", "it"}, {"g", g.json()}}));
  } else {
    st.items.erase(gid);
    send(J::obj({{"m", "ix"}, {"id", gid}, {"p", p.id}}));
  }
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
bool uncanny(const Mob& m) {
  return m.k != "troll" && (m.d->rig == "troll" || one(m.k, {"hrimgrim", "eldgrim", "gjenganger", "ghostwolf", "warg", "draugen", "haugbui",
                                                             "helhest", "nattravn", "garm"}));
}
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
void Sim::stepArrows(double dt) {
  auto touches = [&](const Mob& m, double x0, double z0, double x1, double z1) {
    if (segDist(m.x, m.z, x0, z0, x1, z1).d < m.d->r + .28) return true;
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
        if (h < base - .5 || h > top) continue;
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
void Sim::stepPlayer(Player& p, double dt, double g) {
  const bool run = p.f & F_RUN && p.a != "idle";
  const World& W = *world;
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
  double cl = 14.7 + worn(p, &Gear::warm) - (p.eq[BODY] ? 3 : 0);
  cl *= 1 - wet * .55;
  const Str hi = p.inv[p.h] ? p.inv[p.h].i : "";
  double x = cl + heat + p.kos * .045 + fxOf(p, Fx::cold) + (in ? fxOf(p, Fx::room) : 0) + (rune("isaz") ? 4 : 0) + (p.heat > 0 ? 8 : 0) +
             1.6 * afterglow(p) + (run ? 4 : 0) +
             (hi == "torch"       ? 4
              : hi == "heartlamp" ? 18
                                  : 0) +
             (in ? 6 + ins * 16 : 0) + (camp.boon[2] ? 2 : 0) - wet * 13 + (bath ? 24 : 0) + (warmb ? 16 : 0);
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
  const double chill = w.wind * 10 * (1 - sh) * (can(p, Flag::star) ? .5 : 1), felt = air - chill + x;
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
  p.warm = clamp(p.warm + (d > 0 ? std::min(warmb ? 4.6 : 2.4, d * .06) : d * .0165 * D->cold) * g, 0, 100);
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
    p.stam = std::max(0., p.stam - dt * (p.f & F_SKI ? 4.5 : 8.5) * (rune("raidho") ? .8 : 1) * (heavy ? 1.8 : 1));
    xpAcc += dt;
    if (xpAcc > 6) {
      xpAcc = 0;
      xp(p, 1.2);
    }
  } else if (p.puff < clock) p.stam = std::min(ms, p.stam + dt * (p.a == "idle" || seat ? 15 : 9) * (heavy ? .6 : 1));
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
    p.job.t += dt * p.job.sp * (1.05 + fxOf(p, Fx::craft));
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
  p.warm = std::max(0., p.warm - g * 46 / last);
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
                   R0(q->felt),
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
                   q->bath}));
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
    if (m->alt) a.push(r1(m->alt));
    else if (m->k == "dog" || m->k == "cat") {
      a.push(0);
      a.push(m->own);
      if (m->hitch) a.push(m->hitch);
    } else if (m->k == "dogsled") {
      a.push(0);
      a.push(std::to_string(r2(pull(*m))));
    }
    e.push(std::move(a));
  }
  return J::obj({{"t", m::round(t * 1e6) / 1e6},
                 {"v", speed},
                 {"k", force == Sky::None ? J() : J(skyName(force))},
                 {"p", p},
                 {"e", e},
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
