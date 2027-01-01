#include <chrono>
/** Plays the rules without a window: is everything reachable, do needs last as long as they should, does a save come back
 *  the same, do the crew find their beds, and does nothing break under thousands of random orders.
 *  rules_test game.json [seeds] [steps] */
#include "sim.h"
#include "trace.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int bad = 0, good = 0;
static void ok(bool c, const Str& what) {
  if (c) good++;
  else {
    bad++;
    std::printf("  FAILED: %s\n", what.c_str());
  }
}
struct Den {
  std::unique_ptr<Sim> s;
  Player* p;
};
/** an open place near a point */
static Vec2d seg(Sim& s, Vec2d a) {
  for (int i = 0; i < 400; i++) {
    const double q = i * 2.4, r = std::sqrt(i) * 3, x = a.x + m::sin(q) * r, z = a.z + m::cos(q) * r;
    if (s.world->forest(x, z) < .25 && s.world->height(x, z) > 1 && s.world->slope(x, z) < .3) {
      const Vec2d c = s.st.collide(x, z, 2);
      if (dist(c.x, c.z, x, z) < .05) return {x, z};
    }
  }
  return a;
}
static Den den(int seed, const char* diff = "normal") {
  Den d;
  simSalt = 77 + seed;
  d.s = std::make_unique<Sim>(seed, diff);
  d.p = &d.s->join("a", "Ann", 0, 0, "astrid");
  d.s->drain();
  return d;
}
static void run(Sim& s, double sec) {
  for (double t = 0; t < sec; t += .1) s.step(.1);
  s.drain();
}
static void well(Player& p) {
  p.hp = 100;
  p.food = p.water = p.rest = p.warm = 95;
}
/** a heated room of four by three tiles with a door and `beds` beds, the player inside */
static bool house(Sim& s, Player& me, int beds, Vec2d* at = nullptr) {
  int cx = 0, cz = 0;
  bool k = false;
  for (int r = 0; r < 90 && !k; r++)
    for (int i = -r; i <= r && !k; i++)
      for (int j = -r; j <= r && !k; j++) {
        if (std::max(std::abs(i), std::abs(j)) != r) continue;
        cx = cellOf(me.x) + i;
        cz = cellOf(me.z) + j;
        k = true;
        s.st.structsNear(cx * 2 + 4, cz * 2 + 3, 8, [&](const Struct&) { k = false; });
        for (int a = -2; a < 6 && k; a++)
          for (int b = -2; b < 5 && k; b++) {
            const double x = (cx + a) * 2 + 1, z = (cz + b) * 2 + 1;
            k = s.world->height(x, z) > .5 && std::fabs(s.world->height(x, z) - s.world->height(cx * 2 + 1, cz * 2 + 1)) < .5;
            if (k && a >= 0 && a < 4 && b >= 0 && b < 3) k = s.st.place("floor", x, z, 0).ok;
          }
      }
  if (!k) return false;
  s.world->near(cx * 2 + 4, cz * 2 + 3, 9, [&](const Node& n) { s.st.nodes[n.id].gone = 1e6; });
  auto put = [&](const char* t, double x, double z, double r = 0) -> Struct* {
    const Placed p = s.st.place(t, cx * 2 + x, cz * 2 + z, r, 0);
    if (!p.ok) {
      std::printf("  house: %s: %s\n", t, p.why.c_str());
      return nullptr;
    }
    Struct q;
    if (BUILD(t).inv) {
      q.hasInv = true;
      q.inv.resize(BUILD(t).inv);
    }
    const Bed b{0, 0, p.y};
    for (int id : p.rm) s.st.remove(id);
    return s.addStruct(t, p.x, p.z, p.r, q, false, &b, 0);
  };
  for (int a = 0; a < 4; a++)
    for (int b = 0; b < 3; b++) put("floor", a * 2 + 1, b * 2 + 1);
  for (int a = 0; a < 4; a++) {
    put(a == 1 ? "wall_door" : "wall", a * 2 + 1, .05);
    put("wall", a * 2 + 1, 5.95);
  }
  for (int b = 0; b < 3; b++) {
    put("wall", .05, b * 2 + 1);
    put("wall", 7.95, b * 2 + 1);
  }
  for (int a = 0; a < 4; a++)
    for (int b = 0; b < 3; b++) put("roof", a * 2 + 1, b * 2 + 1);
  if (Struct* h = put("hearth", 1, 5.2, 4)) {
    h->lit = true;
    h->fuel = 9000;
  }
  static const double B[3][2] = {{7.2, 1.3}, {5.6, 1.3}, {7.2, 4.4}};
  for (int i = 0; i < beds; i++) put("bed", B[i][0], B[i][1], 0);
  if (Struct* c = put("chest", 3.4, 5.4, 4)) addItem(c->inv, "cmeat", 12);
  put("choppingblock", -2, 3);
  put("workbench", 5, 5.2, 4);
  me.x = cx * 2 + 3;
  me.z = cz * 2 + 2.4;
  me.y = s.st.ground(me.x, me.z);
  if (at) *at = {me.x, me.z};
  return true;
}
static void content() {
  std::printf("content\n");
  std::set<Str> have{"stick", "stone", "torch", "bark"};
  for (const auto& [k, n] : D.nodes.list)
    for (const Drop& d : n.drops) have.insert(d.i);
  have.insert({"log", "fish", "dmeat", "dfish", "stariron", "meat", "bone", "blubber"});
  for (const auto& [k, m] : D.mobs.list)
    for (const Drop& d : m.drops) have.insert(d.i);
  for (const auto& [k, b] : D.bosses.list)
    if (!b.rune.empty()) have.insert("rune_" + b.rune);
  for (const auto& [k, l] : D.loot)
    for (const Drop& d : l) {
      have.insert(d.i);
      ok(D.items.has(d.i), "loot " + k + " has no item " + d.i);
    }
  for (const CrewDef& c : D.crew)
    for (const Drop& d : c.make) have.insert(d.i);
  for (bool more = true; more;) {
    more = false;
    for (const Recipe& r : D.recipes) {
      bool all = !have.count(r.out);
      for (const auto& [i, n] : r.in) all &= have.count(i) > 0;
      if (all) {
        have.insert(r.out);
        if (!r.best.empty()) have.insert(r.best);
        if (!r.how.empty()) have.insert("burnt");
        more = true;
      }
    }
    for (const Crop& c : D.crops)
      if (have.count(c.seed) && have.insert(c.out).second) more = true;
    for (const auto& [k, b] : D.build.list) {
      auto could = [&](const Cost& c) {
        for (const auto& [i, n] : c)
          if (!have.count(i)) return false;
        return true;
      };
      if (!could(b.cost)) continue;
      if (b.work.days > 0) {
        bool any = b.work.any.empty();
        for (const Str& i : b.work.any) any |= have.count(i) > 0;
        if (any && could(b.work.in) && have.insert(b.work.out).second) more = true;
      }
      if (b.herd.most && have.count(b.herd.beast) && have.insert(b.herd.out).second) more = true;
      if (k == "well") have.insert("coldwater");
    }
    for (const auto* T : {&D.trades, &D.wares})
      for (const Trade& t : *T)
        if (have.count(t.give) && have.insert(t.get).second) more = true;
  }
  for (const auto& [k, b] : D.build.list) {
    if (!b.accept.empty() || !b.acceptKind.empty()) ok(!b.acceptName.empty(), "nobody is told what goes into: " + k);
    for (const Str& i : b.accept) ok(D.items.has(i), "room for nothing: " + k + " " + i);
  }
  for (const auto& [k, d] : D.items.list)
    if (!d.hidden) ok(have.count(k), "nobody can ever have: " + k);
  for (const Recipe& r : D.recipes) {
    ok(D.items.has(r.out), "recipe for nothing: " + r.id);
    for (const auto& [i, n] : r.in) ok(D.items.has(i) && n > 0, "recipe " + r.id + " asks for " + i);
  }
  for (const auto& [k, b] : D.build.list)
    for (const auto& [i, n] : b.cost) ok(have.count(i), "building " + k + " asks for " + i);
  for (const auto& [k, p] : D.perks.list) {
    for (const Str& o : p.to) ok(D.perks.has(o), "thread from " + k + " to nowhere");
    std::set<Str> way{k};
    for (bool more = true; more;) {
      more = false;
      for (const Str& q : std::set<Str>(way))
        for (const Str& o : D.perks[q].to)
          if (way.insert(o).second) more = true;
    }
    bool root = false;
    for (const Str& q : way) root |= D.perks[q].to.empty();
    ok(root, "skill hangs loose: " + k);
  }
  for (const ErrandDef& e : D.errands) {
    ok(e.kind == "go" || e.kind == "hunt" ? true : D.items.has(e.i), "errand for " + e.i);
    for (const auto& [i, n] : e.give) ok(D.items.has(i), "errand gives " + i);
  }
  ok(pointsAt(xpFor(7)) == 7 && pointsAt(xpFor(7) - .01) == 6, "skill points round wrongly");
  std::printf("  %zu items, %zu recipes, %zu buildings, %zu skills. Points at 500 / 2000 / 6000 xp: %d %d %d\n", D.items.size(),
              D.recipes.size(), D.build.size(), D.perks.size(), pointsAt(500), pointsAt(2000), pointsAt(6000));
  Perks k;
  ok(canLearn(k, 1e6, "blow") != "" && canLearn(k, 1e6, "swing") == "", "the web opens at its edge");
  k["swing"] = 1;
  ok(canLearn(k, 1e6, "timber") == "", "a thread from swing does not lead to timber");
  k["edge"] = 1;
  k["arm"] = 1;
  ok(canLearn(k, 1e6, "soft") == "", "the web has no way across to hunting");
}
static void needs() {
  std::printf("needs, on a day of 24 minutes\n");
  for (double day : {960., 1440., 2160.}) {
    Den d = den(7);
    d.s->day = day;
    Vec2d at;
    if (!house(*d.s, *d.p, 1, &at)) {
      ok(false, "no room for a house");
      return;
    }
    well(*d.p);
    double low = 0, none = 0;
    for (double t = 0; t < 6000 && !none; t += .1) {
      d.p->warm = 95;
      d.p->water = 95;
      d.p->rest = 95;
      d.p->hp = 100;
      d.s->step(.1);
      if (!low && d.p->food < 28) low = t;
      if (d.p->food <= 0) none = t;
    }
    d.s->drain();
    std::printf("  day of %.0f min: food low after %.1f h, gone after %.1f h of the game\n", day / 60, low / day * 24, none / day * 24);
    ok(none / day > .8 && none / day < 2.6, "a full meal should last one to two days");
  }
  Den d = den(7);
  Player& p = *d.p;
  well(p);
  p.xp = 0;
  const double h0 = d.s->t;
  for (int i = 0; i < 600; i++) d.s->step(.1);
  std::printf("  one minute of play moves the clock %.1f minutes\n", (d.s->t - h0) * 1440);
  ok(std::fabs((d.s->t - h0) * 1440 - 60) < 1, "the clock should move a minute a second");
}
/** what the panel by the clock says: the air with its wind outside, a room indoors, never sixty degrees */
static void feels() {
  std::printf("how it feels\n");
  auto at = [&](double t, Sky k, int fires, bool home) {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = t;
    s.force = k;
    Vec2d in;
    if (home && !house(s, p, 1, &in)) {
      ok(false, "no room for a house");
      return std::pair{0., 0.};
    }
    if (home) {
      if (!fires)
        for (auto& [id, q] : s.st.structs)
          if (q->t == "hearth") q->lit = false;
      p.x = in.x;
      p.z = in.z;
      p.y = s.st.stand(in.x, in.z, s.world->height(in.x, in.z) + .8);
    }
    for (int i = 0; i < fires; i++) {
      Struct f;
      f.lit = f.ever = true;
      f.fuel = 900;
      const Bed b{0, 0, p.y};
      s.addStruct(home ? "stove" : "campfire", p.x + (i % 2 ? -1.3 : 1.3), p.z + i * .3, 0, f, true, &b, 0);
    }
    for (int i = 0; i < 120; i++) {
      well(p);
      p.wet = 0;
      p.warm = 60;
      s.step(.1);
    }
    p.warm = 60;
    for (int i = 0; i < 100; i++) s.step(.1); /* before the troll is at the wall */
    s.drain();
    return std::pair{p.show, (p.warm - 60) * 6};
  };
  struct {
    const char* n;
    double t;
    Sky k;
    int f;
    bool h;
    double lo, hi;
  } L[] = {{"day 2, noon", 2.45, Sky::Clear, 0, false, -18, -5},
           {"day 5, night", 5.95, Sky::Clear, 0, false, -37, -12},
           {"day 12, noon", 12.45, Sky::Clear, 0, false, -36, -12},
           {"day 12, night", 12.95, Sky::Clear, 0, false, -46, -18},
           {"day 12, storm", 12.45, Sky::Blizzard, 0, false, -52, -22},
           {"day 5, noon by a campfire", 5.45, Sky::Clear, 1, false, -10, 22},
           {"day 5, night, house without fire", 5.95, Sky::Clear, 0, true, -28, 4},
           {"day 5, night, house, one fire", 5.95, Sky::Clear, 1, true, 14, 25},
           {"day 5, night, house, three fires", 5.95, Sky::Clear, 3, true, 16, 26}};
  for (const auto& q : L) {
    const auto [f, w] = at(q.t, q.k, q.f, q.h);
    std::printf("  %-36s %4.0f degrees, warmth %+.1f a minute\n", q.n, f, w);
    ok(f >= q.lo && f <= q.hi, Str(q.n) + fmt(" feels like %.0f", f));
  }
}
/** what clothes are worth against real cold: they buy time, they do not make a summer of it */
static void cold() {
  std::printf("clothes against cold\n");
  using Set = std::vector<std::pair<int, Str>>;
  const Set home{{BODY, "sweater"}, {HEAD, "woolhat"}},
      hide{{BODY, "hidecoat"}, {HEAD, "furhat"}, {HANDS, "furmitts"}, {FEET, "hideboots"}},
      polar{{BODY, "polarcoat"}, {HEAD, "polarhat"}, {HANDS, "furmitts"}, {FEET, "sealboots"}};
  auto run = [&](const Set& w, double t, Sky k, bool wet, const char* a, double secs) {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = t;
    s.force = k;
    s.mobs.clear();
    for (const auto& [e, i] : w) {
      p.eq[e] = {};
      p.eq[e].i = i;
      p.eq[e].n = 1;
    }
    p.warm = 80;
    p.wet = wet ? 100 : 0;
    double low = 80;
    for (int i = 0; i < secs * 10; i++) {
      p.food = p.water = p.stam = 100;
      p.rest = 90;
      p.hp = 100;
      p.kos = 40;
      p.a = a;
      s.mobs.clear();
      s.step(.1);
      low = std::min(low, p.warm);
    }
    return std::pair{p.warm, low};
  };
  struct {
    const char* n;
    const Set* w;
    double t;
    Sky k;
    bool wet;
    const char* a;
    double secs, lo, hi;
  } L[] = {{"sweater, day 2 noon, walking", &home, 2.45, Sky::Clear, false, "walk", 240, 45, 95},
           {"sweater, day 12 night, standing", &home, 12.95, Sky::Clear, false, "idle", 240, 0, 25},
           {"hides, day 5 night, walking", &hide, 5.95, Sky::Clear, false, "walk", 240, 40, 85},
           {"hides, day 12 night, standing", &hide, 12.95, Sky::Clear, false, "idle", 240, 15, 62},
           {"polar furs, day 12 night, walking", &polar, 12.95, Sky::Clear, false, "walk", 240, 45, 90},
           {"polar furs, day 12 storm, standing", &polar, 12.45, Sky::Blizzard, false, "idle", 240, 20, 70},
           {"polar furs, soaked, day 12 night", &polar, 12.95, Sky::Clear, true, "walk", 120, 0, 40}};
  for (const auto& q : L) {
    const auto [e, low] = run(*q.w, q.t, q.k, q.wet, q.a, q.secs);
    std::printf("  %-38s 80 -> %3.0f in %.0f s\n", q.n, e, q.secs);
    ok(e >= q.lo && e <= q.hi, Str(q.n) + fmt(" ends at %.0f", e));
  }
}
/** a husky speaks when something hunts, once, and not at a moose having its breakfast */
static void husky() {
  std::printf("a husky at night\n");
  auto night = [&](const char* k, const char* st, double secs) {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = 9.95;
    s.force = Sky::Clear;
    s.mobs.clear();
    Mob& g = s.spawn("dog", p.x + 1, p.z);
    g.own = p.id;
    g.st = "follow";
    const int beast = k ? s.spawn(k, p.x + 17, p.z).id : 0;
    int said = 0, barks = 0;
    s.drain();
    for (int i = 0; i < secs * 10; i++) {
      well(p);
      for (auto& [id, m] : s.mobs)
        if (id == beast) {
          m->st = st;
          m->tm = 9;
          m->x = p.x + 17;
          m->z = p.z;
          if (Str(st) == "chase") m->tgt = p.id;
        } else if (m->k != "dog") m->st = "dead"; /* nobody else tonight */
      s.wild.dog(g, .1);
      for (const J& m : s.drain()) {
        const J& q = m["m"].isNull() ? m.at(0) : m;
        if (starts(q["x"].str(), "Your husky growls")) said++;
        if (q["k"].str() == "bark") barks++;
      }
    }
    std::printf("  %-22s %d warnings, %d barks in %.0f s\n", k ? (Str(k) + ", " + st).c_str() : "nobody", said, barks, secs);
    return std::pair{said, barks};
  };
  ok(night(nullptr, "", 60).second == 0, "it barks at nothing");
  ok(night("moose", "idle", 60).second == 0, "it barks at a moose that eats");
  ok(night("lemming", "idle", 60).second == 0, "it barks at a lemming");
  const auto w = night("wolf", "chase", 60);
  ok(w.first == 1 && w.second >= 1 && w.second <= 2, "it does not warn of a wolf, or does not stop");
}
/** how long one step of the rules takes at worst, in a valley somebody has lived in for a while */
static void pace() {
  std::printf("pace\n");
  Den d = den(7);
  Sim& s = *d.s;
  Player& p = *d.p;
  Vec2d in;
  house(s, p, 2, &in);
  for (int i = 0; i < 4; i++) {
    GrowSpec g;
    g.plan = i % 2 ? "sun" : "room";
    const Growth G = grow(s.st, g, in.x + (i < 2 ? 8 : -8), in.z + (i % 2 ? 5 : -5), p.y);
    if (!G.ok) continue;
    for (const GrowPiece& q : G.add) {
      const Bed at{0, 0, q.p.y};
      s.addStruct(q.t, q.p.x, q.p.z, q.p.r, {}, true, &at, q.p.l);
    }
  }
  auto ms = [] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
  std::vector<double> l;
  double snap = 0;
  s.t = 13;
  for (int i = 0; i < 9000; i++) {
    well(p);
    p.x = in.x + std::sin(i * .004) * 60;
    p.z = in.z + std::cos(i * .003) * 60;
    const double a = ms();
    s.step(.1);
    const double b = ms();
    if (i % 3 == 0) {
      const Str x = s.snapshot().dump();
      s.drain();
    }
    snap += ms() - b;
    l.push_back(b - a);
  }
  std::vector<double> o = l;
  std::sort(o.begin(), o.end());
  double sum = 0;
  for (double v : l) sum += v;
  const double a = ms();
  const Str j = s.save().dump();
  const double b = ms();
  const Sim back(J::parse(j));
  const double c = ms();
  std::printf("  a step %.3f ms on average, one in a hundred over %.2f, the worst %.2f; news %.3f ms\n", sum / l.size(),
              o[o.size() * 99 / 100], o.back(), snap / l.size());
  std::printf("  a save of %.0f kB written in %.1f ms, read in %.1f ms\n", j.size() / 1e3, b - a, c - b);
  std::vector<std::pair<double, int>> w;
  for (int i = 0; i < (int)l.size(); i++) w.push_back({-l[i], i});
  std::sort(w.begin(), w.end());
  std::printf("  slowest steps:");
  for (int i = 0; i < 8; i++) std::printf(" %d (%.2f)", w[i].second, -w[i].first);
  std::printf("\n");
  ok(sum / l.size() < 2, "the rules are slow");
}
/** layers of clothes, kits that belong together, skis and sleds that have been worked on, walls that become doors */
static void outfit() {
  std::printf("clothes, skis and sleds\n");
  Den d = den(7);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.mobs.clear();
  auto stock = [&](const Cost& c) {
    for (const auto& [i, n] : c)
      for (int left = n; left > 0; left -= ITEM(i).stack) {
        Stack q;
        q.i = i;
        q.n = std::min(left, ITEM(i).stack);
        p.inv.push_back(q);
      }
  };
  auto wear = [&](const Str& i) {
    Stack q;
    q.i = i;
    q.n = 1;
    p.inv[0] = q;
    s.cmd("a", J::obj({{"c", "item"}, {"i", 0}}));
    p.inv[0].clear();
  };
  for (const Attire& a : D.kits) {
    for (Stack& q : p.eq) q.clear();
    s.refit(p);
    const Powers was = s.powers(p);
    int n = 0;
    std::set<int> used;
    for (const Str& i : a.of) {
      if (!used.insert(ITEM(i).wear).second) continue;
      wear(i);
      ok(p.eq[ITEM(i).wear].i == i, i + " cannot be worn");
      n++;
    }
    ok(n >= a.need, a.name + " can never be whole");
    const Powers now = s.powers(p);
    double gain = 0;
    for (int f = 0; f < (int)Fx::COUNT; f++) gain += std::fabs(now.fx[f] - was.fx[f]);
    ok(gain > .1, a.name + " does nothing");
    const Sim b(s.save());
    for (const auto& [id, q] : b.players)
      for (int e = 0; e < SLOTS; e++) ok(q->eq[e].i == p.eq[e].i, "a save loses clothes");
  }
  // every improvement that says it fits skis changes something, and the need is respected
  Struct bench;
  s.addStruct("workbench", p.x + 1.5, p.z, 0, bench);
  Struct* fo = s.addStruct("forge", p.x - 1.6, p.z, 0, bench);
  fo->up.push_back("anvil");
  s.addStruct("loom", p.x, p.z + 1.7, 0, bench);
  p.inv.assign(1, {});
  p.inv[0].i = "skis";
  p.inv[0].n = 1;
  int fitted = 0;
  for (const auto& [id, m] : D.mods.list) {
    if (!has(m.on, Str("skis")) || m.slot == "rune" || m.slot == "hole") continue;
    p.inv.resize(1);
    stock(m.cost);
    const Gear a = gear(p.inv[0]);
    s.cmd("a", J::obj({{"c", "mod"}, {"i", 0}, {"u", id}}));
    ok(has(p.inv[0].u, id), id + " will not go on the skis");
    const Gear b = gear(p.inv[0]);
    ok(a.glide != b.glide || a.climb != b.climb || a.carve != b.carve || a.hop != b.hop || a.push != b.push || a.scare != b.scare ||
           a.buoy != b.buoy,
       id + " changes nothing");
    fitted++;
  }
  std::printf("  %d improvements for skis, glide +%.0f%%, jumps %.0f\n", fitted, gear(p.inv[0]).glide * 100, gear(p.inv[0]).hop);
  ok(gear(p.inv[0]).glide > .15 && gear(p.inv[0]).hop > 1, "the best skis are not better");
  // a jump on skis past a wolf cuts it
  s.refit(p);
  Mob& w = s.spawn("wolf", p.x + .9, p.z);
  const double hp = w.hp;
  Sim::Report r{p.x, p.z, p.y, p.r, "ski", 0, F_SKI};
  s.state("a", r);
  r.f = F_SKI | F_DODGE;
  s.state("a", r);
  ok(w.hp < hp, "steel edges do not cut");
  s.mobs.clear();
  // sleds
  for (const char* k : {"sled", "dogsled"}) {
    Mob& m = s.spawn(k, p.x + 1, p.z + 1);
    m.hasInv = m.keep = true;
    m.inv.resize(Str(k) == "sled" ? 20 : 40);
    const size_t before = m.inv.size();
    for (int round = 0; round < 3; round++)
      for (const auto& [id, u] : D.upg.list) {
        if (!has(u.fits, Str(k)) || has(m.up, id)) continue;
        if (!u.need.empty() && !has(m.up, u.need)) continue;
        bool past = false;
        for (const Str& o : m.up)
          if (D.upg[o].slot == u.slot && D.upg[o].need == id) past = true;
        if (past) continue;
        p.inv.assign(1, {});
        stock(u.cost);
        s.cmd("a", J::obj({{"c", "upgrade"}, {"id", -m.id}, {"u", id}}));
        ok(has(m.up, id), id + Str(" will not go on a ") + k);
      }
    std::printf("  %s: %d places, %d improvements\n", k, (int)m.inv.size(), (int)m.up.size());
    ok(m.inv.size() >= before + 28, "a sled does not get larger");
    m.inv.back().i = "log";
    m.inv.back().n = 1;
    const Sim b(s.save());
    bool kept = false;
    for (const auto& [i, q] : b.mobs)
      if (q->k == k && q->up == m.up && q->inv.size() == m.inv.size()) kept = true;
    ok(kept, "a save loses what was done to a sled");
  }
  // walls and floors that become something else, one after another
  s.mobs.clear();
  Vec2d in;
  if (house(s, p, 1, &in)) {
    p.x = in.x;
    p.z = in.z;
    p.y = s.st.ground(in.x, in.z);
    int turned = 0;
    for (int round = 0; round < 6; round++) {
      std::vector<int> l;
      for (const auto& [id, q] : s.st.structs)
        if (!recast(q->t).empty() && dist(q->x, q->z, p.x, p.z) < 8) l.push_back(id);
      for (int id : l) {
        const Struct* q = s.st.get(id);
        if (!q) continue;
        const auto to = recast(q->t);
        const Str t = to[(id + round) % to.size()];
        if (t == q->t) continue;
        const double x = q->x, z = q->z;
        const int lv = q->l;
        p.inv.assign(1, {});
        stock(BUILD(t).cost);
        const size_t n = s.st.structs.size();
        s.cmd("a", J::obj({{"c", "recast"}, {"id", id}, {"to", t}}));
        bool is = false;
        s.st.structsNear(x, z, .2, [&](const Struct& e) { is |= e.t == t && e.l == lv; });
        turned += is;
        ok(s.st.structs.size() <= n, "a wall became two");
      }
    }
    std::printf("  %d pieces turned into something else\n", turned);
    ok(turned > 40, "walls will not change");
  }
}
/** rooms, storeys, towers and verandas added to a house that stands: nothing hangs in the air, and what should be closed is closed */
/** what is hewn loose in deep snow, on slopes and ledges too, lies where one can take it, and one E takes all of a kind */
static void hewing() {
  std::printf("hewing in deep snow\n");
  int rocks = 0, lumps = 0, steep = 0;
  for (int seed : {7, 11, 42}) {
    Den d = den(seed);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.mobs.clear();
    s.st.snow.deep = s.st.snow.fallen = .85;
    int n0 = 0;
    for (const Node& n : s.world->nodes) {
      if (n.d->tool != "pick" || n0++ % 9 || s.st.gone(n.id)) continue;
      // stand where a player could stand
      bool ok_ = false;
      for (int i = 0; i < 24 && !ok_; i++) {
        const double a = i * .262, x = n.x + m::sin(a) * (n.d->r * n.s + .7), z = n.z + m::cos(a) * (n.d->r * n.s + .7);
        const Vec2d q = s.st.collide(x, z, .3, false, s.st.ground(x, z));
        if (dist(q.x, q.z, x, z) > .05 || s.world->open(x, z) || std::fabs(s.st.ground(x, z) - n.y) > 1.2) continue;
        p.x = x;
        p.z = z;
        p.y = s.st.ground(x, z);
        ok_ = true;
      }
      if (!ok_) continue;
      well(p);
      p.inv.assign(40, {});
      p.inv[0].i = "ironpick";
      p.inv[0].n = 1;
      p.h = 0;
      s.st.items.clear();
      p.sleep = 0;
      p.pack = (int)D.packs.size();
      for (int i = 0; i < 90 && !s.st.gone(n.id); i++) {
        p.stam = 100;
        p.cd = 0;
        s.cmd(p.id, J::obj({{"c", "swing"}, {"a", m::atan2(n.x - p.x, n.z - p.z)}, {"id", n.id}}));
        s.clock += .7;
      }
      if (!s.st.gone(n.id)) continue;
      rocks++;
      if (s.world->slope(n.x, n.z) > .5) steep++;
      for (const auto& [id, g] : s.st.items) {
        lumps++;
        const double h = s.st.ground(g.x, g.z);
        ok(dist(g.x, g.z, n.x, n.z) < 1.3, "something flew away from the rock");
        ok(std::fabs(h - p.y) < 2.3, fmt("%s fell %.1f m down", g.i.c_str(), p.y - h).c_str());
        ok(!s.world->open(g.x, g.z), "something fell into open water");
      }
      for (int tries = 0; tries < 12 && !s.st.items.empty(); tries++) {
        for (Stack& q : p.inv)
          if (q && q.i != "ironpick") q = {};
        const int id = s.st.items.begin()->first;
        const Str kind = s.st.items.begin()->second.i;
        const Ground g = s.st.items.begin()->second;
        if (dist(g.x, g.z, p.x, p.z) > 2.5) { // a step nearer
          const Pos q = s.st.move(p.x, p.z, (g.x - p.x) * .5, (g.z - p.z) * .5, .3, false, p.y);
          p.x = q.x;
          p.z = q.z;
          p.y = q.y;
        }
        s.cmd(p.id, J::obj({{"c", "use"}, {"k", "item"}, {"id", id}}));
      }
      ok(s.st.items.empty(), fmt("%d things cannot be taken at a %s", (int)s.st.items.size(), n.d->name.c_str()).c_str());
    }
  }
  std::printf("  %d rocks, %d of them on slopes, %d lumps\n", rocks, steep, lumps);
}
/** birds fly in, come down on land that is theirs, and do so in the dark time too; and everything that lives here is met in the end */
static void meetings() {
  std::printf("meeting animals\n");
  std::map<Str, int> met;
  for (double day : {2.3, 9.4}) {
    int flocks = 0, landed = 0, birds = 0;
    double most = 0;
    for (int seed : {7, 21, 42}) {
      Den d = den(seed);
      Sim& s = *d.s;
      Player& p = *d.p;
      s.t = day;
      s.force = Sky::Cloudy;
      const Vec2d home{p.x, p.z};
      std::map<int, int> known;
      for (int i = 0; i < 9000; i++) {
        well(p);
        p.dead = 0;
        if (i % 1500 == 0)
          for (int k = 0; k < 60; k++) { // another part of the valley every few minutes
            const double x = home.x + (s.R() - .5) * 260, z = home.z + (s.R() - .5) * 260;
            if (std::fabs(x) > 320 || std::fabs(z) > 320 || s.world->height(x, z) < .8 || s.world->slope(x, z) > .5) continue;
            p.x = x;
            p.z = z;
            p.y = s.st.stand(x, z, 99);
            break;
          }
        s.t = day + std::fmod(i * .1 / DAY, .2);
        s.step(.1);
        if (i % 50 == 0) s.drain();
        int now_ = 0;
        for (const auto& [id, m] : s.mobs) {
          if (m->keep || m->d->brain.empty()) continue;
          if (dist(m->x, m->z, p.x, p.z) < 30) met[m->k]++;
          if (m->d->brain != "bird") continue;
          now_++;
          int& was = known[id];
          if (!was) {
            was = m->inbound ? 1 : 3;
            birds++;
            if (m->inbound == 1) flocks++;
          } else if (was == 1 && m->st == "idle") {
            was = 2;
            landed++;
            ok(m->alt == 0, "a bird stands in the air");
            ok(s.world->open(m->x, m->z) ? m->d->feet() > 1 : true, "a land bird came down in open water");
            const Vec2d q = s.st.collide(m->x, m->z, m->d->r, true, s.st.ground(m->x, m->z));
            ok(dist(q.x, q.z, m->x, m->z) < .2, "a bird came down inside something");
          }
        }
        most = std::max(most, (double)now_);
      }
    }
    std::printf("  day %.1f: %d birds came to settle, %d did; at most %.0f about\n", day + 1, flocks, landed, most);
    ok(flocks > 6, fmt("only %d birds in three quarters of an hour", flocks).c_str());
    ok(landed > flocks * .75, "birds stay in the air");
    ok(most < 22, fmt("%.0f birds at once", most).c_str());
  }
  std::printf("  met %d kinds\n", (int)met.size());
  ok(met.size() >= 18, fmt("only %d kinds of animal met", (int)met.size()).c_str());
}
/** every bird that comes comes down, looks for food, goes up when one comes near, settles again, and is never gone in plain sight; and
 *  it can be shot on the wing, and falls where one can pick it up */
