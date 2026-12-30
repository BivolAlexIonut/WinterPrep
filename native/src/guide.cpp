#include "guide.h"
#include "ui.h"
using namespace pal;
static Str S(int n) { return std::to_string(n); }
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
Guide::Guide(Ui& u) : u(u), g(u.g), k(u.k), c(u.c) {}
struct Lesson {
  const char *id, *title, *text;
  std::vector<std::pair<Str, Str>> keys;
};
static const std::vector<Lesson>& course() {
  static const std::vector<Lesson> L{
      {"walk",
       "Find your feet",
       "Walk a little way over the snow. Packed snow and trails are faster.",
       {{"W A S D", "walk"}, {"Shift", "run"}}},
      {"look",
       "Look around",
       "Turn the view and move closer. You can also hold the right mouse button.",
       {{"Q", "turn"}, {"Wheel", "zoom"}}},
      {"gather",
       "Sticks and stones",
       "Everything begins with these. Walk up to one and pick it up. Follow the red arrow.",
       {{"E", "pick up"}}},
      {"pack", "Open your pack", "All you carry is here, and everything you can make from it.", {{"Tab", "pack"}}},
      {"axe", "Make a stone axe", "Two sticks and two stones, by hand. It is under Tools.", {{"Click", "Stone axe"}}},
      {"hold", "Take it in hand", "The numbers choose what you hold.", {}},
      {"fell",
       "Fell a tree",
       "Stand close, point at the trunk and hold the button down. It falls away from you, and it is heavy.",
       {{"Click", "hold to chop"}}},
      {"fire",
       "Lay a campfire",
       "Four sticks, four stones. Choose Fire, then Campfire, and put it on the ground.",
       {{"B", "build"}, {"Click", "place"}}},
      {"light",
       "Light it",
       "Step up to it and choose what to burn: sticks catch at once, logs last, coal burns fierce. Birch bark or resin is your tinder.",
       {{"E", "tend the fire"}, {"Click", "what to burn"}}},
      {"drink",
       "Something hot",
       "At a burning fire choose Hot water. It melts, it boils, then take it off. Click it in your pack to drink.",
       {{"E", "tend the fire"}, {"Right click", "take it off"}}},
      {"room",
       "Four walls and a roof",
       "The cold comes at night. Lay floor tiles, set a wall on every outer side, one of them with a door, and a roof over each tile.",
       {{"B", "House"}, {"R", "turn"}}},
      {"sleep",
       "Sleep through the dark",
       "A bedroll is under Furnish. Keep a fire burning beside it.",
       {{"B", "Furnish"}, {"E", "sleep"}}}};
  return L;
}
int Guide::steps() { return (int)course().size(); }
int Guide::slotOf(const Str& i) const {
  for (int s = 0; s < 8 && s < (int)g.inv.size(); s++)
    if (g.inv[s] && g.inv[s].i == i) return s + 1;
  return 0;
}
J Guide::json() const {
  J l = J::arr();
  for (const Str& s : seen) l.push(s);
  return J::obj({{"step", step}, {"seen", l}});
}
void Guide::load(const J& j) {
  step = j["step"].i();
  for (const J& s : j["seen"].items()) seen.insert(s.str());
}
void Guide::hear(const J& m) {
  const Str& t = m["m"].str();
  if (t == "fx" && m["p"].str() == g.me && (m["k"].str() == "sip" || m["k"].str() == "eat")) did(m["k"].str() == "sip" ? "drink" : "eat");
  if (t == "skills") did("skills");
}
/** a red arrow over the thing that is meant, or at the edge of the screen toward it */
void Guide::point(double x, double y, double z) {
  if (!u.view || !u.open.empty()) return;
  const View::Dot p = u.view->project(x, y, z);
  const double b = std::fabs(std::sin(k.now * 3.4)) * 9;
  double sx = p.x / c.scale, sy = p.y / c.scale;
  if (p.ok && sx > 20 && sy > 40 && sx < c.W - 20 && sy < c.H - 120) {
    c.shadow({sx - 12, sy - 46 - b, 24, 24}, 12, 10, Col(red, .7));
    c.sign("drop", sx - 15, sy - 50 - b, 30, Col(0xfff3e0));
    c.sign("drop", sx - 12, sy - 47 - b, 24, Col(red));
    return;
  }
  const double a = std::atan2(x - g.x, -(z - g.z)) + u.view->yaw, r = std::min(c.W, c.H) * .3;
  sx = c.W / 2 + std::sin(a) * r * 1.25;
  sy = c.H / 2 - std::cos(a) * r;
  c.disc(sx, sy, 19, Col(red, .92), Col(0xfff3e0), 2);
  c.sign("up", sx - 11, sy - 11, 22, Col(0xffffff), a);
  c.center(S((int)dist(x, z, g.x, g.z)) + " m", sx, sy + 20, 13.5, Col(snow), BOLD, 18, true);
}
double Guide::lesson(double y) {
  if (!teaching()) return 0;
  const Lesson& L = course()[step];
  const Str id = L.id;
  double part = -1;
  Str count, title = L.title;
  std::vector<std::pair<Str, Str>> keys = L.keys;
  bool ok = false;
  WorldState& st = *g.st;
  auto near = [&](auto want, double& x, double& yy, double& z) {
    double b = 70;
    bool f = false;
    g.world->near(g.x, g.z, b, [&](const Node& n) {
      if (st.gone(n.id) || !want(n)) return;
      const double d = dist(n.x, n.z, g.x, g.z);
      if (d < b) {
        b = d;
        x = n.x;
        yy = n.y + (n.d->tree ? 2.4 : .7);
        z = n.z;
        f = true;
      }
    });
    return f;
  };
  double X = 0, Yy = 0, Z = 0;
  bool mark = false;
  auto built = [&](const Str& t, bool lit) {
    const Struct* b = nullptr;
    double bd = 40;
    for (const auto& [i, q] : st.structs)
      if (q->t == t && !q->ever && (!lit || q->lit)) {
        const double d = dist(q->x, q->z, g.x, g.z);
        if (d < bd) {
          bd = d;
          b = q.get();
        }
      }
    return b;
  };
  if (id == "walk") {
    part = clamp(walked / 9);
    ok = walked > 9;
  } else if (id == "look") {
    if (u.view) ok = std::fabs(u.view->yawT - yaw0) > .5 || std::fabs(u.view->zoomT - zoom0) > 2;
  } else if (id == "gather") {
    const int a = std::min(4, g.count("stick")), b = std::min(4, g.count("stone"));
    part = (a + b) / 8.;
    count = "Sticks " + S(a) + " of 4, stones " + S(b) + " of 4";
    ok = a + b >= 8;
    mark = near(
        [&](const Node& n) {
          return (a < 4 && in(n.name(), {"sticks", "sapling", "driftwood", "scrub"})) || (b < 4 && n.name() == "stones");
        },
        X, Yy, Z);
  } else if (id == "pack") ok = u.open == "pack";
  else if (id == "axe") {
    for (const Stack& s : g.inv)
      if (s && ITEM(s.i).tool == "axe") ok = true;
  } else if (id == "hold") {
    int s = 0;
    for (int i = 0; i < 8 && i < (int)g.inv.size(); i++)
      if (g.inv[i] && ITEM(g.inv[i].i).tool == "axe") s = i + 1;
    keys = {{s ? S(s) : Str("1 to 8"), "hold the axe"}};
    ok = g.tool() == "axe";
  } else if (id == "fell") {
    ok = has(g.goals, "fell") || deeds.count("fell");
    if (!ok) mark = near([&](const Node& n) { return n.d->tree && n.s < 1.15; }, X, Yy, Z);
    if (g.tool() != "axe") {
      int s = 0;
      for (int i = 0; i < 8 && i < (int)g.inv.size(); i++)
        if (g.inv[i] && ITEM(g.inv[i].i).tool == "axe") s = i + 1;
      if (s) keys = {{S(s), "take the axe"}};
    }
  } else if (id == "fire") {
    ok = built("campfire", false);
    const int a = std::min(4, g.have("stick", k.now)), b = std::min(4, g.have("stone", k.now));
    if (!ok) {
      count = "Sticks " + S(a) + " of 4, stones " + S(b) + " of 4";
      if (a + b < 8)
        mark = near(
            [&](const Node& n) {
              return (a < 4 && in(n.name(), {"sticks", "sapling", "driftwood", "scrub"})) || (b < 4 && n.name() == "stones");
            },
            X, Yy, Z);
    }
  } else if (id == "light") {
    ok = built("campfire", true) || has(g.goals, "fire");
    if (const Struct* f = built("campfire", false); f && !ok) {
      mark = true;
      X = f->x;
      Yy = f->y + .9;
      Z = f->z;
    }
    const bool t = g.have("bark", k.now) || g.have("resin", k.now) || g.tool() == "torch";
    if (!t) {
      count = "No tinder. Birch trees have bark";
      mark = near([&](const Node& n) { return n.name() == "birch"; }, X, Yy, Z);
    }
  } else if (id == "drink") {
    ok = has(g.goals, "drink") || deeds.count("drink");
    if (const Struct* f = built("campfire", true); f && !ok && dist(f->x, f->z, g.x, g.z) > 4) {
      mark = true;
      X = f->x;
      Yy = f->y + .9;
      Z = f->z;
    }
  } else if (id == "room") {
    ok = has(g.goals, "room");
    int fl = 0, wa = 0, dr = 0, ro = 0;
    for (const auto& [i, q] : st.structs) {
      if (dist(q->x, q->z, g.x, g.z) > 60) continue;
      const Kind kd = q->d->kind;
      if (kd == Kind::Cell) (q->t == "roof" ? ro : fl)++;
      else if (isWall(q->t)) {
        wa++;
        dr += q->t == "wall_door";
      }
    }
    count = !fl       ? Str("First a few floor tiles, side by side")
            : wa < 4  ? "Walls on the outer sides, " + S(wa) + " so far"
            : !dr     ? Str("One wall must have a door")
            : ro < fl ? "A roof over every tile, " + S(ro) + " of " + S(fl)
                      : Str("Look for a gap: every outer side needs a wall");
    part = fl ? clamp((std::min(1., wa / (2 * std::sqrt((double)fl) + 2.)) + (dr > 0) + ro / (double)fl) / 3) : 0;
  } else if (id == "sleep") {
    ok = has(g.goals, "sleep");
    if (!ok && dayLight(g.t) > .4 && g.vit(V_REST, 90) > 80) count = "Work while it is light. The dusk will tell you when";
  }
  if (ok && okT <= 0) {
    okT = 1.15;
    k.sound("goal");
  }
  if (mark && okT <= 0) point(X, Yy, Z);
  if (okT > 0 && (okT -= k.dt) <= 0) {
    okT = 0;
    step++;
    walked = 0;
    if (u.view) {
      yaw0 = u.view->yawT;
      zoom0 = u.view->zoomT;
    }
    return lesson(y);
  }
  const double w = 226, th = c.paraH(title, w, 17, BOLD, 22), bh = c.paraH(L.text, w, 14.5, PLAIN, 19),
               nh = count.empty() ? 0 : c.paraH(count, w, 14, BOLD, 19) + 4, h = 24 + th + bh + nh + 36 + (part >= 0 ? 12 : 0) + 8;
  const Rect r{14, y, 252, h};
  k.solid(r);
  c.shadow(r, 4, 16, Col(okT > 0 ? ok ? 0x6fb580 : gold : gold, okT > 0 ? .6 : .22));
  c.box(r, Col(0x213a5e, .95), Col(0x13223b, .95), 4, Col(okT > 0 ? pal::ok : gold, .8), 1);
  c.text("First steps, " + S(step + 1) + " of " + S(steps()), 27, y + 7, 12.5, Col(mute), BOLD, 17);
  const Str sk = "Skip";
  const double sw = c.width(sk, 12.5, BOLD);
  const Rect sr{r.x + r.w - sw - 16, y + 5, sw + 12, 20};
  c.text(sk, sr.x + 6, y + 7, 12.5, Col(k.over(sr) ? snow : mute), BOLD, 17);
  if (k.over(sr)) k.tip("Skip the first steps. Cards about new things stay");
  double q = y + 25;
  c.para(title, 27, q, w, 17, Col(okT > 0 ? pal::ok : gold), BOLD, 22);
  if (okT > 0) c.sign("check", 31 + c.width(title, 17, BOLD), q + 3, 16, Col(pal::ok));
  q += th;
  c.para(L.text, 27, q, w, 14.5, Col(soft), PLAIN, 19);
  q += bh + 4;
  if (nh) {
    c.para(count, 27, q, w, 14, Col(snow), BOLD, 19);
    q += nh;
  }
  if (part >= 0) {
    k.meter({27, q + 2, w, 6}, part, Col(ember), Col(gold), Col(0, .5));
    q += 12;
  }
  double x = 27;
  for (const auto& [a, b] : keys) {
    x += k.key(a, x, q + 5) + 5;
    x += c.text(b, x, q + 4, 14, Col(snow), BOLD, 21) + 11;
  }
  if (k.click("skipsteps", sr)) {
    step = steps();
    k.sound("ui");
  }
  return h;
}
// ---------------------------------------------------------------- cards
void Guide::offer(Card q, bool now) {
  if (!on || seen.count(q.id)) return;
  seen.insert(q.id);
  if (now) cards.insert(cards.begin() + std::min<size_t>(1, cards.size()), std::move(q));
  else if (cards.size() < 9) cards.push_back(std::move(q));
}
/** what a thing is for, said once, the first time you hold it */
void Guide::item(const Str& i) {
  const ItemDef& d = ITEM(i);
  Card q;
  q.id = "i:" + i;
  q.icon = d.icon;
  q.title = d.name;
  q.text = d.desc;
  std::vector<Str> uses;
  for (const Recipe& r : D.recipes)
    if (uses.size() < 4)
      for (const auto& [m, n] : r.in)
        if (m == i) {
          const Str nm = lower(ITEM(r.out).name);
          if (!has(uses, nm)) uses.push_back(nm);
        }
  if (uses.size() < 4)
    for (const auto& [b, e] : D.build.list) {
      if (uses.size() >= 4 || e.hidden || e.cat == "Camp") continue;
      for (const auto& [m, n] : e.cost)
        if (m == i) {
          uses.push_back(lower(e.name));
          break;
        }
    }
  const int s = slotOf(i);
  const Str key = s ? S(s) : Str("Tab");
  if (D.build.has(i) && D.build[i].cat == "Camp") {
    q.keys = {{"B", "Camp, " + lower(d.name)}, {"F", "pack it up again"}};
    q.done = [this, i] {
      for (const auto& [id, t] : g.st->structs)
        if (t->t == i && !t->ever && dist(t->x, t->z, g.x, g.z) < 20) return true;
      return false;
    };
    q.life = 22;
  } else if (d.wear >= 0) {
    q.keys = {{"Tab", "click it to put it on"}};
    const int w = d.wear;
    q.done = [this, i, w] { return g.eq[w] && g.eq[w].i == i; };
    q.life = 18;
  } else if (!d.tool.empty()) {
    const Str t = d.tool;
    q.keys = {{key, "hold it"},
              {"Click", t == "bow"                       ? "hold to draw, let go to shoot"
                        : t == "crossbow"                ? "shoot"
                        : t == "throw"                   ? "throw"
                        : t == "rod"                     ? "fish at a hole in the ice"
                        : t == "torch" || t == "lantern" ? "swing it"
                        : t == "axe"                     ? "chop trees"
                        : t == "pick"                    ? "break rock and ore"
                        : t == "shovel"                  ? "clear snow"
                        : t == "hammer"                  ? "mend a wall"
                                                         : "strike"}};
    q.done = [this, i] { return g.heldItem() == i; };
    q.life = 18;
    if (!d.ammo.empty()) {
      Str a;
      for (const Str& m : d.ammo) a = m;
      q.text += " Needs " + lower(ITEM(a).name) + "s in your pack.";
    }
  } else if (d.food || d.water || d.hp || d.rest) {
    q.keys = {{"Tab", "click it to use it"}};
    if (d.risk) q.text += " Cook it at a fire first.";
    else {
      const int n = g.count(i);
      q.done = [this, i, n] { return g.count(i) < n; };
    }
  }
  if (!uses.empty()) {
    Str t = " Used for ";
    for (size_t n = 0; n < uses.size(); n++) t += (n ? n + 1 == uses.size() ? " and " : ", " : "") + uses[n];
    q.text += t + ".";
  }
  if (q.text.empty() && q.keys.empty()) {
    seen.insert(q.id);
    return;
  }
  if (d.fuel && q.keys.empty()) q.text += " It burns.";
  if (!q.text.empty() && q.text[0] == ' ') q.text.erase(0, 1);
  offer(q);
}
void Guide::things() {
  std::map<Str, int> have;
  for (const Stack& s : g.inv)
    if (s) have[s.i] += s.n;
  for (const Stack& s : g.eq)
    if (s) have[s.i] += s.n;
  if (first) {
    first = false;
    if (step < 3)
      for (const auto& [i, n] : have) seen.insert("i:" + i);
    last = have;
    return;
  }
  for (const auto& [i, n] : have)
    if (!last.count(i) && !seen.count("i:" + i)) item(i);
  last = have;
}
/** the first time something happens to you */
void Guide::moments() {
  auto say = [&](const char* id, bool when, const Str& icon, const Str& title, const Str& text, std::vector<std::pair<Str, Str>> keys = {},
                 std::function<bool()> done = nullptr, bool now = true) {
    if (when && !seen.count(id)) {
      Card q;
      q.id = id;
      q.icon = icon;
      q.title = title;
      q.text = text;
      q.keys = std::move(keys);
      q.done = std::move(done);
      q.life = 16;
      offer(q, now);
    }
  };
  const double warm = g.vit(V_WARM, 90), h = hourOf(g.t);
  bool wolf = false, bear = false, deer = false;
  for (const auto& [id, m] : g.mobs)
    if (m.a != "die") {
      const double d = dist(m.x, m.z, g.x, g.z);
      if (m.k == "wolf" && d < 34) wolf = true;
      if (in(m.k, {"bear", "moose", "muskox", "polarbear"}) && d < 26) bear = true;
      if (in(m.k, {"hare", "reindeer", "roedeer", "fox"}) && d < 28) deer = true;
    }
  const int torch = slotOf("torch"), pts = pointsAt(g.xp) - spent(g.perks);
  const Room* r = g.st->roomAt(g.x, g.z, g.fy);
  int mates = 0;
  for (const auto& m : g.mates) mates += m.state;
  say("dusk", h > 13.6 && h < 23 && dayLight(g.t) < .3 && g.t > .4, "i_torch", "It is getting dark",
      "Night is long and far colder. Be beside a fire or under a roof, and keep wood at hand.",
      {{torch ? S(torch) : Str("Tab"), torch ? "hold the torch" : "make a torch"}}, [this] { return in(g.tool(), {"torch", "lantern"}); });
  say("cold", warm < 48, "campfire", "You are losing warmth",
      "When Warmth runs out, health goes. Fire, walls, dry clothes and hot drinks bring it back. Wind takes it fastest.", {},
      [this] { return g.vit(V_WARM, 0) > 60; });
  say("hungry", g.vit(V_FOOD, 90) < 45, "i_cmeat", "You are getting hungry",
      "Berries, fish and meat. Cook at a fire, raw food can make you ill.", {{"Tab", "eat something"}},
      [this] { return deeds.count("eat") > 0; });
  say("thirsty", g.vit(V_WATER, 90) < 45, "i_water", "Your mouth is dry",
      "Melt snow by a fire for hot water. Eating snow helps too, but it chills you.", {{"V", "eat snow"}},
      [this] { return g.vit(V_WATER, 0) > 55; });
  say("tired", g.vit(V_REST, 90) < 40, "bedroll", "You need sleep",
      "Tired people have half the breath. A bedroll by a fire will do, a bed indoors is better.", {}, nullptr);
  say("heavy", g.kg > g.cap, "i_log", "Too much to carry", "You walk slowly and tire fast. Drop something, build a chest, or pull a sled.",
      {{"G", "drop what you hold"}}, [this] { return g.kg <= g.cap; });
  say("wolves", wolf, "i_pelt", "Wolves",
      "They circle, then one jumps in. Firelight and a torch in hand make them doubt. Turn toward them, and roll out of the way when one crouches.",
      {{"Space", "roll"}}, [this] { return g.dodge > 0; });
  say("bear", bear, "i_bearcloak", "Give it room",
      "Big animals warn first. Back away slowly, do not run, and never get between two of them.", {{"C", "walk softly"}});
  say("game", deer && g.t > .45, "i_bow", "Game near by",
      "They smell you when the wind blows from you to them. Watch the wind arrow, walk softly, and use a bow or a spear.",
      {{"C", "walk softly"}}, nullptr, false);
  const double sn = stormIn(g.seed, g.t);
  say("storm", sn > 0 && sn < 5, "barometer", "A storm is coming",
      "Open fires burn out, and you will not see your own hands. Get under a roof with wood for the night.", {}, nullptr);
  say("ice", g.ice, "i_fish", "You are on the ice",
      "White ice holds, dark ice does not. When it groans, go back the way you came. With an axe you can cut a hole and fish.", {},
      nullptr);
  say("wet", g.vit(V_WET, 0) > 30, "campfire", "Wet through", "Wet clothes keep out half the cold. Dry off by a fire.", {},
      [this] { return g.vit(V_WET, 0) < 10; });
  say("hurt", g.vit(V_HP, 100) < 55, "i_bandage", "You are hurt",
      "Wounds close by themselves when you are warm and fed. A bandage is quicker.", {}, nullptr);
  say("points", pts > 0, "h_" + (g.my() && D.heroes.has(g.my()->ch) ? g.my()->ch : Str("astrid")), "A skill point",
      "Work teaches. Spend the point on the web of skills, each one opens the threads around it.", {{"K", "skills"}},
      [this] { return u.open == "skills"; });
  say(
      "improve", has(g.goals, "bench"), "i_hammer", "Better, not only more", "Point at anything you have built to improve or paint it.",
      {{"U", "improve"}}, [this] { return u.open == "im"; }, false);
  say("mark", !g.marks.empty(), "i_compass", "Something on the map",
      "Marks show what people have seen: smoke, wrecks, tracks. The compass points there too.", {{"M", "map"}},
      [this] { return u.open == "map"; });
  say("tasks", !g.tasks.empty(), "board", "Errands",
      "People ask for things and pay for them. Goods are handed in at a camp board, or to whoever asked.", {{"J", "journal"}},
      [this] { return u.open == "journal" || u.open == "board"; });
  say("kos", r && r->closed && has(g.goals, "hearth"), "rug", "Kos",
      "A room with a fire, rugs, candles and good chairs makes you hardier for hours after you leave it.", {{"B", "Furnish"}}, nullptr,
      false);
  say("bigfour", has(g.goals, "kos") || g.t > 3, "i_tent", "Beyond the next hill",
      "A tent, a sleeping bag and a camp stove fold into your pack. With them a day’s walk has no end.",
      {{"Tab", "Camping, at a workbench"}}, nullptr, false);
  say("crew", mates > 0, "bed", "Someone to bring home",
      "They follow you. Lead them to a closed room with a bed of its own, and they will work for the camp every day they are fed.", {},
      nullptr);
  {
    bool forge = false, sock = false;
    g.st->structsNear(g.x, g.z, 6, [&](const Struct& q) {
      if (q.t == "forge") forge = true;
    });
    for (const Stack& s : g.inv)
      if (s && !D.mods.list.empty() && starts(s.i, "rune_")) sock = true;
    say("forge", forge, "forge", "The anvil",
        "Stand by it and press E. Your blade or tool lies in front of you, and you see every change before you make it.",
        {{"E", "work at the anvil"}}, [this] { return u.open == "forge"; });
    say("runes", sock, "i_runeblank", "A sign in stone",
        "Set it into a weapon, a tool or a coat at the forge. It comes out again whole if you change your mind.", {}, nullptr);
  }
  say("saga", g.t > 2.02 && step > 5, "b_grabein", "Something keeps the wolves together",
      "Grandmother wrote about the great beasts of this valley, one after another. Her book says how to call each one, and what it leaves.",
      {{"L", "the saga book"}}, [this] { return u.open == "saga"; });
  say("foe", g.facing(), "b_" + (g.foes.empty() ? Str("grabein") : g.foes.begin()->second.k), "Read the snow",
      "Red marks where the next blow lands. Step out of it, or roll through. The yellow bar is its balance: break it and strike.",
      {{"Space", "roll"}}, [this] { return !g.facing(); });
  {
    bool lake = false;
    if (g.world->gen == 3 && !g.swimming())
      for (int i = 0; i < 8 && !lake; i++) lake = g.world->open(g.x + std::sin(i * .785) * 9, g.z + std::cos(i * .785) * 9);
    say("lake", lake, "i_pearl", "Water that never freezes",
        "You can drink here, fish from the bank, or swim. Everyone lasts a different time in the cold: the ring round your heart is yours. Light a fire before you go in, not after.",
        {{"E", "drink"}}, [this] { return g.swimming(); });
  }
  if (u.view)
    say("track", !u.view->freshTrack.empty(), "i_hide", "Somebody walked here",
        "Prints this sharp are not an hour old. Follow them with the wind in your face, and walk softly the last stretch.",
        {{"C", "walk softly"}}, [this] { return g.f & F_SNEAK; });
  say("swim", g.swimming(), "i_sealcoat", "In the water",
      "Swim for the shore before the ring runs out. A heavy pack drags you down. Warm up properly afterwards and your body learns: you last longer every time.",
      {}, [this] { return !g.swimming(); });
  say("deepsnow", g.snowHere > .5 && !g.ski, "i_shovel", "Deep in it",
      "Snow this deep holds you. Every step packs it, so push on, or clear a path: swing a shovel, or your bare hands. Fires melt what lies round them.",
      {{"Click", "dig, with a shovel or empty hands"}, {"Tab", "make a snow shovel, 3 sticks and 2 bark"}},
      [this] { return g.snowHere < .3; });
  say(
      "bleeding",
      [&] {
        for (const auto& [id, m] : g.mobs)
          if ((m.a == "limp" || m.a == "weak") && dist(m.x, m.z, g.x, g.z) < 30) return true;
        return false;
      }(),
      "i_ironspear", "It is wounded",
      "A good hit bleeds. Let it run, and follow the red in the snow at a walk: it tires, lies down, and dies. Others smell the blood too, so do not wait too long.",
      {}, nullptr);
  say(
      "caller",
      [&] {
        bool rack = false;
        g.st->structsNear(g.x, g.z, 24, [&](const Struct& q) {
          if (q.d->rack && !q.h.empty()) rack = true;
        });
        return rack;
      }(),
      "dryingrack", "Meat on the wind",
      "What hangs here is smelt for miles, and sooner or later something comes for it. A burning torch post beside the rack keeps most of them off, and so does a roofed smokehouse.",
      {{"B", "Fire, torch post"}}, nullptr);
  say("sunk", g.sunk.on, "i_fish", "Through the ice",
      "Do not thrash. Get your arms over the edge and pull until you are out, then crawl to thicker ice and make a fire at once.",
      {{"E", "pull, again and again"}}, [this] { return !g.sunk.on; });
  say(
      "cook",
      u.open == "fire" &&
          [&] {
            const Struct* f = g.st->get(u.fireId);
            if (!f) return false;
            for (const Spit& q : f->ck)
              if (q) return true;
            return false;
          }(),
      "i_goldmeat", "Watch it brown",
      "The upper bar is the side toward the fire. When it reaches the gold, turn it; when both stand in the gold, take it off. Pots want stirring instead. Coal and resin cook fast, peat forgives.",
      {{"Click", "turn or stir"}, {"Right click", "take it off"}}, nullptr);
  say("bow", in(g.tool(), {"bow"}) && g.heldItem() != "sling", "i_bow", "The cross",
      "Hold the button with the cursor on your prey: a cross closes round it. Gold means it is marked, red means full strength. Then let go. It works uphill and down.",
      {{"Hold", "draw"}, {"Let go", "loose"}}, nullptr);
  {
    const Stack* tired = nullptr;
    int room = 0;
    for (const Stack& q : g.inv) {
      room += !q;
      if (wears(q) && q.worn() && (!tired || q.d < tired->d) && (broken(q) || (q.d < gear(q).dur * .12 && keeps(q)))) tired = &q;
    }
    say("worn", tired, tired ? ITEM(tired->i).icon : Str("forge"), "It is nearly worn out",
        "What you have improved never falls apart. It breaks and stays in your pack until a forge makes it new, runes and all.",
        {{"E", "at a forge, then Make it new"}}, [this] { return u.open == "forge"; });
    say("bag", g.st && !g.inv.empty() && room < 3 && g.pack < (int)D.packs.size(), "pk_1", "Your rucksack is full",
        "It can grow four times: more places, more kilos. Beside a workbench open the pack and choose Rucksack.", {{"Tab", "Rucksack"}},
        [this] { return u.open == "pack"; });
  }
  {
    const double th = thawAt(g.seed, g.t);
    say("thaw", th > .5, "i_water", "A thaw",
        "Mild wind after the storm. The snow sinks by itself for a day or so, beds grow faster, and the ice is as thick as before. Then the frost comes back.",
        {}, nullptr);
  }
  say("yard", g.st->snow.deep > .55 && !g.st->snow.yards.empty(), "i_shovel", "Snow and your yard",
      "Round a hearth or a stove people come and go, and the snow stays low for a dozen metres. Further out it piles up until the next thaw. Stone paths and snow fences keep more of it away.",
      {}, nullptr);
  {
    bool seeds = false;
    for (const Crop& c : D.crops)
      if (g.count(c.seed)) seeds = true;
    say("seeds", seeds, "i_seed_kale", "Seeds",
        "Build, Homestead: a cold frame outdoors, or a planter for a warm room. Plant with E, water it, and compost gives half as much again.",
        {{"B", "Homestead"}}, [this] { return u.open == "build"; });
  }
  {
    int dogs = 0;
    bool sled = false;
    for (const auto& [i, m] : g.mobs) {
      if (m.k == "dog" && m.own == g.me) dogs++;
      if (m.k == "dogsled") sled = true;
    }
    say("dogs", dogs > 0 && !sled, "dogsled", "A husky can pull",
        "Build a dog sled from the Homestead page and stand by it. One dog glides, two fly. Feed them: a hungry dog pulls with half a heart.",
        {{"B", "Homestead"}}, [this] { return g.ride > 0; });
    say("drive", g.ride > 0, "dogsled", "On the runners",
        "Steer with the same keys as walking. The dogs turn when they have room, and slow down uphill and on bare ground. Whatever lies on the sled weighs nothing to you.",
        {{"Shift", "faster"}, {"E", "step off"}, {"F", "open the load"}}, nullptr);
  }
  {
    const Stack* sk = skisOf(g.inv, g.h);
    say("skihop", g.ski && g.moving > 3, "i_skis", "Jump",
        "On skis you jump instead of rolling, the way you steer. Nothing reaches you while you are in the air, and you keep the speed.",
        {{"Space", "jump"}}, [this] { return g.ski && g.dodge > 0; });
    say("skiwork", sk && sk->u.empty() && g.station("workbench"), "m_glidewax", "Better skis",
        "Tar, wax, sealskin, bindings, poles: skis are improved here, and it shows. Steel edges are made at a forge.",
        {{"Tab", "Clothes and skis"}}, [this] {
          const Stack* q = skisOf(g.inv, g.h);
          return q && !q->u.empty();
        });
    bool sled = false, plain = true;
    for (const auto& [i, m] : g.mobs)
      if ((m.k == "sled" || m.k == "dogsled") && dist(m.x, m.z, g.x, g.z) < 5) {
        sled = true;
        plain &= m.up.empty();
      }
    say("sledwork", sled && plain, "sl_sides", "Room for more", "Point at the sled to give it sides, a longer bed, runners, a lantern.",
        {{"U", "improve it"}}, [this] { return u.open == "im"; });
    int worn = 0;
    for (const Stack& q : g.eq) worn += (bool)q;
    say("layers", worn > 2 && g.t > 2, "i_woolunder", "Layers",
        "There is room for wool under the coat, trousers over the wool, a cloak over it all and a mask before the face. Things that belong together do more.",
        {{"Tab", "what you wear"}}, [this] { return u.open == "pack"; });
    const Room* room = g.st ? g.st->roomAt(g.x, g.z, g.fy) : nullptr;
    say("growing", room && room->closed && g.t > 3, "wall_window", "The house can grow",
        "Whole rooms, a storey, a tower, a veranda: the walls and the roof make way by themselves.", {{"B", "House, Add a room"}},
        [this] { return u.open == "grow"; });
  }
  say("coalhunt", g.count("coal") > 0 && g.t > 1.5, "i_coal", "More coal",
      "Black seams stick out of the rock all over the valley. A charcoal kiln makes eight coal from five logs, under Build, Fire.", {},
      nullptr);
  say("orehunt", g.count("copperore") + g.count("tinore") + g.count("silverore") > 0 && !g.count("bronze"), "i_copperore",
      "Metal, the old way",
      "A smelting pit needs stone, clay and hides, and no iron at all. Ore and coal go in, bars come out. Three copper and one tin make four of bronze.",
      {{"B", "Work, smelting pit"}}, nullptr);
  say("clayhunt", g.count("clay") > 0, "i_clay", "Clay",
      "A potter’s wheel shapes cups, bowls and jugs, a pit kiln fires them. Any cup and any bowl in your pack makes drinks warmer and meals bigger.",
      {{"B", "Work"}}, nullptr);
  say("book", !g.field.empty(), g.field.empty() ? Str("i_page") : "a_" + g.field.begin()->first, "A page has been written",
      "Every kind of animal you bring down gets a page in the field book. The other half of the book knows every thing: how it is made, from what, and where to look.",
      {{"N", "the book"}}, [this] { return u.open == "book"; });
  say(
      "hillside",
      [&] {
        for (const Stoop& q : g.st->stoops())
          if (q.n > 1 && dist(q.x, q.z, g.x, g.z) < 9) return true;
        return false;
      }(),
      "steps", "Built on a slope",
      "Stone grows down to the ground under your floor by itself, and the door gets its own steps. Door steps, under Build, House, does the same for any open side.",
      {}, nullptr);
  say("quiver", g.quivered(), "i_quiver", "A quiver on your back",
      "Every arrow and bolt goes into it by itself, up to 999 of each kind, and weighs nothing there. The small slots over the belt choose what flies next.",
      {{"Z", "next kind"}}, nullptr);
  say("shafts", !g.quivered() && g.count("arrow") > 30, "i_quiver", "Room for arrows",
      "With a quiver on your back arrows no longer fill the pack. Two pieces of leather and a rope, at the workbench.",
      {{"Tab", "Clothing"}}, nullptr);
  say("homing", !g.heldItem().empty() && ITEM(g.heldItem()).home > 0, g.heldItem().empty() ? Str("i_hookaxe") : ITEM(g.heldItem()).icon,
      "It comes back", "Click to throw. It strikes on the way out, turns, strikes again on the way home, and lands in your hand.",
      {{"Click", "throw"}}, [this] { return g.away(); });
  say(
      "sauna",
      [&] {
        for (const auto& [id, s] : g.st->structs)
          if (s->d->seat.sauna && dist(s->x, s->z, g.x, g.z) < 7) return true;
        return false;
      }(),
      "sauna", "A sauna",
      "Light the stove and wait until the stones are hot. Inside, throw water for steam and swing the whisk when the two rings meet. The deeper the warmth, the longer it follows you out.",
      {{"F", "light"}, {"E", "go in"}}, [this] { return u.open == "sauna"; });
  say(
      "daybed",
      g.day > 0 &&
          [&] {
            for (const auto& [id, s] : g.st->structs)
              if (!s->d->beds.empty() && dist(s->x, s->z, g.x, g.z) < 3) return true;
            return false;
          }(),
      "bed", "Sleep whenever you like",
      "You can lie down rested, too, and choose when to wake. Some of the great beasts only come at night.", {{"E", "lie down"}},
      [this] { return g.sleeping; });
  say("clomp", g.ski && g.slick < .3 && g.moving > .3, "i_skis", "No snow here",
      "On bare ground skis are two planks on your feet. Take them off until you see white again.", {{"X", "take them off"}},
      [this] { return !g.ski || g.slick > .7; });
  say("skis", skisOf(g.inv, g.h), "i_skis", "Skis", "Twice as fast over snow and ice, and they spread your weight.", {{"X", "put them on"}},
      [this] { return g.ski; });
}
void Guide::frame(double dt) {
  if (!g.ready) return;
  const double mv = std::hypot(g.x - px, g.z - pz);
  if (mv < 4) walked += mv;
  px = g.x;
  pz = g.z;
  if (!yaw0 && u.view) {
    yaw0 = u.view->yawT;
    zoom0 = u.view->zoomT;
  }
  if (g.dead || g.sleeping || !on) return;
  if ((tick -= dt) <= 0) {
    tick = .5;
    if (!g.inv.empty()) things();
    if (step > 3 || g.t > .55) moments();
  }
  if (cards.empty()) {
    calm = 0;
    return;
  }
  if (!u.open.empty() && u.open != "pack") return;
  if (g.facing()) {
    size_t i = 0;
    while (i < cards.size() && cards[i].id != "foe") i++;
    if (i == cards.size() || cards[i].t > 7) return;
    if (i) std::swap(cards[0], cards[i]);
  }
  Card& q = cards[0];
  q.t += dt;
  if (q.ok < 0 && q.done && q.t > .6 && q.done()) {
    q.ok = 1.1;
    k.sound("goal");
  }
  if (q.ok >= 0 && (q.ok -= dt) <= 0) {
    cards.erase(cards.begin());
    return;
  }
  if (q.ok < 0 && q.t > q.life) {
    cards.erase(cards.begin());
    return;
  }
  if (u.open == "pack" && c.W < 1330) return;
  const double w = 288, tw = w - 74, th = c.paraH(q.title, tw, 17, BOLD, 21), bh = c.paraH(q.text, w - 24, 14.5, PLAIN, 19),
               kh = q.keys.empty() ? 0 : 30, h = std::max(58., th + 28) + bh + kh + 16, in0 = clamp(q.t * 4),
               out = q.ok >= 0 ? clamp(q.ok * 3) : clamp((q.life - q.t) * 2),
               x = c.W - 16 - w * (1 - std::pow(1 - in0, 3)) + (1 - out) * 40, y = clamp(c.H * .24, 190, 260);
  const double al = c.alpha;
  c.alpha = al * std::min(in0, out);
  const Rect r{x, y, w, h};
  k.solid(r);
  const bool dn = q.ok >= 0;
  c.shadow(r, 5, 18, Col(dn ? pal::ok : gold, .3));
  c.box(r, Col(0x213a5e, .97), Col(0x13223b, .97), 5, Col(dn ? pal::ok : gold, .8), 1);
  c.icon(q.icon, x + 10, y + 9, 48);
  c.text(q.id.substr(0, 2) == "i:" ? "New" : "Good to know", x + 66, y + 8, 12.5, Col(mute), BOLD, 16);
  c.para(q.title, x + 66, y + 24, tw, 17, Col(dn ? pal::ok : gold), BOLD, 21);
  if (dn) c.sign("check", x + w - 28, y + 10, 17, Col(pal::ok));
  double yy = y + std::max(58., th + 28) + 4;
  c.para(q.text, x + 12, yy, w - 24, 14.5, Col(soft), PLAIN, 19);
  yy += bh + 6;
  double kx = x + 12;
  for (const auto& [a, b] : q.keys) {
    kx += k.key(a, kx, yy + 1) + 5;
    kx += c.text(b, kx, yy, 14, Col(snow), BOLD, 21) + 11;
  }
  if (!dn) {
    const double left = clamp(1 - q.t / q.life);
    c.box({x + 1, y + h - 3, (w - 2) * left, 2}, Col(gold, .6));
    if (cards.size() > 1) c.right("+" + S((int)cards.size() - 1), x + w - 26, y + 8, 12.5, Col(mute), BOLD, 16);
    const Rect xr{x + w - 24, y + 6, 18, 18};
    c.sign("cross", xr.x + 4, xr.y + 4, 10, Col(k.over(xr) ? snow : mute));
    if (k.click("card", xr)) {
      q.t = q.life;
      k.sound("ui");
    }
  }
  c.alpha = al;
}
