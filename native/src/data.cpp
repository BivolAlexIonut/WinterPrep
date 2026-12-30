#include "data.h"
Data D;
const char* const EQUIP[SLOTS] = {"head", "body", "hands", "feet", "off", "neck", "legs", "under", "cloak", "face"};
const char* const WARDROBE[WORN] = {"head", "body", "hands", "feet", "scarf", "pack", "legs", "cloak", "face"};
int slotOf(const Str& s) {
  for (int i = 0; i < SLOTS; i++)
    if (s == EQUIP[i]) return i;
  return -1;
}
static Cost cost(const J& j) {
  Cost c;
  for (const auto& f : j.fields()) c.emplace_back(f.first, f.second.i());
  return c;
}
static std::vector<Str> strs(const J& j) {
  std::vector<Str> l;
  for (const auto& v : j.items()) l.push_back(v.str());
  return l;
}
static std::vector<Drop> drops(const J& j) {
  std::vector<Drop> l;
  for (const auto& v : j.items()) l.push_back({v.at(0).str(), v.at(1).i(), v.at(2).i(), v.at(3).num(1)});
  return l;
}
static Powers power(const J& fx, const J& flags) {
  Powers p;
#define X(n) p.fx[(int)Fx::n] = fx[#n].num();
  FXS(X)
#undef X
  for (const auto& f : flags.items()) {
#define X(n) \
  if (f.str() == #n) p.flag[(int)Flag::n] = true;
    FLAGS(X)
#undef X
  }
  return p;
}
static Hero hero(const Str& id, const J& j) {
  Hero h;
  h.id = id;
  h.name = j["name"].str();
  h.title = j["title"].str();
  h.story = j["story"].str();
  h.hc = j["hc"].str();
  h.good = strs(j["good"]);
  h.bad = strs(j["bad"]);
  h.p = power(j["fx"], j["flags"]);
  for (const auto& k : j["kit"].items()) h.kit.emplace_back(k.at(0).str(), k.at(1).i());
  h.w = j["w"].num(1);
  h.h = j["h"].num(1);
  h.head = j["head"].num(1);
  const J& l = j["look"];
  h.look = {l["face"].str(),  l["hair"].str(), l["tail"].str(), l["hat"].str(),        l["coat"].str(),
            l["beard"].str(), l["mitt"].str(), l["boot"].str(), l["scarf"].num(1) != 0};
  return h;
}
void loadData(std::string_view text) {
  const J j = J::parse(text);
  D = Data{};
#define N(f) d.f = v[#f].num()
#define S(f) d.f = v[#f].str()
#define B(f) d.f = (bool)v[#f]
  for (const auto& [k, v] : j["items"].fields()) {
    auto& d = D.items.add(k);
    S(name);
    S(icon);
    S(desc);
    S(tool);
    S(look);
    d.wearName = v["wear"].str();
    d.wear = slotOf(d.wearName);
    N(kg);
    d.stack = v["stack"].i(1);
    N(power);
    N(dmg);
    N(dur);
    N(warm);
    N(food);
    N(water);
    N(heat);
    N(rest);
    N(hp);
    N(cozy);
    N(risk);
    N(fuel);
    N(balm);
    N(spd);
    N(reach);
    N(sweep);
    N(troll);
    N(sea);
    N(knock);
    N(draw);
    N(mul);
    N(burn);
    N(guard);
    N(armor);
    N(dry);
    N(sneak);
    N(luck);
    N(might);
    N(swim);
    N(grease);
    N(wind);
    N(quick);
    N(cup);
    N(bowl);
    d.sips = v["sips"].i();
    B(pure);
    N(crit);
    N(chill);
    N(sear);
    N(bleed);
    S(glow);
    S(rune);
    B(hidden);
    d.sock = v["sock"].i(1);
    d.ammo = strs(v["ammo"]);
    N(home);
    N(storm);
    S(cls);
    N(haste);
    N(glide);
    N(climb);
    N(carve);
    N(hop);
    N(push);
    N(scare);
    N(buoy);
    for (const auto& [f, n] : v["fx"].fields()) {
#define X(q) \
  if (f == #q) d.fx.push_back({(int)Fx::q, n.num()});
      FXS(X)
#undef X
    }
  }
  for (const auto& v : j["recipes"].items()) {
    Recipe d;
    S(id);
    S(out);
    S(at);
    S(cat);
    S(needTool);
    S(up);
    S(how);
    S(look);
    S(best);
    S(way);
    S(keep);
    d.n = v["n"].i(1);
    d.in = cost(v["in"]);
    N(t);
    D.recipes.push_back(d);
  }
  for (const auto& [k, v] : j["build"].fields()) {
    auto& d = D.build.add(k);
    S(name);
    S(cat);
    S(desc);
    S(station);
    S(use);
    S(icon);
    S(trim);
    S(acceptName);
    S(as);
    if (d.as.empty()) d.as = k;
    B(oven);
    d.flame[0] = v["flame"].at(0).num();
    d.flame[1] = v["flame"].at(1).num();
    for (const auto& [h, l] : v["dish"].fields()) {
      auto& o = d.dish[h];
      auto p3 = [](const J& q) { return std::array<double, 3>{q.at(0).num(), q.at(1).num(), q.at(2).num()}; };
      if (l.at(0).isNum()) o.push_back(p3(l));
      else
        for (const J& q : l.items()) o.push_back(p3(q));
    }
    if (v.has("flue")) {
      const J& q = v["flue"];
      d.flue = {q.at(0).i(), q.at(1).num(), q.at(2).num(), q.at(3).num(), q.at(4).num()};
    }
    if (v.has("steam")) {
      const J& q = v["steam"];
      d.steam = {q["quick"].num(1), q["most"].num(3), q["hold"].num(1), {q["at"].at(0).num(), q["at"].at(1).num(.9), q["at"].at(2).num()}};
    }
    const Str& kd = v["kind"].str();
    d.kind = kd == "cell"     ? Kind::Cell
             : kd == "edge"   ? Kind::Edge
             : kd == "wall"   ? Kind::Wall
             : kd == "entity" ? Kind::Entity
             : kd == "stair"  ? Kind::Stair
                              : Kind::Free;
    d.cost = cost(v["cost"]);
    d.hp = v["hp"].num(100);
    N(kos);
    N(light);
    N(lie);
    if (v.has("box")) {
      d.hasBox = true;
      d.box[0] = v["box"].at(0).num();
      d.box[1] = v["box"].at(1).num();
    }
    if (v.has("fire")) {
      d.hasFire = true;
      const J& f = v["fire"];
      d.fire = {f["max"].num(), f["heat"].num(), f["r"].num(), f["burn"].num()};
    }
    if (v.has("seat")) {
      d.hasSeat = true;
      const J& q = v["seat"];
      d.seat.h = q["h"].num();
      for (const auto& a : q["at"].items()) d.seat.at.push_back({a.at(0).num(), a.at(1).num()});
      d.seat.lean = (bool)q["lean"];
      d.seat.bath = (bool)q["bath"];
      d.seat.rock = (bool)q["rock"];
      d.seat.sauna = (bool)q["sauna"];
      d.seat.low = (bool)q["low"];
    }
    if (v.has("work")) {
      const J& q = v["work"];
      WorkDef& k = d.work;
      k.in = cost(q["in"]);
      k.any = strs(q["any"]);
      k.count = q["count"].i(1);
      k.out = q["out"].str();
      k.need = q["need"].str();
      k.n = q["n"].i(1);
      k.most = q["most"].i(1);
      k.batch = q["batch"].i();
      k.days = q["days"].num(1);
    }
    if (v.has("herd")) {
      const J& q = v["herd"];
      HerdDef& k = d.herd;
      k.beast = q["beast"].str();
      k.out = q["out"].str();
      k.also = q["also"].str();
      k.most = q["most"].i(1);
      k.feed = strs(q["feed"]);
      k.days = q["days"].num(1);
    }
    if (v["beds"].isNum()) {
      d.beds_ = v["beds"].i();
      d.rate = v["rate"].num(1);
      d.indoor = (bool)v["indoor"];
    }
    d.inv = v["inv"].i();
    d.rack = v["rack"].i();
    for (const auto& b : v["beds"].items()) d.beds.push_back({b.at(0).num(), b.at(1).num(), b.at(2).num()});
    if (v["accept"].isArr()) d.accept = strs(v["accept"]);
    else d.acceptKind = v["accept"].str();
    B(ice);
    B(hidden);
    B(noburn);
    B(paint);
    B(onice);
    B(window);
    B(high);
    B(ceiling);
    B(snowy);
    N(tent);
    N(shell);
    N(ins);
  }
  D.cats = strs(j["cats"]);
  for (const auto& [k, v] : j["crops"].fields())
    D.crops.push_back({k, v["name"].str(), v["seed"].str(), v["out"].str(), v["n"].at(0).num(1), v["n"].at(1).num(1), v["days"].num(1)});
  for (const auto& v : j["kits"].items()) {
    Attire d;
    S(id);
    S(name);
    S(icon);
    S(text);
    d.of = strs(v["of"]);
    d.need = v["need"].i(3);
    d.p = power(v["fx"], v["flags"]);
    D.kits.push_back(d);
  }
  for (const auto& v : j["packs"].items()) {
    PackDef d;
    S(name);
    S(desc);
    S(model);
    N(kg);
    d.slots = v["slots"].i();
    d.cost = cost(v["cost"]);
    D.packs.push_back(d);
  }
  for (const auto& [k, v] : j["nodes"].fields()) {
    auto& d = D.nodes.add(k);
    S(name);
    S(tool);
    S(skill);
    N(hp);
    N(r);
    N(respawn);
    d.logs = v["logs"].i();
    B(tree);
    B(block);
    d.drops = drops(v["drops"]);
    d.models = strs(v["models"]);
  }
  for (const auto& [k, v] : j["mobs"].fields()) {
    auto& d = D.mobs.add(k);
    S(name);
    S(mood);
    S(brain);
    S(rig);
    S(tint);
    d.size = v["size"].num(1);
    B(legend);
    N(hp);
    N(r);
    N(walk);
    N(trot);
    N(run);
    N(dmg);
    N(reach);
    N(sight);
    N(nose);
    N(wind);
    N(cd);
    N(xp);
    B(herd);
    B(raid);
    B(sea);
    B(swims);
    B(water);
    d.drops = drops(v["drops"]);
  }
  for (const auto& [k, v] : j["lore"].fields()) {
    Beast d;
    d.k = k;
    S(grp);
    S(la);
    S(life);
    S(food);
    S(signs);
    S(you);
    S(fact);
    D.beasts.push_back(d);
  }
  D.trollRage = j["troll"]["rage"].num(9);
  for (const auto& [k, v] : j["loot"].fields()) D.loot[k] = drops(v);
  for (const auto& v : j["trades"].items())
    D.trades.push_back({v["give"].at(0).str(), v["get"].at(0).str(), v["give"].at(1).i(), v["get"].at(1).i()});
  for (const auto& v : j["wares"].items())
    D.wares.push_back({v["give"].at(0).str(), v["get"].at(0).str(), v["give"].at(1).i(), v["get"].at(1).i()});
  for (const auto& v : j["crew"].items()) {
    CrewDef d;
    S(id);
    S(name);
    S(job);
    S(look);
    S(at);
    S(lost);
    S(work);
    d.need = cost(v["need"]);
    d.lines = strs(v["lines"]);
    d.make = drops(v["make"]);
    D.crew.push_back(d);
  }
  for (const auto& v : j["errands"].items()) {
    ErrandDef d;
    S(kind);
    S(i);
    S(say);
    d.n = v["n"].i(1);
    d.xp = v["x"].num();
    d.give = cost(v["give"]);
    D.errands.push_back(d);
  }
  for (const auto& v : j["runes"].items()) D.runes.push_back({v["id"].str(), v["glyph"].str(), v["name"].str(), v["fx"].str()});
  for (const auto& v : j["pages"].items()) D.pages.push_back({v["title"].str(), v["text"].str()});
  for (const auto& v : j["goals"].items()) D.goals.push_back({v["id"].str(), v["title"].str(), v["hint"].str()});
  D.colors = strs(j["colors"]);
  for (const auto& [k, v] : j["upg"].fields()) {
    auto& d = D.upg.add(k);
    S(name);
    S(desc);
    S(slot);
    S(need);
    S(model);
    S(kind);
    d.fits = strs(v["for"]);
    d.cost = cost(v["cost"]);
    N(ins);
    N(kos);
    N(inv);
    N(glide);
    d.hp = v["hp"].num(1);
    d.burn = v["burn"].num(1);
    d.heat = v["heat"].num(1);
    d.r = v["r"].num(1);
    d.max = v["max"].num(1);
    d.speed = v["speed"].num(1);
    d.calm = v["calm"].num(1);
    d.hasHeat = v.has("heat");
  }
  for (const auto& [k, v] : j["mods"].fields()) {
    auto& d = D.mods.add(k);
    S(name);
    S(desc);
    S(slot);
    S(at);
    S(up);
    d.on = strs(v["on"]);
    d.cost = cost(v["cost"]);
    N(dmg);
    N(power);
    N(dur);
    N(stam);
    N(spd);
    N(troll);
    N(draw);
    N(reach);
    N(bleed);
    N(guard);
    N(warm);
    N(dry);
    N(carry);
    N(armor);
    N(sneak);
    N(knock);
    N(wind);
    N(glide);
    N(climb);
    N(carve);
    N(hop);
    N(push);
    N(scare);
    N(buoy);
    S(need);
    S(glow);
    S(rune);
    N(crit);
    N(leech);
    N(chill);
    N(sear);
    N(loot);
    N(mend);
    N(haste);
    N(learn);
    N(regen);
    N(dawn);
    d.want = v["need"].isStr() ? 0 : v["need"].num();
    if (!v["need"].isStr()) d.need.clear();
    d.sock = v["sock"].i();
  }
  for (const auto& [k, v] : j["strokes"].fields())
    for (const auto& q : v.items()) {
      std::vector<float> l;
      for (const auto& n : q.items()) l.push_back((float)n.num());
      D.strokes[k].push_back(l);
    }
  for (const auto& [k, v] : j["bosses"].fields()) {
    auto& d = D.bosses.add(k);
    d.id = k;
    S(title);
    S(when);
    S(place);
    S(where);
    S(lore);
    S(prep);
    S(rune);
    N(from);
    B(side);
    B(wreck);
    B(storm);
    d.offer = cost(v["offer"]);
    d.how = strs(v["how"]);
    d.gives = strs(v["gives"]);
    for (const auto& q : v["phases"].items()) d.phases.push_back(q.num());
    const J& l = v["look"];
    d.npc = l["npc"].str();
    d.hold = l["hold"].str();
    d.body = l["body"].str();
    d.glow = l["glow"].str();
    d.scale = l["scale"].num(1);
    for (const auto& q : l["trim"].items())
      d.trim.push_back({q.at(0).str(), q.at(1).str(), q.at(2).num(), q.at(3).num(), q.at(4).num(), q.at(5).num(), q.at(6).num(),
                        q.at(7).num(), q.at(8).num(1)});
    for (const auto& q : v["moves"].items()) {
      BossMove m;
      const J& v = q;
      {
        auto& d = m;
        S(k);
        S(i);
        S(an);
        S(zone);
        N(dmg);
        d.w = v["w"].num(1);
        d.t = v["t"].num(.6);
        d.r = v["r"].num(2);
        d.v = v["v"].num(8);
        d.len = v["len"].num(10);
        N(near);
        d.far = v["far"].num(99);
        N(cd);
        N(spread);
        d.arc = v["arc"].num(1);
        N(d);
        d.gap = v["gap"].num(.3);
        N(turn);
        d.life = v["life"].num(1.7);
        d.n = v["n"].i(1);
        d.m = v["m"].i(1);
        d.p = v["p"].i();
        d.cap = v["cap"].i(9);
        B(lunge);
        B(lead);
        B(away);
        B(hunt);
        B(wave);
        B(rear);
      }
      d.moves.push_back(m);
    }
  }
  auto named = [](const J& a) {
    std::vector<Named> l;
    for (const auto& v : a.items()) l.push_back({v.at(0).str(), v.at(1).str()});
    return l;
  };
  D.paints = named(j["paints"]);
  D.dyes = named(j["dyes"]);
  D.hairs = named(j["hairs"]);
  D.patterns = strs(j["patterns"]);
  for (const auto& v : j["habitats"].items())
    D.habitats.push_back({v.at(0).str(), v.at(1).i(), v.at(2).i(), v.at(3).num(), v.at(4).str(), v.at(5).num(), v.at(6).str()});
  for (const auto& [k, v] : j["heroes"].fields()) D.heroes.add(k) = hero(k, v);
  D.plain = hero("", j["plain"]);
  for (const auto& [k, v] : j["branches"].fields()) {
    auto& d = D.branches.add(k);
    S(name);
    S(about);
  }
  for (const auto& [k, v] : j["perks"].fields()) {
    auto& d = D.perks.add(k);
    S(b);
    S(name);
    S(text);
    S(i);
    d.max = v["max"].i(1);
    d.cost = v["cost"].i(1);
    d.x = v["at"].at(0).num();
    d.y = v["at"].at(1).num();
    d.to = strs(v["to"]);
    d.p = power(v["fx"], v.has("flag") ? J::arr({v["flag"]}) : J::arr());
  }
#undef N
#undef S
#undef B
}
const Hero& heroOf(const Str& id) {
  const Hero* h = D.heroes.get(id);
  return h ? *h : D.plain;
}
int pointsAt(double xp) { return ifloor((-70 + std::sqrt(4900 + 36 * std::max(0., xp))) / 18 + 1e-9); }
int spent(const Perks& k, const Str& b) {
  int n = 0;
  for (const auto& [i, r] : k) {
    const Perk* p = D.perks.get(i);
    if (p && (b.empty() || p->b == b)) n += r * p->cost;
  }
  return n;
}
Str canLearn(const Perks& k, double xp, const Str& id) {
  const Perk* p = D.perks.get(id);
  if (!p) return "Unknown";
  auto i = k.find(id);
  if (i != k.end() && i->second >= p->max) return "Mastered";
  bool way = p->to.empty() || i != k.end();
  auto got = [&](const Str& q) {
    auto j = k.find(q);
    return j != k.end() && j->second > 0;
  };
  for (const Str& q : p->to) way |= got(q);
  if (!way)
    for (const auto& [q, d] : D.perks.list)
      if (has(d.to, id) && got(q)) way = true;
  if (!way) return "No thread leads here yet";
  const int left = pointsAt(xp) - spent(k);
  return left >= p->cost ? "" : p->cost > 1 ? fmt("Takes %d points", p->cost) : Str("No points to spend");
}
Powers powers(const Str& ch, const Perks& k) {
  Powers r = heroOf(ch).p;
  for (const auto& [i, n] : k) {
    const Perk* p = D.perks.get(i);
    if (!p || !n) continue;
    for (int f = 0; f < (int)Fx::COUNT; f++) r.fx[f] += p->p.fx[f] * n;
    for (int f = 0; f < (int)Flag::COUNT; f++) r.flag[f] |= p->p.flag[f];
  }
  return r;
}
int wornOf(const Attire& k, const Stack* eq) {
  int n = 0;
  for (int i = 0; i < SLOTS; i++)
    if (eq[i] && has(k.of, eq[i].i)) n++;
  return n;
}
void dressed(Powers& p, const Stack* eq) {
  for (int i = 0; i < SLOTS; i++)
    if (eq[i] && !broken(eq[i]))
      for (const auto& [f, v] : ITEM(eq[i].i).fx) p.fx[f] += v;
  for (const Attire& k : D.kits)
    if (wornOf(k, eq) >= k.need)
      for (int f = 0; f < (int)Fx::COUNT; f++) p.fx[f] += k.p.fx[f];
}
const Stack* skisOf(const Inv& v, int held) {
  const Stack* b = nullptr;
  double bs = -9;
  for (int i = 0; i < (int)v.size(); i++) {
    if (!v[i] || ITEM(v[i].i).cls != "skis") continue;
    if (i == held) return &v[i];
    const Gear g = gear(v[i]);
    const double s = g.glide * 3 + g.hop * .2 + g.climb * .3 + g.carve * .1 + .01 * v[i].u.size();
    if (s > bs) {
      bs = s;
      b = &v[i];
    }
  }
  return b;
}
Cost cut(const Cost& c, double k) {
  if (k <= 0) return c;
  Cost r = c;
  for (auto& q : r) q.second = std::max(1, (int)m::round(q.second * (1 - std::min(.6, k)) - .01));
  return r;
}
Dye cleanDye(const J& v) {
  auto n = [](const J& a, size_t mx) {
    const int i = a.i();
    return i >= 0 && i < (int)mx ? i : 0;
  };
  if (!v.isArr()) return {};
  return {n(v.at(0), D.dyes.size()), n(v.at(1), D.dyes.size()), n(v.at(2), D.patterns.size())};
}

J Stack::json() const {
  if (!n) return {};
  J j = J::obj({{"i", i}, {"n", n}});
  if (d >= 0) j.set("d", d);
  if (!u.empty()) j.set("u", J::list(u));
  if (c.any()) j.set("c", c.json());
  return j;
}
Stack Stack::from(const J& j) {
  Stack s;
  if (!j.isObj() || !D.items.has(j["i"].str())) return s;
  s.i = j["i"].str();
  s.n = j["n"].i(1);
  s.d = j["d"].num(-1);
  for (const auto& v : j["u"].items()) {
    const Str u = v.str() == "runed" ? Str("r_thurisaz") : v.str();
    if (D.mods.has(u)) s.u.push_back(u);
  }
  s.c = cleanDye(j["c"]);
  return s;
}
J invJson(const Inv& v) {
  J j = J::arr();
  for (const auto& s : v) j.push(s.json());
  return j;
}
Inv invFrom(const J& j) {
  Inv v;
  for (const auto& s : j.items()) v.push_back(Stack::from(s));
  return v;
}
Gear gear(const Stack& s) {
  Gear g;
  if (!s.n) return g;
  const ItemDef* p = D.items.get(s.i);
  if (!p) return g;
  const ItemDef& d = *p;
  auto z = [](double v, double e) { return v ? v : e; };
  g.def = p;
  g.swim = d.swim;
  g.dmg = d.dmg;
  g.power = d.power;
  g.dur = d.dur;
  g.reach = d.reach;
  g.spd = z(d.spd, d.tool == "pick" ? .6 : .48);
  g.troll = z(d.troll, 1);
  g.draw = z(d.draw, .8);
  g.guard = d.guard;
  g.warm = d.warm;
  g.dry = d.dry;
  g.wind = d.wind;
  g.haste = d.haste;
  g.glide = d.glide;
  g.climb = d.climb;
  g.carve = d.carve;
  g.hop = d.hop;
  g.push = d.push;
  g.scare = d.scare;
  g.buoy = d.buoy;
  g.armor = d.armor;
  g.sneak = d.sneak;
  g.knock = d.knock;
  g.crit = d.crit;
  g.chill = d.chill;
  g.sear = d.sear;
  g.bleed = d.bleed;
  for (const auto& u : s.u) {
    const Mod* q = D.mods.get(u);
    if (!q) continue;
    auto x = [](double& a, double b) {
      if (b) a *= b;
    };
    x(g.dmg, q->dmg);
    x(g.power, q->power);
    x(g.dur, q->dur);
    x(g.stam, q->stam);
    x(g.spd, q->spd);
    x(g.troll, q->troll);
    x(g.draw, q->draw);
    g.reach += q->reach;
    g.bleed += q->bleed;
    g.guard += q->guard;
    g.warm += q->warm;
    g.dry += q->dry;
    g.wind += q->wind;
    g.glide += q->glide;
    g.climb += q->climb;
    g.carve += q->carve;
    g.hop += q->hop;
    g.push += q->push;
    g.scare += q->scare;
    g.buoy += q->buoy;
    g.carry += q->carry;
    g.armor += q->armor;
    g.sneak += q->sneak;
    g.knock += q->knock;
    g.crit += q->crit;
    g.leech += q->leech;
    g.chill += q->chill;
    g.sear += q->sear;
    g.loot += q->loot;
    g.mend += q->mend;
    g.haste += q->haste;
    g.learn += q->learn;
    g.regen += q->regen;
    g.want += q->want;
    x(g.dawn, q->dawn);
  }
  if (g.dur) g.dur = m::round(g.dur);
  if (broken(s)) {
    g.dmg *= .3;
    g.power *= .3;
    g.guard = g.crit = g.leech = g.chill = g.sear = g.bleed = 0;
  }
  return g;
}
bool wears(const Stack& s) {
  if (!s.n || s.i == "torch") return false;
  const ItemDef& d = ITEM(s.i);
  return d.dur > 0 && d.stack == 1 && (!d.tool.empty() || d.wear >= 0);
}
bool broken(const Stack& s) { return s.d >= 0 && s.d <= 0 && wears(s); }
bool keeps(const Stack& s) {
  if (!wears(s)) return false;
  if (!s.u.empty()) return true;
  for (const Recipe& r : D.recipes)
    if (r.out == s.i) return !r.at.empty();
  return true;
}
Cost renewCost(const Stack& s) {
  Cost c;
  const double top = gear(s).dur;
  if (!top || !wears(s)) return c;
  const double k = clamp(1 - std::max(0., s.worn() ? s.d : top) / top, .1, 1);
  static const std::set<Str> COMMON{"stick", "plank", "stone", "iron", "steel",    "nails",  "hide",   "leather", "rope",
                                    "fiber", "bark",  "cloth", "bone", "stariron", "copper", "bronze", "silver",  "flint"};
  for (const Recipe& r : D.recipes)
    if (r.out == s.i) {
      for (const auto& [i, n] : r.in)
        if (COMMON.count(i)) c.push_back({i, std::max(1, (int)m::round(n * k * .5))});
      break;
    }
  if (c.empty()) {
    const Str t = classOf(s.i);
    if (t == "bow" || t == "rod") c = {{"stick", 2}, {"rope", 1}};
    else c = {{top >= 700 ? "steel" : "iron", 1}};
  }
  return c;
}
int sockets(const Stack& s) {
  if (!s.n) return 0;
  const ItemDef& d = ITEM(s.i);
  if (d.stack != 1 || (d.tool.empty() && d.wear < 0) || d.wear == NECK || s.i == "torch") return 0;
  int n = d.sock;
  for (const Str& u : s.u) n += D.mods[u].sock;
  return std::min(4, n);
}
int runesIn(const Stack& s) {
  int n = 0;
  for (const Str& u : s.u) n += D.mods[u].slot == "rune";
  return n;
}
Str tag(const Stack& s) {
  if (!s.n) return "";
  Str t = s.i;
  for (const Str& u : s.u) t += (&u == &s.u[0] ? ":" : ",") + u;
  return t;
}
Stack untag(const Str& t) {
  Stack s;
  const size_t c = t.find(':');
  s.i = t.substr(0, c);
  s.n = s.i.empty() ? 0 : 1;
  if (c != Str::npos)
    for (size_t b = c + 1; b <= t.size();) {
      size_t e = t.find(',', b);
      if (e == Str::npos) e = t.size();
      if (e > b) s.u.push_back(t.substr(b, e - b));
      b = e + 1;
    }
  return s;
}
Str classOf(const Str& i) {
  const ItemDef& d = ITEM(i);
  return !d.cls.empty() ? d.cls : !d.tool.empty() ? d.tool : d.wearName;
}
bool missile(const Str& i) {
  static std::set<Str> l;
  if (l.empty())
    for (const auto& [k, d] : D.items.list)
      if (d.tool == "bow" || d.tool == "crossbow")
        for (const Str& a : d.ammo)
          if (a != "stone" && a != "flare") l.insert(a);
  return l.count(i) > 0;
}
Str loadWith(const ItemDef& d, const Str& want, const std::function<int(const Str&)>& have) {
  if (!want.empty() && has(d.ammo, want) && have(want) > 0) return want;
  for (const Str& i : d.ammo)
    if (have(i) > 0) return i;
  return "";
}
std::vector<Str> modsFor(const Stack& s) {
  std::vector<Str> l;
  if (!s.n || ITEM(s.i).stack != 1 || s.i == "heartlamp") return l;
  const Str c = classOf(s.i);
  for (const auto& [k, q] : D.mods.list)
    if (has(q.on, c)) l.push_back(k);
  return l;
}