static void fowl() {
  std::printf("birds\n");
  for (int mode = 0; mode < 3; mode++) { // standing still, walking about, hunting
    int came = 0, landed = 0, gone = 0, pecks = 0, again = 0, shots = 0, hits = 0;
    double longest = 0;
    for (int seed : {7, 21, 42}) {
      Den d = den(seed);
      Sim& s = *d.s;
      Player& p = *d.p;
      s.force = Sky::Clear;
      struct T {
        double air = 0, far = 0, stuck = 0;
        bool come = false, landed = false, up = false, dead = false;
      };
      std::map<int, T> l;
      Rng R(seed);
      double a = 0, next = 0;
      if (mode == 2) {
        p.inv[0].i = "longbow";
        p.inv[0].n = 1;
        p.h = 0;
      }
      for (int i = 0; i < 7000; i++) {
        s.t = 2.3 + std::fmod(i * .1 / DAY, .25);
        well(p);
        p.dead = p.sunk = 0;
        p.stam = 100;
        p.f = 0;
        p.a = mode == 1 ? "walk" : "idle";
        if (mode == 1) {
          if (i % 60 == 0) a = R() * 6.28;
          if (i % 200 < 120) {
            const Pos q = s.st.move(p.x, p.z, m::sin(a) * .3, m::cos(a) * .3, .3, false, p.y);
            p.x = q.x;
            p.z = q.z;
            p.y = q.y;
          }
        } else if (mode == 2) {
          p.inv[1].i = "arrow";
          p.inv[1].n = 20;
          if (s.clock > next)
            for (const auto& [id, m] : s.mobs)
              if (m->d->brain == "bird" && m->st != "dead" && m->alt > 1.5 && dist(m->x, m->z, p.x, p.z) < 20) {
                next = s.clock + 1.5;
                shots++;
                s.cmd(p.id, J::obj({{"c", "shoot"}, {"a", m::atan2(m->x - p.x, m->z - p.z)}, {"pow", 1}, {"id", id}}));
                break;
              }
        }
        s.step(.1);
        if (i % 50 == 0) s.drain();
        for (const auto& [id, m] : s.mobs) {
          if (m->d->brain != "bird") continue;
          const bool fresh = !l.count(id);
          T& q = l[id];
          if (fresh) {
            q.come = m->st == "fly" && m->inbound == 1;
            came += q.come;
          }
          q.far = dist(m->x, m->z, p.x, p.z);
          if (m->st == "dead") {
            hits += !q.dead;
            q.dead = true;
          } else if (m->alt > .05) {
            q.air += .1;
            if (m->inbound == 1) longest = std::max(longest, q.air);
            if (q.landed) q.up = true;
          } else {
            q.air = 0;
            if (q.come && !q.landed) landed++;
            if (q.up) again++;
            q.landed = true;
            q.up = false;
            pecks += m->an == "eat";
            q.stuck = m->st == "fly" ? q.stuck + .1 : 0;
            if (q.stuck > 1 && q.stuck < 1.1) ok(false, "a bird flies on the ground");
          }
        }
        for (auto j = l.begin(); j != l.end();)
          if (!s.mobs.count(j->first)) {
            gone += !j->second.dead && j->second.far < 44;
            j = l.erase(j);
          } else ++j;
      }
      if (mode == 2)
        for (const auto& [id, g] : s.st.items)
          if (g.i == "bird") ok(!s.world->open(g.x, g.z) || s.st.floorAt(g.x, g.z), "a shot bird fell into open water");
    }
    std::printf(
        "  %s: %d came, %d came down, %d times up and down again, longest in the air %.0f s, %d gone in plain sight; %d arrows, %d birds\n",
        mode == 0   ? "standing"
        : mode == 1 ? "walking"
                    : "hunting",
        came, landed, again, longest, gone, shots, hits);
    ok(came > 8, "no birds");
    ok(mode == 2 || landed >= came - 6, fmt("only %d of %d birds came down", landed, came).c_str());
    ok(longest < 45, fmt("a bird hangs in the air for %.0f s", longest).c_str());
    ok(gone == 0, fmt("%d birds vanished in plain sight", gone).c_str());
    if (mode < 2) ok(pecks > 300, "birds do not look for food");
    if (mode == 1) ok(again > 5, "a bird that was frightened never settles again");
    if (mode == 2) ok(shots > 8 && hits > shots * .5, fmt("%d arrows, %d birds", shots, hits).c_str());
  }
}
/** a gate in a fence: six sticks, shut it stops you and the goat, open it lets you through; and names on chests */
static void gates() {
  std::printf("gates and names\n");
  Den d = den(7);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.mobs.clear();
  const BuildDef& b = D.build["fencegate"];
  ok(b.cost.size() == 1 && b.cost[0].first == "stick" && b.cost[0].second == 6, "a fence gate is made of six sticks");
  ok(isDoor("fencegate") && isLow("fencegate"), "a fence gate opens, and one can look over it");
  const Vec2d in = seg(s, {p.x, p.z});
  p.x = in.x;
  p.z = in.z;
  p.y = s.world->height(p.x, p.z);
  p.inv.assign(24, {});
  p.inv[0].i = "stick";
  p.inv[0].n = 10;
  const Placed at = s.st.place("fencegate", p.x, p.z + 1, 0);
  ok(at.ok, "no place for a gate: " + at.why);
  s.cmd(p.id, J::obj({{"c", "build"}, {"b", "fencegate"}, {"x", p.x}, {"z", p.z + 1}, {"r", 0}}));
  for (int i = 0; i < 80; i++) s.step(.1);
  Struct* g = nullptr;
  for (auto& [id, q] : s.st.structs)
    if (q->t == "fencegate") g = q.get();
  ok(g != nullptr, "the gate was not built");
  if (!g) return;
  ok(countItem(p.inv, "stick") == 4, fmt("the gate cost %d sticks", 10 - countItem(p.inv, "stick")).c_str());
  auto through = [&] { // straight through the middle, a step at a time
    const double a = yawOf(*g), nx = m::sin(a), nz = m::cos(a);
    double x = g->x - nx * 1.2, z = g->z - nz * 1.2;
    for (int i = 0; i < 60; i++) {
      const Vec2d v = s.st.collide(x + nx * .05, z + nz * .05, .3, false, g->y);
      x = v.x;
      z = v.z;
    }
    return (x - g->x) * nx + (z - g->z) * nz > .8;
  };
  ok(!through(), "a shut gate stops nobody");
  p.x = g->x + 1;
  p.z = g->z + 1;
  s.cmd(p.id, J::obj({{"c", "use"}, {"k", "struct"}, {"id", g->id}}));
  ok(g->open && through(), "an open gate lets nobody through");
  s.cmd(p.id, J::obj({{"c", "use"}, {"k", "struct"}, {"id", g->id}}));
  ok(!g->open && !through(), "the gate does not shut again");
  // names
  const Bed w{0, 0, p.y};
  for (const char* t : {"chest", "storecrate", "bigcrate", "seachest"}) {
    Struct e;
    e.hasInv = true;
    e.inv.resize(D.build[t].inv);
    Struct* c = s.addStruct(t, p.x + 1.5, p.z, 0, e, true, &w, 0);
    s.cmd(p.id, J::obj({{"c", "name"}, {"id", c->id}, {"x", "  Mat pentru <iarnă> "}}));
    ok(c->name == "Mat pentru iarnă" && titleOf(*c) == c->name, Str(t) + " is called " + c->name);
    s.cmd(p.id, J::obj({{"c", "name"}, {"id", c->id}, {"x", "ååååååååååååååååååååååååååååå"}}));
    ok(c->name.size() == 40, "a long name is cut in the middle of a letter");
    const J j = c->json();
    ok(j["name"].str() == c->name || j["s"]["name"].str() == c->name, "the name is not kept in the save");
    s.cmd(p.id, J::obj({{"c", "name"}, {"id", c->id}, {"x", ""}}));
    ok(titleOf(*c) == D.build[t].name, "without a name it is what it is");
    s.takeAway(c->id);
  }
  s.cmd(p.id, J::obj({{"c", "name"}, {"id", g->id}, {"x", "Porten"}}));
  ok(g->name.empty(), "a gate got a name");
}
/** a skier in a friend's camp, seen over a line that hiccups: even, close to the truth, and never lost for good */
static void line() {
  std::printf("friends on skis\n");
  for (double jitter : {.0, .03, .08})
    for (double speed : {3.5, 10., 16.}) {
      Rng R(3);
      Trace p;
      Clock c;
      double told = -1, x = 0, z = 0, r = 0, was = 0, sum = 0, sq = 0, late = 0;
      int n = 0;
      const double theirs = 1234.5; // their clock runs from another beginning
      struct Msg {
        double at, x, t;
      };
      std::vector<Msg> toCamp, toMe;
      double lastA = 0, lastB = 0;
      for (int k = 0; k < 400; k++) { // twenty times a second they say where they are; the line keeps the order
        const double t = k * .05;
        lastA = std::max(lastA, t + .02 + R() * jitter);
        toCamp.push_back({lastA, t * speed, t + theirs});
      }
      for (int k = 1; k < 200; k++) { // ten times a second the camp passes on the newest
        const double t = k * .1;
        const Msg* m = nullptr;
        for (const Msg& q : toCamp)
          if (q.at <= t) m = &q;
        lastB = std::max(lastB, t + .02 + R() * jitter);
        if (m) toMe.push_back({lastB, m->x, m->t});
      }
      size_t i = 0;
      for (int f = 0; f < 18 * 60; f++) {
        const double now = f / 60.;
        for (; i < toMe.size() && toMe[i].at <= now; i++)
          if (toMe[i].t != told) {
            told = toMe[i].t;
            p.push(c.here(now, told), toMe[i].x, 0, 0);
          }
        p.sample(now - .15, x, z, r);
        if (now > 3) {
          const double v = (x - was) * 60;
          sum += v;
          sq += v * v;
          n++;
          late = std::max(late, std::fabs(now * speed - x) / speed);
        }
        was = x;
      }
      const double m = sum / n, dev = std::sqrt(std::max(0., sq / n - m * m)) / m;
      ok(dev < (jitter > .05 ? .45 : .12),
         fmt("at %.1f m/s with %.0f ms of hiccups they jerk by %.0f%%", speed, jitter * 1000, dev * 100).c_str());
      ok(late < .45, fmt("they are seen %.2f s late", late).c_str());
      std::printf("  %4.1f m/s, %2.0f ms: uneven by %.1f%%, at most %.2f s behind\n", speed, jitter * 1000, dev * 100, late);
    }
  // the line is dead for three seconds, and the skier goes on
  Den d = den(7);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.mobs.clear();
  const double x0 = p.x, z0 = p.z;
  for (int i = 0; i < 10; i++) {
    s.step(.1);
    s.state(p.id, {x0, z0, p.y, 0, "ski", 0, F_SKI, i * .1});
  }
  for (int i = 0; i < 30; i++) s.step(.1);
  s.state(p.id, {x0 + 30, z0, p.y, 0, "ski", 0, F_SKI, 4});
  ok(dist(p.x, p.z, x0 + 30, z0) < 1, "after a gap in the line a skier stays lost for ever");
  s.step(.1);
  s.state(p.id, {x0 + 90, z0, p.y, 0, "ski", 0, F_SKI, 4.1});
  ok(dist(p.x, p.z, x0 + 30, z0) < 1, "a leap of sixty metres is believed");
}
/** up from every bed, wherever it stands and however full the room is: on this side of the walls, with room to walk */
static void beds() {
  std::printf("getting up\n");
  Rng R(9);
  int nights = 0, tight = 0;
  for (int seed : {7, 42}) {
    Den d = den(seed);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.mobs.clear();
    Vec2d in;
    if (!house(s, p, 0, &in)) continue;
    std::vector<int> made;
    for (int round = 0; round < 80; round++) {
      for (int id : made) s.takeAway(id);
      made.clear();
      static const char* const BEDS[] = {"bed", "doublebed", "bunkbed", "bedroll"};
      static const char* const STUFF[] = {"chest", "wardrobe", "table", "cupboard", "barrel", "storecrate", "bookshelf", "bigcrate"};
      const double y = s.st.stand(in.x, in.z, 99);
      auto put = [&](const char* t, double q) -> Struct* {
        for (int k = 0; k < 30; k++) {
          const double x = in.x + (R() - .5) * 7, z = in.z + (R() - .5) * 5, r = q >= 0 ? q : (int)(R() * 4) * PI / 2;
          if (!s.st.roomAt(x, z, y) || s.st.roomAt(x, z, y) != s.st.roomAt(in.x, in.z, y)) continue;
          bool clash = false;
          for (int id : made)
            if (const Struct* o = s.st.get(id)) clash |= dist(o->x, o->z, x, z) < .85;
          if (clash) continue;
          const Bed at{0, 0, y};
          Struct* o = s.addStruct(t, x, z, r, {}, true, &at, 0);
          made.push_back(o->id);
          return o;
        }
        return nullptr;
      };
      Struct* b = put(BEDS[(int)(R() * 4)], -1);
      if (!b) continue;
      const int n = (int)(R() * 9);
      for (int i = 0; i < n; i++) put(STUFF[(int)(R() * 8)], -1);
      // somewhere beside the bed where one can really come from
      const Vec2d from = s.st.freeSpot(b->x + (R() - .5), b->z + (R() - .5), y);
      if (!s.st.roomy(from.x, from.z, y) || s.st.roomAt(from.x, from.z, y) != s.st.roomAt(in.x, in.z, y)) continue;
      p.x = from.x;
      p.z = from.z;
      p.y = s.st.stand(p.x, p.z, y);
      p.warm = 80;
      const Room* room = s.st.roomAt(p.x, p.z, p.y);
      s.cmd(p.id, J::obj({{"c", "use"}, {"k", "struct"}, {"id", b->id}}));
      if (!p.sleep) continue;
      nights++;
      const int how = round % 4;
      if (how == 1 || how == 3) { // somebody builds where they came from
        const Bed at{0, 0, y};
        made.push_back(s.addStruct("barrel", p.bed.x, p.bed.z, 0, {}, true, &at, 0)->id);
        tight++;
      }
      if (how < 2) s.cmd(p.id, J::obj({{"c", "wake"}}));
      else { // or the line goes while they sleep, and they come back
        const Str id = p.id;
        s.leave(id);
        s.join(id, "Back", 0, 0, "");
      }
      const Vec2d v = s.st.collide(p.x, p.z, .3, false, p.y);
      ok(dist(v.x, v.z, p.x, p.z) < .07, "up from bed and into something");
      ok(s.st.roomAt(p.x, p.z, p.y) == room, "up from bed on the wrong side of a wall");
      ok(std::fabs(p.y - y) < .5, "up from bed on another floor");
      ok(s.st.reach(p.x, p.z, p.y, 28) >= std::min(28, how == 1 || how == 3 ? 6 : 28), "up from bed with nowhere to go");
    }
  }
  std::printf("  %d nights, %d with the way blocked\n", nights, tight);
}
/** roofs over any plan at all: no hole, no step where two wings meet, smoke that comes out above it */
static void roofs() {
  std::printf("roofs that meet\n");
  Rng R(17);
  Den d = den(7);
  Sim& s = *d.s;
  int spans = 0, plans = 0;
  for (int round = 0; round < 260; round++) {
    std::set<std::pair<int, int>> on;
    const int n = 1 + (int)(R() * 4);
    for (int k = 0; k < n; k++) { // rectangles thrown on top of each other, sometimes with a corner bitten off
      const int x0 = (int)(R() * 7), z0 = (int)(R() * 7), w = 1 + (int)(R() * 5), h = 1 + (int)(R() * 5);
      for (int x = x0; x < x0 + w; x++)
        for (int z = z0; z < z0 + h; z++)
          if (R() > .03) on.insert({x, z});
    }
    WorldState& st = s.st;
    std::vector<int> made;
    const Bed at{0, 0, 60};
    for (const auto& [x, z] : on) made.push_back(s.addStruct("roof", x * 2 + 1, z * 2 + 1, 0, {}, false, &at, 0)->id);
    const auto all = roofForms(st);
    size_t tiles = 0;
    for (const RoofForm& f : all) {
      if (std::fabs(f.y - 60) > .01) continue;
      plans++;
      spans += (int)f.spans.size();
      tiles += f.tiles.size();
      bool low = false, high = false, bare = false, torn = false;
      for (const RoofForm::Tile& t : f.tiles) {
        bare |= t.in.empty();
        for (double u = .05; u < 2; u += .19)
          for (double v = .05; v < 2; v += .19) {
            const double h = f.h(t, t.x * 2 + u, t.z * 2 + v);
            low |= h < PITCH * .049;
            high |= h > PITCH * 12;
            // steep steps only where a gable stands: along the line between two tiles, never inside one
            const double h2 = f.h(t, t.x * 2 + std::min(1.999, u + .01), t.z * 2 + v),
                         h3 = f.h(t, t.x * 2 + u, t.z * 2 + std::min(1.999, v + .01));
            torn |= std::fabs(h2 - h) > PITCH * .011 || std::fabs(h3 - h) > PITCH * .011;
          }
      }
      ok(!bare && !low, "a tile without a roof over it");
      ok(!high, "a roof as high as a church");
      ok(!torn, "a roof with a step in the middle of a tile");
    }
    ok(tiles == on.size(), "every tile belongs to one roof");
    for (int id : made) st.remove(id);
  }
  std::printf("  %d roofs, %d ridges\n", plans, spans);
  // smoke
  Den e = den(9);
  Vec2d in;
  if (!house(*e.s, *e.p, 1, &in)) return ok(false, "no house to light a fire in");
  for (const auto& [k, b] : D.build.list) {
    if (!b.flue.kind) continue;
    Struct* q = e.s->addStruct(k, in.x, in.z, 0, {}, false, nullptr, 0);
    const auto all = roofForms(e.s->st);
    const Flue f = flueOf(e.s->st, all, *q);
    ok(f.kind && f.roof > -1e8, (k + " has no way out for its smoke indoors").c_str());
    ok(f.y1 > f.roof + .5 && f.y0 < f.y1, (k + " smokes under the roof").c_str());
    e.s->st.remove(q->id);
    Struct* o = e.s->addStruct(k, in.x + 40, in.z, 0, {}, false, nullptr, 0);
    const Flue g = flueOf(e.s->st, all, *o);
    ok(b.flue.kind == Flue::Hood ? !g.kind : g.kind != Flue::None && g.y1 > g.y0, (k + " under the open sky").c_str());
    e.s->st.remove(o->id);
  }
}
static void growing() {
  std::printf("houses that grow\n");
  std::map<Str, int> tried, did;
  std::map<Str, std::map<Str, int>> why;
  Rng R(5);
  for (int seed : {7, 9, 42, 11}) {
    for (int round = 0; round < 10; round++) {
      Den d = den(seed);
      Sim& s = *d.s;
      Player& p = *d.p;
      s.mobs.clear();
      Vec2d in;
      if (!house(s, p, 1, &in)) continue;
      bool draughty = false;
      for (int step = 0; step < 7; step++) {
        GrowSpec g;
        const GrowPlan& P = GROWS[step == 0 ? 0 : (int)(R() * GROWS.size())];
        g.plan = P.id;
        g.w = P.sized && R() < .5 ? 1 + (int)(R() * 4) : P.w;
        g.d = P.deep && R() < .4 ? 1 + (int)(R() * 3) : P.d;
        g.light = (int)(R() * 4);
        g.way = R() < .4 ? "wall_door" : R() < .8 ? "wall_arch" : "none";
        g.whole = R() < .6;
        g.out = R() < .4;
        g.floor = R() < .3 ? "floor_plank" : "floor";
        p.x = in.x + (R() - .5) * 5;
        p.z = in.z + (R() - .5) * 5;
        p.y = s.st.ground(p.x, p.z);
        const double x = in.x + (R() - .5) * 12, z = in.z + (R() - .5) * 12;
        const Growth G = grow(s.st, g, x, z, p.y);
        tried[g.plan]++;
        if (!G.ok) {
          why[g.plan][G.why]++;
          ok(!G.why.empty(), "a plan that fails says nothing");
          continue;
        }
        did[g.plan]++;
        p.inv.assign(40, {});
        int k = 0;
        for (const auto& [i, n] : G.cost)
          for (int left = n; left > 0; left -= ITEM(i).stack) {
            Stack q;
            q.i = i;
            q.n = std::min(left, ITEM(i).stack);
            p.inv[k++] = q;
          }
        const size_t was = s.st.structs.size();
        s.cmd(p.id, J::obj({{"c", "grow"}, {"x", x}, {"z", z}, {"s", g.json()}}));
        ok(s.st.structs.size() == was + G.add.size() - G.rm.size(),
           g.plan + fmt(": %d pieces planned, %d stand", (int)(G.add.size() - G.rm.size()), (int)(s.st.structs.size() - was)));
        for (const auto& [id, q] : s.st.structs)
          if (!q->d->hidden && !q->ever) {
            const auto l = s.st.orphans(*q);
            (void)l;
          }
        // everything stands on something
        int air = 0;
        Struct none;
        none.id = -99;
        none.x = in.x;
        none.z = in.z;
        for (double u : {-9., 0., 9.})
          for (double v : {-9., 0., 9.}) {
            none.x = in.x + u;
            none.z = in.z + v;
            air += (int)s.st.orphans(none).size();
          }
        ok(!air, g.plan + fmt(": %d pieces hang in the air", air));
        if (g.plan == "veranda" || g.plan == "balcony" || g.plan == "open") draughty = true;
        if (!draughty)
          if (g.plan == "room" || g.plan == "sun" || g.plan == "store" || g.plan == "porch" || g.plan == "storey" || g.plan == "tower") {
            const GrowPiece* f = nullptr;
            for (const GrowPiece& q : G.add)
              if (starts(q.t, "floor") || q.t == "loft") f = &q;
            if (f) {
              Room* r = s.st.roomAt(f->p.x, f->p.z, f->p.y + .2);
              ok(r && r->closed, g.plan + ": the wind blows through it");
            }
          }
      }
    }
  }
  for (const auto& [k, n] : tried) {
    std::printf("  %-8s %d of %d", k.c_str(), did[k], n);
    std::vector<std::pair<int, Str>> l;
    for (const auto& [w, c] : why[k]) l.push_back({-c, w});
    std::sort(l.begin(), l.end());
    for (size_t i = 0; i < l.size() && i < 4; i++) std::printf("%s %s (%d)", i ? "," : "  -", l[i].second.c_str(), -l[i].first);
    std::printf("\n");
    ok(did[k] > 0, k + " never works");
  }
}
/** how often it storms, how deep it gets, and that the snow goes again */
static void storms() {
  std::printf("storms\n");
  double most = 0, least = 9, top = 0, after = 0;
  int seeds = 0;
  for (int seed = 1; seed <= 12; seed++) {
    SnowField f;
    int n = 0;
    bool was = false;
    double peak = 0, low = 0, mean = 0;
    int k = 0;
    for (double t = .36; t < 45; t += .01) {
      const Weather w = weatherAt(seed, t);
      const bool b = w.kind == Sky::Blizzard;
      if (b && !was) n++;
      was = b;
      f.step(.01, w.snow, w.wind, b, thawAt(seed, t));
      peak = std::max(peak, f.deep);
      if (t > 15) {
        mean += f.deep;
        k++;
        low += f.deep < .3;
      }
    }
    const double gap = 45. / n;
    most = std::max(most, gap);
    least = std::min(least, gap);
    top += peak;
    after += low / k;
    seeds++;
    if (seed < 5)
      std::printf("  seed %d: %d storms in 45 days, deepest %.2f m, mean %.2f m, shallow %.0f%% of the time\n", seed, n, peak, mean / k,
                  low / k * 100);
  }
  ok(most < 4 && least > 1.8, fmt("a storm every %.1f days", most));
  ok(top / seeds > .6, fmt("the deepest snow is only %.2f m", top / seeds));
  ok(after / seeds > .4, fmt("shallow only %.2f of the time", after / seeds));
}
static void camping() {
  std::printf("camping\n");
  Den d = den(11);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.t = 9.9;
  s.force = Sky::Blizzard;
  const auto put = [&](const char* t, double x, double z) {
    for (int i = 0; i < 40; i++) {
      const double a = i * .5, u = p.x + x + m::sin(a) * i * .3, v = p.z + z + m::cos(a) * i * .3;
      const Placed q = s.st.place(t, u, v, 0);
      if (!q.ok) continue;
      Struct o;
      const Bed b{0, 0, q.y};
      return s.addStruct(t, q.x, q.z, 0, o, true, &b);
    }
    return (Struct*)nullptr;
  };
  well(p);
  run(s, 40);
  const double out = p.felt;
  Struct* t = put("bigtent", 0, 6);
  ok(t, "a lavvu finds no place");
  if (!t) return;
  p.x = t->x + .5;
  p.z = t->z + .6;
  p.y = s.st.ground(p.x, p.z);
  well(p);
  run(s, 40);
  const double in0 = p.felt;
  Struct st;
  st.lit = true;
  st.fuel = 400;
  s.addStruct("campstove", t->x, t->z, 0, st, true);
  run(s, 40);
  std::printf("  polar night, storm: outside feels %.0f, in the lavvu %.0f, with the stove %.0f\n", out, in0, p.felt);
  ok(in0 > out + 8 && p.felt > in0 + 15 && p.felt > 8, "a tent with a stove should be livable");
  const Vec2d q = s.st.collide(t->x, t->z + 2.35, .3), w = s.st.collide(t->x + 2.35, t->z, .3);
  ok(dist(q.x, q.z, t->x, t->z + 2.35) < .05, "the tent door is shut");
  ok(dist(w.x, w.z, t->x + 2.35, t->z) > .1, "one can walk through the tent wall");
  addItem(p.inv, "firewood", 3);
  J c = J::obj({{"c", "use"}, {"k", "struct"}, {"id", t->id}, {"alt", 1}});
  const int id = t->id;
  p.x = t->x;
  p.z = t->z + 2;
  s.cmd("a", c);
  ok(!s.st.get(id) && countItem(p.inv, "bigtent") == 1, "packing up a tent gives it back");
  Struct* tr = put("beartrap", 3, 3);
  ok(tr, "no place for a trap");
  if (tr) {
    tr->full = true;
    Mob& m = s.spawn("wolf", tr->x, tr->z);
    const double hp = m.hp;
    const int mid = m.id;
    p.x += 40;
    run(s, .4);
    Mob* q2 = s.mob(mid);
    ok(!q2 || q2->st == "dead" || q2->hp < hp, "a trap does nothing");
  }
  p.inv[0] = Stack{};
  p.inv[0].i = "firepot";
  p.inv[0].n = 2;
  p.h = 0;
  {
    const Vec2d q5 = seg(s, {p.x, p.z});
    p.x = q5.x;
    p.z = q5.z;
    p.y = s.st.ground(p.x, p.z);
  }
  Mob& m = s.spawn("wolf", p.x, p.z + 5);
  m.st = "idle";
  const int mid = m.id;
  s.clock += 9;
  s.cmd("a", J::obj({{"c", "shoot"}, {"a", 0}, {"pow", 1}}));
  run(s, 1.5);
  Mob* q3 = s.mob(mid);
  ok(!q3 || q3->hp < 46, "a fire pot does nothing");
}
static void crew(int seed) {
  Den d = den(seed);
  Sim& s = *d.s;
  Player& p = *d.p;
  int lost = 0;
  for (const auto& a : s.camp.mates) {
    const Mob* m = s.mob(a.mob);
    ok(m, "a survivor is missing from the valley");
    if (!m) continue;
    const Vec2d q = s.st.collide(m->x, m->z, .25);
    ok(dist(q.x, q.z, m->x, m->z) < .1 && !s.world->isWater(m->x, m->z),
       "a survivor is stuck at " + std::to_string(m->x) + " " + std::to_string(m->z));
    lost++;
  }
  ok(lost == 5, "five should be lost");
  Vec2d home;
  if (!house(s, p, 3, &home)) {
    ok(false, "no room for a house");
    return;
  }
  for (int k = 0; k < 2; k++) {
    Saga::Mate& a = s.camp.mates[k];
    Mob& m = *s.mob(a.mob);
    p.x = m.x + 1;
    p.z = m.z;
    p.y = s.st.stand(p.x, p.z, 99);
    for (Stack& q : p.inv) q.clear();
    for (const auto& [i, n] : D.crew[k].need) addItem(p.inv, i, n);
    well(p);
    s.cmd("a", J::obj({{"c", "talk"}, {"id", m.id}, {"o", "give"}}));
    ok(a.state == 1, D.crew[k].name + " does not come along");
    run(s, 2);
    p.x = home.x;
    p.z = home.z;
    p.y = s.st.ground(p.x, p.z);
    run(s, 9);
    ok(a.state == 2, D.crew[k].name + " does not settle");
  }
  ok(s.camp.beds(home.x, home.z) == 3, "beds are counted wrongly");
  int walked = 0, stuck = 0, slept = 0, worked = 0;
  s.t = std::floor(s.t) + .33;
  std::map<int, Vec2d> was;
  for (int i = 0; i < 14400; i++) {
    well(p);
    s.step(.1);
    if (i % 10) continue;
    for (int k = 0; k < 2; k++) {
      Mob& m = *s.mob(s.camp.mates[k].mob);
      if (dist(was[k].x, was[k].z, m.x, m.z) > .3) walked++;
      was[k] = {m.x, m.z};
      if (m.an == "sleep") slept++;
      if (m.an == "chop" || m.an == "work") worked++;
      s.st.ajar = true;
      if (m.an == "walk" || m.an == "idle") {
        const Vec2d q = s.st.collide(m.x, m.z, .2, true, s.st.ground(m.x, m.z));
        if (dist(q.x, q.z, m.x, m.z) > .12) stuck++;
      }
      s.st.ajar = false;
    }
  }
  s.drain();
  std::printf("  valley %d: two at home, in a day %d s walking, %d s working, %d s asleep, %d s inside a wall\n", seed, walked, worked,
              slept, stuck);
  ok(walked > 60 && slept > 200 && worked > 60, "the crew stand about");
  ok(stuck < 20, "the crew walk through walls");
  int logs = 0;
  for (const auto& [id, q] : s.st.structs)
    if (q->t == "chest") logs += countItem(q->inv, "log") + countItem(q->inv, "firewood");
  for (const auto& [id, g] : s.st.items)
    if (g.i == "log" || g.i == "firewood") logs += g.n;
  ok(logs >= 4, "the stoker leaves no wood");
}
static void saga(int seed) {
  Den d = den(seed);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.bump("ailu");
  s.t = 3.3;
  std::set<Str> kinds;
  for (int day = 0; day < 9 && kinds.size() < 4; day++)
    for (double h : {.1, .55}) {
      s.t = 3 + day + h;
      s.camp.nextEvent = 0;
      well(p);
      p.dead = false;
      run(s, 3);
      for (const auto& e : s.camp.events) kinds.insert(e.k);
      while (!s.camp.events.empty()) {
        s.camp.events[0].until = 0;
        const size_t n = s.camp.events.size();
        const double x = s.camp.events[0].x;
        run(s, 1.2);
        if (s.camp.events.size() == n && s.camp.events[0].x == x) break;
      }
    }
  Str l;
  for (const Str& k : kinds) l += k + " ";
  std::printf("  valley %d: happened %s\n", seed, l.c_str());
  ok(kinds.size() >= 3, "too little happens");
  s.t = 9.5;
  for (int k = 0; k < 3; k++) {
    for (int g = 0; g < 6 && s.camp.legends[k].stage < 4; g++) {
      well(p);
      run(s, 1.3);
      const auto& L = s.camp.legends[k];
      ok(L.stage > 0, "a legend leaves no tracks");
      if (!L.sid) break;
      p.dead = false;
      p.down = 0;
      p.x = L.x + 1;
      p.z = L.z;
      p.y = s.st.stand(p.x, p.z, 99);
      s.cmd("a", J::obj({{"c", "use"}, {"k", "struct"}, {"id", L.sid}}));
      s.drain();
    }
    const auto& L = s.camp.legends[k];
    Mob* m = s.mob(L.mob);
    ok(L.stage == 4 && m, "tracks lead nowhere");
    if (m) {
      s.hurtMob(*m, 99999, &p, 0);
      run(s, 2);
    }
    ok(s.camp.legends[k].stage == 5, "a legend will not die");
  }
  ok(s.stat("legend") == 3, "legends are not counted");
  // errands of every kind
  for (size_t i = 0; i < D.errands.size(); i++) {
    const ErrandDef& e = D.errands[i];
    well(p);
    p.dead = false;
    s.camp.tasks.clear();
    s.camp.tasks.push_back({900 + (int)i, (int)i, 0, "Áilu", s.t + 2});
    const double was = s.stat("errands");
    if (e.kind == "bring") {
      for (Stack& q : p.inv) q.clear();
      addItem(p.inv, e.i, e.n);
      const Poi& a = s.world->poi("lavvu");
      p.x = a.x + 3;
      p.z = a.z + 5;
      p.y = s.st.stand(p.x, p.z, 99);
      s.cmd("a", J::obj({{"c", "errand"}, {"id", 900 + (int)i}, {"o", "give"}}));
    } else if (e.kind == "hunt")
      for (int n = 0; n < e.n; n++) {
        Mob& m = s.spawn(e.i, p.x + 3, p.z);
        s.hurtMob(m, 99999, &p, 0);
      }
    else if (e.kind == "make") s.camp.made(e.i, e.n);
    else {
      s.flags["went_" + e.i] = 0;
      const Poi& a = s.world->poi(e.i.c_str());
      p.x = a.x + 2;
      p.z = a.z + 2;
      p.y = s.st.stand(p.x, p.z, 99);
      run(s, 1.3);
    }
    s.drain();
    ok(s.stat("errands") == was + 1, "errand cannot be done: " + e.kind + " " + e.i);
  }
}
static Str plain(const J& j) { return j.dump(); }
static void saves(int seed) {
  Den d = den(seed);
  house(*d.s, *d.p, 2);
  d.s->bump("ailu");
  d.s->camp.newDay();
  d.s->camp.nextEvent = 0;
  run(*d.s, 30);
  const J a = d.s->save();
  Sim b(a);
  const J c = b.save();
  ok(plain(a["camp"]) == plain(c["camp"]), "errands and crew change in a save");
  ok(plain(a["structs"]) == plain(c["structs"]), "buildings change in a save");
  ok(plain(a["players"]) == plain(c["players"]), "people change in a save");
  ok(a["day"].num() == c["day"].num(), "the length of a day is lost");
  J old = J::obj();
  for (const auto& [k, v] : a.fields())
    if (k != "camp" && k != "day" && k != "v") old.set(k, v);
  old.set("v", 4);
  J mobs = J::arr();
  for (const J& m : a["mobs"].items())
    if (m["k"].str() != "crew") mobs.push(m);
  old.set("mobs", mobs);
  Sim o(old);
  ok(o.camp.mates.size() == 5 && o.mob(o.camp.mates[0].mob), "a winter from version 2.0 has no crew");
  o.join("a", "Ann");
  for (int i = 0; i < 600; i++) o.step(.1);
  o.drain();
}
/** every great beast: does the offering exist by then, does it use all it has, can it be beaten, does it leave what it should */
static void bosses() {
  std::set<Str> got;
  std::map<Str, int> tier;
  int n = 0;
  double was = 0;
  for (const auto& [k, b] : D.bosses.list) {
    ok(D.mobs.has(k), "no body for " + k);
    ok(!b.moves.empty(), k + " does nothing");
    for (const Str& g : b.gives) ok(D.items.has(g), k + " promises " + g);
    for (const auto& [i, c] : b.offer) {
      ok(D.items.has(i), k + " wants " + i);
      for (const auto& [o, bb] : D.bosses.list)
        if (!bb.side)
          for (const Drop& q : MOB(o).drops)
            if (q.i == i && MOB(o).legend && i != "pelt" && i != "bone" && i != "meat" && i != "amber" && i != "stariron" && i != "rope" &&
                i != "iron" && i != "steel" && i != "glass" && i != "blubber" && i != "tallow" && i != "coal" && i != "feather" &&
                i != "whitepelt" && i != "cloudberry" && i != "fish" && i != "stone" && i != "pearl" && i != "silk")
              ok(got.count(i) > 0, k + " wants " + i + " before anyone can have it");
    }
    if (!b.side) {
      ok(b.from > was, k + " comes too early");
      was = b.from;
      n++;
      for (const Drop& q : MOB(k).drops) got.insert(q.i);
    }
  }
  ok(n >= 15, "fifteen were promised");
  for (const auto& [k, b] : D.bosses.list) {
    Den d = den(21);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = b.from + 1;
    Vec2d at{66, 236};
    p.x = at.x;
    p.z = at.z;
    p.y = s.st.ground(p.x, p.z);
    s.world->near(at.x, at.z, 24, [&](const Node& q) {
      if (q.d->block) s.st.nodes[q.id].gone = 1e6;
    });
    Mob* m = s.court.summon(k, at.x + 5, at.z);
    ok(m, "cannot be called: " + k);
    if (!m) continue;
    const int id = m->id;
    std::map<Str, int> did;
    double hurt = 0;
    int stunned = 0;
    Rng R(7);
    double low = 1;
    for (int i = 0; i < 3000 && s.mob(id); i++) {
      well(p);
      p.hp = 1e4;
      m = s.mob(id);
      if (i % 40 == 0) {
        p.x = at.x + (R() - .5) * 16;
        p.z = at.z + (R() - .5) * 16;
        p.y = s.st.ground(p.x, p.z);
      }
      for (auto& f : s.court.fights)
        if (f->mob == id) {
          if (f->mv >= 0 && f->st == "wind") did[f->d->moves[f->mv].k]++;
          if (f->st == "stun") stunned++;
        }
      if (i == 900 || i == 1900) m->hp = m->d->hp * (i == 900 ? .55 : .25);
      if (k == "kraken" && i % 90 == 89)
        for (auto& f : s.court.fights)
          for (int c : std::vector<int>(f->crew))
            if (Mob* q = s.mob(c)) s.hurtMob(*q, 9999, &p, 0);
      s.step(.1);
      low = std::min(low, m ? 1. : 0.);
      if (i % 50 == 0) s.snapshot();
      for (const J& j : s.drain())
        if (j["m"].str() == "fx" && j["k"].str() == "hurt") hurt += j["n"].num();
      if (!std::isfinite(p.x + p.hp)) break;
    }
    std::set<Str> all;
    for (const BossMove& v : b.moves) all.insert(v.k);
    Str miss;
    for (const Str& v : all)
      if (!did.count(v)) miss += v + " ";
    ok(miss.empty(), k + " never used: " + miss);
    ok(hurt > 60, k + " is harmless");
    m = s.mob(id);
    ok(m, k + " wandered off");
    if (!m) continue;
    ok(std::isfinite(m->x + m->z + m->r + m->alt), k + " lost its place");
    std::printf("  %-13s day %2.0f, %5.0f health, %4.1f harm a second to someone who stands about\n", k.c_str(), b.from + 1, MOB(k).hp,
                hurt / 300);
    for (int i = 0; i < 400 && s.mob(id) && s.mob(id)->st != "dead"; i++) {
      p.hp = 1e4;
      for (auto& f : s.court.fights)
        for (int c : std::vector<int>(f->crew))
          if (Mob* q = s.mob(c)) s.hurtMob(*q, 9999, &p, 0);
      s.hurtMob(*s.mob(id), 2000, &p, 0);
      s.step(.1);
      s.drain();
    }
    ok(s.court.kills(k) == 1, k + " will not die");
    int left = 0;
    for (const auto& [i, g] : s.st.items)
      if (!MOB(k).drops.empty() && g.i == MOB(k).drops[0].i) left++;
    for (const Stack& q : p.inv)
      if (q && q.i == MOB(k).drops[0].i) left++;
    ok(left, k + " leaves nothing");
    run(s, 3);
    for (const auto& [i, q] : s.mobs) ok(q->own != "boss" || q->st == "dead", "helpers of " + k + " stay behind");
  }
  // the whole way: a stone, an offering, the book's order
  Den d = den(5);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.t = 3.95;
  p.x = 66;
  p.z = 236;
  p.y = s.st.ground(p.x, p.z);
  Struct* st = s.addStruct("ritestone", p.x + 1.5, p.z, 0, {}, true);
  const int sid = st->id;
  auto call = [&](const char* b) {
    s.cmd("a", J::obj({{"c", "rite"}, {"id", sid}, {"b", b}}));
    s.drain();
  };
  call("grabein");
  ok(!s.court.rite.d, "a ritual without an offering");
  for (Stack& q : p.inv) q.clear();
  for (const auto& [i, n0] : D.bosses["grabein"].offer) addItem(p.inv, i, n0 + 1);
  call("brakar");
  ok(!s.court.rite.d, "the second before the first");
  call("grabein");
  ok(s.court.rite.d, "the ritual does not begin: " + riteWhy(D.bosses["grabein"], *s.world, s.st, s.t, p.x, p.z));
  run(s, 8);
  ok(s.court.busy(), "nobody came");
  const J sv = s.save();
  Sim b(sv);
  int back = 0;
  for (const auto& [i, g] : b.st.items)
    if (g.i == "bone") back += g.n;
  ok(back == 4 && b.court.fights.empty(), "a saved fight should give the offering back");
}
/** a fair fighter: walks up, strikes, rolls out of most of what is announced. How long, and how much blood? */
static int part = -1;
static void duels() {
  static const struct {
    const char* k;
    const char* w;
    std::vector<Str> u;
    double armor;
  } G[] = {{"solvgaupa", "ironspear", {}, 0},
           {"grabein", "ironspear", {"honed"}, 0},
           {"jervmor", "sword", {"honed"}, .1},
           {"storgalten", "sword", {"honed"}, .15},
           {"brakar", "sword", {"honed", "t1"}, .2},
           {"ulvhedin", "sword", {"honed", "t1", "r_mannaz"}, .3},
           {"draugen", "steelsword", {"honed", "t1"}, .3},
           {"steintuss", "bearpaw", {"weighted", "t1", "r_thurisaz"}, .3},
           {"haugbui", "drownblade", {"honed", "t2"}, .4},
           {"gammeltann", "drownblade", {"steeled", "t2"}, .4},
           {"huldra", "drownblade", {"steeled", "t2", "r_mannaz"}, .4},
           {"myrdraug", "drownblade", {"steeled", "t2", "r_mannaz"}, .45},
           {"nattravn", "drownblade", {"steeled", "t3", "r_mannaz"}, .45},
           {"marebukk", "drownblade", {"steeled", "t3", "r_mannaz", "r_perthro"}, .45},
           {"lindorm", "drownblade", {"steeled", "t3", "r_mannaz", "r_perthro"}, .5},
           {"ratatosk", "sword", {"honed", "t1"}, .2},
           {"garm", "drownblade", {"steeled", "t3", "r_mannaz", "r_perthro"}, .5},
           {"helhest", "drownblade", {"steeled", "t3", "r_mannaz"}, .5},
           {"nidhogg", "rimeblade", {"steeled", "t4", "r_mannaz", "r_perthro"}, .6},
           {"midgardsorm", "dawnblade", {"steeled", "t5", "r_mannaz", "r_dagaz"}, .6},
           {"fossegrim", "drownblade", {"steeled", "t3", "r_mannaz", "r_eihwaz"}, .5},
           {"edderdronning", "drownblade", {"steeled", "t3", "r_mannaz"}, .5},
           {"kongekrabbe", "drownblade", {"steeled", "t3", "r_mannaz", "r_perthro"}, .5},
           {"dovregubben", "dovrehammer", {"weighted", "t2", "r_thurisaz", "r_mannaz"}, .5},
           {"kraken", "dovrehammer", {"weighted", "t3", "r_mannaz", "r_perthro"}, .5},
           {"hrimgrim", "krakenspear", {"steeled", "t3", "r_thurisaz", "r_mannaz"}, .5},
           {"skadi", "rimeblade", {"steeled", "t4", "r_mannaz", "r_perthro"}, .5},
           {"hraesvelg", "rimeblade", {"steeled", "t4", "r_mannaz", "r_perthro"}, .5},
           {"eldgrim", "rimeblade", {"steeled", "t4", "r_mannaz", "r_perthro"}, .5},
           {"fenrir", "emberaxe", {"steeled", "t4", "r_mannaz", "r_perthro"}, .5},
           {"jutul", "fenriclaw", {"steeled", "t5", "r_tiwaz", "r_perthro"}, .5},
           {"vinterkongen", "fenriclaw", {"steeled", "t5", "r_tiwaz", "r_perthro", "r_dagaz"}, .5}};
  int at0 = 0;
  for (const auto& g : G) {
    if (part >= 0 && at0++ % 4 != part) continue;
    double T = 0, H = 0;
    int won = 0;
    constexpr int N = 5;
    for (int q = 0; q < N; q++) {
      Den d = den(21 + q);
      Sim& s = *d.s;
      Player& p = *d.p;
      const BossDef& b = D.bosses[g.k];
      s.t = b.from + 1;
      const Vec2d at{66, 236};
      const Vec2d w = seg(s, at);
      p.x = w.x;
      p.z = w.z;
      p.y = s.st.ground(p.x, p.z);
      for (Stack& e : p.inv) e.clear();
      p.inv[0].i = g.w;
      p.inv[0].n = 1;
      p.inv[0].u = g.u;
      p.inv[0].d = gear(p.inv[0]).dur;
      p.h = 0;
      Mob* m = s.court.summon(g.k, p.x, p.z);
      if (!m) continue;
      const int id = m->id;
      struct Tele {
        Str s;
        double x, z, a, r, l, at;
      };
      std::vector<Tele> te;
      double blood = 0, roll = -9, ra = 0, next = 0;
      Rng R(q + 3);
      int i = 0;
      for (; i < 3600 && s.mob(id) && s.mob(id)->st != "dead"; i++) {
        well(p);
        p.hp = 100 + i * 0;
        m = s.mob(id);
        double hx = m->x, hz = m->z, br = m->d->r;
        s.court.gap(*m, p.x, p.z, hx, hz);
        if (s.court.hidden(*m))
          for (auto& f : s.court.fights) {
            double bd = 1e9;
            for (int c : f->crew)
              if (Mob* a = s.mob(c)) {
                const double e = dist(a->x, a->z, p.x, p.z);
                if (a->st != "dead" && e < bd) {
                  bd = e;
                  hx = a->x;
                  hz = a->z;
                  br = a->d->r;
                }
              }
          }
        const double a = m::atan2(hx - p.x, hz - p.z);
        double l = dist(hx, hz, p.x, p.z), mx = 0, mz = 0;
        p.f = 0;
        bool danger = false;
        for (const Tele& t : te)
          if (t.at > s.clock - .05 && t.at < s.clock + .75) {
            const double dx = p.x - t.x, dz = p.z - t.z, u = dx * m::sin(t.a) + dz * m::cos(t.a),
                         v = std::fabs(dx * m::cos(t.a) - dz * m::sin(t.a));
            if (t.s == "circle" ? m::hypot(dx, dz) < t.r + .5
                : t.s == "line" ? u > -1 && u < t.l + 1 && v < t.r + .7
                                : m::hypot(dx, dz) < t.r + .5 && std::fabs(wrapPi(m::atan2(dx, dz) - t.a)) < t.l + .2) {
              danger = true;
              if (t.at < s.clock + .3 && s.clock > next) {
                next = s.clock + .9;
                if (R() < .8) {
                  roll = s.clock;
                  ra = t.s == "line" ? t.a + (R() < .5 ? 1.4 : -1.4) : m::atan2(dx, dz);
                }
              }
            }
          }
        if (s.clock - roll < .42) {
          p.f = F_DODGE;
          mx = m::sin(ra) * 6.5;
          mz = m::cos(ra) * 6.5;
        } else {
          const double re = gear(p.inv[0]).reach ? 2.4 : 2;
          if (l > br + re - .3 && !danger) {
            mx = m::sin(a) * 4.4;
            mz = m::cos(a) * 4.4;
          } else if (danger && l < br + re + 1) {
            mx = -m::sin(a) * 3;
            mz = -m::cos(a) * 3;
          }
          if (l < br + re + .6 && R() < .8) s.cmd("a", J::obj({{"c", "swing"}, {"a", a}}));
        }
        const Pos o = s.st.move(p.x, p.z, mx * .1, mz * .1, .3, false, p.y);
        p.x = o.x;
        p.z = o.z;
        p.y = s.st.ground(p.x, p.z);
        p.vx = mx;
        p.vz = mz;
        s.step(.1);
        for (const J& j : s.drain()) {
          if (j["m"].str() == "tele")
            te.push_back({j["s"].str(), j["x"].num(), j["z"].num(), j["a"].num(), j["r"].num(), j["l"].num(), s.clock + j["t"].num()});
          if (j["m"].str() == "fx" && j["k"].str() == "hurt") blood += j["n"].num() * (1 - g.armor);
        }
        if (te.size() > 60) te.erase(te.begin(), te.begin() + 30);
      }
      if (s.court.kills(g.k)) won++;
      T += i * .1;
      H += blood;
    }
    std::printf("  %-13s %-12s %3.0f s, %4.0f blood, %d of %d\n", g.k, g.w, T / N, H / N, won, N);
  }
}
/** tempering, sockets and runes */
static void smithy() {
  {
    Den d = den(9);
    Sim& s = *d.s;
    Mob& m = s.spawn("wolf", d.p->x + 3, d.p->z);
    s.drain();
    s.hurtMob(m, 1, d.p, 0);
    bool hit = false;
    for (const J& q : s.drain())
      if (q["m"].str() == "fx" && q["k"].str() == "hit" && q["k2"].str() == "wolf") hit = true;
    ok(hit, "a blow is heard as a blow");
  }
  Den d = den(9);
  Sim& s = *d.s;
  Player& p = *d.p;
  Struct f;
  f.up = {"anvil"};
  s.addStruct("forge", p.x + 1.6, p.z, 0, f, true);
  for (Stack& q : p.inv) q.clear();
  addItem(p.inv, "steelsword", 1);
  for (const char* i :
       {"iron", "coal", "steel", "runesilver", "stariron", "hrimheart", "rune_tiwaz", "rune_sowilo", "rune_dagaz", "rune_perthro"})
    addItem(p.inv, i, 30);
  auto mod = [&](const char* u) {
    s.cmd("a", J::obj({{"c", "mod"}, {"i", 0}, {"u", u}}));
    s.drain();
    return has(p.inv[0].u, Str(u));
  };
  const double d0 = gear(p.inv[0]).dmg;
  ok(!mod("t2"), "second heat before the first");
  for (const char* u : {"t1", "t2", "t3", "t4", "t5"}) ok(mod(u), Str("cannot temper to ") + u);
  ok(std::fabs(gear(p.inv[0]).dmg / d0 - 1.65) < .01, "tempering adds up wrongly");
  ok(sockets(p.inv[0]) == 2, "two sockets expected");
  ok(mod("r_tiwaz") && mod("r_sowilo") && !mod("r_dagaz"), "sockets");
  ok(mod("bored") && mod("r_dagaz"), "a bored socket");
  ok(!mod("r_dagaz") || runesIn(p.inv[0]) == 3, "the same rune twice");
  const int n = countItem(p.inv, "rune_tiwaz");
  s.cmd("a", J::obj({{"c", "unset"}, {"i", 0}, {"u", "r_tiwaz"}}));
  ok(countItem(p.inv, "rune_tiwaz") == n + 1 && !has(p.inv[0].u, Str("r_tiwaz")), "a rune taken out is lost");
  const Stack q = untag(tag(p.inv[0]));
  ok(q.i == p.inv[0].i && q.u == p.inv[0].u, "an item in one word");
}
/** open water, the older land, and whether anything lives out there */
static void land(int seed) {
  World w(seed, 3), o(seed, 2), p(seed, 25);
  ok(w.lay.ponds.size() >= 4, "too few open lakes");
  ok(!w.isWater(w.start.x, w.start.z), "one lands in the water");
  int wet = 0, all = 0;
  for (const auto& t : w.trails)
    for (const Vec2d& q : t) {
      all++;
      wet += w.open(q.x, q.z);
    }
  ok(wet == 0, fmt("%d of %d steps of the trails are under water", wet, all));
  double near = 1e9, near2 = 1e9;
  for (const Node& n : w.nodes)
    if (n.name() == "iron") near = std::min(near, dist(n.x, n.z, w.start.x, w.start.z));
  for (const Node& n : p.nodes)
    if (n.name() == "iron") near2 = std::min(near2, dist(n.x, n.z, p.start.x, p.start.z));
  ok(near < 125 && near2 < 125, "no iron near the beach");
  ok(o.nodes.size() <= p.nodes.size() && o.h == p.h, "the old land moved");
  for (size_t i = 0; i < o.nodes.size(); i++)
    if (o.nodes[i].x != p.nodes[i].x || o.nodes[i].k != p.nodes[i].k) {
      ok(false, "old trees moved");
      break;
    }
  ok(!o.open(0, 0), "old land melts");
}
static void water() {
  for (int i = 0; i < 12; i++) land(3 + i * 13);
  Str line;
  double least = 1e9, most = 0;
  for (const auto& [id, h] : D.heroes.list) {
    simSalt = 5;
    Sim s(7, "normal");
    Player& p = s.join("a", "Ann", 0, 0, id);
    s.t = 1.45;
    s.force = Sky::Clear;
    const Round q = s.world->lay.ponds[0];
    const double cx = q.x * s.world->lay.flip;
    const Vec2d in{cx + q.r * .55, q.z};
    ok(s.world->open(in.x, in.z) && s.world->height(in.x, in.z) < -1, "the lake is a puddle");
    double T = 0;
    p.hp = s.top(p);
    const double hp = p.hp;
    p.x = in.x;
    p.z = in.z;
    p.y = 0;
    p.a = "swim";
    while (T < 300 && p.hp >= hp) {
      p.stam = 100;
      p.food = p.water = p.rest = 90;
      p.warm = std::max(p.warm, 20.);
      s.step(.1);
      T += .1;
      if (T > 1) ok(p.swim, "nobody floats");
    }
    line += id + fmt(" %.0f s, ", T);
    least = std::min(least, T);
    most = std::max(most, T);
    ok(p.wet > 90, "dry in the water");
    const Vec2d out{s.world->start.x, s.world->start.z};
    p.x = out.x;
    p.z = out.z;
    p.y = s.st.ground(out.x, out.z);
    const double dip = p.dip;
    for (int k = 0; k < 300; k++) {
      well(p);
      s.step(.1);
    }
    ok(!p.swim && p.dip < dip, "the cold never leaves");
  }
  std::printf("  how long each lasts in the water: %s\n", line.c_str());
  ok(least > 25 && most < 130 && most > least * 1.6, "everybody is alike in the water");
  int kinds = 0, seen = 0, prints = 0;
  for (int seed : {7, 42, 5, 9}) {
    Den d = den(seed);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = .36;
    std::set<int> ids;
    std::set<Str> k;
    std::vector<Vec2d> way;
    for (const auto& t : s.world->trails)
      for (size_t i = t.size(); i-- > 0;) way.push_back(t[i]);
    size_t at = 0;
    for (int i = 0; i < 6000; i++) {
      well(p);
      if (at < way.size()) {
        const double e = dist(way[at].x, way[at].z, p.x, p.z);
        if (e > 60) {
          p.x = way[at].x;
          p.z = way[at].z;
        }
        if (e < 1.5 || e > 60) at++;
        else {
          p.x += (way[at].x - p.x) / e * .31;
          p.z += (way[at].z - p.z) / e * .31;
        }
      }
      p.y = s.st.ground(p.x, p.z);
      s.step(.1);
      for (const J& j : s.drain()) prints += j["m"].str() == "spoor";
      for (const auto& [id, m] : s.mobs)
        if (!m->keep && dist(m->x, m->z, p.x, p.z) < 24 && ids.insert(id).second) k.insert(m->k);
    }
    seen += ids.size();
    kinds += k.size();
  }
  std::printf("  ten minutes on the trail: %.1f animals of %.1f kinds, %.0f trails of prints\n", seen / 4., kinds / 4., prints / 4.);
  ok(seen >= 4 * 7 && kinds >= 4 * 3, "the valley is empty");
  ok(prints > 40, "nobody leaves tracks");
  int killed = 0, bitten = 0;
  for (int seed : {7, 42, 5}) {
    Den d = den(seed);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = 3.95;
    p.x = 66;
    p.z = 236;
    p.y = s.st.ground(66, 236);
    const int pack = s.next;
    for (int i = 0; i < 4; i++) {
      Mob& m = s.spawn("wolf", p.x + 22 + i, p.z + 4);
      m.pack = pack;
      m.tgt = "a";
      m.st = "pack";
    }
    double last = 0;
    for (double T = 0; T < 90; T += .1) {
      well(p);
      const double h = p.hp;
      s.step(.1);
      bitten += p.hp < h - 3;
      Mob* c = nullptr;
      for (auto& [id, m] : s.mobs)
        if (m->k == "wolf" && m->st != "dead" && dist(m->x, m->z, p.x, p.z) < 2.4) c = m.get();
      if (c && T - last > .9) {
        last = T;
        killed += c->hp <= 20;
        s.hurtMob(*c, 20, &p, 0);
      }
    }
  }
  std::printf("  three packs of four: %d killed, %d bites\n", killed, bitten);
  ok(killed >= 8, "the wolves run as soon as one is dead");
}
/** snow that piles up and goes away, ice that lets you out again, blood, and callers */
static void winter() {
  {
    double snowing = 0, storm = 0, total = 0, runs = 0, longest = 0;
    for (int seed = 1; seed <= 40; seed++) {
      double run0 = 0;
      for (double t = .36; t < 14.5; t += .01) {
        const Weather w = weatherAt(seed, t);
        const bool sn = w.snow > .06;
        total++;
        snowing += sn;
        storm += w.kind == Sky::Blizzard;
        if (sn) run0 += .01;
        else {
          if (run0 > 0) {
            runs++;
            longest = std::max(longest, run0);
          }
          run0 = 0;
        }
      }
    }
    std::printf("  it snows %.0f%% of the time, storms %.0f%%, the longest fall %.1f days\n", snowing / total * 100, storm / total * 100,
                longest);
    ok(snowing / total > .15 && snowing / total < .42, "too much or too little snow");
    ok(longest < 1.5, "it never stops snowing");
  }
  {
    Den d = den(7);
    Sim& s = *d.s;
    SnowField f = s.st.snow;
    Str l;
    double most = 0, least = 9;
    for (double t = .36; t < 14; t += .002) {
      const Weather w = weatherAt(7, t);
      f.step(.002, w.snow > .06 ? w.snow : 0, w.wind, w.kind == Sky::Blizzard);
      most = std::max(most, f.deep);
      if (t > 3.4) least = std::min(least, f.deep);
      if (std::fmod(t, 1) < .002) l += fmt("%.2f ", f.deep);
    }
    std::printf("  metres of snow, morning by morning: %s\n", l.c_str());
    ok(most > .55 && most < 1.6, "storms bring too little or too much");
    ok(least < .42, "it never packs down");
  }
  {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.force = Sky::Clear;
    const Vec2d a = seg(s, {66, 236});
    p.x = a.x;
    p.z = a.z;
    p.y = s.st.ground(a.x, a.z);
    s.st.snow.deep = 1.1;
    s.st.snow.dents.clear();
    const double before = s.st.drift(a.x + 3, a.z);
    ok(before > .4, "no deep snow to try");
    for (Stack& q : p.inv) q.clear();
    p.inv[0].i = "shovel";
    p.inv[0].n = 1;
    p.inv[0].d = 320;
    p.h = 0;
    int blows = 0;
    for (; blows < 60 && s.st.drift(p.x, p.z + 1.05) > .1; blows++) {
      p.stam = 100;
      s.cmd("a", J::obj({{"c", "swing"}, {"a", 0}}));
      run(s, .6);
    }
    std::printf("  one step through %.2f m: %d swings of the shovel", before, blows);
    ok(blows <= 6, "shovelling takes for ever");
    p.inv[0].clear();
    const double x0 = p.x + 6;
    p.x = x0;
    blows = 0;
    for (; blows < 60 && s.st.drift(p.x, p.z + .8) > .15; blows++) {
      p.stam = 100;
      s.cmd("a", J::obj({{"c", "swing"}, {"a", 0}}));
      run(s, .6);
    }
    std::printf(", %d with bare hands", blows);
    ok(blows < 26, "hands never get through");
    Struct fire;
    fire.fuel = 900;
    fire.lit = true;
    s.addStruct("campfire", p.x + 8, p.z, 0, fire, true);
    const double f0 = s.st.drift(p.x + 9, p.z);
    run(s, 60);
    const double f1 = s.st.drift(p.x + 9, p.z), far = s.st.drift(p.x + 15, p.z);
    std::printf(", a fire melts %.2f to %.2f in a minute (further off %.2f)\n", f0, f1, far);
    ok(f1 < .12 && far > .3, "fire does not melt snow");
    const J sv = s.save();
    Sim b(sv);
    ok(b.st.drift(p.x + 9, p.z) < .15 && std::fabs(b.st.snow.deep - s.st.snow.deep) < .01, "a save forgets the snow");
    s.st.snow.fallen += .8;
    s.st.snow.deep = 1.5;
    ok(s.st.drift(p.x + 9, p.z) > .35, "new snow does not fill the path");
  }
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    Vec2d in;
    ok(house(s, p, 1, &in), "no room for a house");
    s.st.snow.yards.clear();
    s.st.snow.deep = 1.4;
    s.st.snow.gale = 1;
    Struct* door = nullptr;
    for (auto& [id, q] : s.st.structs)
      if (q->t == "wall_door") door = q.get();
    p.x = door->x;
    p.z = door->z + .9;
    p.y = s.st.stand(p.x, p.z, door->y + .3);
    int tries = 0;
    for (; tries < 20 && !door->open; tries++) {
      s.cmd("a", J::obj({{"c", "use"}, {"k", "struct"}, {"id", door->id}}));
      run(s, .3);
      for (auto& [id, q] : s.st.structs)
        if (q->t == "wall_door") door = q.get();
    }
    std::printf("  a door snowed in opens at push %d\n", tries);
    ok(door->open && tries >= 2 && tries < 9, "a snowed-in door");
  }
  {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.t = 1.45;
    s.force = Sky::Clear;
    Vec2d at;
    bool found = false;
    for (double x = -300; x < 300 && !found; x += 3)
      for (double z = -300; z < 300 && !found; z += 3)
        if (s.world->isWater(x, z) && !s.world->open(x, z) && s.world->ice(x, z, s.t) < .4) {
          at = {x, z};
          found = true;
        }
    ok(found, "no thin ice");
    p.x = at.x;
    p.z = at.z;
    p.y = 0;
    double T = 0;
    while (T < 20 && !p.sunk) {
      s.step(.1);
      T += .1;
    }
    ok(p.sunk > 0, "thin ice holds");
    const double t0 = T;
    int tugs = 0;
    bool hang = false;
    while (T < 60 && p.sunk > 0) {
      if ((int)(T * 10) % 3 == 0) {
        s.cmd("a", J::obj({{"c", "climb"}}));
        tugs++;
      }
      s.step(.1);
      T += .1;
      const J q = s.snapshot();
      if (q["p"].at(0).at(4).str() == "hang") hang = true;
    }
    std::printf("  through the ice after %.1f s, out again after %.1f s and %d pulls, health %.0f, warmth %.0f\n", t0, T - t0, tugs, p.hp,
                p.warm);
    ok(!p.sunk && !p.dead && T - t0 < 9 && hang, "nobody gets out of the ice");
    ok(dist(p.x, p.z, at.x, at.z) > 1, "still over the hole");
    for (int i = 0; i < 30; i++) s.step(.1);
    ok(!p.sunk, "straight back in");
    Den e = den(7);
    Sim& s2 = *e.s;
    Player& q = *e.p;
    s2.t = 1.45;
    s2.force = Sky::Clear;
    q.x = at.x;
    q.z = at.z;
    q.y = 0;
    for (T = 0; T < 60 && !(T > 8 && !q.sunk); T += .1) s2.step(.1);
    std::printf("  without lifting a finger: out after %.0f s, health %.0f\n", T, q.hp);
    ok(!q.sunk && !q.dead, "drowned while waiting");
  }
  {
    double gone = 0, far = 0, slow = 0;
    int n = 0, lays = 0;
    for (const char* k : {"reddeer", "roedeer", "fjordhorse", "reindeer"})
      for (int q = 0; q < 3; q++) {
        Den d = den(40 + q);
        Sim& s = *d.s;
        Player& p = *d.p;
        s.t = 1.45;
        s.force = Sky::Clear;
        s.flags["visit"] = 99;
        const Vec2d a = seg(s, {66, 236});
        p.x = a.x;
        p.z = a.z;
        p.y = s.st.ground(a.x, a.z);
        Mob& m = s.spawn(k, a.x + 9, a.z);
        m.keep = false;
        const int id = m.id;
        m.x = p.x + 5;
        m.tgt = "a";
        s.hurtMob(m, 17, &p, PI / 2);
        s.wild.wound(m, 17);
        Mob* v = s.mob(id);
        if (!v || v->st == "dead") continue;
        ok(v->wound > .15, Str("a spear does not wound ") + k);
        double T = 0, x = 0, z = 0, vmax = 0, vlate = 0;
        bool lay = false;
        while (T < 240 && s.mob(id) && s.mob(id)->st != "dead") {
          v = s.mob(id);
          x = v->x;
          z = v->z;
          if (T < 8) vmax = std::max(vmax, v->v);
          if (v->hp < v->d->hp * .4) vlate = std::max(vlate, v->v);
          lay |= v->st == "down";
          well(p);
          s.step(.1);
          T += .1;
        }
        ok(s.mob(id) && s.mob(id)->st == "dead", Str(k) + " does not bleed to death");
        lays += lay;
        gone += T;
        far += dist(a.x, a.z, x, z);
        slow += vlate / std::max(.1, vmax);
        n++;
      }
    std::printf("  one arrow: dead after %.0f s, %.0f m away, at the end %.0f%% as fast\n", gone / n, far / n, slow / n * 100);
    ok(gone / n > 14 && gone / n < 95, "bleeding takes too long or too short");
    ok(slow / n < .75, "it does not tire");
    ok(lays >= n / 2, "they never lie down");
  }
  {
    int came = 0;
    Str who;
    for (int q = 0; q < 6; q++) {
      Den d = den(60 + q);
      Sim& s = *d.s;
      Player& p = *d.p;
      s.t = 2.45;
      s.force = Sky::Clear;
      s.flags["visit"] = 99;
      const Vec2d a = seg(s, {66, 236});
      p.x = a.x;
      p.z = a.z;
      p.y = s.st.ground(a.x, a.z);
      bool c = false;
      for (int i = 0; i < 1500 && !c; i++) {
        if (i % 300 == 0) {
          Mob& m = s.spawn("reddeer", a.x + 12, a.z + 5);
          m.tgt = "a";
          m.st = "flee";
          m.tm = 4;
          s.wild.wound(m, 40);
        }
        well(p);
        s.step(.1);
        for (auto& [id, m] : s.mobs)
          if (m->st == "come" || (m->pack && s.wild.packs.count(m->pack) && s.wild.packs[m->pack].st == "come")) {
            c = true;
            who += m->k + " ";
            break;
          }
      }
      came += c;
    }
    std::printf("  blood brought somebody in %d of 6 hunts: %s\n", came, who.c_str());
    ok(came >= 4, "nobody smells the blood");
  }
  {
    int visits = 0, eaten = 0, hurtN = 0, seen = 0;
    Str who;
    const int N = 5;
    for (int q = 0; q < N; q++) {
      Den d = den(80 + q);
      Sim& s = *d.s;
      Player& p = *d.p;
      Vec2d in;
      if (!house(s, p, 1, &in)) continue;
      s.t = .4;
      Struct r;
      for (int i = 0; i < 6; i++) r.h.push_back({"meat", 99});
      Struct* rk = s.addStruct("dryingrack", in.x - 7, in.z, 0, r, true);
      const int id = rk->id;
      std::set<int> come, near;
      while (s.t < 4.4) {
        well(p);
        p.x = in.x;
        p.z = in.z;
        const double h = p.hp;
        s.step(.1);
        hurtN += p.hp < h - 3;
        for (auto& [i, m] : s.mobs) {
          if (m->st == "come" && m->home && come.insert(m->id).second) who += m->k + " ";
          if (m->d->dmg >= 9 && dist(m->x, m->z, p.x, p.z) < 26 && near.insert(m->id).second) seen++;
        }
        s.drain();
        if (Struct* k = s.st.get(id))
          if (k->h.size() < 6) {
            eaten += 6 - k->h.size();
            while (k->h.size() < 6) k->h.push_back({"meat", 99});
          }
      }
      visits += come.size();
    }
    std::printf(
        "  four days at home with meat on the rack: %.1f callers a game (%s), %.1f pieces eaten, %.1f dangerous beasts within sight\n",
        visits / (double)N, who.c_str(), eaten / (double)N, seen / (double)N);
    ok(visits >= N * 2 && visits <= N * 9, "callers come too rarely or too often");
    ok(eaten >= N, "nobody steals");
    ok(seen >= N, "four days and no predator");
  }
}
/** nonsense orders by the thousand */
/** what hands do: cook, burn, shoot up and down hill, roll, reach (and not through walls), and who gets out of bed */
static void hands() {
  {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    s.force = Sky::Clear;
    const Vec2d a = seg(s, {66, 236});
    p.x = a.x;
    p.z = a.z;
    p.y = s.st.ground(a.x, a.z);
    Struct f;
    f.lit = true;
    f.fuel = 200;
    const int id = s.addStruct("campfire", p.x + 1.4, p.z, 0, f, true)->id;
    for (Stack& q : p.inv) q.clear();
    addItem(p.inv, "meat", 6);
    addItem(p.inv, "lingon", 9);
    addItem(p.inv, "coal", 2);
    addItem(p.inv, "stick", 8);
    auto cook = [&](const char* k, int i, const char* r = "") {
      s.cmd("a", J::obj({{"c", "cook"}, {"id", id}, {"do", k}, {"i", i}, {"r", r}}));
    };
    auto at = [&]() -> Struct& { return *s.st.get(id); };
    cook("put", 0, "cmeat");
    cook("put", 1, "cmeat");
    cook("put", 3, "tea");
    cook("put", 0, "cmeat");
    ok(countItem(p.inv, "meat") == 4 && at().ck.size() >= 4 && at().ck[3], "food does not get over the fire");
    cook("put", 2, "tea");
    ok(!at().ck[2], "tea on a stick");
    double t0 = 0;
    while (t0 < 60 && at().ck[0].a < 1) {
      s.step(.1);
      t0 += .1;
    }
    cook("turn", 0);
    while (t0 < 90 && at().ck[0].b < 1) {
      s.step(.1);
      t0 += .1;
    }
    ok(verdict(at().ck[0]) == 2, "turned in time and still not golden");
    cook("take", 0);
    ok(countItem(p.inv, "goldmeat") == 1, "no golden roast");
    cook("take", 3);
    ok(countItem(p.inv, "tea") >= 1, "no tea");
    std::printf("  a golden roast takes %.0f s", t0);
    ok(t0 > 10 && t0 < 40, "cooking takes for ever or no time");
    run(s, 20);
    ok(verdict(at().ck[1]) == -1, "forgotten meat does not burn");
    cook("take", 1);
    ok(countItem(p.inv, "burnt") == 1, "no charcoal");
    cook("put", 0, "cmeat");
    cook("take", 0);
    ok(countItem(p.inv, "meat") == 4, "raw meat does not come back");
    const double h0 = at().hot;
    s.cmd("a", J::obj({{"c", "use"}, {"k", "struct"}, {"id", id}, {"item", "coal"}, {"n", 1}}));
    ok(countItem(p.inv, "coal") == 1 && at().hot > h0 + .05, "coal does not burn hotter");
    const J sv = s.save();
    Sim b(sv);
    ok(std::fabs(b.st.get(id)->hot - at().hot) < .01, "a save forgets the fire");
    std::printf(", coal makes the fire %.2f times as hot\n", at().hot);
  }
  { // arrows: a deer below a slope, a deer above one
    int hit = 0, shots = 0;
    double lowest = 0, highest = 0;
    for (int seed : {7, 9, 11}) {
      Den d = den(seed);
      Sim& s = *d.s;
      Player& p = *d.p;
      s.force = Sky::Clear;
      for (int i = 0; i < 4000 && shots < 90; i++) {
        const double x = s.R() * 500 - 250, z = s.R() * 500 - 250, a = s.R() * 6.283, l = 9 + s.R() * 11, u = x + m::sin(a) * l,
                     v = z + m::cos(a) * l;
        if (s.world->isWater(x, z) || s.world->isWater(u, v)) continue;
        const double y0 = s.st.ground(x, z), y1 = s.st.ground(u, v), h = y1 - y0;
        if (std::fabs(h) < 2.5 || std::fabs(h) > 7) continue;
        bool clear = true;
        for (int k = 1; k < 20; k++) {
          const double q = k / 20.;
          if (s.st.ground(lrp(x, u, q), lrp(z, v, q)) > lrp(y0 + 1.3, y1 + .6, q) - .15) clear = false;
          s.world->near(lrp(x, u, q), lrp(z, v, q), 2.4, [&](const Node& n) {
            if (n.d->block) clear = false;
          });
        }
        if (!clear) continue;
        p.x = x;
        p.z = z;
        p.y = y0;
        p.f = 0;
        s.mobs.clear();
        for (Stack& q : p.inv) q.clear();
        p.inv[0].i = "bow";
        p.inv[0].n = 1;
        addItem(p.inv, "arrow", 5);
        p.h = 0;
        Mob& m = s.spawn("reddeer", u, v);
        m.st = "eat";
        m.v = 0;
        const double hp = m.hp;
        const int id = m.id;
        s.clock += 5;
        s.cmd("a", J::obj({{"c", "shoot"}, {"a", a}, {"pow", 1}, {"id", id}}));
        for (int k = 0; k < 14; k++) s.step(.1);
        const Mob* q = s.mob(id);
        if (!q || q->hp < hp - 5) hit++;
        shots++;
        lowest = std::min(lowest, h);
        highest = std::max(highest, h);
        well(p);
      }
    }
    std::printf("  %d of %d arrows find a deer %.0f m below to %.0f m above\n", hit, shots, -lowest, highest);
    ok(shots > 30 && hit > shots * .85, "arrows miss on slopes");
  }
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    Vec2d in;
    ok(house(s, p, 1, &in), "no room for a house");
    Struct* door = nullptr;
    double x0 = 1e9, x1 = -1e9, z0 = 1e9;
    for (auto& [id, q] : s.st.structs) {
      if (q->t == "wall_door") door = q.get();
      if (q->t == "floor") {
        x0 = std::min(x0, q->x);
        x1 = std::max(x1, q->x);
        z0 = std::min(z0, q->z);
      }
    }
    ok(door, "no door");
    door->open = false;
    const Bed fl{0, 0, door->y};
    const int bench = s.addStruct("bench", x0, z0 + .1, 0, {}, true, &fl)->id;
    Struct c;
    c.hasInv = true;
    c.inv.resize(8);
    const int box = s.addStruct("chest", x1, z0 + .1, 0, c, true, &fl)->id;
    auto reach = [&](double x, double z, int id) {
      p.x = x;
      p.z = z;
      p.y = s.st.stand(x, z, door->y + .3);
      return !s.st.apart(p.x, p.z, p.y, *s.st.get(id));
    };
    ok(reach(x0, z0 + 1.2, bench) && reach(x1, z0 + 1.2, box), "a wall inside the room");
    ok(!reach(x0, z0 - 1.9, bench) && !reach(x1, z0 - 1.9, box) && !reach(x0 - 1.9, z0, bench), "one can reach through the wall");
    p.x = x1;
    p.z = z0 - 1.9;
    s.drain();
    s.cmd("a", J::obj({{"c", "use"}, {"k", "struct"}, {"id", box}}));
    bool opened = false;
    for (const J& m : s.drain())
      if (m["m"].str() == "open" || (m["j"].isObj() && m["j"]["m"].str() == "open")) opened = true;
    ok(!opened, "a chest opens through the wall");
  }
  { // one of the crew, left in the middle of a bed pushed into a corner, as an older save may have it
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    Vec2d in;
    ok(house(s, p, 2, &in), "no room for a house");
    Struct* bed = nullptr;
    for (auto& [id, q] : s.st.structs)
      if (!q->d->beds.empty()) bed = q.get();
    ok(bed, "no bed");
    auto& a = s.camp.mates[0];
    Mob* m = s.mob(a.mob);
    ok(m, "no crew");
    if (bed && m) {
      a.state = 2;
      a.hx = in.x;
      a.hz = in.z;
      a.wait = 0;
      m->x = bed->x;
      m->z = bed->z;
      m->own = "home";
      m->an = "idle";
      s.t = std::floor(s.t) + .45;
      s.force = Sky::Clear;
      double stuck = 0;
      for (int i = 0; i < 300; i++) {
        s.step(.1);
        well(p);
        m = s.mob(a.mob);
        if (!m) break;
        const Vec2d v = s.st.collide(m->x, m->z, .2, true, s.st.ground(m->x, m->z));
        if (dist(v.x, v.z, m->x, m->z) > .05 && !starts(m->an, "sit") && m->an != "sleep") stuck += .1;
      }
      std::printf("  a helper stands in the bed for %.1f s\n", stuck);
      ok(stuck < 1, "a helper is stuck in the bed");
    }
  }
  {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    p.stam = 60;
    const double was = p.stam;
    for (int i = 0; i < 3; i++) {
      s.state("a", {p.x + .2, p.z, p.y, 0, "run", 0, F_DODGE});
      s.step(.1);
      s.state("a", {p.x, p.z, p.y, 0, "run", 0, 0});
      s.step(.1);
    }
    std::printf("  three rolls cost %.0f stamina\n", was - p.stam);
    ok(was - p.stam > 35, "rolling is free");
    p.inv[0].clear();
    addItem(p.inv, "horn", 1);
    for (int i = 0; i < INV; i++)
      if (p.inv[i].i == "horn") p.h = i < HOT ? i : 0;
    std::swap(p.inv[0], p.inv[p.h]);
    p.h = 0;
    if (p.inv[0].i != "horn")
      for (Stack& q : p.inv)
        if (q.i == "horn") std::swap(q, p.inv[0]);
    p.stam = 5;
    s.cmd("a", J::obj({{"c", "horn"}}));
    ok(p.stam > 50, "a horn does nothing");
  }
}
/** a rucksack that grows, and things that break without being lost */
static void kit() {
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    for (Stack& q : p.inv) q.clear();
    auto big = [&] {
      s.cmd("a", J::obj({{"c", "bigger"}}));
      s.drain();
    };
    const double c0 = s.cap(p);
    for (const PackDef& q : D.packs)
      for (const auto& [i, n] : q.cost) addItem(p.inv, i, n);
    big();
    ok(p.pack == 0, "a rucksack grows without a workbench");
    s.addStruct("workbench", p.x + 1.5, p.z, 0, {}, true);
    for (int i = 0; i < 4; i++) {
      big();
      ok(p.pack == i + 1 && (int)p.inv.size() == packSlots(i + 1), "step " + std::to_string(i + 1) + " of the rucksack");
    }
    bool left = false;
    for (const Stack& q : p.inv) left |= (bool)q;
    ok(!left, "the price of a rucksack was not paid in full");
    big();
    ok(p.pack == 4 && p.inv.size() == 56, "a fifth step");
    ok(s.cap(p) - c0 > 79 && s.cap(p) - c0 < 81, "the kilos do not add up");
    std::printf("  the largest rucksack: %d places, %.0f kg\n", (int)p.inv.size(), s.cap(p));
    for (int i = 0; i < 56; i++) {
      p.inv[i].i = "stone";
      p.inv[i].n = 1;
    }
    Sim b(s.save());
    const Player* o = b.player("a");
    ok(o && o->pack == 4 && o->inv.size() == 56 && o->inv[55].i == "stone", "a save forgets the rucksack");
    s.hurt(p, 9999, "test");
    for (int i = 0; i < 900 && !p.dead; i++) s.step(.1);
    ok(p.dead, "still alive");
    int kept = 0;
    for (auto& [id, q] : s.st.structs)
      if (q->t == "backpack") kept += countItem(q->inv, "stone");
    ok(kept == 56, "a lost rucksack holds " + std::to_string(kept) + " of 56");
    s.cmd("a", J::obj({{"c", "respawn"}}));
    ok(p.inv.size() == 56 && p.pack == 4, "the rucksack is lost with its owner");
  }
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    for (const auto& [id, q] : D.items.list) {
      Stack k;
      k.i = id;
      k.n = 1;
      k.d = q.dur;
      if (!wears(k)) continue;
      k.d = 0;
      const Cost c = renewCost(k);
      ok(!c.empty() && broken(k), "no way to renew " + id);
      for (const auto& [i, n] : c) ok(D.items.has(i) && n > 0 && n < 9, "a strange price for " + id);
      k.d = q.dur * .95;
      int a = 0, b = 0;
      for (const auto& [i, n] : renewCost(k)) a += n;
      for (const auto& [i, n] : c) b += n;
      ok(a <= b, id + " costs more when it is hardly worn");
    }
    auto hold = [&](const char* i, double left, std::vector<Str> u = {}) -> Stack& {
      for (Stack& q : p.inv) q.clear();
      p.h = 0;
      Stack& q = p.inv[0];
      q.i = i;
      q.n = 1;
      q.u = std::move(u);
      q.d = left;
      return q;
    };
    auto tell = [&](J c) {
      s.clock += 3;
      s.cmd("a", c);
      s.drain();
    };
    for (int i = 0; i < 40 && hold("stoneaxe", .5); i++) {
      s.wear(p, 1);
      if (!p.inv[0]) break;
    }
    ok(!p.inv[0], "a plain stone axe lasts for ever");
    hold("stoneaxe", .5, {"grip"});
    for (int i = 0; i < 40; i++) s.wear(p, 1);
    ok(p.inv[0].i == "stoneaxe" && broken(p.inv[0]) && p.inv[0].u.size() == 1, "an improved axe is lost");
    hold("bow", 1, {"t1"});
    addItem(p.inv, "arrow", 9);
    int shots = 0;
    for (int i = 0; i < 60 && !broken(p.inv[0]); i++) {
      const int n = countItem(p.inv, "arrow");
      if (!n) addItem(p.inv, "arrow", 9);
      tell(J::obj({{"c", "shoot"}, {"a", 1}, {"pow", 1}}));
      shots++;
    }
    ok(p.inv[0].i == "bow" && broken(p.inv[0]) && has(p.inv[0].u, Str("t1")), "a bow is lost when it breaks");
    const int left = countItem(p.inv, "arrow");
    tell(J::obj({{"c", "shoot"}, {"a", 1}, {"pow", 1}}));
    ok(countItem(p.inv, "arrow") == left, "a broken bow shoots");
    const Gear g = gear(p.inv[0]);
    tell(J::obj({{"c", "renew"}, {"i", 0}}));
    ok(broken(p.inv[0]), "renewed without a forge");
    s.addStruct("forge", p.x + 1.6, p.z, 0, {}, true);
    tell(J::obj({{"c", "renew"}, {"i", 0}}));
    ok(broken(p.inv[0]), "renewed for nothing");
    for (const auto& [i, n] : renewCost(p.inv[0])) addItem(p.inv, i, n);
    tell(J::obj({{"c", "renew"}, {"i", 0}}));
    ok(p.inv[0].d == g.dur && has(p.inv[0].u, Str("t1")), "the forge does not renew a bow");
    ok(!countItem(p.inv, "stick") && !countItem(p.inv, "rope"), "the bow was renewed for less than its price");
    const int m = countItem(p.inv, "arrow");
    tell(J::obj({{"c", "shoot"}, {"a", 1}, {"pow", 1}}));
    ok(countItem(p.inv, "arrow") == m - 1, "a renewed bow does not shoot");
    hold("steelsword", 0, {"honed", "t1", "t2"});
    {
      Stack w = p.inv[0];
      w.d = 9;
      ok(gear(p.inv[0]).dmg < gear(w).dmg * .4, "a broken sword is as good as a whole one");
    }
    p.eq[OFF].i = "ironshield";
    p.eq[OFF].n = 1;
    p.eq[OFF].d = 0;
    ok(gear(p.eq[OFF]).guard == 0, "a broken shield guards");
    addItem(p.inv, "steel", 9);
    addItem(p.inv, "iron", 9);
    addItem(p.inv, "leather", 9);
    tell(J::obj({{"c", "renew"}, {"all", 1}}));
    ok(!broken(p.inv[0]) && !broken(p.eq[OFF]) && gear(p.eq[OFF]).guard > 0, "not everything was renewed");
    std::printf("  a bow with half its string gave %d shots, then waited for the forge\n", shots);
  }
}
/** beds, sheds, wheels, water in the house, a sled with dogs before it, coal enough for everybody, snow that goes away again */
static void farm() {
  Den d = den(9);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.force = Sky::Clear;
  for (Stack& q : p.inv) q.clear();
  p.pack = 4;
  p.inv.resize(56);
  auto use = [&](int id, int alt = 0) {
    s.cmd("a", J::obj({{"c", "use"}, {"k", "struct"}, {"id", id}, {"alt", alt}}));
    s.drain();
  };
  auto put = [&](const char* t, double u, double v) { return s.addStruct(t, p.x + u, p.z + v, 0, {}, true)->id; };
  auto at = [&](int id) -> Struct& { return *s.st.get(id); };
  auto days = [&](double k) {
    for (double q = 0; q < k; q += .01) s.stepHome(.01);
  };
  {
    const int b = put("coldframe", 1.6, 0);
    use(b);
    ok(at(b).text.empty(), "a bed grows without seeds");
    addItem(p.inv, "seed_kale", 3);
    addItem(p.inv, "compost", 1);
    addItem(p.inv, "coldwater", 9);
    use(b, 1);
    ok(at(b).full, "compost does nothing");
    use(b);
    ok(at(b).text == "kale" && countItem(p.inv, "seed_kale") == 2, "nothing was planted");
    double t = 0;
    while (t < 9 && at(b).res < 1) {
      days(.1);
      t += .1;
      if (at(b).resin < .1) use(b);
    }
    std::printf("  kale under glass is ripe after %.1f days, watered\n", t);
    ok(t > .5 && t < 3, "kale takes for ever, or no time");
    use(b);
    ok(countItem(p.inv, "kale") >= 4 && at(b).text.empty(), "no harvest");
    ok(countItem(p.inv, "seed_kale") >= 3, "seeds do not come back");
    const int c = put("planter", -1.6, 0);
    addItem(p.inv, "seed_herb", 1);
    use(c);
    ok(!at(c).text.empty(), "nothing in the planter");
    days(1);
    ok(at(c).res < .2, "a planter grows out in the cold");
  }
  {
    const int k = put("kiln", 0, 2.4);
    addItem(p.inv, "log", 10);
    use(k);
    ok(at(k).wood == 2 && !countItem(p.inv, "log"), "the kiln takes no logs");
    days(.4);
    use(k);
    ok(countItem(p.inv, "coal") == 8, "no coal comes out");
    days(.4);
    ok(at(k).n == 8 && at(k).wood == 0, "the second batch");
    const int b = put("boiler", 0, -2.2);
    days(.2);
    ok(!at(b).n, "a cold boiler boils");
    Struct f;
    f.lit = true;
    f.fuel = 300;
    s.addStruct("campfire", p.x + 1.6, p.z - 2.2, 0, f, true);
    days(.2);
    ok(at(b).n == 6, "a warm boiler does not");
    use(b);
    ok(countItem(p.inv, "water") >= 6, "no hot water");
  }
  {
    const int f = put("feeder", 1.9, -3.2);
    Struct& q = at(f);
    q.hasInv = true;
    q.inv.resize(12);
    addItem(q.inv, "firewood", 9);
    Struct* fire = nullptr;
    s.st.structsNear(p.x, p.z, 6, [&](Struct& e) {
      if (e.t == "campfire") fire = &e;
    });
    fire->fuel = 20;
    days(.01);
    ok(fire->fuel > 60 && countItem(q.inv, "firewood") < 9, "the rack does not feed the fire");
  }
  {
    const int h = put("henhouse", 3, 0);
    addItem(p.inv, "hen", 2);
    addItem(p.inv, "barley", 6);
    use(h);
    use(h);
    ok(at(h).wood == 2 && !countItem(p.inv, "hen"), "hens stay outside");
    use(h, 1);
    ok(at(h).resin > 1, "hens do not eat");
    days(1);
    ok(at(h).n >= 3, "no eggs");
    use(h);
    ok(countItem(p.inv, "egg") >= 3, "eggs stay in the straw");
    const Sim b(s.save());
    ok(b.st.structs.at(h)->wood == 2, "a save lets the hens out");
  }
  {
    const int k = put("sink", -3, 0);
    p.water = 20;
    use(k);
    ok(p.water < 25, "a tap without a well");
    put("well", -3, 6);
    use(k);
    ok(p.water > 60, "a tap with a well is dry");
    const int c = countItem(p.inv, "coldwater");
    use(k, 1);
    ok(countItem(p.inv, "coldwater") == c + 4, "no bottles");
    const int w = put("shower", -3, -2);
    p.wet = 80;
    p.warm = 40;
    use(w);
    ok(p.wet == 0 && p.warm > 75, "no hot shower");
  }
  {
    const Vec2d o = seg(s, {66, 236});
    p.x = o.x;
    p.z = o.z;
    p.y = s.st.ground(o.x, o.z);
    for (auto& [i, m] : s.mobs)
      if (m->k == "dog") m->own.clear();
    Mob& sl = s.spawn("dogsled", p.x + 1, p.z);
    sl.hasInv = true;
    sl.inv.resize(40);
    sl.keep = true;
    const int id = sl.id;
    auto ride = [&] {
      s.cmd("a", J::obj({{"c", "use"}, {"k", "mob"}, {"id", id}}));
      s.drain();
    };
    ride();
    ok(s.mob(id)->own.empty(), "a sled without dogs is driven");
    for (int i = 0; i < 2; i++) {
      Mob& q = s.spawn("dog", p.x + 2, p.z + i);
      q.own = "a";
      q.st = "follow";
      q.keep = true;
      q.fed = s.t;
    }
    ride();
    ok(s.mob(id)->own == "a" && std::fabs(s.pull(*s.mob(id)) - 2) < .01, "two dogs do not pull");
    for (int i = 0; i < 40; i++) {
      s.state("a", {p.x + m::sin(1) * .9, p.z + m::cos(1) * .9, p.y, 1, "idle", 0, F_RIDE});
      s.step(.1);
      well(p);
    }
    int ahead = 0;
    for (auto& [i, m] : s.mobs)
      if (m->k == "dog" && m->hitch == id && (m->x - p.x) * m::sin(1) + (m->z - p.z) * m::cos(1) > 1.5) ahead++;
    ok(ahead == 2, "the dogs are not before the sled");
    ok(dist(s.mob(id)->x, s.mob(id)->z, p.x, p.z) < 2.4, "the sled is left behind");
    ride();
    ok(s.mob(id)->own.empty(), "one cannot step off");
    s.step(.1);
    for (auto& [i, m] : s.mobs) ok(!m->hitch, "a dog still in harness");
    const Sim b(s.save());
    bool kept = false;
    for (auto& [i, m] : b.mobs)
      if (m->k == "dogsled" && m->inv.size() == 40) kept = true;
    ok(kept, "a save loses the sled");
  }
  {
    int few = 999, all = 0;
    double nearest = 0;
    for (int seed : {7, 9, 11, 42, 90210}) {
      World w(seed);
      int n = 0;
      double b = 1e9;
      for (const Node& q : w.nodes)
        if (q.name() == "coal") {
          n++;
          b = std::min(b, dist(q.x, q.z, w.start.x, w.start.z));
        }
      few = std::min(few, n);
      all += n;
      nearest = std::max(nearest, b);
    }
    std::printf("  coal: %d seams in the poorest valley, %d on average, the first at most %.0f m from the beach\n", few, all / 5, nearest);
    ok(few > 60 && nearest < 90, "too little coal");
  }
  {
    double worst = 0, low = 9;
    for (int seed : {7, 42, 90210, 5}) {
      SnowField F;
      for (double t = .36; t < 24; t += .002) {
        const Weather w = weatherAt(seed, t);
        F.step(.002, w.snow > .06 ? w.snow : 0, w.wind, w.kind == Sky::Blizzard, thawAt(seed, t));
        worst = std::max(worst, F.deep);
        if (t > 5 && t < 9) low = std::min(low, F.deep);
      }
    }
    std::printf("  snow: at most %.0f cm, down to %.0f cm between the storms\n", worst * 100, low * 100);
    ok(worst < .9 && low < .15, "the snow never goes");
    Den e = den(7);
    Sim& q = *e.s;
    const Vec2d o = seg(q, {66, 236});
    q.st.snow.deep = .9;
    const double was = q.st.drift(o.x + 3, o.z);
    q.addStruct("hearth", o.x, o.z, 0, {}, true);
    ok(was > .5 && q.st.drift(o.x + 3, o.z) < .32 && q.st.drift(o.x + 18, o.z) > .4, "a home is buried");
  }
  {
    Den e = den(9);
    Sim& q = *e.s;
    Player& u = *e.p;
    Mob& m = q.spawn("elkhound", u.x + 1.5, u.z);
    const int id = m.id;
    for (Stack& i : u.inv) i.clear();
    addItem(u.inv, "meat", 12);
    u.h = 0;
    for (int i = 0; i < 12 && q.mob(id); i++) {
      q.mob(id)->x = u.x + 1.5;
      q.mob(id)->z = u.z;
      q.cmd("a", J::obj({{"c", "use"}, {"k", "mob"}, {"id", id}}));
      q.drain();
    }
    bool dog = false;
    for (auto& [i, k] : q.mobs)
      if (k->k == "dog" && k->own == "a") dog = true;
    ok(dog, "a lost husky is never won");
  }
}
/** houses on hillsides: they stand on something, and the door can be reached */
static void hill() {
  int tried = 0, stood = 0, stairs = 0, climbed = 0, came = 0, out = 0, beasts = 0;
  double tall = 0;
  std::map<Str, int> why;
  for (int seed : {7, 9, 42, 11}) {
    Den d = den(seed);
    Sim& s = *d.s;
    WorldState& st = s.st;
    const World& w = *s.world;
    Rng R(seed * 31);
    for (int n = 0; n < 900 && tried < 160; n++) {
      const int cx = (int)((R() - .5) * 150), cz = (int)((R() - .5) * 150);
      const double x = cx * 2 + 1, z = cz * 2 + 1, sl = w.slope(x, z);
      if (sl < .15 || sl > .62 || w.height(x, z) < 1.5) continue;
      bool clear = true;
      w.near(x, z, 7, [&](const Node& q) {
        if (q.d->block) clear = false;
      });
      st.structsNear(x, z, 9, [&](const Struct&) { clear = false; });
      for (const Poi& q : w.pois)
        if (dist(q.x, q.z, x, z) < 16) clear = false;
      if (!clear) continue;
      tried++;
      std::vector<const Struct*> f;
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 2; j++) {
          const Placed p = st.place("floor", x + i * 2, z + j * 2, 0, 0);
          const Bed b{p.x, p.z, p.y};
          if (p.ok) f.push_back(s.addStruct("floor", p.x, p.z, p.r, {}, true, &b));
          else why[p.why]++;
        }
      if (f.size() < 4) continue;
      stood++;
      for (const Struct* q : f) {
        double lo = 1e9;
        for (int a : {-1, 1})
          for (int b : {-1, 1}) lo = std::min(lo, w.height(q->x + a, q->z + b));
        tall = std::max(tall, q->y - lo);
        ok(q->y - lo < 5.2, "a floor stands on stilts");
      }
      // a door on every open side in turn: whatever the hill does, somebody must be able to walk in and out
      for (const Struct* q : f)
        for (int e = 0; e < 4; e++) {
          static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
          if (st.floorAt(q->x + DX[e] * 2, q->z + DZ[e] * 2)) continue;
          const Placed p = st.place("wall_door", q->x + DX[e] * .95, q->z + DZ[e] * .95, 0, 0);
          if (!p.ok) continue;
          Struct a;
          a.open = true;
          const Bed bd{p.x, p.z, p.y};
          const int id = s.addStruct("wall_door", p.x, p.z, p.r, a, true, &bd)->id;
          st.get(id)->open = true;
          st.version++;
          int steps = 0;
          for (const Stoop& o : st.stoops())
            if (o.id == id) steps = o.n;
          const double far = std::max(1.4, steps * RUN + 1.0), ox = p.x + DX[e] * far, oz = p.z + DZ[e] * far;
          if (w.height(ox, oz) < .3 || w.slope(ox, oz) > .9) {
            s.removeStruct(id);
            continue;
          }
          bool rock = false;
          w.near((ox + p.x) / 2, (oz + p.z) / 2, far * .6 + 1.2, [&](const Node& k) {
            if (k.d->block) rock = true;
          });
          if (rock || w.height(ox, oz) > q->y + .75) {
            s.removeStruct(id);
            continue;
          }
          stairs++;
          climbed += steps > 1;
          Pos m{ox, oz, st.ground(ox, oz)};
          for (int k = 0; k < 220 && !st.floorAt(m.x, m.z); k++)
            m = st.move(m.x, m.z, -DX[e] * .07 + (p.x - m.x) * .06 * (DX[e] ? 0 : 1), -DZ[e] * .07 + (p.z - m.z) * .06 * (DZ[e] ? 0 : 1),
                        .3, false, m.y);
          const bool in = st.floorAt(m.x, m.z) && std::fabs(m.y - q->y - FLOOR_TOP) < .02;
          came += in;
          if (!in && came < stairs - 6)
            std::printf("  stuck at a door %.2f above the ground, %d steps, seed %d\n", q->y - w.height(ox, oz), steps, seed);
          m = {q->x, q->z, q->y + FLOOR_TOP};
          for (int k = 0; k < 220 && dist(m.x, m.z, q->x, q->z) < 1 + far - .2; k++)
            m = st.move(m.x, m.z, DX[e] * .07, DZ[e] * .07, .3, false, m.y);
          out += dist(m.x, m.z, q->x, q->z) > 1.5 && std::fabs(m.y - st.ground(m.x, m.z)) < .7;
          Pos b{ox, oz, st.ground(ox, oz)};
          for (int k = 0; k < 220 && !st.floorAt(b.x, b.z); k++) b = st.moveMob(b.x, b.z, -DX[e] * .07, -DZ[e] * .07, .3);
          beasts += st.floorAt(b.x, b.z) != nullptr;
          s.removeStruct(id);
        }
      std::vector<int> l;
      for (const Struct* q : f) l.push_back(q->id);
      if (n % 3)
        for (int i : l) s.removeStruct(i);
    }
  }
  std::printf(
      "  %d sites on slopes, %d built on, floors up to %.1f m above the ground; %d doors, %d with steps; %d walked in, %d walked out, %d beasts followed\n",
      tried, stood, tall, stairs, climbed, came, out, beasts);
  for (const auto& [t, k] : why) std::printf("  %d times: %s\n", k, t.c_str());
  ok(stood > tried * .6, "hillsides cannot be built on");
  ok(climbed > 40, "no door ever got steps");
  ok(came >= stairs * .97 && out >= stairs * .97, "doors nobody can use");
  {
    Den d = den(9);
    Sim& s = *d.s;
    WorldState& st = s.st;
    const World& w = *s.world;
    Player& p = *d.p;
    int made = 0;
    for (const auto& [k, f] : std::map<int, Struct*>(st.floors.begin(), st.floors.end()))
      for (int e = 0; e < 4 && made < 3; e++) {
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        const Placed q = st.place("steps", f->x + DX[e] * .95, f->z + DZ[e] * .95, 0, 0);
        if (!q.ok) continue;
        const Bed b0{q.x, q.z, q.y};
        const int id = s.addStruct("steps", q.x, q.z, q.r, {}, true, &b0)->id;
        const double g0 = st.ground(q.x + DX[e] * .4, q.z + DZ[e] * .4);
        ok(g0 > w.height(q.x + DX[e] * .4, q.z + DZ[e] * .4) + .1, "steps that are not there");
        const Sim b(s.save());
        ok(!b.st.stoops().empty(), "a save forgets the steps");
        made++;
        s.removeStruct(id);
      }
    (void)p;
    ok(st.place("steps", 200, 200, 0, 0).ok == false, "steps without a floor");
  }
}
/** what lies in the rock and what is made of it; cups and bowls; the field book */
static void metal() {
  {
    std::map<Str, int> few;
    std::map<Str, double> far;
    for (int seed : {7, 9, 11, 42, 90210, 5}) {
      World w(seed);
      std::map<Str, int> n;
      std::map<Str, double> b;
      for (const Node& q : w.nodes) {
        n[q.name()]++;
        auto i = b.try_emplace(q.name(), 1e9).first;
        i->second = std::min(i->second, dist(q.x, q.z, w.start.x, w.start.z));
      }
      for (const char* k : {"copper", "tinstone", "silverlead", "soapstone", "garnetrock", "quartz", "flintrock", "claybank"}) {
        few[k] = few.count(k) ? std::min(few[k], n[k]) : n[k];
        far[k] = std::max(far[k], b.count(k) ? b[k] : 999.);
      }
      for (int i = w.vein0; i < (int)w.nodes.size(); i++) ok(!w.isWater(w.nodes[i].x, w.nodes[i].z), "ore under water");
    }
    for (const auto& [k, n] : few) std::printf("  %s: at least %d in a valley, the first within %.0f m\n", k.c_str(), n, far[k]);
    for (const char* k : {"copper", "tinstone", "claybank"}) ok(few[k] >= 10 && far[k] < 110, Str(k) + " is too far or too rare");
    for (const char* k : {"silverlead", "quartz", "garnetrock", "soapstone", "flintrock"}) ok(few[k] >= 4, Str(k) + " is too rare");
  }
  Den d = den(9);
  Sim& s = *d.s;
  Player& p = *d.p;
  s.force = Sky::Clear;
  p.pack = 4;
  p.inv.assign(56, {});
  auto put = [&](const char* t, double u, double v) { return s.addStruct(t, p.x + u, p.z + v, 0, {}, true)->id; };
  auto make = [&](const char* r) {
    s.cmd("a", J::obj({{"c", "craft"}, {"r", r}, {"n", 1}}));
    for (int i = 0; i < 120 && p.hasJob; i++) s.step(.1);
    s.drain();
  };
  put("smeltpit", 1.6, 0);
  put("potwheel", -1.6, 0);
  put("pitkiln", 0, 2.2);
  put("workbench", 0, -2.2);
  addItem(p.inv, "copperore", 6);
  addItem(p.inv, "tinore", 2);
  addItem(p.inv, "coal", 6);
  for (int i = 0; i < 3; i++) make("copper");
  make("tinbar");
  ok(countItem(p.inv, "copper") == 3 && countItem(p.inv, "tinbar") == 1, "the pit smelts nothing");
  make("bronze");
  ok(countItem(p.inv, "bronze") == 4, "no bronze");
  addItem(p.inv, "leather", 1);
  make("bronzesword");
  ok(!countItem(p.inv, "bronzesword"), "cast without a mould");
  addItem(p.inv, "soapstone", 3);
  make("mould");
  make("bronzesword");
  ok(countItem(p.inv, "bronzesword") == 1 && countItem(p.inv, "mould") == 1 && countItem(p.inv, "bronze") == 1,
     "a sword and the mould kept");
  addItem(p.inv, "clay", 5);
  addItem(p.inv, "stick", 6);
  for (const char* q : {"rawcup", "rawbowl", "rawjug", "claycup", "claybowl", "clayjug"}) make(q);
  ok(countItem(p.inv, "claycup") && countItem(p.inv, "claybowl") && countItem(p.inv, "clayjug"), "the potter makes nothing");
  auto eat = [&](const char* what, bool vessels) {
    p.inv.assign(56, {});
    addItem(p.inv, what, 1);
    if (vessels) {
      addItem(p.inv, "silvercup", 1);
      addItem(p.inv, "silverbowl", 1);
    }
    p.food = p.water = 10;
    p.heat = 0;
    p.hp = 60;
    s.cmd("a", J::obj({{"c", "item"}, {"i", 0}}));
    s.drain();
    return std::pair{p.food, p.heat};
  };
  const auto a = eat("stew", false), b = eat("stew", true), t0 = eat("tea", false), t1 = eat("tea", true);
  ok(b.first > a.first * 1.15, "a bowl does nothing");
  ok(t1.second > t0.second * 1.6, "a cup does nothing");
  bool sick = false;
  for (int i = 0; i < 60; i++) {
    eat("meat", true);
    if (p.hp < 60) sick = true;
  }
  ok(!sick, "silver lets one be sick");
  p.inv.assign(56, {});
  addItem(p.inv, "copperflask", 1);
  auto sip = [&] {
    p.water = 20;
    s.cmd("a", J::obj({{"c", "item"}, {"i", 0}}));
    s.drain();
    return p.water > 30;
  };
  int n = 0;
  while (n < 20 && sip()) n++;
  ok(n == 6, "a flask of " + std::to_string(n));
  Struct f;
  f.lit = true;
  f.fuel = 300;
  s.addStruct("campfire", p.x + 1.2, p.z + 1.2, 0, f, true);
  ok(!sip() && sip(), "a fire does not fill the flask");
  {
    bool wrote = false;
    int told = 0;
    for (int i = 0; i < BY_HEART + 1; i++) {
      Mob& m = s.spawn("fox", p.x + 2, p.z);
      s.hurtMob(m, 999, &p, 0);
      for (const J& j : s.drain()) {
        if (j["m"].str() == "field" && j["k"]["fox"].i() == i + 1) told++;
        if (j["m"].str() == "fx" && j["k"].str() == "page") wrote = true;
      }
    }
    ok(wrote && told == BY_HEART + 1, "the field book stays empty");
    Mob& m = s.spawn("wolf", p.x + 2, p.z);
    s.hurtMob(m, 999, nullptr, 0);
    s.drain();
    ok(!s.stat("fb_wolf"), "a page for a beast nobody brought down");
    const Sim z(s.save());
    ok(z.stat("fb_fox") == BY_HEART + 1, "a save tears pages out");
    J old = s.save();
    J st = J::obj();
    st.set("k_hare", 3);
    old.set("stats", st);
    const Sim y(old);
    ok(y.stat("fb_hare") == 3, "an older winter forgets what was hunted");
  }
  for (const auto& [k, m] : D.mobs.list)
    if (m.mood != "boss" && m.mood != "none" && !m.mood.empty()) ok(D.beast(k) != nullptr, "no page for " + k);
  for (const Beast& b : D.beasts)
    ok(D.mobs.has(b.k) && !b.life.empty() && !b.food.empty() && !b.signs.empty() && !b.you.empty() && !b.fact.empty(),
       "a thin page: " + b.k);
}
/** 2.9: a quiver without a bottom, a chosen arrow, sleep on purpose, weapons that come home, upgrades that stay, and the sauna */
static void north() {
  std::printf("quiver, sleep, thrown and home, smith, sauna\n");
  auto cmd = [](Sim& s, Player& p, const J& c) { s.cmd(p.id, c); };
  auto slot = [](Player& p, const Str& i) {
    for (size_t k = 0; k < p.inv.size(); k++)
      if (p.inv[k] && p.inv[k].i == i) return (int)k;
    return -1;
  };
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    well(p);
    s.force = Sky::Clear;
    for (Stack& q : p.inv) q.clear();
    addItem(p.inv, "bow", 1);
    s.give(p, "arrow", 60);
    run(s, .5);
    ok(countItem(p.inv, "arrow") == 60 && countItem(p.qv, "arrow") == 0, "without a quiver arrows stay in the pack");
    int used = 0;
    for (const Stack& q : p.inv) used += (bool)q;
    ok(used == 2, "sixty arrows take one place");
    addItem(p.inv, "quiver", 1);
    cmd(s, p, J::obj({{"c", "item"}, {"i", slot(p, "quiver")}}));
    run(s, .5);
    ok(p.eq[NECK] && p.eq[NECK].i == "quiver" && countItem(p.qv, "arrow") == 60 && !countItem(p.inv, "arrow"),
       "arrows go into the quiver by themselves");
    s.give(p, "arrow", 900);
    s.give(p, "ironarrow", 500);
    s.give(p, "steelbolt", 300);
    s.give(p, "stone", 3);
    ok(countItem(p.qv, "arrow") == 960 && countItem(p.qv, "ironarrow") == 500 && countItem(p.qv, "steelbolt") == 300 &&
           countItem(p.inv, "stone") == 3,
       "a quiver holds hundreds of each kind");
    ok(weight(p.inv) < 5, "what is in the quiver weighs nothing");
    s.give(p, "arrow", 100);
    ok(countItem(p.qv, "arrow") == 999 && countItem(p.inv, "arrow") == 61, "999 of a kind, the rest goes into the pack");
    s.dropItem("ironarrow", 7, p.x, p.z);
    run(s, 1);
    ok(countItem(p.qv, "ironarrow") == 507, "arrows picked up go into the quiver");
    p.h = slot(p, "bow");
    for (int i = 0; i < 6; i++) s.step(.1);
    auto shootOne = [&] {
      const int a = countItem(p.qv, "arrow"), b = countItem(p.qv, "ironarrow");
      run(s, 1);
      cmd(s, p, J::obj({{"c", "shoot"}, {"a", 0}, {"pow", 1}}));
      return a > countItem(p.qv, "arrow") ? Str("arrow") : b > countItem(p.qv, "ironarrow") ? Str("ironarrow") : Str();
    };
    ok(shootOne() == "ironarrow", "the best arrow goes first when nothing is chosen");
    cmd(s, p, J::obj({{"c", "ammo"}, {"i", "arrow"}}));
    ok(p.am[0] == "arrow" && shootOne() == "arrow", "the chosen arrow goes on the string");
    cmd(s, p, J::obj({{"c", "ammo"}, {"i", "steelbolt"}}));
    ok(p.am[0] == "arrow" && p.am[1] == "steelbolt", "bolts are chosen apart from arrows");
    cmd(s, p, J::obj({{"c", "ammo"}, {"i", "log"}}));
    ok(p.am[0] == "arrow" && p.am[1] == "steelbolt", "a log is not an arrow");
    {
      Sim b(J::parse(s.save().dump()), s.world);
      Player& q = *b.player("a");
      ok(countItem(q.qv, "ironarrow") == countItem(p.qv, "ironarrow") && q.am[0] == "arrow" && q.am[1] == "steelbolt",
         "the quiver comes back from a save");
    }
    Struct box;
    box.hasInv = true;
    box.inv.resize(12);
    Struct* c = s.addStruct("chest", p.x + 1.5, p.z, 0, std::move(box));
    const int iron = countItem(p.qv, "ironarrow");
    int k = -1;
    for (size_t i = 0; i < p.qv.size(); i++)
      if (p.qv[i] && p.qv[i].i == "ironarrow") k = (int)i;
    if (c) {
      cmd(s, p, J::obj({{"c", "quick"}, {"a", "v"}, {"b", "s" + std::to_string(c->id)}, {"i", k}}));
      ok(countItem(p.qv, "ironarrow") == 0 && countItem(s.st.get(c->id)->inv, "ironarrow") == iron, "arrows can be put into a chest");
      cmd(s, p, J::obj({{"c", "loot"}, {"a", "s" + std::to_string(c->id)}}));
      ok(countItem(p.qv, "ironarrow") == iron, "and taken out again, straight into the quiver");
    } else ok(false, "no room for a chest");
    cmd(s, p, J::obj({{"c", "unequip"}, {"e", "neck"}}));
    run(s, .5);
    int all = countItem(p.inv, "arrow");
    ok(!p.eq[NECK] && all >= 1000 && countItem(p.qv, "arrow") == 0, "taken off, the quiver empties into the pack");
    for (Stack& q : p.inv)
      if (!q) {
        q.i = "stone";
        q.n = 20;
      }
    const int before = countItem(p.inv, "ironarrow") + countItem(p.qv, "ironarrow");
    run(s, 2);
    ok(countItem(p.inv, "ironarrow") + countItem(p.qv, "ironarrow") == before, "no arrow is ever lost");
  }
  {
    Den d = den(7);
    Sim& s = *d.s;
    Player& p = *d.p;
    well(p);
    s.force = Sky::Clear;
    Vec2d at;
    if (house(s, p, 1, &at)) {
      int bed = 0;
      for (const auto& [id, q] : s.st.structs)
        if (q->t == "bed") bed = id;
      const Struct& b = *s.st.get(bed);
      s.flags["visit"] = 99; /* nobody sniffs at the door tonight */
      s.t = 3.35;
      p.rest = 100;
      p.x = b.x;
      p.z = b.z + 1.3;
      p.y = b.y;
      auto lie = [&] {
        p.x = b.x;
        p.z = b.z + 1.3;
        cmd(s, p, J::obj({{"c", "use"}, {"k", "struct"}, {"id", bed}}));
      };
      lie();
      ok(p.sleep == bed && p.until > s.t, "a rested man may lie down in broad daylight");
      ok(isNight(p.until), "and wakes when it is dark");
      const double u = p.until;
      for (int i = 0; i < 9000 && p.sleep; i++) {
        well(p);
        s.step(.1);
      }
      s.drain();
      ok(!p.sleep && isNight(s.t) && std::fabs(s.t - u) < .02, fmt("he does wake in the dark: %.3f, meant %.3f", s.t, u));
      std::printf("  lay down at %.1f, woke at %.1f\n", .35 * 24, hourOf(s.t));
      s.t = 5.3;
      lie();
      for (const char* k : {"morning", "noon", "midnight", "night"}) {
        cmd(s, p, J::obj({{"c", "until"}, {"k", k}}));
        ok(p.until > s.t && p.until < s.t + 1.7, Str("the hour for waking lies ahead: ") + k);
      }
      cmd(s, p, J::obj({{"c", "until"}, {"k", "noon"}}));
      ok(std::fabs(hourOf(p.until) - 12) < .01, "noon is noon");
      cmd(s, p, J::obj({{"c", "wake"}}));
      ok(!p.sleep && !p.until, "one can always get up");
      s.t = 6.95;
      p.rest = 20;
      lie();
      for (int i = 0; i < 20000 && p.sleep; i++) {
        p.hp = p.food = p.water = p.warm = 95;
        s.step(.1);
      }
      s.drain();
      ok(!p.sleep && p.rest > 95, fmt("a tired one still sleeps until rested: %.2f at %.2f", p.rest, s.t));
    } else ok(false, "no room for a house");
  }
  for (const char* w : {"hookaxe", "ravenaxe", "homehammer", "thunderer"}) {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    well(p);
    s.force = Sky::Clear;
    {
      const Vec2d c = seg(s, {p.x, p.z});
      p.x = c.x;
      p.z = c.z;
      p.y = s.st.ground(p.x, p.z);
    }
    for (Stack& q : p.inv) q.clear();
    addItem(p.inv, w, 1);
    p.h = 0;
    const double far = ITEM(w).home;
    double a = 0;
    for (int i = 0; i < 24; i++) {
      bool open = true;
      const double b = i * PI / 12;
      for (double r = 1; r < 8; r += .5) {
        const double x = p.x + m::sin(b) * r, z = p.z + m::cos(b) * r;
        if (std::fabs(s.st.ground(x, z) - p.y) > .8) open = false;
        s.world->near(x, z, 2.4, [&](const Node& n) {
          if (n.d->block) open = false;
        });
      }
      if (open) {
        a = b;
        break;
      }
    }
    Mob& m = s.spawn("moose", p.x + m::sin(a) * 6, p.z + m::cos(a) * 6);
    m.hp = 5000;
    m.st = "idle";
    Mob& o = s.spawn("moose", p.x + m::sin(a) * 6 + m::cos(a) * 3.4, p.z + m::cos(a) * 6 - m::sin(a) * 3.4);
    o.hp = 5000;
    const int mid = m.id, oid = o.id;
    auto hold = [&] {
      for (int id : {mid, oid})
        if (Mob* q = s.mob(id)) {
          q->st = "idle";
          q->v = 0;
        }
    };
    s.drain();
    cmd(s, p, J::obj({{"c", "shoot"}, {"a", a}, {"id", mid}}));
    ok(p.away > 0 && p.inv[0] && p.inv[0].i == w, Str(w) + " leaves the hand but not the pack");
    const double x0 = s.mob(mid)->hp;
    cmd(s, p, J::obj({{"c", "shoot"}, {"a", a}, {"id", mid}}));
    double out = 0, back = 0, T = 0;
    for (; T < 7 && p.away; T += .05) {
      hold();
      s.step(.05);
      const double h = s.mob(mid) ? s.mob(mid)->hp : 0;
      if (h < x0 && !out) out = x0 - h;
      else if (out && x0 - h > out + 1) back = x0 - h - out;
    }
    s.drain();
    ok(out > 10, Str(w) + " bites on the way out");
    ok(!p.away && T < 3, Str(w) + " comes home");
    std::printf("  %-10s %3.0f out, %3.0f back, %.2f s, reach %.0f m\n", w, out, back, T, far);
    if (ITEM(w).storm) ok(s.mob(oid)->hp < 5000, "lightning leaps to the next");
    for (int q = 0; q < 6; q++) {
      p.cd = 0;
      p.stam = 90;
      cmd(s, p, J::obj({{"c", "shoot"}, {"a", a + PI}, {"x", p.x - m::sin(a) * 4}, {"z", p.z - m::cos(a) * 4}}));
      run(s, 2);
    }
    ok(p.inv[0].d < ITEM(w).dur, "it wears like anything else");
    p.cd = 0;
    cmd(s, p, J::obj({{"c", "shoot"}, {"a", a + PI}, {"x", p.x - m::sin(a) * 9}, {"z", p.z - m::cos(a) * 9}}));
    ok(p.away > 0, "and it can be thrown again");
    s.leave("a");
    ok(!p.away, "whoever leaves takes it along");
    run(s, 1);
  }
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    well(p);
    for (Stack& q : p.inv) q.clear();
    addItem(p.inv, "steelsword", 1);
    p.pack = 4;
    p.inv.resize(packSlots(4));
    for (const char* i : {"stone", "tallow", "leather", "iron", "bone", "nails", "resin", "steel", "plank", "rope"})
      for (int k = 0; k < 2; k++) addItem(p.inv, i, 10);
    Struct f;
    s.addStruct("forge", p.x + 1.6, p.z, 0, f, true);
    for (auto& [id, q] : s.st.structs)
      if (q->t == "forge") q->up = {"anvil"};
    for (const char* u : {"honed", "grip", "light", "riveted", "barbed", "steeled"}) cmd(s, p, J::obj({{"c", "mod"}, {"i", 0}, {"u", u}}));
    s.drain();
    const auto& u = p.inv[0].u;
    auto in = [&](const char* q) { return std::find(u.begin(), u.end(), q) != u.end(); };
    ok(in("grip") && in("light") && in("riveted") && in("barbed") && in("steeled"), "one improvement does not push out another");
    ok(!in("honed"), "steel goes over the honed edge");
    const Gear G = gear(p.inv[0]);
    std::printf("  steel sword with all of it: %.0f damage, a blow every %.2f s\n", G.dmg, G.spd);
    addItem(p.inv, "hookaxe", 1);
    int k = slot(p, "hookaxe");
    cmd(s, p, J::obj({{"c", "mod"}, {"i", k}, {"u", "steeled"}}));
    ok(p.inv[k].u.size() == 1, "a homing axe can be improved like an axe");
  }
  for (const char* w : {"saunahut", "barrelsauna", "smokesauna", "tentsauna"}) {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    well(p);
    s.force = Sky::Clear;
    {
      const Vec2d c = seg(s, {p.x, p.z});
      p.x = c.x;
      p.z = c.z + 2.4;
      p.y = s.st.ground(p.x, p.z);
      Struct f;
      f.fuel = 900;
      f.lit = true;
      s.addStruct(w, c.x, c.z, 0, f, true);
    }
    int id = 0;
    for (const auto& [i, q] : s.st.structs)
      if (q->t == w) id = i;
    Struct& f = *s.st.get(id);
    ok(places(f).empty(), "nobody cooks in a sauna");
    double warm = 0;
    while (warm < 400 && saunaHeat(f.res, f.resin) < 76) {
      s.step(.1);
      warm += .1;
      well(p);
    }
    ok(warm < (f.d->steam.quick < 1 ? 240 : 130), Str(w) + " gets hot");
    addItem(p.inv, "birchwhisk", 1);
    p.a = "sit";
    cmd(s, p, J::obj({{"c", "sauna"}, {"do", "in"}, {"id", id}}));
    ok(p.bath == id, Str(w) + ": one can go in");
    p.x = f.x;
    p.z = f.z;
    double T = 0, top = 0, w0 = p.water;
    for (; T < 240 && p.glow < f.d->steam.most - .001; T += .1) {
      p.x = f.x;
      p.z = f.z;
      p.water = std::max(p.water, 40.);
      if (saunaHeat(f.res, f.resin) < 88) cmd(s, p, J::obj({{"c", "sauna"}, {"do", "ladle"}}));
      cmd(s, p, J::obj({{"c", "sauna"}, {"do", "whisk"}, {"q", .8}}));
      f.fuel = std::max(f.fuel, 300.);
      s.step(.1);
      top = std::max(top, saunaHeat(f.res, f.resin));
    }
    (void)w0;
    ok(p.bath == id && p.glow >= f.d->steam.most - .01 && T < 120, Str(w) + ": the whole way in two minutes");
    const double st0 = 0;
    (void)st0;
    cmd(s, p, J::obj({{"c", "sauna"}, {"do", "out"}}));
    s.drain();
    ok(!p.bath && p.bliss == std::floor(f.d->steam.most) && p.blissT > s.t + .3 && s.afterglow(p) > 0,
       Str(w) + " leaves its warmth in you");
    const double bl = p.bliss, till = p.blissT;
    std::printf("  %-12s hot after %3.0f s, full after %3.0f s, %3.0f degrees at most, lasts %.1f days\n", w, warm, T, top, till - s.t);
    p.x = f.x;
    p.z = f.z + 3;
    p.y = s.st.ground(p.x, p.z);
    s.st.snow.deep = .3;
    p.f |= F_DODGE;
    s.step(.1);
    ok(p.bliss == bl + 1 && p.blissT > till, "straight into the snow is worth a step more");
    p.f = 0;
    s.step(.1);
    const double b2 = p.bliss;
    p.f |= F_DODGE;
    s.step(.1);
    ok(p.bliss == b2, "but only once");
    p.f = 0;
    {
      Sim b(J::parse(s.save().dump()), s.world);
      ok(b.afterglow(*b.player("a")) == p.bliss, "the glow is kept in a save");
    }
    s.t = p.blissT + .01;
    ok(s.afterglow(p) == 0, "and passes in the end");
  }
  {
    Den d = den(9);
    Sim& s = *d.s;
    Player& p = *d.p;
    well(p);
    Struct f;
    s.addStruct("saunahut", p.x, p.z - 2, 0, f, true);
    int id = 0;
    for (const auto& [i, q] : s.st.structs)
      if (q->t == "saunahut") id = i;
    cmd(s, p, J::obj({{"c", "sauna"}, {"do", "in"}, {"id", id}}));
    for (int i = 0; i < 300; i++) {
      p.x = s.st.get(id)->x;
      p.z = s.st.get(id)->z;
      cmd(s, p, J::obj({{"c", "sauna"}, {"do", "ladle"}}));
      cmd(s, p, J::obj({{"c", "sauna"}, {"do", "whisk"}, {"q", 1}}));
      s.step(.1);
    }
    ok(p.glow < .05, "a cold sauna does nothing");
    s.takeAway(id);
    s.step(.1);
    ok(!p.bath, "nobody sits in a sauna that is gone");
  }
  for (const auto& [k, b] : D.build.list)
    if (b.hasFire && b.station == "fire") {
      Struct f;
      f.t = k;
      f.d = &b;
      const auto l = places(f);
      ok(std::count(l.begin(), l.end(), Str("pot")) == 1, "a place for the pot: " + k);
      if (!b.dish.empty())
        for (const auto& [h, q] : b.dish)
          for (const auto& c : q) ok(std::fabs(c[0]) < b.box[0] + .2 && c[1] > .3 && c[1] < 1.6, "food hangs over the fire of " + k);
    }
}
static void fuzz(int seed, int steps) {
  Den d = den(seed, seed % 3 == 0 ? "cosy" : seed % 3 == 1 ? "normal" : "fimbul");
  Sim& s = *d.s;
  s.join("b", "Bo", 1, 0, "bjorn");
  Rng R((uint32_t)seed * 977 + 5);
  auto pick = [&](size_t n) { return n ? (int)std::min<size_t>(n - 1, (size_t)(R() * n)) : 0; };
  const std::vector<Str> ids{"a", "b"};
  if (seed % 2) house(s, *d.p, 2);
  s.bump("ailu");
  s.t = 1 + R() * 9;
  for (int i = 0; i < steps; i++) {
    const Str id = ids[pick(2)];
    Player& p = *s.player(id);
    if (R() < .02) {
      well(p);
      if (p.dead) s.cmd(id, J::obj({{"c", "respawn"}}));
    }
    if (R() < .03) {
      const Poi& q = s.world->pois[pick(s.world->pois.size())];
      p.x = q.x + 4;
      p.z = q.z + 4;
      p.y = s.st.stand(p.x, p.z, 99);
    }
    if (R() < .02) {
      const auto& l = s.world->lay.ponds;
      if (!l.empty()) {
        const Round& q = l[pick(l.size())];
        p.x = q.x * s.world->lay.flip + (R() - .5) * q.r * 2;
        p.z = q.z + (R() - .5) * q.r * 2;
        p.y = s.st.stand(p.x, p.z, 99);
      }
    }
    if (R() < .05) s.give(p, D.items.list[pick(D.items.size())].first, 1 + pick(12), -1, true);
    if (R() < .004) { s.camp.nextEvent = 0; }
    if (R() < .004) s.t += R() * .3;
    if (R() < .0025) {
      s.court.nextSide = 0;
      s.court.summon(D.bosses.list[pick(D.bosses.size())].first, p.x + 4, p.z);
    }
    if (R() < .01) s.spawn(D.mobs.list[pick(D.mobs.size())].first, p.x + R() * 10 - 5, p.z + R() * 10 - 5).tgt = id;
    if (R() < .02) {
      std::vector<Mob*> l;
      for (auto& [k, m] : s.mobs)
        if (m->k == "crew") l.push_back(m.get());
      if (!l.empty()) {
        Mob& m = *l[pick(l.size())];
        p.x = m.x + 1;
        p.z = m.z;
        for (const auto& [it, n] : D.crew[(int)m.n].need) s.give(p, it, n, -1, true);
      }
    }
    std::vector<int> st, mo, it;
    s.st.structsNear(p.x, p.z, 7, [&](const Struct& q) { st.push_back(q.id); });
    for (auto& [k, m] : s.mobs)
      if (dist(m->x, m->z, p.x, p.z) < 9) mo.push_back(k);
    for (auto& [k, g] : s.st.items)
      if (dist(g.x, g.z, p.x, p.z) < 6) it.push_back(k);
    auto one = [&](std::vector<int>& l) { return l.empty() ? pick(500) : l[pick(l.size())]; };
    J c = J::obj();
    switch (pick(34)) {
      case 31: {
        GrowSpec g;
        g.plan = GROWS[pick(GROWS.size())].id;
        g.w = pick(9) - 1;
        g.d = pick(8) - 1;
        g.light = pick(5) - 1;
        g.whole = pick(2);
        g.out = pick(2);
        g.way = pick(2) ? "wall_door" : pick(2) ? "none" : "wall_arch";
        const double x = p.x + (R() - .5) * 14, z = p.z + (R() - .5) * 14;
        if (pick(3)) // often enough somebody can pay for it
          for (const auto& [i, n] : grow(s.st, g, x, z, p.y).cost) s.give(p, i, n, -1, true);
        c = J::obj({{"c", "grow"}, {"x", x}, {"z", z}, {"s", g.json()}});
        break;
      }
      case 32: {
        const Struct* q = s.st.get(one(st));
        const auto to = q ? recast(q->t) : std::vector<Str>{};
        if (to.empty()) break;
        const Str t = to[pick(to.size())];
        for (const auto& [i, n] : BUILD(t).cost) s.give(p, i, n, -1, true);
        c = J::obj({{"c", "recast"}, {"id", q->id}, {"to", t}, {"all", pick(2)}});
        break;
      }
      case 33: c = J::obj({{"c", "upgrade"}, {"id", -one(mo)}, {"u", D.upg.list[pick(D.upg.size())].first}}); break;
      case 26: {
        static const char* W[] = {"morning", "noon", "midnight", "night", "rest", "never"};
        c = J::obj({{"c", "until"}, {"k", W[pick(6)]}});
        break;
      }
      case 27: {
        static const char* A[] = {"arrow", "firearrow", "bolt", "steelbolt", "log", "nothing"};
        const char* a = A[pick(6)];
        if (R() < .2 && D.items.has(a)) {
          s.give(p, a, 1 + pick(30));
          if (R() < .3) s.give(p, "quiver", 1);
        }
        c = J::obj({{"c", "ammo"}, {"i", a}});
        break;
      }
      case 28: {
        static const char* W[] = {"in", "in", "out", "ladle", "whisk", "whisk"};
        int hut = one(st);
        for (int q : st)
          if (const Struct* h = s.st.get(q); h && h->d->seat.sauna) hut = q;
        if (R() < .05) {
          static const char* H[] = {"saunahut", "barrelsauna", "smokesauna", "tentsauna"};
          Struct f;
          f.lit = R() < .7;
          f.fuel = 200;
          s.addStruct(H[pick(4)], p.x + 1, p.z + 1, 0, f, true);
        }
        c = J::obj({{"c", "sauna"}, {"do", W[pick(6)]}, {"id", hut}, {"q", R() * 2 - .5}});
        break;
      }
      case 29: {
        static const char* W[] = {"hookaxe", "ravenaxe", "homehammer", "thunderer", "repeater", "warflail"};
        if (R() < .3) {
          p.inv[0].clear();
          p.inv[0].i = W[pick(6)];
          p.inv[0].n = 1;
          p.h = 0;
          s.refresh(p);
        }
        c = J::obj({{"c", "shoot"}, {"a", R() * 6.28}, {"pow", R()}});
        break;
      }
      case 30: c = J::obj({{"c", R() < .5 ? "drop" : "quick"}, {"a", "v"}, {"i", pick(14) - 1}, {"n", pick(20)}}); break;
      case 24: c = R() < .5 ? J::obj({{"c", "renew"}, {"i", pick(24)}}) : J::obj({{"c", "renew"}, {"all", 1}}); break;
      case 25: {
        c = J::obj({{"c", "bigger"}});
        for (Stack& q : p.inv)
          if (R() < .1 && wears(q)) q.d = R() < .5 ? .5 : 0;
        break;
      }
      case 22: {
        std::vector<int> fi;
        s.st.structsNear(p.x, p.z, 4, [&](const Struct& q) {
          if (q.d->hasFire) fi.push_back(q.id);
        });
        c = J::obj({{"c", "cook"},
                    {"id", one(fi)},
                    {"i", pick(7)},
                    {"do", R() < .5   ? "put"
                           : R() < .5 ? "turn"
                                      : "take"},
                    {"r", D.recipes[pick(D.recipes.size())].id}});
        break;
      }
      case 23:
        c = R() < .5 ? J::obj({{"c", "horn"}})
                     : J::obj({{"c", "shoot"},
                               {"a", R() * 6.28},
                               {"pow", R()},
                               {"id", one(mo)},
                               {"x", p.x + R() * 40 - 20},
                               {"y", R() * 20 - 5},
                               {"z", p.z + R() * 40 - 20}});
        break;
      case 0:
      case 1: {
        const double a = R() * 6.28, l = R() * .5;
        s.state(id, {p.x + std::sin(a) * l, p.z + std::cos(a) * l, p.y, a, R() < .5 ? "walk" : "run", pick(8), pick(32)});
        break;
      }
      case 2: {
        int n = -1;
        s.world->near(p.x, p.z, 4, [&](const Node& q) { n = q.id; });
        c = J::obj({{"c", "swing"}, {"a", R() * 6.28}, {"id", n}});
        break;
      }
      case 3: c = J::obj({{"c", "shoot"}, {"a", R() * 6.28}, {"pow", R()}}); break;
      case 4:
      case 5: c = J::obj({{"c", "use"}, {"k", "struct"}, {"id", one(st)}, {"alt", R() < .3 ? 1 : 0}, {"many", 1}}); break;
      case 6: c = J::obj({{"c", "use"}, {"k", "mob"}, {"id", one(mo)}, {"alt", R() < .5 ? 1 : 0}}); break;
      case 7: c = J::obj({{"c", "use"}, {"k", "item"}, {"id", one(it)}}); break;
      case 8: c = J::obj({{"c", "craft"}, {"r", D.recipes[pick(D.recipes.size())].id}, {"n", 1 + pick(3)}}); break;
      case 9:
      case 10:
        c = J::obj({{"c", "build"},
                    {"b", D.build.list[pick(D.build.size())].first},
                    {"x", p.x + R() * 8 - 4},
                    {"z", p.z + R() * 8 - 4},
                    {"r", pick(8)},
                    {"l", pick(3)},
                    {"p", pick(6)}});
        break;
      case 11: c = J::obj({{"c", "demolish"}, {"id", one(st)}}); break;
      case 12: c = J::obj({{"c", "item"}, {"i", pick(24)}}); break;
      case 13: c = J::obj({{"c", "drop"}, {"i", pick(24)}, {"n", 1 + pick(5)}}); break;
      case 14:
        c = J::obj({{"c", "learn"}, {"i", D.perks.list[pick(D.perks.size())].first}});
        p.xp += 40;
        break;
      case 15: c = J::obj({{"c", "talk"}, {"id", one(mo)}, {"o", R() < .5 ? "give" : R() < .5 ? "follow" : "stay"}}); break;
      case 16:
        c = J::obj({{"c", "errand"},
                    {"id", s.camp.tasks.empty() ? 1 : s.camp.tasks[pick(s.camp.tasks.size())].id},
                    {"o", R() < .8 ? "give" : "drop"}});
        break;
      case 17: c = J::obj({{"c", "rest"}, {"i", one(it)}, {"x", p.x + R() * 6}, {"z", p.z + R() * 6}, {"y", p.y}}); break;
      case 18: c = J::obj({{"c", "trade"}, {"i", pick(16)}, {"set", pick(2)}}); break;
      case 19:
        c = J::obj(
            {{"c", "move"}, {"a", "i"}, {"i", pick(24)}, {"b", st.empty() ? Str("i") : "s" + std::to_string(one(st))}, {"j", pick(24)}});
        break;
      case 20: c = J::obj({{"c", "upgrade"}, {"id", one(st)}, {"u", D.upg.list[pick(D.upg.size())].first}}); break;
      default:
        c = R() < .5   ? J::obj({{"c", "wake"}})
            : R() < .5 ? J::obj({{"c", "rite"}, {"id", one(st)}, {"b", D.bosses.list[pick(D.bosses.size())].first}})
                       : J::obj({{"c", R() < .8 ? "mod" : "unset"}, {"i", pick(24)}, {"u", D.mods.list[pick(D.mods.size())].first}});
    }
    if (c.has("c")) s.cmd(id, c);
    s.step(.1);
    const auto out = s.drain();
    (void)out;
    if (i % 40 == 0) {
      s.snapshot();
      for (const Str& q : ids) {
        const Player& w = *s.player(q);
        ok(std::isfinite(w.x + w.z + w.y + w.hp + w.warm + w.food + w.rest + w.xp) && w.hp <= 400 && std::fabs(w.x) < HALF,
           "a number went wrong");
        for (const Stack& k : w.inv)
          if (k) ok(k.n <= ITEM(k.i).stack && D.items.has(k.i), "a stack of " + std::to_string(k.n) + " " + k.i);
      }
      for (auto& [k, m] : s.mobs) ok(std::isfinite(m->x + m->z + m->r + m->hp), "a beast went wrong: " + m->k);
      if (bad > 12) return;
    }
    if (i % 1500 == 1499) {
      const J a = s.save();
      Sim b(a);
      {
        const J z = b.save();
        const Str was = plain(a["structs"]), now = plain(z["structs"]);
        size_t at = 0;
        while (at < was.size() && at < now.size() && was[at] == now[at]) at++;
        ok(was == now,
           "a save changed: " + was.substr(at > 90 ? at - 90 : 0, 160) + "   became   " + now.substr(at > 90 ? at - 90 : 0, 160));
      }
    }
    if (s.over) return;
  }
}
int main(int n, char** v) {
  std::ifstream f(n > 1 ? v[1] : "data/game.json");
  std::stringstream t;
  t << f.rdbuf();
  loadData(t.str());
  const int seeds = n > 2 ? atoi(v[2]) : 4, steps = n > 3 ? atoi(v[3]) : 3000;
  const Str only = n > 4 ? v[4] : "";
  auto want = [&](const char* k) { return only.empty() || only == k; };
  if (want("content")) content();
  if (want("north")) north();
  if (want("needs")) needs();
  if (want("feels")) feels();
  if (want("cold")) cold();
  if (want("storms")) storms();
  if (want("hewing")) hewing();
  if (want("meetings")) meetings();
  if (want("fowl")) fowl();
  if (want("gates")) gates();
  if (want("line")) line();
  if (want("beds")) beds();
  if (want("roofs")) roofs();
  if (want("growing")) growing();
  if (want("outfit")) outfit();
  if (want("pace")) pace();
  if (want("husky")) husky();
  if (want("camping")) camping();
  if (want("crew")) {
    std::printf("crew\n");
    for (int i = 0; i < std::min(3, seeds); i++) crew(7 + i * 31);
  }
  if (want("saga")) {
    std::printf("happenings, legends, errands\n");
    for (int i = 0; i < std::min(3, seeds); i++) saga(5 + i * 17);
  }
  if (want("bosses")) {
    std::printf("great beasts\n");
    bosses();
    smithy();
  }
  if (starts(only, "duels")) {
    if (only.size() > 5) part = only[5] - '0';
    duels();
  }
  if (want("water")) {
    std::printf("land and water\n");
    water();
  }
  if (want("winter")) {
    std::printf("winter\n");
    winter();
  }
  if (want("hands")) {
    std::printf("hands\n");
    hands();
  }
  if (want("kit")) {
    std::printf("rucksacks and worn things\n");
    kit();
  }
  if (want("farm")) {
    std::printf("the homestead\n");
    farm();
  }
  if (want("hill")) {
    std::printf("houses on hillsides\n");
    hill();
  }
  if (want("metal")) {
    std::printf("ore, clay and the field book\n");
    metal();
  }
  if (want("saves")) {
    std::printf("saves\n");
    for (int i = 0; i < std::min(4, seeds); i++) saves(3 + i);
  }
  if (want("fuzz") || starts(only, "fuzz")) {
    std::printf("random orders: %d valleys, %d each\n", seeds, steps);
    const int part_ = starts(only, "fuzz") && only.size() > 4 ? only[4] - '0' : -1;
    for (int i = 0; i < seeds; i++)
      if (part_ < 0 || i % 4 == part_) fuzz(100 + i, steps);
  }
  std::printf("%d checks passed, %d failed\n", good, bad);
  return bad ? 1 : 0;
}
