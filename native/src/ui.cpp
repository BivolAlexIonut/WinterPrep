#include "ui.h"
#include "notes.h"
using namespace pal;
static uint32_t hashStr(const Str& s) {
  uint32_t h = 7;
  for (unsigned char ch : s) h = h * 31 + ch;
  return h;
}
static const std::pair<const char*, uint32_t> PINS[5] = {
    {"Mark", 0xc23b32}, {"Wood", 0x7a5a2c}, {"Ore", 0x5b6b80}, {"Food", 0x4d8a4a}, {"Danger", 0xe08a2a}};
static Str S(int n) { return std::to_string(n); }
static Str deg(double v) { return S((int)m::round(v)) + "°"; }
Str qty(int n, const Str& i) {
  static const std::unordered_map<Str, Str> MANY{
      {"stick", "sticks"},          {"log", "logs"},        {"stone", "stones"},     {"plank", "planks"},
      {"iron", "iron bars"},        {"hide", "hides"},      {"pelt", "thick pelts"}, {"antler", "antlers"},
      {"torch", "torches"},         {"dfish", "stockfish"}, {"cloth", "wool cloth"}, {"rope", "ropes"},
      {"steel", "steel bars"},      {"leather", "leather"}, {"bone", "bones"},       {"glass", "glass panes"},
      {"whitepelt", "white pelts"}, {"arrow", "arrows"}};
  auto m = MANY.find(i);
  return S(n) + " " + (n > 1 && m != MANY.end() ? m->second : lower(ITEM(i).name));
}
Ui::Ui(Kit& k, Game& g) : k(k), c(k.c), g(g), seen(48 * 48) {
  g.ears.push_back([this](const J& m) { hear(m); });
}

// ---------------------------------------------------------------- news from the host
void Ui::hear(const J& m) {
  guide.hear(m);
  const Str& t = m["m"].str();
  if (t == "fx" && m["k"].str() == "page") freshPages.push_back({m["k2"].str(), 0});
  else if (t == "toast") toast(m["x"].str(), m["k"].str().c_str());
  else if (t == "got") {
    k.sound("got");
    const Str& i = m["i"].str();
    for (Got& q : gots)
      if (q.i == i) {
        q.n += m["n"].i();
        q.t = 2.6;
        return;
      }
    gots.push_back({i, m["n"].i(), 2.6});
    if (gots.size() > 6) gots.erase(gots.begin());
  } else if (t == "sx") {
    if (cont == "s" + S(m["id"].i()) || (open == "im" && imId == m["id"].i())) close();
  } else if (t == "open") {
    cont = m["id"].str();
    contName = m["name"].str();
    show("pack");
  } else if (t == "trade") {
    tradeLine = m["line"].str();
    tradeWho = m["who"].isNull() ? Str("Áilu") : m["who"].str();
    tradeSet = m["set"].i();
    show("trade");
  } else if (t == "talk") {
    talking = m;
    show("talk");
  } else if (t == "board") show("board");
  else if (t == "forge") {
    forgeId = m["id"].i();
    pickMod.clear();
    show("forge");
  } else if (t == "rite") {
    riteId = m["id"].i();
    sagaTab = "great";
    sagaSel = nextBoss();
    show("saga");
  } else if (t == "boss") heardBoss(m);
  else if (t == "skills") {
  } else if (t == "goal" && guide.teaching()) {
    if (m["id"].str() == "fell") guide.did("fell");
  } else if (t == "goal") {
    k.sound("goal");
    for (const Goal& q : D.goals)
      if (q.id == m["id"].str()) toast("Done: " + q.title, "good");
  } else if (t == "lore") {
    if (onPage) onPage(S(m["n"].i()));
    k.sound("pick");
  } else if (t == "chat") {
    bubbles[m["id"].str()] = {m["x"].str(), 7};
    if (m["id"].str() != g.me) toast(m["name"].str() + ": " + m["x"].str(), "info");
  }
}
void Ui::toast(const Str& x, const char* kind) {
  for (const Toast& t : toasts)
    if (t.x == x && t.t < t.life) return;
  const Str q = kind;
  if (q == "warn" || q == "storm") k.sound("warn");
  toasts.push_back({x, q, 0, 2.6 + x.size() * .045});
  if (toasts.size() > 4) toasts.erase(toasts.begin());
}
void Ui::show(const Str& o) {
  const Str cc = cont, nn = contName;
  if (open != o) {
    close();
    cont = cc;
    contName = nn;
    k.forget(o);
  }
  open = o;
  k.sound(o == "saga" || o == "book" ? "page" : "ui");
  if (o != "build" || !building.empty()) stopBuild();
  if (modify && o != "im") setModify(false);
  sel = {"", -1};
  mapOld = true;
  if (o == "map") explore();
}
void Ui::close() {
  if (open == "forge" && view) view->bench.on = false;
  if (open == "fire" && view) view->hearth.on = false;
  open.clear();
  riteId = 0;
  cont.clear();
  sel = {"", -1};
  hand = {};
  sure.clear();
  if (starts(k.focus, "seek")) k.focus.clear();
  seek.clear();
  seekB.clear();
  ledg.clear();
  trail.clear();
  pop.clear();
  popPin = false;
}
void Ui::setModify(bool on) {
  if (on) {
    close();
    stopBuild();
  }
  modify = on;
}
void Ui::nextPaint(int d) {
  if (!BUILD(building).paint) return;
  const int n = (int)D.paints.size();
  paint = (paint + d + n) % n;
  k.sound("ui");
}
void Ui::nextTab(int d) {
  if (open != "build") return;
  for (size_t i = 0; i < D.cats.size(); i++)
    if (D.cats[i] == cat) {
      cat = D.cats[(i + d + D.cats.size()) % D.cats.size()];
      k.forget("bm");
      return;
    }
}
Cost Ui::price(const Str& b) const { return cut(BUILD(b).cost, std::min(.6, g.fx(Fx::cost))); }
bool Ui::can(const Cost& q) {
  for (const auto& [i, n] : q)
    if (g.have(i, k.now) < n) return false;
  return true;
}
bool Ui::afford(const Str& b) { return can(price(b)); }
std::vector<Span> Ui::cost(const Cost& q) {
  std::vector<Span> l;
  for (const auto& [i, n] : q) l.push_back({qty(n, i), Col(g.have(i, k.now) >= n ? ok : bad)});
  return l;
}
const Inv& Ui::arr(const Str& cn) const {
  static const Inv none;
  if (cn == "i" || cn == "h") return g.inv;
  if (cn == "v") return g.qv;
  auto i = g.conts.find(cn);
  return i == g.conts.end() ? none : i->second;
}
Stack Ui::at(const Str& cn, int i) const {
  if (cn == "q") return i >= 0 && i < SLOTS ? g.eq[i] : Stack{};
  const Inv& v = arr(cn);
  return i >= 0 && i < (int)v.size() ? v[i] : Stack{};
}
/** a button that asks once more before it does something that cannot be undone */
bool Ui::really(const Str& id, Rect r, const Str& label, const Str& again) {
  const bool ask = sure == id && k.now - sureT < 4;
  if (!k.button(id, r, ask ? again : label, {ask})) return false;
  if (ask) {
    sure.clear();
    return true;
  }
  sure = id;
  sureT = k.now;
  return false;
}

// ---------------------------------------------------------------- things in boxes
void Ui::slot(const Stack& s, const Str& cn, int i, Rect r, int num, bool on, const char* empty) {
  const bool o = k.over(r);
  const Str key = cn + "/" + S(i);
  const double hv = k.ease("s" + key, o ? 1 : 0, 20);
  if (!c.dry) {
    const Str ck = key + s.i;
    auto w = countWas.find(key);
    const int now_ = s ? s.n * 1000 + (int)(hashStr(s.i) % 1000) : 0;
    if (w == countWas.end()) countWas[key] = now_;
    else if (w->second != now_) {
      if (s && (w->second / 1000 < s.n || w->second % 1000 != now_ % 1000)) countT[key] = k.now;
      w->second = now_;
    }
  }
  double popT = 1;
  if (auto q = countT.find(key); q != countT.end()) {
    const double e = (k.now - q->second) / .32;
    if (e < 1) popT = 1 + .26 * std::sin(PI * clamp(e)) * (1 - e * .3);
  }
  if (o) {
    overSlot.c = cn;
    overSlot.i = i;
  }
  if (on && cn != "h") c.shadow(r, 4, 9, Col(gold, .33));
  c.box(r, on ? Col(0x23395c, .9) : Col(0x101d33, .85), 4, Col(on || (o && open == "pack") ? gold : line), on ? 2 : 1);
  if (hv > .02) c.box(r, Col(0xffffff, .06 * hv), 4);
  const bool mine = hand.held && hand.on && hand.c == cn && hand.i == i;
  if (s && !mine) {
    const ItemDef& d = ITEM(s.i);
    const double z = r.w * .86 * popT * (1 + .09 * hv);
    c.icon(d.icon, r.x + (r.w - z) / 2, r.y + (r.h - z) / 2, z);
    if (s.n > 1) c.right(S(s.n), r.x + r.w - 4, r.y + r.h - 20, 14, Col(snow), BOLD, 19, true);
    else {
      int rn = 0, pt = 0;
      for (const Str& u : s.u)
        if (D.mods[u].slot == "rune") {
          const Col gc((uint32_t)strtoul(D.mods[u].glow.c_str(), nullptr, 16));
          glyph(D.mods[u].rune, r.x + r.w - 9 - rn++ * 10., r.y + 10, 11, gc, 1.8);
        } else if (D.mods[u].slot == "temper") {
          for (int q = 0; q < u[1] - '0'; q++) c.disc(r.x + r.w - 7 - q * 6., r.y + r.h - 12, 2.1, Col(ember));
        } else pt++;
      if (pt) c.sign("spark", r.x + 4, r.y + r.h - 16, 9, Col(gold));
    }
    if (d.dur && s.worn()) {
      const double v = clamp(s.d / gear(s).dur);
      if (v < 1) {
        const Rect b{r.x + 5, r.y + r.h - 6, r.w - 10, 3};
        c.box(b, Col(0, .6), 1.5);
        c.box({b.x, b.y, b.w * v, 3}, Col(v < .25 ? ember : ok), 1.5);
      }
    }
  }
  if (s && !mine && broken(s)) {
    c.box(r.in(1), Col(0x8a1c14, .38), 4);
    c.line(r.x + r.w * .72, r.y + r.h * .14, r.x + r.w * .52, r.y + r.h * .4, 2.2, Col(0xffb0a0));
    c.line(r.x + r.w * .52, r.y + r.h * .4, r.x + r.w * .62, r.y + r.h * .52, 2.2, Col(0xffb0a0));
    c.line(r.x + r.w * .62, r.y + r.h * .52, r.x + r.w * .36, r.y + r.h * .86, 2.2, Col(0xffb0a0));
  }
  if (!s && empty) c.center(empty, r.x + r.w / 2, r.y + r.h - 19, 12, Col(mute));
  if (num) c.text(S(num), r.x + 5, r.y + 1, 12, Col(mute), BOLD, 16);
  if (!o || !s) return;
  for (int b : {0, 2})
    if (k.in.hit[b] && !hand.held) {
      hand = {cn, i, b, k.in.mx, k.in.my, false, true};
      ask = {"slot", k.now, false};
    }
  if (cn == "h" && !hand.on) k.tip(ITEM(s.i).name);
}
/** what a click on a slot does when nothing was dragged */
void Ui::slotUsed(const Str& cn, int i, int b) {
  if (cn == "h") {
    g.h = i;
    k.sound("ui");
    return;
  }
  const Stack s = at(cn, i);
  if (cn == "q") {
    if (s) send(J::obj({{"c", "unequip"}, {"e", EQUIP[i]}}));
    return;
  }
  if (!s) return;
  if (cn == "v" && cont.empty()) {
    if (b == 2) send(J::obj({{"c", "drop"}, {"a", "v"}, {"i", i}, {"n", std::min(s.n, 20)}}));
    else {
      send(J::obj({{"c", "ammo"}, {"i", s.i}}));
      k.sound("ui");
    }
    return;
  }
  if (!cont.empty()) {
    const Str to = cn == "i" || cn == "v" ? cont : Str("i");
    if (b == 2 || k.in.shift) {
      const Inv& v = arr(to);
      for (int j = 0; j < (int)v.size(); j++)
        if (!v[j]) {
          send(J::obj({{"c", "move"}, {"a", cn}, {"i", i}, {"b", to}, {"j", j}, {"n", (s.n + 1) / 2}}));
          return;
        }
    } else send(J::obj({{"c", "quick"}, {"a", cn}, {"i", i}, {"b", to}}));
    return;
  }
  if (b == 2) {
    send(J::obj({{"c", "drop"}, {"i", i}}));
    return;
  }
  const ItemDef& d = ITEM(s.i);
  if (d.wear >= 0 || d.food || d.water || d.hp || d.rest || d.balm) send(J::obj({{"c", "item"}, {"i", i}}));
  else sel = {cn, i};
}
/** finish a drag: onto another slot, onto yourself, or out on the snow */
void Ui::drops() {
  if (!hand.held) return;
  const Stack s = at(hand.c, hand.i);
  if (!s) {
    hand = {};
    return;
  }
  if (!hand.on && std::hypot(k.in.mx - hand.x, k.in.my - hand.y) > 7) hand.on = true;
  if (!hand.on && hand.b == 0 && ask.id == "slot" && k.in.down[0] && k.now - ask.t > .38) {
    ask.shown = true;
    tellOf(s.i, false);
  }
  if (hand.on) {
    const double z = 52 * k.ease("handz", 1.16, 18, .7), hx = k.ease("handx", k.in.mx, 34, k.in.mx),
                 hy = k.ease("handy", k.in.my, 34, k.in.my);
    c.shadow({hx - z * .3, hy + z * .12, z * .6, z * .4}, 12, 10, Col(0, .4));
    c.icon(ITEM(s.i).icon, hx - z / 2, hy - z / 2, z);
    if (hand.b == 2 && s.n > 1) c.text(S((s.n + 1) / 2), k.in.mx + 10, k.in.my + 8, 15, Col(snow), BOLD, 19, true);
  }
  if (!k.in.up[hand.b]) {
    if (!k.in.down[hand.b]) hand = {};
    return;
  }
  const Hand d = std::exchange(hand, {});
  if (!d.on) {
    if (ask.id == "slot" && ask.shown) return;
    if (overSlot.c == d.c && overSlot.i == d.i) slotUsed(d.c, d.i, d.b);
    return;
  }
  const Str a = d.c == "h" ? Str("i") : d.c;
  if (overSlot.i >= 0) {
    if (overSlot.c == d.c && overSlot.i == d.i) return;
    if (overSlot.c == "q") {
      if (a == "i" && ITEM(s.i).wear >= 0) send(J::obj({{"c", "item"}, {"i", d.i}}));
    } else if (a == "q") send(J::obj({{"c", "unequip"}, {"e", EQUIP[d.i]}}));
    else if (a == "v" && (overSlot.c == "i" || overSlot.c == "h")) k.sound("thud");
    else
      send(J::obj({{"c", "move"},
                   {"a", a},
                   {"i", d.i},
                   {"b", overSlot.c == "h" ? Str("i") : overSlot.c},
                   {"j", overSlot.i},
                   {"n", d.b == 2 ? (s.n + 1) / 2 : 0}}));
  } else if (!k.overUi() || k.pressed("world")) {
    if (a == "i" || a == "v") send(J::obj({{"c", "drop"}, {"a", a}, {"i", d.i}, {"n", d.b == 2 ? (s.n + 1) / 2 : 0}}));
  }
}
static Str needs(const Cost& c) {
  Str o;
  for (const auto& [i, n] : c) o += (o.empty() ? "" : ", ") + qty(n, i);
  return o;
}
double Ui::info(double x, double y, double w) {
  Str cn = overSlot.c;
  int i = overSlot.i;
  if (i < 0 || !at(cn, i)) {
    cn = sel.first;
    i = sel.second;
  }
  const Stack s = at(cn, i);
  std::vector<Str> f;
  if (!s) {
    const double h =
        c.paraH(
            cont.empty()
                ? "Hover for details. Click to use food or put on clothes, drag to move, right-click to drop. Hold the button on a thing to learn where it comes from."
                : "Click to move a stack across. Drag to place it. Right-click takes half.",
            w - 22, 15) +
        16;
    c.box({x, y, w, std::max(78., h)}, Col(0x0d1a2e, .8), 4);
    c.para(
        cont.empty()
            ? "Hover for details. Click to use food or put on clothes, drag to move, right-click to drop. Hold the button on a thing to learn where it comes from."
            : "Click to move a stack across. Drag to place it. Right-click takes half.",
        x + 11, y + 8, w - 22, 15, Col(soft));
    return std::max(78., h);
  }
  const ItemDef& d = ITEM(s.i);
  const Gear q = gear(s);
  auto pc = [](double v) { return S((int)m::round(v * 100)) + "%"; };
  if (d.food) f.push_back("food +" + num(d.food));
  if (d.water) f.push_back("water +" + num(d.water));
  if (d.hp) f.push_back("health +" + num(d.hp));
  if (d.rest) f.push_back("rest +" + num(d.rest));
  if (d.heat) f.push_back("warms you for " + num(d.heat) + " s");
  if (q.warm) f.push_back("+" + num(q.warm) + "° warmth");
  if (d.dmg && !d.tool.empty()) f.push_back(S((int)m::round(q.dmg)) + " damage");
  if (d.mul && d.mul != 1) f.push_back("×" + num(d.mul) + " arrow damage");
  if (d.sweep) f.push_back("hits " + num(d.sweep));
  if (q.troll > 1) f.push_back("×" + num(r1(q.troll)) + " to trolls");
  if (q.guard) f.push_back("blocks " + pc(q.guard));
  if (q.armor) f.push_back(pc(q.armor) + " less damage");
  if (q.dry) f.push_back("keeps off " + pc(std::min(.9, q.dry)) + " of wet");
  if (q.carry) f.push_back("+" + num(q.carry) + " kg");
  if (q.swim) f.push_back(pc(q.swim) + " longer in cold water");
  if (q.crit) f.push_back(pc(q.crit) + " chance to strike double");
  if (q.leech) f.push_back("gives back " + pc(q.leech) + " as life");
  if (q.bleed) f.push_back("wounds bleed");
  if (q.chill) f.push_back("slows with cold");
  if (q.sear) f.push_back("sets alight");
  if (q.regen) f.push_back("heals you slowly");
  if (q.dawn > 1) f.push_back("×" + num(q.dawn) + " to great beasts");
  if (const int n = sockets(s))
    f.push_back(runesIn(s) ? S(runesIn(s)) + " of " + S(n) + (n == 1 ? " rune set" : " runes set")
                           : S(n) + (n == 1 ? " socket" : " sockets"));
  if (broken(s)) f.push_back("broken: a forge makes it new for " + needs(renewCost(s)));
  else if (q.dur && s.worn()) f.push_back(pc(clamp(s.d / q.dur)) + " left");
  if (d.cup) f.push_back("hot drinks last " + pc(d.cup) + " longer");
  if (d.bowl) f.push_back("meals give " + pc(d.bowl) + " more");
  if (d.pure) f.push_back("nothing from it makes you sick");
  if (d.sips) f.push_back(S(s.worn() ? (int)std::ceil(s.d) : d.sips) + " of " + S(d.sips) + " cups in it");
  if (d.might) f.push_back("+" + pc(d.might) + " harder blows");
  if (d.luck) f.push_back("+" + pc(d.luck) + " luck");
  if (d.fuel) f.push_back("burns " + num(d.fuel) + " s");
  f.push_back(num(d.kg) + " kg");
  Str line, mods;
  for (const Str& t : f) line += (line.empty() ? "" : ", ") + t;
  for (const Str& u : s.u) mods += (mods.empty() ? "" : ", ") + D.mods[u].name;
  const double nh = 22, fh = c.paraH(line, w - 22, 14.5, BOLD, 18), dh = c.paraH(d.desc, w - 22, 15, PLAIN, 19),
               h = std::max(78., nh + fh + dh + (mods.empty() ? 0 : 19) + 16);
  c.box({x, y, w, h}, Col(0x0d1a2e, .8), 4);
  c.text(d.name, x + 11, y + 8, 16.5, Col(snow), BOLD, nh);
  c.para(line, x + 11, y + 8 + nh, w - 22, 14.5, Col(gold), BOLD, 18);
  c.para(d.desc, x + 11, y + 8 + nh + fh, w - 22, 15, Col(soft), PLAIN, 19);
  if (!mods.empty()) c.text(c.fit(mods, w - 22, 14.5, BOLD), x + 11, y + 8 + nh + fh + dh, 14.5, Col(gold), BOLD, 19);
  return h;
}
void Ui::pack() {
  const bool box = !cont.empty();
  const Str title = box ? contName : Str("Pack");
  const bool shut = k.window(
      "pack", 980, c.H - 110, Kit::Middle, title,
      [&](double x, double y, double w) {
        if (box) return;
        double tx = x + w - c.width("Craft", 16, BOLD) - c.width("Coats", 16, BOLD) - c.width("Dye clothes", 16, BOLD) -
                    c.width("Rucksack", 16, BOLD) - 110;
        if (k.tab("pt0", tx, y + 6, "Craft", ptab == "craft")) ptab = "craft";
        if (k.tab("pt1", tx, y + 6, "Coats", ptab == "gear")) ptab = "gear";
        if (k.tab("pt3", tx, y + 6, "Rucksack", ptab == "bag")) ptab = "bag";
        if (k.tab("pt2", tx, y + 6, "Dye clothes", false)) show("wear");
      },
      [&](double x, double y, double w) {
        if (open != "pack") return 200.;
        const int cols = (g.inv.size() + 7) / 8 * 58. > c.H - 430 ? 10 : 8;
        const double lw = std::min(462., w * .5), s = (lw - (cols - 1) * 4) / cols;
        double h = 9;
        const Str kg = num(g.kg) + " / " + num(g.cap) + " kg";
        c.text("Pack", x, y + h, 14.5, Col(mute), BOLD);
        c.right(kg, x + lw, y + h, 14.5, Col(g.kg > g.cap ? bad : snow), BOLD);
        h += 25;
        for (int i = 0; i < (int)g.inv.size(); i++)
          slot(g.inv[i], "i", i, {x + (i % cols) * (s + 4), y + h + (i / cols) * (s + 4), s, s}, i < 8 ? i + 1 : 0,
               sel == std::pair<Str, int>{"i", i});
        h += ((int)g.inv.size() + cols - 1) / cols * (s + 4) + 5;
        double warm = 0;
        for (const Stack& q : g.eq)
          if (q) warm += gear(q).warm;
        c.text("Wearing", x, y + h, 14.5, Col(mute), BOLD);
        c.right("+" + num(warm) + "° warmth", x + lw, y + h, 14.5, Col(snow), BOLD);
        h += 25;
        static const char* const N[SLOTS] = {"head", "body", "hands", "feet", "shield", "charm"};
        const double e = std::min(62., (lw - 25) / 6);
        for (int i = 0; i < SLOTS; i++) slot(g.eq[i], "q", i, {x + i * (e + 5), y + h, e, e}, 0, false, N[i]);
        h += e + 9;
        if (g.quivered()) {
          std::vector<int> qi;
          for (int i = 0; i < (int)g.qv.size(); i++)
            if (g.qv[i]) qi.push_back(i);
          int all = 0;
          for (int i : qi) all += g.qv[i].n;
          c.text("Quiver", x, y + h, 14.5, Col(mute), BOLD);
          c.right(qi.empty() ? Str("empty. Arrows and bolts find their own way in") : S(all) + " shafts, no weight", x + lw, y + h, 14.5,
                  Col(soft), PLAIN);
          h += 24;
          const double qs = std::min(52., (lw - 9 * 4) / 10);
          for (size_t n = 0; n < qi.size(); n++) {
            const Stack& q = g.qv[qi[n]];
            const Rect r{x + (n % 10) * (qs + 4), y + h + (n / 10) * (qs + 4), qs, qs};
            slot(q, "v", qi[n], r, 0, q.i == g.am[0] || q.i == g.am[1]);
            if (k.over(r)) k.tip(ITEM(q.i).name + (cont.empty() ? ". Click to shoot this kind first" : ". Click to put it away"));
          }
          h += qi.empty() ? 0 : (qi.size() + 9) / 10 * (qs + 4) + 6;
        }
        h += info(x, y + h, lw);
        const double rx = x + lw + 18, rw = w - lw - 18;
        double rh = 0;
        if (box) {
          const Inv& v = arr(cont);
          rh = 9;
          c.text(contName, rx, y + rh, 14.5, Col(mute), BOLD);
          if (!g.onlyOf.empty()) c.right(g.onlyOf + " only", rx + rw, y + rh, 14.5, Col(snow), BOLD);
          rh += 25;
          const int n = std::max(1, (int)((rw + 4) / 58));
          const int per = std::min(n, v.size() > 30 ? 8 : v.size() % 5 ? 6 : 5);
          for (int i = 0; i < (int)v.size(); i++) slot(v[i], cont, i, {rx + (i % per) * 58, y + rh + (i / per) * 58, 54, 54});
          rh += (v.size() + per - 1) / per * 58 + 6;
          double bx = rx;
          auto bt = [&](const char* id, const Str& l, bool hot) {
            const double bw = c.width(l, 16, BOLD) + 28;
            if (bx + bw > rx + rw && bx > rx) {
              bx = rx;
              rh += 43;
            }
            const Rect r{bx, y + rh, bw, 36};
            bx += bw + 7;
            return k.button(id, r, l, {hot});
          };
          if (bt("all", "Take all", true)) send(J::obj({{"c", "loot"}, {"a", cont}}));
          if (bt("same", "Store matching", false)) send(J::obj({{"c", "stash"}, {"b", cont}, {"same", 1}}));
          if (bt("stash", "Store all but hotbar", false)) send(J::obj({{"c", "stash"}, {"b", cont}}));
          rh += 45;
        } else {
          rh = std::max(h, std::min(620., c.H - 220));
          double top = 0;
          const double y0 = y;
          if (ptab == "craft") {
            if (seeker("seek", {rx, y + 5, rw, 34}, seek, "Search: an axe, rope, fish, medicine...")) k.offset("craftcraft" + craft) = 0;
            top = 44;
            if (!ledg.empty() && starts(ledg, "r:")) top += ledger(ledg, rx + 2, y + top, rw - 4);
          }
          k.scroll("craft" + ptab + craft, {rx, y0 + top, rw, std::max(90., rh - top)}, [&](double a, double b, double cw) {
            return ptab == "gear" ? gearTab(a, b, cw) : ptab == "bag" ? bagTab(a, b, cw) : recipes(a, b, cw);
          });
        }
        return std::max(h, rh);
      });
  if (shut) close();
}
double Ui::recipes(double x, double y, double w) {
  static const char* const CATS[10] = {"All",   "Tools",   "Weapons", "Clothing", "Vessels",
                                       "Runes", "Camping", "Food",    "Medicine", "Materials"};
  const Str find = plainText(seek);
  double h = 2, tx = x;
  if (find.empty())
    for (const char* q : CATS) {
      if (tx + c.width(q, 14, BOLD) + 18 > x + w) {
        tx = x;
        h += 28;
      }
      if (k.tab(Str("cf") + q, tx, y + h, q, craft == q, 14, 9)) craft = q;
    }
  if (find.empty()) h += 34;
  bool some = false;
  std::vector<Str> ats{"", "fire", "chop", "loom", "workbench", "smelt", "wheel", "pitkiln", "forge"};
  std::stable_sort(ats.begin(), ats.end(), [&](const Str& a, const Str& b) { return g.station(a) > g.station(b); });
  static const std::unordered_map<Str, Str> NAMES{{"", "By hand"},
                                                  {"fire", "At a fire"},
                                                  {"workbench", "At the workbench"},
                                                  {"chop", "At the chopping block"},
                                                  {"loom", "At the loom"},
                                                  {"forge", "At the forge"},
                                                  {"smelt", "At the smelting pit"},
                                                  {"wheel", "At the potter’s wheel"},
                                                  {"pitkiln", "In the pit kiln"}};
  for (const Str& at : ats) {
    const bool here = g.station(at);
    std::vector<std::pair<int, const Recipe*>> l;
    for (const Recipe& r : D.recipes) {
      if (r.at != at) continue;
      if (find.empty() ? craft != "All" && r.cat != craft : !matches(r, find)) continue;
      bool known = !find.empty() || here || at.empty() || r.in.empty();
      if (!known)
        for (const auto& q : r.in)
          if (g.have(q.first, k.now)) known = true;
      if (known) l.push_back({here && (r.up.empty() || g.station(at, r.up)) && can(r.in) ? 0 : 1, &r});
    }
    if (l.empty()) continue;
    some = true;
    auto rank = [&](const std::pair<int, const Recipe*>& a) {
      return find.empty() || plainText(ITEM(a.second->out).name).find(find) != Str::npos ? a.first : a.first + 2;
    };
    std::stable_sort(l.begin(), l.end(), [&](auto& a, auto& b) { return rank(a) < rank(b); });
    c.text(NAMES.at(at), x, y + h, 15.5, Col(gold), TITLE, 22);
    if (!here) c.text("not in reach", x + c.width(NAMES.at(at), 15.5, TITLE) + 8, y + h, 13.5, Col(mute), PLAIN, 22);
    h += 27;
    std::vector<Kit::Card> cs;
    for (const auto& [no, r] : l) {
      const ItemDef& d = ITEM(r->out);
      Kit::Card q;
      q.id = "r" + r->id;
      q.icon = d.icon;
      q.title = d.name + (r->n > 1 ? " ×" + S(r->n) : "");
      q.price = cost(r->in);
      if (r->in.empty()) q.price.push_back({"snow", Col(ok)});
      if (!r->up.empty() && !g.station(at, r->up)) q.price.push_back({"needs " + lower(D.upg[r->up].name), Col(bad)});
      q.dim = no;
      q.tip = d.desc;
      cs.push_back(q);
    }
    int u = -1, how = 0;
    h += k.cards(cs, x, y + h, w, 205, 42, u, how) + 13;
    if (k.hotCard >= 0 && asks("rc" + l[k.hotCard].second->id, true)) tellOf(l[k.hotCard].second->out, false);
    if (u >= 0 && !(how == 1 && ask.shown)) {
      k.sound("ui");
      if (l[u].first) {
        ledg = "r:" + l[u].second->id;
        trail.clear();
      } else send(J::obj({{"c", "craft"}, {"r", l[u].second->id}, {"n", how == 3 || k.in.shift ? 5 : 1}}));
    }
  }
  if (!find.empty()) {
    const double f = findings(find, x, y + h, w);
    if (f) {
      some = true;
      h += f;
    }
    if (!some) h += c.para("Nothing in the valley goes by that name.", x, y + h + 4, w, 15.5, Col(soft)) + 8;
  }
  return h;
}
double Ui::gearTab(double x, double y, double w) {
  std::vector<std::pair<Str, int>> l;
  auto bench = [](const Stack& q) {
    std::vector<Str> o;
    for (const Str& u : modsFor(q))
      if (D.mods[u].at != "forge") o.push_back(u);
    return o;
  };
  for (int i = 0; i < (int)g.inv.size(); i++)
    if (!bench(g.inv[i]).empty()) l.push_back({"i", i});
  for (int i = 0; i < SLOTS; i++)
    if (!bench(g.eq[i]).empty()) l.push_back({"q", i});
  double top_ =
      c.para(
          "Weapons, tools, shields and runes: stand by a forge and press E. Coats, hats and boots are lined and waxed here, at a workbench.",
          x, y + 6, w, 14.5, Col(soft), PLAIN, 19) +
      14;
  if (l.empty()) return top_;
  y += top_;
  if (!has(l, gsel)) gsel = l[0];
  double h = 4;
  const int per = std::max(1, (int)((w + 4) / 54));
  for (size_t i = 0; i < l.size(); i++) {
    const Rect r{x + (i % per) * 54., y + h + (i / per) * 54., 50, 50};
    const Stack s = at(l[i].first, l[i].second);
    const bool on = l[i] == gsel;
    c.box(r, Col(on ? 0x23395c : 0x101d33), 4, Col(on || k.over(r) ? gold : line), on ? 2 : 1);
    c.icon(ITEM(s.i).icon, r.x + 3, r.y + 3, 44);
    if (k.over(r)) k.tip(ITEM(s.i).name);
    if (k.click("gs" + S(i), r)) {
      gsel = l[i];
      k.sound("ui");
    }
  }
  h += (l.size() + per - 1) / per * 54. + 8;
  const Stack s = at(gsel.first, gsel.second);
  const Gear G = gear(s);
  const J where = gsel.first == "q" ? J::obj({{"e", EQUIP[gsel.second]}}) : J::obj({{"i", gsel.second}});
  auto to = [&](J q) {
    for (const auto& [a, b] : where.fields()) q.set(a, b);
    send(q);
  };
  c.text(ITEM(s.i).name, x, y + h, 17, Col(gold), TITLE, 30);
  if (G.dur && s.worn() && s.d < G.dur) {
    const Str t = g.station("grind") ? "Sharpen and mend" : "Mend at a grindstone";
    const double bw = c.width(t, 14, BOLD) + 22;
    if (k.button("whet", {x + w - bw, y + h, bw, 28}, t, {false, false, 14})) to(J::obj({{"c", "whet"}}));
  }
  h += 38;
  std::vector<Kit::Card> cs;
  const auto ms = bench(s);
  for (const Str& q : ms) {
    const Mod& m = D.mods[q];
    const bool on = has(s.u, q), here = g.station(m.at) && (m.up.empty() || g.station(m.at, m.up));
    bool swap = false;
    if (!on)
      for (const Str& u : s.u)
        if (D.mods[u].slot == m.slot) swap = true;
    Kit::Card k2;
    k2.id = "mod" + q;
    k2.icon = ITEM(m.cost[0].first).icon;
    k2.title = m.name;
    k2.desc = m.desc + (swap ? ". Replaces what is there" : "");
    if (!on) {
      k2.price = cost(m.cost);
      if (!here) k2.price.push_back({m.up.empty() ? "by a " + m.at : D.upg[m.up].name, Col(bad)});
    }
    k2.done = k2.off = on;
    k2.dim = !on && !(here && can(m.cost));
    cs.push_back(k2);
  }
  int u = -1, how = 0;
  h += k.cards(cs, x, y + h, w, 222, 42, u, how);
  if (u >= 0) {
    k.sound("ui");
    to(J::obj({{"c", "mod"}, {"u", ms[u]}}));
  }
  return h + top_;
}

// ---------------------------------------------------------------- building and changing
void Ui::build() {
  static const std::unordered_map<Str, Str> N{{"House", "House"},          {"Fire", "Fire"},    {"Work", "Work and storage"},
                                              {"Farm", "Homestead"},       {"Home", "Furnish"}, {"Wall", "On walls"},
                                              {"Light", "Light and yard"}, {"Camp", "Camp"}};
  std::vector<Str> ids;
  std::vector<Kit::Card> cs;
  const Str find = plainText(seekB);
  for (const auto& [id, d] : D.build.list)
    if ((find.empty() ? d.cat == cat : matches(d, find)) && !d.hidden) {
      Kit::Card q;
      q.id = "b" + id;
      q.icon = d.icon.empty() ? id : d.icon;
      q.title = d.name;
      q.price = cost(price(id));
      if (d.kos) q.price.push_back({"+" + num(d.kos) + " kos", Col(mute)});
      q.dim = !afford(id);
      q.tip = d.desc;
      cs.push_back(q);
      ids.push_back(id);
    }
  int u = -1, how = 0;
  k.hotCard = -1;
  const bool shut = k.window(
      "bm", 980, c.H * .44 + 40, Kit::Bottom, "Build",
      [&](double x, double y, double) {
        for (const Str& q : D.cats)
          if (k.tab("cat" + q, x, y + 6, N.count(q) ? N.at(q) : q, q == cat && find.empty())) {
            cat = q;
            seekB.clear();
            k.forget("bm");
            k.sound("ui");
          }
      },
      [&](double x, double y, double w) {
        double h = 40;
        if (seeker("seekB", {x, y, std::min(340., w), 32}, seekB, "Search: a bed, light, storage...")) k.forget("bm");
        if (cs.empty()) return h + c.para("Nothing to build goes by that name.", x, y + h, w, 15.5, Col(soft)) + 8;
        return h + k.cards(cs, x, y + h, w, 222, 48, u, how);
      });
  if (k.hotCard >= 0 && k.hotCard < (int)ids.size() && u < 0 && !k.in.down[0] && !afford(ids[k.hotCard]))
    k.tip(BUILD(ids[k.hotCard]).desc + " Click to see what is missing");
  if (!ledg.empty() && starts(ledg, "b:")) {
    const double w = std::min(480., c.W - 24), was = c.alpha;
    c.dry = true;
    const double h = ledger(ledg, 0, 0, w);
    c.dry = false;
    c.alpha = was;
    const double top = c.H - 86 - std::min(c.H * .44 + 40, c.H * .44 + 40), ly = std::max(8., top - h - 2);
    const Rect lr{(c.W - w) / 2, ly, w, h - 10};
    k.solid(lr);
    ledger(ledg, lr.x, lr.y, w);
    if (building.size()) return;
  }
  if (u >= 0) {
    if (afford(ids[u])) {
      close();
      building = ids[u];
    } else {
      ledg = "b:" + ids[u];
      trail.clear();
    }
    k.sound("ui");
  } else if (shut) close();
}
bool Ui::wide() const {
  const Struct* s = g.st->get(imId);
  return s && (s->d->kind == Kind::Edge || s->d->kind == Kind::Cell);
}
double Ui::swatches(int part, int now, double x, double y, double w) {
  const int n = (int)D.paints.size(), per = std::max(1, (int)((w + 7) / 41));
  for (int i = 0; i < n; i++) {
    const Rect r{x + i % per * 41., y + i / per * 41., 34, 34};
    const bool on = i == now, o = k.over(r);
    if (on) c.box(r.in(-4), Col(gold), 21);
    if (on) c.box(r.in(-2), Col(panel), 19);
    if (D.paints[i].hex.empty()) c.planks(r, 17);
    else {
      const Col p((uint32_t)strtoul(D.paints[i].hex.c_str(), nullptr, 16));
      c.box(r, p, 17, Col(0xffffff, o ? .8 : .19), 2);
    }
    if (o) k.tip(D.paints[i].name);
    if (k.click("sw" + S(part) + "-" + S(i), r))
      send(J::obj({{"c", "paint"}, {"id", imId}, {"col", i}, {"part", part}, {"all", imAll && wide() ? 1 : 0}}));
  }
  return (n + per - 1) / per * 41. + 4;
}
void Ui::change() {
  const Struct* s = g.st->get(imId);
  if (!s) return close();
  const BuildDef& d = *s->d;
  const double mx = maxHp(*s);
  const int all = imAll && wide() ? 1 : 0;
  const bool shut = k.window("im", 980, c.H - 110, Kit::Middle, d.name, nullptr, [&](double x, double y, double w) {
    double h = 2, bx = x + w;
    auto bt = [&](const Str& id, const Str& l, bool hot) {
      const double bw = c.width(l, 16, BOLD) + 28;
      bx -= bw + 7;
      return k.button(id, {bx + 7, y + h, bw, 36}, l, {hot});
    };
    {
      const double bw = c.width("Sure? Press again", 16, BOLD) + 24;
      bx -= bw + 7;
      if (really("tear", {bx + 7, y + h, bw, 36}, "Dismantle", "Sure? Press again"))
        send(J::obj({{"c", "demolish"}, {"id", imId}, {"k", "struct"}}));
    }
    if (bt("mend", "Mend", false)) send(J::obj({{"c", "mend"}, {"id", imId}, {"all", all}}));
    if (wide() && bt("imall", imAll ? "The whole house" : "Only this piece", imAll)) imAll = !imAll;
    k.meter({x, y + h + 14, 130, 8}, s->hp / mx, Col(0x7fbf7a), Col(0x7fbf7a));
    c.text(s->hp >= mx - 1 ? Str("Sound") : "Damaged, " + S((int)m::round(clamp(s->hp / mx) * 100)) + "%", x + 140, y + h, 14.5, Col(mute),
           PLAIN, 36);
    h += 50;
    std::vector<Str> ids;
    std::vector<Kit::Card> cs;
    for (const auto& [id, u] : D.upg.list) {
      if (!has(u.fits, s->t)) continue;
      const bool on = has(s->up, id), wait = !u.need.empty() && !has(s->up, u.need);
      const Cost p = cut(u.cost, g.fx(Fx::upg));
      Kit::Card q;
      q.id = "up" + id;
      q.icon = u.model.empty() ? ITEM(u.cost[0].first).icon : u.model;
      q.title = u.name;
      q.desc = u.desc;
      if (!on) {
        if (wait) q.price = {{"after " + lower(D.upg[u.need].name), Col(bad)}};
        else q.price = cost(p);
      }
      q.done = q.off = on;
      q.dim = !on && (wait || !can(p));
      cs.push_back(q);
      ids.push_back(id);
    }
    if (cs.empty()) h += c.para("Nothing to add to this one.", x, y + h, w, 16, Col(soft)) + 8;
    else {
      int u = -1, how = 0;
      h += k.cards(cs, x, y + h, w, 272, 48, u, how) + 8;
      if (u >= 0) {
        k.sound("ui");
        send(J::obj({{"c", "upgrade"}, {"id", imId}, {"u", ids[u]}, {"all", all}}));
      }
    }
    if (d.paint) {
      c.text(d.trim.empty() ? "Colour" : "Paint", x, y + h + 6, 15.5, Col(gold), TITLE, 22);
      h += 36;
      h += swatches(1, s->c, x + 4, y + h, w - 8);
    }
    if (!d.trim.empty()) {
      c.text(d.trim, x, y + h + 6, 15.5, Col(gold), TITLE, 22);
      h += 36;
      h += swatches(2, s->c2, x + 4, y + h, w - 8);
    }
    return h;
  });
  if (shut) close();
}
void Ui::trade() {
  std::vector<Kit::Card> cs;
  const auto& TT = tradeSet ? D.wares : D.trades;
  for (size_t i = 0; i < TT.size(); i++) {
    const Trade& t = TT[i];
    const int ask = iceil(t.ng * (1 + g.fx(Fx::trade)) - .01);
    const bool okk = g.count(t.give) >= ask;
    Kit::Card q;
    q.id = "t" + S(i);
    q.icon = ITEM(t.get).icon;
    q.title = qty(t.nt, t.get);
    q.price = {{"for " + qty(ask, t.give), Col(okk ? ok : bad)}};
    q.dim = !okk;
    q.tip = ITEM(t.get).desc;
    cs.push_back(q);
  }
  int u = -1, how = 0;
  if (k.window("trade", 980, c.H - 110, Kit::Middle, tradeWho, nullptr, [&](double x, double y, double w) {
        double h = c.para("“" + tradeLine + "”", x, y + 2, w, 17.5, Col(snow)) + 14;
        return h + k.cards(cs, x, y + h, w, 250, 48, u, how);
      }))
    close();
  if (u >= 0) send(J::obj({{"c", "trade"}, {"i", u}, {"set", tradeSet}}));
}

// ---------------------------------------------------------------- journal and skills
void Ui::journal() {
  static const std::pair<const char*, const char*> T[5] = {
      {"goals", "Tasks"}, {"errands", "Errands"}, {"pages", "Pages"}, {"runes", "Rune stones"}, {"guide", "Survival notes"}};
  if (k.window(
          "journal", 760, c.H - 110, Kit::Middle, "Journal",
          [&](double x, double y, double) {
            for (const auto& t : T)
              if (k.tab(Str("j") + t.first, x, y + 6, t.second, jtab == t.first)) {
                jtab = t.first;
                k.forget("journal");
                k.sound("ui");
              }
          },
          [&](double x, double y, double w) {
            double h = 0;
            auto note = [&](const Str& a, const Str& b, bool done, bool tick = false) {
              const double hh = c.paraH(b, w - 24, 16, PLAIN, 22) + 24 + 16;
              const double al = c.alpha;
              if (done) c.alpha = .55 * al;
              c.box({x, y + h, w, hh}, Col(dark), 4);
              c.text(a, x + 12, y + h + 7, 16.5, Col(snow), BOLD, 23);
              if (tick) c.sign("check", x + 18 + c.width(a, 16.5, BOLD), y + h + 11, 15, Col(ok));
              c.para(b, x + 12, y + h + 31, w - 24, 16, Col(soft), PLAIN, 22);
              c.alpha = al;
              h += hh + 7;
            };
            if (jtab == "errands") h = errands(x, y, w, true);
            if (jtab == "goals")
              for (const Goal& q : D.goals) {
                const bool d = has(g.goals, q.id);
                note(q.title, q.hint, d, d);
              }
            if (jtab == "pages") {
              if (g.lore.empty()) h = c.para("Torn pages lie near the old buildings. None found yet.", x, y, w, 16, Col(soft));
              for (int n : g.lore)
                if (n >= 0 && n < (int)D.pages.size()) note(D.pages[n].title, D.pages[n].text, false);
            }
            if (jtab == "runes")
              for (const RuneDef& r : D.runes) {
                if (has(g.runes, r.id)) note(r.name, r.fx, false);
                else note("An unread stone", "Five runestones stand in the valley. Each one read is a gift to everyone in camp.", true);
              }
            if (jtab == "guide")
              for (const auto& q : NOTES) note(q[0], q[1], false);
            return h;
          }))
    close();
}
static const std::unordered_map<Str, uint32_t> BC{{"wood", 0x8fb56a},  {"hunt", 0xe08a5a},   {"food", 0xf0c069},
                                                  {"build", 0x7fb0dc}, {"endure", 0xd98a98}, {"trail", 0x8fd0c8}};
/** a spider's web: spokes for the six callings, threads between them, and every skill a knot */
void Ui::skills() {
  const int all = pointsAt(g.xp), left = std::max(0, all - spent(g.perks));
  const double a = xpFor(all), n = xpFor(all + 1);
  const PView* me = g.my();
  const Str hero = me ? me->ch : Str();
  const Hero& H = heroOf(hero);
  if (k.window(
          "skills", std::min(1240., c.W - 30), c.H - 24, Kit::Middle,
          left ? S(left) + " skill point" + (left > 1 ? "s" : "") + " to spend" : Str("Skills"),
          [&](double x, double y, double w) {
            const Rect b{x + w - 150, y + 6, 150, 33};
            if (spent(g.perks)) {
              if (really("forget", b, "Start over", "Take all back?")) send(J::obj({{"c", "forget"}}));
            } else k.button("forget", b, "Start over", {false, true});
            const Rect m{b.x - 220, y + 18, 206, 9};
            if (m.x > x) {
              k.meter(m, (g.xp - a) / (n - a), Col(ember), Col(gold));
              if (k.over(m.in(-6)))
                k.tip(S((int)m::round(g.xp - a)) + " of " + S((int)(n - a)) + " to the next point. Everything you do teaches you");
            }
          },
          [&](double x, double y, double w) {
            const double h = std::max(330., c.H - 24 - 74 - 12);
            if (c.dry) return h;
            const Rect R{x, y, w, h};
            c.box(R, Col(0x101d33), Col(0x0a1424), 5);
            c.clip(R);
            const bool over = k.over(R);
            if (over && k.in.wheel) {
              const double was = webZ;
              webZ = clamp(webZ * std::pow(1.12, k.in.wheel), .8, 2.4);
              const double mx = k.in.mx - x - w / 2 - webX, my = k.in.my - y - h / 2 - webY;
              webX -= mx * (webZ / was - 1);
              webY -= my * (webZ / was - 1);
            }
            if (over && k.in.hit[0] && !webHot) {
              webDrag = true;
              webMX = k.in.mx;
              webMY = k.in.my;
              webFar = 0;
            }
            if (webDrag) {
              if (!k.in.down[0]) webDrag = false;
              else {
                webX += k.in.mx - webMX;
                webY += k.in.my - webMY;
                webFar += std::hypot(k.in.mx - webMX, k.in.my - webMY);
                webMX = k.in.mx;
                webMY = k.in.my;
              }
            }
            const double U = h / 2 / 5.95 * webZ, V0 = std::min(w / 2 / 6.6 * webZ, U * 1.5), lim = V0 * 4;
            webX = clamp(webX, -lim, lim);
            webY = clamp(webY, -lim, lim);
            const double X = x + w / 2 + webX, Y = y + h / 2 + webY;
            auto P = [&](const Perk& p) { return Vec2d{X + p.x * V0, Y + p.y * U}; };
            int bi = 0;
            for (const auto& [b, br] : D.branches.list) { // the web itself, slack between its spokes
              const double q0 = bi * PI / 3, q1 = q0 + PI / 3;
              const uint32_t bc = BC.at(b);
              c.line(X, Y, X + std::sin(q0) * V0 * 5.35, Y - std::cos(q0) * U * 5.35, 1.4, Col(bc, .34));
              for (int ring = 1; ring <= 5; ring++)
                for (int i = 0; i < 7; i++) {
                  auto at = [&](double t) {
                    const double q = lrp(q0, q1, t), rr = ring * (1 - .115 * std::sin(PI * t));
                    return Vec2d{X + std::sin(q) * rr * V0, Y - std::cos(q) * rr * U};
                  };
                  const Vec2d u = at(i / 7.), v = at((i + 1) / 7.);
                  c.line(u.x, u.z, v.x, v.z, 1, Col(0xb9cdea, .24));
                }
              const double pulse = std::fmod(k.now * .22 + bi * .17, 1);
              c.disc(X + std::sin(q0) * V0 * 5.35 * pulse, Y - std::cos(q0) * U * 5.35 * pulse, 2.2 * std::sqrt(webZ),
                     Col(bc, .7 * std::sin(PI * pulse)));
              const double sd = std::sin(q0), cq = std::cos(q0),
                           tx = X + sd * V0 * 5.0 + (std::fabs(sd) < .1 ? V0 * .95 : m::sign(sd) * V0 * .95),
                           ty = Y - cq * U * (std::fabs(sd) < .1 ? 5.0 : 5.15) -
                                (std::fabs(sd) < .1 ? 0
                                 : cq > 0           ? U * .05
                                                    : -U * .1),
                           fs = clamp(17 * std::sqrt(webZ), 14, 24);
              c.center(br.name, tx, ty - fs * .7, fs, Col(bc), TITLE, fs * 1.3, true);
              bi++;
            }
            auto rank = [&](const Str& id) {
              auto i = g.perks.find(id);
              return i == g.perks.end() ? 0 : i->second;
            };
            for (const auto& [id, p] : D.perks.list) {
              const Vec2d v = P(p);
              auto thread = [&](double ux, double uz, bool on, bool half, uint32_t bc) {
                if (on) c.line(ux, uz, v.x, v.z, 7 * webZ, Col(bc, .16));
                c.line(ux, uz, v.x, v.z, on ? 3 : half ? 2 : 1.4, on ? Col(bc) : half ? Col(bc, .62) : Col(0x8ba3c6, .5));
                if (on) {
                  const double q = std::fmod(k.now * .55 + ux * .013 + uz * .007, 1);
                  c.disc(lrp(ux, v.x, q), lrp(uz, v.z, q), 3 * std::sqrt(webZ), Col(0xffffff, .85 * std::sin(PI * q)));
                }
              };
              if (p.to.empty()) thread(X, Y, rank(id), true, BC.at(p.b));
              for (const Str& o : p.to) {
                const Vec2d u = P(D.perks[o]);
                thread(u.x, u.z, rank(id) && rank(o), rank(id) || rank(o), BC.at(rank(o) || !rank(id) ? D.perks[o].b : p.b));
              }
            }
            {
              const double r0 = U * .46;
              c.shadow({X - r0, Y - r0, 2 * r0, 2 * r0}, r0, 18, Col(gold, .3));
              c.disc(X, Y, r0, Col(0x1b2f4e));
              c.icon(D.heroes.has(hero) ? "h_" + hero : Str("i_compass"), X - r0 * .86, Y - r0 * .86, r0 * 1.72);
              c.ring(X, Y, r0 + 3, 4, clamp((g.xp - a) / (n - a)), Col(gold), Col(0x0b1424));
            }
            for (auto i = flows.begin(); i != flows.end();) {
              const double was = i->second;
              i->second += k.dt;
              const Perk& a0 = D.perks[i->first];
              const Vec2d u = P(a0);
              std::vector<Str> nb = a0.to;
              for (const auto& [o, q] : D.perks.list)
                if (has(q.to, i->first)) nb.push_back(o);
              for (const Str& o : nb) {
                const Perk& q = D.perks[o];
                const Vec2d v = P(q);
                const double t = clamp(was / .55);
                if (was < .55) {
                  const double e = t * t * (3 - 2 * t);
                  const Col fc(BC.at(a0.b));
                  for (int n = 0; n < 5; n++) {
                    const double z = std::max(0., e - n * .05);
                    c.disc(lrp(u.x, v.x, z), lrp(u.z, v.z, z), (5 - n * .8) * std::sqrt(webZ),
                           Col(n ? BC.at(a0.b) : 0xffffff, .9 - n * .16));
                  }
                  (void)fc;
                }
                if (was < .55 && i->second >= .55 && canLearn(g.perks, g.xp, o) != "No thread leads here yet" && !g.perks.count(o)) {
                  k.wave(v.x, v.z, U * .75, Col(BC.at(q.b), .9), .5, 4);
                  k.sparks(v.x, v.z, 9, Col(BC.at(q.b)), 120, 2.4, .5, 0);
                }
              }
              if (i->second > 1) i = flows.erase(i);
              else ++i;
            }
            bool hot = false;
            const double comeIn = k.age("skillsin");
            const Str* hov = nullptr;
            const double sz0 = U * .37;
            for (const auto& [id, p] : D.perks.list) {
              Vec2d v = P(p);
              const int r = rank(id);
              const Str why = canLearn(g.perks, g.xp, id);
              const bool can = why.empty(), full = r >= p.max, shut = !r && why == "No thread leads here yet", big = p.cost > 2;
              const double rr = sz0 * (big ? 1.24 : p.cost > 1 ? 1.08 : 1);
              const uint32_t bc = BC.at(p.b);
              const Rect q{v.x - rr, v.z - rr, 2 * rr, 2 * rr};
              const bool o = over && std::hypot(k.in.mx - v.x, k.in.my - v.z) < rr + 2;
              if (o) hov = &id;
              if (o && can) hot = true;
              bool done = false;
              const double hp = can ? k.hold("sk" + id, o, p.cost > 1 ? 1. : .75, done) : 0;
              const double e = Kit::back((comeIn - std::hypot(p.x, p.y) * .045) / .3), hv = k.ease("w" + id, o ? 1 : 0, 16);
              double burst = 0;
              if (auto q = webGlow.find(id); q != webGlow.end()) burst = q->second;
              if (e <= .01) continue;
              const Vec2d v0 = v;
              c.push(v0.x, v0.z, std::max(.01, e) * (1 + .08 * hv + .16 * hp + .5 * burst * burst), std::sin(k.now * 83) * hp * 3.4,
                     std::cos(k.now * 71) * hp * 3.4);
              const double al = c.alpha;
              if (shut) c.alpha = al * (o ? .95 : .7);
              double& gl = webGlow[id];
              gl = std::max(0., gl - k.dt * 1.3);
              if (r || can || gl > 0) c.shadow(q, rr, (can ? 9 + 4 * std::sin(k.now * 3.4 + p.x) : 7) + gl * 26, Col(bc, can ? .6 : .38));
              if (hp > 0) {
                c.shadow(q, rr, 10 + 34 * hp, Col(0xffffff, .5 * hp));
                c.ring(v.x, v.z, rr + 8, 5, hp, Col(0xffffff), Col(0x0a1424, .8));
                if (std::fmod(k.now, .045) < k.dt) {
                  const double an = hp * 6.283;
                  k.sparks(v.x + std::sin(an) * (rr + 6), v.z - std::cos(an) * (rr + 6), 2, Col(bc), 90, 2.4, .45, 60);
                }
              }
              if (r && !shut) {
                const double an = k.now * 1.1 + p.x * 2;
                c.disc(v.x + std::cos(an) * (rr + 5), v.z + std::sin(an) * (rr + 5), 2, Col(bc, .8));
              }
              c.disc(v.x, v.z, rr,
                     Col(full ? 0x2a4a35
                         : r  ? 0x2b4c74
                              : 0x182a45),
                     Col(o          ? 0xffffff
                         : full     ? gold
                         : r || can ? bc
                                    : 0x3c5275),
                     o || full ? 3 : 2);
              const double z = rr * 1.36;
              c.icon(D.items.has(p.i) ? ITEM(p.i).icon : Str("i_stick"), v.x - z / 2, v.z - z / 2, z, 1, r || can ? 0 : .8);
              const double dw = 5.5 * std::sqrt(webZ) + 2, gx = v.x - (p.max * dw - 2) / 2;
              for (int i = 0; i < p.max; i++)
                c.disc(gx + i * dw + (dw - 2) / 2, v.z + rr + 5, dw * .32, Col(i < r ? bc : 0x0a1322), Col(i < r ? bc : 0x5a7299), 1);
              if (shut) c.sign("lock", v.x + rr * .45, v.z - rr * 1.02, rr * .62, Col(mute));
              if (webZ > 1.25) c.center(p.name, v.x, v.z + rr + 10, 12.5, Col(snow), BOLD, 16, true);
              if (burst > 0) c.disc(v.x, v.z, rr, Col(0xffffff, burst * .8));
              c.pop();
              c.alpha = al;
              if (done) {
                k.sound("learned");
                gl = 1;
                flows[id] = 0;
                send(J::obj({{"c", "learn"}, {"i", id}}));
                k.sparks(v0.x, v0.z, 70, Col(bc), 380, 4, 1.1, 120);
                k.sparks(v0.x, v0.z, 26, Col(0xffffff), 240, 2.6, .8, 60);
                k.wave(v0.x, v0.z, U * 1.3, Col(0xffffff), .45, 6);
                k.wave(v0.x, v0.z, U * 2.2, Col(bc), .75, 4);
                k.wave(v0.x, v0.z, U * 3.2, Col(bc, .6), 1.1, 2);
              }
            }
            webHot = hot;
            {
              const Str id = hov ? *hov : webLast;
              if (hov) webLast = *hov;
              const double bw = std::min(290., w * .4), bx = x + 12;
              if (const Perk* p = D.perks.get(id)) {
                const int r = rank(id);
                const Str why = canLearn(g.perks, g.xp, id);
                const uint32_t bc = BC.at(p->b);
                const double th = c.paraH(p->text, bw - 24, 15, PLAIN, 20), nh = c.paraH(p->name, bw - 24, 19, TITLE, 24),
                             bh = nh + th + 74, by = y + h - bh - 12;
                c.shadow({bx, by, bw, bh}, 5, 14, Col(0, .5));
                c.box({bx, by, bw, bh}, Col(0x182a45, .96), Col(0x101d33, .96), 5, Col(bc, .7), 1);
                c.para(p->name, bx + 12, by + 9, bw - 24, 19, Col(snow), TITLE, 24);
                c.para(p->text, bx + 12, by + 13 + nh, bw - 24, 15, Col(soft), PLAIN, 20);
                c.text(D.branches[p->b].name + ", " + S(r) + " of " + S(p->max), bx + 12, by + 19 + nh + th, 13.5, Col(bc), BOLD, 18);
                c.text(why.empty() ? (p->cost > 1 ? "Hold to learn, " + S(p->cost) + " points" : Str("Hold to learn")) : why, bx + 12,
                       by + 39 + nh + th, 14.5,
                       Col(why.empty()         ? gold
                           : why == "Mastered" ? ok
                                               : mute),
                       BOLD, 20);
              } else {
                Str t = "Every skill hangs on a thread. Learn one and the threads from it open the next, also across to other callings.";
                if (!H.title.empty()) {
                  t += " " + H.name + ": ";
                  for (size_t i = 0; i < H.good.size(); i++) t += (i ? ", " : "") + lower(H.good[i]);
                  t += ".";
                }
                const double th = c.paraH(t, bw - 24, 14.5, PLAIN, 19);
                c.box({bx, y + h - th - 34, bw, th + 22}, Col(0x182a45, .9), 5, Col(line), 1);
                c.para(t, bx + 12, y + h - th - 24, bw - 24, 14.5, Col(soft), PLAIN, 19);
              }
              c.right("Wheel to zoom, drag to move", x + w - 12, y + h - 26, 13, Col(mute));
            }
            c.unclip();
            return h;
          }))
    close();
}
// ---------------------------------------------------------------- errands and people
Str Ui::errandText(const Game::TaskV& t) {
  const ErrandDef& e = D.errands[t.def];
  if (e.kind == "bring") return "Bring " + qty(e.n, e.i) + " (" + S(std::min(e.n, g.have(e.i, k.now))) + " at hand)";
  if (e.kind == "hunt") return "Hunt " + lower(MOB(e.i).name) + ": " + S(t.have) + " of " + S(e.n);
  if (e.kind == "make") return "Make " + lower(ITEM(e.i).name) + ": " + S(t.have) + " of " + S(e.n);
  return "Go to " + g.world->poi(e.i.c_str()).name;
}
double Ui::errands(double x, double y, double w, bool act) {
  double h = 0;
  if (g.tasks.empty())
    return c.para(
               "No errands just now. New ones come in the morning, from Áilu, from the crew you have brought home, and onto the camp board.",
               x, y, w, 16, Col(soft)) +
           8;
  for (const Game::TaskV& t : g.tasks) {
    const ErrandDef& e = D.errands[t.def];
    const Str say = "“" + e.say + "” " + t.from;
    const double iw = w - 24 - 58, sh = c.paraH(say, iw, 16, PLAIN, 21), hh = sh + 78;
    c.box({x, y + h, w, hh}, Col(dark), 5);
    const Str ic = e.kind == "hunt" ? Str("i_pelt") : e.kind == "go" ? Str("i_compass") : ITEM(e.i).icon;
    c.icon(ic, x + 10, y + h + 12, 46);
    double q = y + h + 9;
    c.para(say, x + 68, q, iw, 16, Col(snow), PLAIN, 21);
    q += sh + 4;
    c.text(errandText(t), x + 68, q, 15, Col(gold), BOLD, 20);
    std::vector<Span> l{{"Gives", Col(mute)}};
    for (const auto& [i, n] : e.give) l.push_back({qty(n, i), Col(ok)});
    l.push_back({fmt("%d hours left", (int)std::max(1., (t.until - g.t) * 24)), Col(mute)});
    k.flow(l, x + 68, q + 22, iw, 14, 8, BOLD);
    if (act) {
      if (e.kind == "bring") {
        const bool can = g.have(e.i, k.now) >= e.n && g.handy();
        if (k.button("er" + S(t.id), {x + w - 124, y + h + hh - 44, 112, 34}, "Hand in", {can, !can})) {
          k.sound("ui");
          send(J::obj({{"c", "errand"}, {"id", t.id}, {"o", "give"}}));
        }
      }
      if (really("dr" + S(t.id), {x + w - 124 - 120, y + h + hh - 44, 112, 34}, "Let it go", "Sure?"))
        send(J::obj({{"c", "errand"}, {"id", t.id}, {"o", "drop"}}));
    }
    h += hh + 7;
  }
  return h;
}
void Ui::board() {
  if (k.window("board", 720, c.H - 110, Kit::Middle, "Camp board", nullptr, [&](double x, double y, double w) {
        double h = errands(x, y, w, true);
        int home = 0;
        for (const auto& m : g.mates) home += m.state == 2;
        h += 6;
        c.text("The Havørna’s crew, " + S(home) + " of " + S((int)D.crew.size()) + " home", x, y + h, 16, Col(gold), TITLE, 24);
        h += 30;
        for (size_t i = 0; i < D.crew.size() && i < g.mates.size(); i++) {
          const CrewDef& q = D.crew[i];
          const auto& m = g.mates[i];
          const bool met = m.state > 0;
          const Rect r{x, y + h, w, 58};
          c.box(r, Col(dark), 5);
          if (met) c.icon("h_" + q.look, r.x + 6, r.y + 4, 50);
          else c.sign("person", r.x + 16, r.y + 14, 30, Col(line));
          c.text(met       ? q.name
                 : m.known ? Str("A survivor, marked on your map")
                           : Str("Still missing"),
                 r.x + 66, r.y + 7, 16, Col(met ? snow : mute), BOLD, 21);
          if (met)
            c.text(c.fit(m.state == 2 ? (m.fed ? q.work : "Hungry. Put food in a chest near the house")
                                      : "Walking with someone, looking for a bed",
                         w - 80, 14.5),
                   r.x + 66, r.y + 30, 14.5, Col(m.state == 2 && !m.fed ? bad : soft), PLAIN, 20);
          h += 64;
        }
        return h;
      }))
    close();
}
void Ui::talk() {
  const J& T = talking;
  if (k.window("talk", 620, c.H - 110, Kit::Middle, T["name"].str(), nullptr, [&](double x, double y, double w) {
        const double pw = 108;
        c.icon("h_" + T["look"].str(), x, y + 4, pw);
        const Str line = "“" + T["x"].str() + "”";
        double h = c.para(line, x + pw + 14, y + 4, w - pw - 14, 18, Col(snow), PLAIN, 25) + 10;
        std::vector<Span> l;
        bool can = true;
        for (const auto& [i, n] : T["need"].fields()) {
          const int have = g.have(i, k.now);
          can &= have >= n.i();
          l.push_back({qty(n.i(), i) + fmt(" (%d)", have), Col(have >= n.i() ? ok : bad)});
        }
        if (!l.empty()) h += k.flow(l, x + pw + 14, y + h, w - pw - 14, 16, 12, BOLD) + 12;
        else h += c.para(T["job"].str(), x + pw + 14, y + h, w - pw - 14, 14.5, Col(mute), PLAIN, 19) + 12;
        h = std::max(h, pw + 12);
        double bx = x + pw + 14;
        for (const J& o : T["opts"].items()) {
          const Str id = o.at(0).str(), t = o.at(1).str();
          const double bw = c.width(t, 16, BOLD) + 34;
          const bool off = id == "give" && !can;
          if (k.button("tk" + id, {bx, y + h, bw, 38}, t, {id == "give", off})) {
            send(J::obj({{"c", "talk"}, {"id", T["id"].i()}, {"o", id}}));
            k.sound("ui");
            close();
            return h;
          }
          bx += bw + 8;
        }
        if (k.button("tkbye", {bx, y + h, 100, 38}, "Goodbye")) close();
        return h + 44;
      }))
    close();
}

// ---------------------------------------------------------------- clothes
void Ui::wear() {
  const PView* me = g.my();
  if (!me) return;
  const Hero& H = heroOf(me->ch);
  static const char* const N[WORN] = {"Hat", "Coat", "Mittens", "Boots", "Scarf", "Pack"};
  auto put = [&](Dye d) {
    send(J::obj({{"c", "dye"}, {"e", wslot}, {"v", J::arr({d.main, d.trim, d.pat})}}));
    k.sound("cloth");
  };
  if (k.window(
          "wear", 400, c.H - 28, Kit::LeftSide, "Clothes", nullptr,
          [&](double x, double y, double w) {
            double h = 0, tx = x;
            auto tab = [&](const Str& id, const Str& l) {
              if (tx + c.width(l, 16, BOLD) + 24 > x + w) {
                tx = x;
                h += 35;
              }
              if (k.tab("ws" + id, tx, y + h, l, wslot == id, 16, 11)) {
                wslot = id;
                k.forget("wear");
                k.sound("ui");
              }
            };
            int e = -1;
            for (int i = 0; i < WORN; i++) {
              if ((i == W_HEAD && !g.eq[HEAD] && H.look.hat.empty()) || (i == W_HANDS && !g.eq[HANDS])) {
                if (wslot == WARDROBE[i]) wslot = "body";
                continue;
              }
              tab(WARDROBE[i], N[i]);
            }
            tab("hair", "Hair");
            for (int i = 0; i < WORN; i++)
              if (wslot == WARDROBE[i]) e = i;
            h += 42;
            auto head = [&](const Str& t, const Str& small = "") {
              c.text(t, x, y + h, 15.5, Col(gold), TITLE, 22);
              if (!small.empty()) c.text(small, x + c.width(t, 15.5, TITLE) + 8, y + h, 13.5, Col(mute), PLAIN, 22);
              h += 28;
            };
            auto grid = [&](const std::vector<Named>& l, int now, const Str& id, const std::function<void(int)>& f) {
              const double s = (w - 9 * 5) / 10;
              for (int i = 0; i < (int)l.size(); i++) {
                const Rect r{x + i % 10 * (s + 5), y + h + i / 10 * (s + 5), s, s};
                const bool on = i == now;
                if (on) c.box(r.in(-3), Col(gold), 6);
                Str hex = l[i].hex;
                if (hex.empty() && id == "hair") hex = H.hc;
                if (hex.empty()) {
                  c.box(r, Col(0x0d1a2e), 4, Col(line), 1);
                  c.sign("cross", r.x + s / 2 - 7, r.y + s / 2 - 7, 14, Col(mute));
                } else c.box(r, Col((uint32_t)strtoul(hex.c_str(), nullptr, 16)), 4, Col(0xffffff, k.over(r) ? .8 : .15), 1);
                if (k.over(r)) k.tip(l[i].name);
                if (k.click(id + S(i), r)) f(i);
              }
              h += (l.size() + 9) / 10 * (s + 5) + 9;
            };
            if (e < 0) {
              if (me->ch.empty()) h += c.para("Hair can be coloured once you play as one of the survivors.", x, y + h, w, 15, Col(soft));
              else {
                head("Hair colour");
                grid(D.hairs, me->hair, "hair", [&](int i) {
                  send(J::obj({{"c", "hair"}, {"v", i}}));
                  k.sound("cloth");
                });
              }
            } else {
              const Dye d = me->dy[e];
              const bool worn = e < 4 && g.eq[e];
              c.text(worn                        ? ITEM(g.eq[e].i).name
                     : e < 4 && !H.title.empty() ? H.name + "’s own"
                                                 : Str("Your own"),
                     x, y + h, 15.5, Col(mute), BOLD, 22);
              h += 27;
              head("Main colour");
              grid(D.dyes, d.main, "d0-", [&](int i) {
                Dye q = d;
                q.main = i;
                put(q);
              });
              head("Trim");
              grid(D.dyes, d.trim, "d1-", [&](int i) {
                Dye q = d;
                q.trim = i;
                put(q);
              });
              head("Pattern", "drawn in the trim colour");
              const double s = (w - 18) / 4;
              auto hexOf = [&](int i, uint32_t none) {
                return Col(i > 0 && i < (int)D.dyes.size() ? (uint32_t)strtoul(D.dyes[i].hex.c_str(), nullptr, 16) : none);
              };
              for (int i = 0; i < (int)D.patterns.size(); i++) {
                const Rect r{x + i % 4 * (s + 6), y + h + i / 4 * 66., s, 60};
                c.box(r, Col(dark), 4, Col(i == d.pat || k.over(r) ? gold : dark), 1);
                c.pattern({r.x + 5, r.y + 5, s - 10, 32}, i, hexOf(d.main, 0xcfc4ae), hexOf(d.trim, 0x8c2f28));
                c.center(c.fit(D.patterns[i], s - 6, 12.5, BOLD), r.x + s / 2, r.y + 38, 12.5, Col(snow), BOLD, 18);
                if (k.click("pat" + S(i), r)) {
                  Dye q = d;
                  q.pat = i;
                  if (i && !q.trim) q.trim = q.main == 1 || q.main == 2 ? 17 : 1;
                  put(q);
                }
              }
              h += (D.patterns.size() + 3) / 4 * 66. + 6;
              if (k.button("plain", {x, y + h, 180, 36}, "As it was made")) put({});
              h += 44;
            }
            return h + c.para("Colours stay with the garment. Turn around with A and D.", x, y + h, w, 14.5, Col(mute));
          },
          0))
    close();
}

// ---------------------------------------------------------------- map
/** remember what has been seen: around everyone, and far around every burning varde */
void Ui::explore() {
  bool any = false;
  auto see = [&](double x, double z, double r) {
    for (int j = 0; j < 48; j++)
      for (int i = 0; i < 48; i++)
        if (!seen[j * 48 + i] && dist(i * 16 + 8 - HALF, j * 16 + 8 - HALF, x, z) < r) {
          seen[j * 48 + i] = 1;
          any = true;
        }
  };
  for (const auto& [id, p] : g.players)
    if (p.on)
      see(id == g.me ? g.x : p.x, id == g.me ? g.z : p.z, id == g.me ? 64 * (1 + g.fx(Fx::far)) * (g.count("spyglass") ? 1.7 : 1) : 64);
  for (const auto& [id, s] : g.st->structs)
    if (s->t == "varde" && s->lit) see(s->x, s->z, 170);
  if (any) {
    mapOld = true;
    if (onKeep && R() < .2) onKeep();
  }
}
GLuint Ui::mapPicture() {
  constexpr int N = 384;
  const World& w = *g.world;
  if (base.empty()) {
    base.resize(N * N * 3);
    for (int j = 0; j < N; j++)
      for (int i = 0; i < N; i++) {
        const double X = i * 2 - HALF, Z = j * 2 - HALF, h = w.height(X, Z);
        double r = 222, gg = 207, b = 172;
        if (h < -.05) {
          const bool sea = w.onFjord(X, Z);
          r = sea ? 150 : 168;
          gg = sea ? 172 : 190;
          b = sea ? 176 : 190;
          if (w.open(X, Z)) {
            r = 74;
            gg = 122;
            b = 150;
          }
        } else {
          const double s = w.height(X - 2, Z - 2) - h, q = clamp(.95 - s * .11, .55, 1.04), hi = clamp((h - 9) / 26);
          r = (r + hi * 22) * q;
          gg = (gg + hi * 28) * q;
          b = (b + hi * 52) * q;
          if (w.forest(X, Z) > .4 && (i * 7 + j * 13) % 5 < 2) {
            r *= .82;
            gg *= .88;
            b *= .8;
          }
          if (std::fmod(h, 6) < .35 && h > 5) {
            r *= .86;
            gg *= .84;
            b *= .8;
          }
          if (w.gen == 3) {
            const Soil o = w.soil(X, Z);
            const double wet = o.bog * .5, burn = o.burn * .6;
            r *= 1 - wet * .5 - burn;
            gg *= 1 - wet * .34 - burn;
            b *= 1 - wet * .5 - burn;
            if (o.meadow > .5 && (i + j * 3) % 5 == 0) {
              r = 196;
              gg = 160;
              b = 84;
            }
          }
          if (w.field(w.trailF, X, Z) > .62 && (i + j) % 4 < 3) {
            r = 150;
            gg = 104;
            b = 66;
          }
        }
        uint8_t* o = &base[(j * N + i) * 3];
        o[0] = (uint8_t)std::min(255., r);
        o[1] = (uint8_t)std::min(255., gg);
        o[2] = (uint8_t)std::min(255., b);
      }
  }
  if (!mapTex) mapTex = texture(N, N, GL_RGBA8, GL_RGB, GL_UNSIGNED_BYTE, base.data());
  if (!mapOld) return mapTex;
  mapOld = false;
  std::vector<uint8_t> o(N * N * 3);
  auto sn = [&](int i, int j) { return i < 0 || j < 0 || i > 47 || j > 47 ? 0. : (double)seen[j * 48 + i]; };
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      const double u = (i + .5) / 8 - .5, v = (j + .5) / 8 - .5;
      const int a = ifloor(u), b = ifloor(v);
      const double fx = u - a, fz = v - b,
                   s = smooth(
                           .15, .85,
                           (sn(a, b) * (1 - fx) + sn(a + 1, b) * fx) * (1 - fz) + (sn(a, b + 1) * (1 - fx) + sn(a + 1, b + 1) * fx) * fz) *
                           .87 +
                       .13;
      static const double F[3] = {201, 184, 143};
      for (int q = 0; q < 3; q++) o[(j * N + i) * 3 + q] = (uint8_t)(F[q] + (base[(j * N + i) * 3 + q] - F[q]) * s);
    }
  gl.ActiveTexture(GL_TEXTURE3);
  gl.BindTexture(GL_TEXTURE_2D, mapTex);
  gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
  gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, N, N, GL_RGB, GL_UNSIGNED_BYTE, o.data());
  gl.ActiveTexture(GL_TEXTURE0);
  return mapTex;
}
static const std::unordered_map<Str, std::pair<const char*, uint32_t>> MARK{
    {"drift", {"boat", 0x2f6fa8}},  {"star", {"star", 0xb98a1e}},  {"whale", {"whale", 0x4a6a80}}, {"pedlar", {"cart", 0x7a4a26}},
    {"crew", {"person", 0x2f7a46}}, {"tracks", {"paw", 0x6b4a86}}, {"lair", {"skull", 0x9a2a24}}};
void Ui::map() {
  const double s = std::min(c.H * .74, c.W - 60);
  bool compass = false;
  for (const Stack& q : g.inv)
    if (q && q.i == "compass") compass = true;
  if (k.window("map", s + 28, c.H - 16, Kit::Middle, valleyName(g.world->seed), nullptr, [&](double x, double y, double w) {
        if (c.dry) return w + 42;
        const Rect m{x, y, w, w};
        c.picture(m, mapPicture());
        c.clip(m);
        const double q = w / (HALF * 2.);
        auto P = [&](double X, double Z) { return Vec2d{x + (X + HALF) * q, y + (Z + HALF) * q}; };
        const double f = w / 1152 * 1.25;
        auto label = [&](const Str& t, double X, double Z, uint32_t col, double dy) {
          const Vec2d p = P(X, Z);
          const double fs = std::max(13., 20 * f);
          for (const auto& o : {std::pair{-1.5, 0.}, {1.5, 0.}, {0., -1.5}, {0., 1.5}, {1.1, 1.1}, {-1.1, 1.1}, {1.1, -1.1}, {-1.1, -1.1}})
            c.center(t, p.x + o.first, p.z + dy + o.second, fs, Col(0xefe3c6, .75), BOLD, fs * 1.2);
          c.center(t, p.x, p.z + dy, fs, Col(col), BOLD, fs * 1.2);
        };
        auto dot = [&](double X, double Z, uint32_t col, double r) {
          const Vec2d p = P(X, Z);
          c.disc(p.x, p.z, r * f + 1, Col(col), Col(0x2a1d12), 1.5);
        };
        auto known = [&](double X, double Z) {
          const int i = ifloor((X + HALF) / 16), j = ifloor((Z + HALF) / 16);
          return i >= 0 && j >= 0 && i < 48 && j < 48 && seen[j * 48 + i];
        };
        for (const auto& [id, t] : g.st->structs)
          if (t->d->kind == Kind::Cell && t->t != "roof") {
            const Vec2d p = P(t->x, t->z);
            c.box({p.x - 1.6, p.z - 1.6, 3.2, 3.2}, Col(0x7a4a26));
          }
        for (const Poi& p : g.world->pois) {
          const bool varde = starts(p.id, "varde");
          if (!p.label ||
              !(known(p.x, p.z) || (varde && (has(g.lore, 3) || has(g.goals, "ailu"))) || (p.id == "lavvu" && has(g.goals, "sleep"))))
            continue;
          bool burns = false;
          if (varde)
            for (const auto& [id, t] : g.st->structs)
              if (t->t == "varde" && t->lit && dist(t->x, t->z, p.x, p.z) < 4) burns = true;
          dot(p.x, p.z, varde ? (burns ? 0xff8a2a : 0x8a7a62) : 0x8c2f28, 7);
          label(p.name, p.x, p.z, 0x3a2a1c, -30 * f - 4);
        }
        for (const auto& [id, t] : g.st->structs) {
          if (t->t == "runestone" && (known(t->x, t->z) || g.pw[Flag::sight]))
            dot(t->x, t->z, has(g.runes, t->rune) ? 0x6db8d8 : 0x8b95a2, 5);
          if (t->t == "backpack") {
            dot(t->x, t->z, 0xd0453a, 6);
            label("Lost pack", t->x, t->z, 0x8c2f28, -30 * f - 4);
          }
        }
        for (const auto& [id, t] : g.mobs)
          if (t.k == "sled" || t.k == "dogsled") dot(t.x, t.z, 0xc98a3a, 4);
        for (const Game::Mark& q : g.marks) {
          auto i = MARK.find(q.k);
          if (i == MARK.end()) continue;
          const Vec2d a = P(q.x, q.z);
          const double rr = std::max(q.r * w / (HALF * 2.), 0.), sz0 = 22 * f + 8;
          if (rr > 4) c.disc(a.x, a.z, rr, Col(i->second.second, .2), Col(i->second.second, .8), 1.5);
          c.disc(a.x, a.z, sz0 * .62, Col(0xfff8e6), Col(i->second.second), 2);
          c.sign(i->second.first, a.x - sz0 / 2, a.z - sz0 / 2, sz0, Col(i->second.second));
          label(q.name, q.x, q.z, i->second.second, sz0 * .7);
        }
        for (const auto& [id, t] : g.st->structs)
          if (t->t == "trailflag" && !t->ever) {
            const Vec2d a = P(t->x, t->z);
            c.sign("flag", a.x - 6 * f - 2, a.z - 18 * f - 4, 18 * f + 6, Col(0xb7332b));
          }
        for (const auto& [id, p] : g.players)
          if (p.on) {
            const bool me = id == g.me;
            const double X = me ? g.x : p.x, Z = me ? g.z : p.z, r = 17 * f + 4;
            const Vec2d a = P(X, Z);
            const double an = PI - (me ? g.r : p.r);
            c.sign("me", a.x - r - 1.5, a.z - r - 1.5, r * 2 + 3, Col(0xfff8e6), an);
            c.sign("me", a.x - r + 1, a.z - r + 1, r * 2 - 2, Col(me ? 0xc23b32 : 0x2f6fa8), an);
            if (!me) label(p.name, X, Z, 0x1f4a70, r);
          }
        for (const Pin& p : pins) {
          const Vec2d a = P(p.x, p.z);
          const double r = 38 * f + 4;
          c.sign("pin", a.x - r / 2 - 1.5, a.z - r - 1.5, r + 3, Col(0x2a1d12));
          c.sign("pin", a.x - r / 2, a.z - r, r, Col(PINS[p.k].second));
          c.disc(a.x, a.z - r * .62, r * .12, Col(0xfff8e6));
        }
        c.unclip();
        if (k.click("mapface", m)) {
          const double X = (k.in.mx - x) / q - HALF, Z = (k.in.my - y) / q - HALF;
          int hit = -1;
          for (size_t i = 0; i < pins.size(); i++)
            if (dist(pins[i].x, pins[i].z, X, Z) < 13) hit = (int)i;
          if (hit >= 0) pins.erase(pins.begin() + hit);
          else if (pins.size() < 12) pins.push_back({m::round(X), m::round(Z), pinK});
          k.sound("ui");
          if (onKeep) onKeep();
        }
        double bx = x + w;
        for (int i = 4; i >= 0; i--) {
          const double bw = c.width(PINS[i].first, 14, BOLD) + 34;
          bx -= bw + 4;
          const Rect r{bx, y + w + 10, bw, 28};
          if (i == pinK) c.box(r, Col(blue), 4, Col(gold), 1);
          c.disc(r.x + 14, r.y + 14, 6, Col(PINS[i].second), Col(0xfff8e6), 2);
          c.text(PINS[i].first, r.x + 25, r.y, 14, Col(snow), BOLD, 28);
          if (k.click("pin" + S(i), r)) {
            pinK = i;
            k.sound("ui");
          }
        }
        c.text(c.fit(compass ? "Click to mark, the compass points there" : "Click the map to mark a place", bx - x - 8, 14), x, y + w + 10,
               14, Col(mute), PLAIN, 28);
        return w + 42;
      }))
    close();
}

// ---------------------------------------------------------------- on screen all the time
void Ui::sky() {
  const double t = g.t, h = hourOf(t), a = sunAlt(t);
  const Weather& w = g.w;
  const Rect r{14, 14, 252, 122};
  k.solid(r);
  c.shadow(r, 4, 14, Col(0, .4));
  c.box(r, Col(0x182a45, .91), Col(0x101d33, .91), 4, Col(line), 1);
  c.knit(r.x, r.y, r.w);
  const double X = r.x + 13, Y = r.y + 28, m = 31;
  const bool day = a > 2, tw = a > -9;
  c.box({X, Y, 62, 62}, Col(day ? 0x6fa3dc : tw ? 0x2c4a86 : 0x0a1330), Col(day ? 0xf3d7b0 : tw ? 0xc08aa0 : 0x1b2f5a), 31);
  if (!day)
    for (int i = 0; i < 16; i++) {
      const double sx = (i * 37) % 60 + 1, sy = (i * 53) % 35 + 1;
      if (std::hypot(sx - m, sy - m) < 28) c.box({X + sx, Y + sy, 1.4, 1.4}, Col(0xffffff, .9));
    }
  if (w.aurora > .15) c.sign("aurora", X + 3, Y + 4, 56, Col(0x5ff0a0, w.aurora * .7));
  if (a > -4) {
    const double sx = clamp(31 + (h - 12) / 12 * 33, 11, 51), sy = clamp(42 - a * 1.7, 11, 48);
    c.shadow({X + sx - 4, Y + sy - 4, 8, 8}, 4, 9, Col(0xffb050, .8));
    c.disc(X + sx, Y + sy, 5.5, Col(0xffd98a));
  } else c.disc(X + 31 + std::sin(t * 6.28) * 16, Y + 17, 4, Col(0xe8eef8));
  c.sign("hills", X, Y, 62, Col(0xe9f0f8));
  c.ring(X + 31, Y + 31, 31.5, 1.8, 1, Col(line), Col(line));
  const double tx = X + 73;
  double ty = r.y + 22;
  c.text(fmt("Day %d, %02d:%02d", dayOf(t), (int)h, (int)(h * 60 + 1e-6) % 60), tx, ty, 19, Col(snow), TITLE, 23);
  ty += 25;
  static const char* const N[5] = {"Clear", "Overcast", "Snowfall", "Blizzard", "Frost fog"};
  const Str sky = thawAt(g.seed, t) > .5 && w.snow < .06  ? "Thaw"
                  : w.kind == Sky::Clear && w.aurora > .3 ? "Northern lights"
                                                          : N[std::max(0, (int)w.kind)];
  c.text(sky + ", " + deg(g.vit(V_AIR, 0)), tx, ty, 15, Col(mute), PLAIN, 19);
  ty += 20;
  const double f = g.vit(V_SHOW, 0), e = g.vit(V_FELT, 0) - 8;
  double x = tx + c.text("Feels ", tx, ty, 15, Col(mute), PLAIN, 19);
  x += c.text(deg(f), x, ty, 15, Col(f < -10 ? 0x8fd0f0 : f < 8 ? 0xcfe6f5 : 0xffc78a), BOLD, 19);
  const bool full = g.vit(V_WARM, 90) > 98.5 && e > 0;
  c.text(full      ? ", you are warm"
         : e > 6   ? ", warming up"
         : e > 0   ? ", holding"
         : e > -10 ? ", cooling"
                   : ", freezing",
         x, ty, 15,
         Col(e > 0     ? mute
             : e > -10 ? 0xa8cbe8
                       : 0xff9d8e),
         PLAIN, 19);
  ty += 20;
  const double yw = view ? view->yaw : 0;
  c.sign("up", tx, ty + 2, 15, Col(gold), std::atan2(std::sin(w.windDir - yw), -std::cos(w.windDir - yw)));
  c.text(w.wind > .75 ? "Gale" : w.wind > .4 ? "Windy" : w.wind > .2 ? "Breeze" : "Light air", tx + 20, ty, 15, Col(mute), PLAIN, 19);
}
void Ui::goal(double y) {
  if (const double h = guide.lesson(y)) {
    wanted(std::max(y + h, h) + 8);
    return;
  }
  if (c.H < 560) return;
  const Goal* G = nullptr;
  for (const Goal& q : D.goals)
    if (!has(g.goals, q.id)) {
      G = &q;
      break;
    }
  const Str a = G ? G->title : "The valley is yours", b = G ? G->hint : "Stay as long as you like.";
  const int left = iceil(SUN_DAY - g.t);
  const Str s = !G                  ? ""
                : g.won             ? "The sun is back."
                : isPolarNight(g.t) ? "Polar night. The sun returns in " + S(left) + " days."
                : g.t < 6           ? "The days are shrinking."
                                    : "The sun returns in " + S(left) + " days.";
  const double w = 226, ah = c.paraH(a, w, 16.5, BOLD, 21), bh = c.paraH(b, w, 14.5, PLAIN, 19),
               sh = s.empty() ? 0 : c.paraH(s, w, 14.5, PLAIN, 19) + 5, h = ah + bh + sh + 23;
  const Rect r{14, y, 252, h};
  const double born = k.age("goal" + a), in0 = Kit::back(born / .4), al0 = c.alpha;
  c.alpha = al0 * clamp(born / .15);
  c.push(14, y + h / 2, 1, (1 - in0) * -150, 0);
  k.solid(r);
  c.shadow(r, 4, 14, Col(0, .35));
  if (born < 1.6) c.shadow(r, 4, 14, Col(gold, .6 * (1 - born / 1.6)));
  c.box(r, Col(0x182a45, .91), Col(0x101d33, .91), 4, Col(line), 1);
  c.para(a, 27, y + 9, w, 16.5, Col(gold), BOLD, 21);
  c.para(b, 27, y + 12 + ah, w, 14.5, Col(soft), PLAIN, 19);
  if (!s.empty()) c.para(s, 27, y + 17 + ah + bh, w, 14.5, Col(mute), PLAIN, 19);
  c.pop();
  c.alpha = al0;
  double my = y + h + 7;
  if (c.H > 640)
    for (size_t i = 0; i < g.tasks.size() && i < 3; i++) {
      const Str t = errandText(g.tasks[i]);
      const double hh = c.paraH(t, w - 20, 14, BOLD, 18) + 12;
      const Rect q{14, my, 252, hh};
      k.solid(q);
      c.box(q, Col(0x182a45, .84), Col(0x101d33, .84), 4, Col(line), 1);
      c.sign("scroll", 21, my + 8, 13, Col(mute));
      c.para(t, 41, my + 6, w - 20, 14, Col(soft), BOLD, 18);
      if (k.click("hudtask" + S((int)i), q)) {
        jtab = "errands";
        show("journal");
      }
      my += hh + 5;
    }
  my += wanted(my);
  for (const auto& [id, p] : g.players)
    if (p.on && id != g.me) {
      const Rect q{14, my, 200, 41};
      c.box(q, Col(0x182a45, .91), Col(0x101d33, .91), 4, Col(line), 1);
      c.text(c.fit(p.name, 180, 14.5, BOLD), 23, my + 4, 14.5, Col(snow), BOLD, 19);
      k.meter({23, my + 25, 182, 4}, p.v[V_HP] / (p.v[V_TOP] ? p.v[V_TOP] : 100), Col(0xe2584c), Col(0xe2584c), Col(0, .5));
      k.meter({23, my + 32, 182, 4}, p.v[V_WARM] / 100, Col(ember), Col(ember), Col(0, .5));
      my += 47;
    }
}
void Ui::vitals() {
  static const struct {
    const char* s;
    uint32_t c;
    const char* n;
  } V[5] = {{"hp", 0xe2584c, "Health"},
            {"warm", 0xff9a48, "Warmth"},
            {"food", 0xd9b06a, "Food"},
            {"water", 0x74bfe8, "Water"},
            {"rest", 0xb7a5e0, "Rest"}};
  const double s = sz(), gap = s < 50 ? 5 : 9, y = c.H - 18 - s;
  double x = 16;
  for (int i = 0; i < 5; i++) {
    const double top = g.vit(V_TOP, 100), v = i ? g.vit((Vit)i, 100) : g.vit(V_HP, 100) / (top ? top : 100) * 100;
    low[i] = v < 25 ? low[i] + k.dt : 0;
    {
      double &sv = vit[i], &lg = vitLag[i];
      if (sv < 0) sv = lg = v;
      const double was = sv;
      sv += (v - sv) * (1 - std::exp(-k.dt * 9));
      if (v > was + 2.5) vitPop[i] = k.now;
      lg = sv > lg ? sv : std::max(sv, lg - k.dt * 22);
    }
    const double b = v < 25 ? 1 + .07 * (1 - std::cos(low[i] * 7)) : 1,
                 r = s / 2 * (b + .16 * std::sin(PI * clamp((k.now - vitPop[i]) / .35))), cx = x + s / 2, cy = y + s / 2;
    c.shadow({cx - r, cy - r, 2 * r, 2 * r}, r, v < 25 ? 10 : 6, v < 25 ? Col(V[i].c, .5) : Col(0, .4));
    c.disc(cx, cy, r, Col(0x132440));
    c.ring(cx, cy, r, 5, clamp(vitLag[i] / 100), Col(0xffffff, .75), Col(0x0b1424, .9));
    c.ring(cx, cy, r, 5, clamp(vit[i] / 100), Col(V[i].c), Col(0, 0));
    if (!i && g.vit(V_DIP, 0) > 1) {
      const double d = clamp(k.ease("dip", g.vit(V_DIP, 0) / 100, 8));
      c.ring(cx, cy, r + 7, 4, 1 - d, Col(d > .8 ? 0xff5a48 : d > .5 ? 0xffc070 : 0x7fd8ff), Col(0x0b1424, .8));
    }
    c.sign(V[i].s, cx - r * .47, cy - r * .47, r * .94, Col(V[i].c));
    if (s > 50) c.center(V[i].n, cx, y + s, 12, Col(mute), BOLD, 15, true);
    if (k.over({x, y, s, s})) k.tip(Str(V[i].n) + " " + S((int)m::round(v)) + "%");
    x += s + gap;
  }
}
/** how long the water will let you stay */
void Ui::water() {
  if (g.sunk.on) { // hands on the edge of the ice
    const double al = c.alpha, x = c.W / 2, y = c.H - (sz() + 128) - (c.W < 890 ? 58 : 0), gr = k.ease("grip", g.vit(V_CRACK, 0), 9),
                 d = g.vit(V_DIP, 0) / 100, w = 290;
    const bool up = g.sunk.climb > 0;
    const double p0 = .5 + .5 * std::sin(k.now * 11);
    c.shadow({x - w / 2, y - 26, w, 70}, 8, 14, Col(0x05101f, .6));
    c.box({x - w / 2, y - 26, w, 70}, Col(0x0e1c33, .93), 6, Col(ice), 1);
    if (!up && g.sunk.t > .8) {
      const Rect r{x - w / 2 + 14, y - 14 + (k.still ? 0 : p0 * 3), 34, 34};
      c.box(r, Col(0xf4f0e4), 5, Col(gold), 2);
      c.center("E", r.x + 17, r.y + 5, 18, Col(0x14233b), BOLD, 24);
    }
    c.text(up              ? "Out you come"
           : g.sunk.t < .8 ? "Through the ice!"
                           : "Pull! Press E again and again",
           x - w / 2 + 60, y - 18, 15.5, Col(snow), BOLD, 21);
    k.meter({x - w / 2 + 60, y + 6, w - 76, 9}, up ? 1 : gr, Col(0x7fd8ff), Col(0xe8f6ff));
    c.text(d > .8    ? "You are freezing to death"
           : d > .45 ? "The cold is taking your hands"
                     : "Kick, and lift yourself over",
           x - w / 2 + 60, y + 19, 13, Col(d > .45 ? bad : soft), PLAIN, 17);
    c.alpha = al;
    return;
  }
  const double d = g.vit(V_DIP, 0) / 100, in0 = k.ease("inwater", g.swimming() ? 1 : 0, 9);
  if (in0 < .02) return;
  const double al = c.alpha, x = c.W / 2, y = c.H - (sz() + 112) - (c.W < 890 ? 58 : 0) + (1 - in0) * 20, e = k.ease("dipc", d, 6);
  const Col q(e > .8 ? 0xff5a48 : e > .5 ? 0xffc070 : 0x7fd8ff);
  const double sh = e > .5 && !k.still ? std::sin(k.now * 46) * (e - .5) * 3 : 0;
  c.alpha = al * in0;
  c.push(x, y, 1, sh, 0);
  c.shadow({x - 27, y - 27, 54, 54}, 27, 12, q.fade(.4 + .2 * std::sin(k.now * 4)));
  c.disc(x, y, 26, Col(0x0e1c33, .92));
  c.ring(x, y, 26, 6, clamp(1 - e), q, Col(0x0b1424));
  c.sign("water", x - 12, y - 13, 24, q);
  c.pop();
  c.center(e > 1     ? "The water is killing you"
           : e > .85 ? "Numb"
           : e > .5  ? "Shivering"
                     : "The cold is bearable",
           x, y + 30, 15, q, BOLD, 20, true);
  c.alpha = al;
}
void Ui::hotbar() {
  const double s = sz(), gap = s < 50 ? 3 : 5, w = s * 8 + gap * 7, x = (c.W - w) / 2, y = c.H - 14 - s - (c.W < 890 ? 58 : 0);
  k.solid({x, y, w, s});
  {
    const double to = x + g.h * (s + gap);
    if (hotX < 0 || std::fabs(hotX - to) > c.W) hotX = to;
    hotX += (to - hotX) * (1 - std::exp(-k.dt * 22));
    c.shadow({hotX, y, s, s}, 5, 12, Col(gold, .5));
  }
  for (int i = 0; i < 8; i++)
    slot(i < (int)g.inv.size() ? g.inv[i] : Stack{}, "h", i, {x + i * (s + gap), y - 6 * k.ease("hb" + S(i), i == g.h ? 1 : 0, 18), s, s},
         i + 1, i == g.h);
  const double ms = g.vit(V_MAXSTAM, 100);
  if (g.stam < ms - 2) k.meter({x + 2, y - 12, w - 4, 5}, g.stam / (ms ? ms : 100), Col(0xcfe6a0), Col(0xf3f0c0), Col(0x0b1424, .69));
  const Str n = g.heldItem();
  shafts(y - 40);
  if (!n.empty() && building.empty() && !modify && !g.swimming()) c.center(ITEM(n).name, c.W / 2, y - 38, 16, Col(snow), BOLD, 22, true);
}
void Ui::menu() {
  static const struct {
    const char *o, *s, *k, *t;
  } M[10] = {{"pack", "pack", "Tab", "Pack and crafting"},
             {"build", "build", "B", "Build"},
             {"modify", "hammer", "U", "Change something you built"},
             {"skills", "star", "K", "Skills"},
             {"wear", "shirt", "O", "Clothes and hair"},
             {"map", "map", "M", "Map"},
             {"journal", "book", "J", "Journal"},
             {"book", "scroll", "N", "The book of the valley: animals and things"},
             {"saga", "skull", "L", "The saga book"},
             {"menu", "gear", "Esc", "Menu"}};
  const double s = sz(), gap = s < 50 ? 3 : 6;
  const int per = c.W >= 1720 ? 10 : 5, rows = (10 + per - 1) / per;
  const double x0 = c.W - 14 - per * (s + gap) + gap, y0 = c.H - 16 - rows * (s + gap) + gap;
  k.solid({x0, y0, c.W - 14 - x0, c.H - 16 - y0});
  const int pts = pointsAt(g.xp) - spent(g.perks);
  for (int i = 0; i < 10; i++) {
    const Rect r{x0 + i % per * (s + gap), y0 + i / per * (s + gap), s, s};
    const Str o = M[i].o;
    const bool on = open == o || (o == "modify" && modify);
    c.box(r, Col(0x182a45, .91), Col(0x101d33, .91), 4, Col(on || k.over(r) ? gold : line), on ? 2 : 1);
    {
      const double hv = k.ease("mn" + o, k.over(r) || on ? 1 : 0, 18), z = 26 * (1 + .18 * hv);
      c.sign(M[i].s, r.x + s / 2 - z / 2, r.y + s / 2 - 1 - z / 2 - 2 * hv, z, Col(hv > .5 ? 0xffffff : 0xdfe8f4),
             std::sin(k.now * 9) * .1 * hv * (k.over(r) ? 1 : 0));
    }
    c.right(M[i].k, r.x + s - 5, r.y + s - 17, 12, Col(mute), BOLD, 16);
    if (o == "skills" && pts > 0) {
      const Str p = S(pts);
      const double w = std::max(20., c.width(p, 13, BOLD) + 11);
      c.shadow({r.x + s + 5 - w, r.y - 7, w, 20}, 10, 6 + 4 * std::sin(k.now * 4), Col(red, .6));
      c.box({r.x + s + 5 - w, r.y - 7, w, 20}, Col(red), 10);
      c.center(p, r.x + s + 5 - w / 2, r.y - 7, 13, Col(snow), BOLD, 20);
    }
    if (k.over(r)) k.tip(M[i].t);
    if (k.click("m" + o, r)) {
      if (o == "menu") {
        if (onMenu) onMenu();
      } else if (o == "modify") {
        k.sound("ui");
        setModify(!modify);
      } else toggle(o);
    }
  }
}
void Ui::chips() {
  std::vector<Span> l;
  auto add = [&](const Str& t, uint32_t q) { l.push_back({t, Col(q)}); };
  auto n = [](double v) { return S((int)m::round(v)); };
  if (g.vit(V_KOS, 0) > 5) add("Kos " + n(g.vit(V_KOS, 0)), gold);
  if (g.vit(V_WET, 0) > 12) add("Wet " + n(g.vit(V_WET, 0)) + "%", ice);
  const double sh = g.vit(V_SHEL, 0);
  add(sh >= 1 ? "Sheltered" : sh > .3 ? "Partly sheltered" : "Exposed", snow);
  if (g.vit(V_BALM, 0)) add("Scent hidden", 0x9fd8a8);
  else if (g.vit(V_SCENT, 1) >= 1.3) add("Strong scent", 0xf0a08a);
  if (g.vit(V_HEAT, 0)) add("Warm inside", ember);
  if (const int q = (int)g.vit(V_BLISS, 0)) {
    static const char* const L[6] = {"", "I", "II", "III", "IV", "V"};
    add(Str("Sauna glow ") + L[std::min(5, q)] + ", " + S((int)std::ceil(g.vit(V_BLISSH, 0))) + " h", 0xffb070);
  }
  const Room* r = g.st->roomAt(g.x, g.z, g.fy);
  if (r && r->closed) {
    add("Room kos " + n(r->kos), snow);
    if (r->ins > .02) add("Insulation " + n(r->ins / .7 * 100) + "%", snow);
  }
  if (g.kg > g.cap) add("Overloaded", bad);
  if (g.snowHere > .4 && !g.ski)
    add(g.snowHere > 1 ? "Snow to the chest" : g.snowHere > .65 ? "Snow to the hips" : "Snow to the knees", g.snowHere > .65 ? bad : snow);
  if (g.ski) add("On skis", snow);
  if (g.vit(V_DIP, 0) > 4 && !g.swimming()) add("Chilled to the bone", ice);
  if (view && !view->freshTrack.empty() && D.mobs.has(view->freshTrack))
    add("Fresh tracks: " + lower(D.mobs[view->freshTrack].name), 0xe8d6a0);
  const double st = stormIn(g.seed, g.t);
  if (st > 0 && st < 4 && g.force == Sky::None) add("Storm coming", ice);
  if (g.pw[Flag::sight]) {
    static const char* const N[5] = {"clear sky", "grey", "snow", "a storm", "frost fog"};
    add(Str("Tomorrow: ") + N[std::max(0, (int)weatherAt(g.seed, g.t + 1).kind)], 0xc9b4f0);
  }
  std::vector<std::vector<std::pair<double, const Span*>>> rows(1);
  double x = 0;
  for (const Span& s : l) {
    const double w = c.width(s.t, 13.5, BOLD) + 20;
    if (x + w > 326 && x > 0) {
      rows.emplace_back();
      x = 0;
    }
    rows.back().push_back({x, &s});
    x += w + 6;
  }
  double y = c.H - 92 - rows.size() * 29. + 5 - (sz() < 50 ? -14 : 0);
  for (const auto& q : rows) {
    for (const auto& [px, s] : q) {
      const double w = c.width(s->t, 13.5, BOLD) + 20;
      c.box({16 + px, y, w, 24}, Col(0x132440, .88), 12, Col(line), 1);
      c.text(s->t, 26 + px, y, 13.5, s->c, BOLD, 24);
    }
    y += 29;
  }
}
/** where the bed is, or the nearest fire, or the beach you landed on */
Vec2d Ui::homeAt() const {
  Vec2d b = g.world->start;
  double s = 1e9;
  for (const auto& [id, q] : g.st->structs) {
    const double w = !q->d->beds.empty() ? 0 : q->d->hasFire && !q->ever ? 4000 : -1;
    if (w < 0 || q->d->hidden) continue;
    const double d = dist(q->x, q->z, g.x, g.z) + w;
    if (d < s) {
      s = d;
      b = {q->x, q->z};
    }
  }
  return b;
}
void Ui::compass() {
  bool on = false;
  for (const Stack& s : g.inv)
    if (s && s.i == "compass") on = true;
  if (!on || !building.empty() || !view) return;
  const double X = c.W - 16 - 52, Y = 14 + 52, yw = view->yaw;
  c.shadow({X - 52, Y - 48, 104, 104}, 52, 10, Col(0, .45));
  c.disc(X, Y, 52, Col(0xd9ae52), Col(0x7b5a22), 4);
  c.disc(X, Y, 37, Col(0xf3e8cd), Col(0x8a6a2c), 2);
  c.sign("north", X - 23, Y - 23, 46, Col(0xb7332b), yw);
  c.sign("south", X - 23, Y - 23, 46, Col(0x6b7480), yw);
  static const char* const N[4] = {"N", "E", "S", "W"};
  for (int i = 0; i < 4; i++) {
    const double a = yw + i * PI / 2;
    c.center(N[i], X + std::sin(a) * 29, Y - std::cos(a) * 29 - 8, i ? 12 : 14, Col(i ? 0x3a2a1c : 0xb7332b), BOLD, 16);
  }
  struct Mk {
    double x, z;
    uint32_t col;
    Str n;
    bool home;
  };
  std::vector<Mk> l;
  const Vec2d h = homeAt();
  l.push_back({h.x, h.z, 0x2f6b3f, "Home", true});
  for (const Pin& p : pins) l.push_back({p.x, p.z, PINS[p.k].second, PINS[p.k].first, false});
  for (const auto& [id, s] : g.st->structs)
    if (s->t == "backpack") l.push_back({s->x, s->z, 0x111111, "Lost pack", false});
    else if (s->t == "trailflag" && !s->ever) l.push_back({s->x, s->z, 0xd0453a, "Flag", false});
  for (const Game::Mark& q : g.marks)
    if (auto i = MARK.find(q.k); i != MARK.end()) l.push_back({q.x, q.z, i->second.second, q.name, false});
  for (const auto& [id, p] : g.players)
    if (p.on && id != g.me) l.push_back({p.x, p.z, 0x2f6fa8, p.name, false});
  double bd = 9;
  const Mk* b = &l[0];
  for (const Mk& m : l) {
    const double a = std::atan2(m.x - g.x, -(m.z - g.z)) + yw, e = std::fabs(wrapPi(a));
    if (e < bd) {
      bd = e;
      b = &m;
    }
    const double px = X + std::sin(a) * 44.5, py = Y - std::cos(a) * 44.5;
    if (m.home) c.box({px - 5.5, py - 5.5, 11, 11}, Col(m.col), 2, Col(0xfff8e6), 2);
    else c.disc(px, py, 5.5, Col(m.col), Col(0xfff8e6), 2);
  }
  c.sign("drop", X - 7, Y - 61, 14, Col(red));
  c.center(b->n + " " + S((int)m::round(dist(b->x, b->z, g.x, g.z))) + " m", X, Y + 56, 14, Col(snow), BOLD, 19, true);
}
void Ui::tips(const Aim& t, const Struct* hov) {
  if (g.ride && t.k == Aim::MobT && t.id == g.ride && (g.glide > 1 || g.t - rideT > .004)) return;
  if (!g.ride) rideT = g.t;
  if (!building.empty() || !open.empty() || !view) return;
  Str name;
  std::vector<std::pair<Str, Str>> l;
  View::Dot p;
  if (hov) {
    const Kind q = hov->d->kind;
    p = view->project(hov->x, hov->y + (q == Kind::Edge ? 1.6 : hov->t == "roof" ? .8 : q == Kind::Cell ? .4 : 1.1), hov->z);
    name = hov->d->name;
    l.push_back(modify ? std::pair<Str, Str>{"Click", "Change"} : std::pair<Str, Str>{"U", "Improve or paint"});
  } else if (t) {
    p = view->project(t.x, t.y, t.z);
    name = t.name;
    l.push_back({"E", t.text});
    if (!t.alt.empty()) l.push_back({"F", t.alt});
    if (t.k == Aim::StructT) {
      const Struct* s = g.st->get(t.id);
      if (s && !s->d->hidden && !s->ever) l.push_back({"U", "Improve"});
    }
  } else return;
  double w = 0;
  for (const auto& q : l) w += k.keyW(q.first) + 6 + c.width(q.second, 15, BOLD);
  w += (l.size() - 1) * 13.;
  const double bw = std::max(w, c.width(name, 14, BOLD)) + 24, x = clamp(p.x / c.scale - bw / 2, 6, c.W - bw - 6),
               y = clamp(p.y / c.scale - 60, 6, c.H - 60);
  c.shadow({x, y, bw, 52}, 4, 10, Col(0, .4));
  c.box({x, y, bw, 52}, Col(0x182a45, .93), Col(0x101d33, .93), 4, Col(line), 1);
  c.center(name, x + bw / 2, y + 5, 14, Col(mute), BOLD, 19);
  double q = x + (bw - w) / 2;
  for (const auto& [a, b] : l) {
    q += k.key(a, q, y + 26) + 6;
    q += c.text(b, q, y + 26, 15, Col(snow), BOLD, 19) + 13;
  }
}
void Ui::names(double dt) {
  if (!view) return;
  for (auto i = bubbles.begin(); i != bubbles.end();)
    if ((i->second.t -= dt) <= 0) i = bubbles.erase(i);
    else ++i;
  for (const auto& [id, p] : g.players) {
    if (!p.on || p.a == "dead") continue;
    const bool me = id == g.me;
    const auto b = bubbles.find(id);
    if (me && b == bubbles.end()) continue;
    const View::Dot q = view->project(me ? g.x : p.x,
                                      (me        ? g.y
                                       : p.known ? p.v[V_Y]
                                                 : g.st->ground(p.x, p.z)) +
                                          (starts(p.a, "sit") ? 1.7 : 2.15),
                                      me ? g.z : p.z);
    if (!q.ok) continue;
    const double x = q.x / c.scale;
    double y = q.y / c.scale;
    if (!me) {
      y -= 20;
      c.center(p.down() > 0 ? p.name + " is down, " + S(iceil(p.down())) + " s" : p.name, x, y, 15, Col(p.down() > 0 ? bad : snow), BOLD,
               20, true);
    }
    if (b != bubbles.end()) {
      const auto l = c.wrap(b->second.x, 222, 15, BOLD);
      double w = 0;
      for (const Str& s : l) w = std::max(w, c.width(s, 15, BOLD));
      const double h = l.size() * 20 + 5;
      y -= h + 2;
      c.box({x - w / 2 - 9, y, w + 18, h}, Col(snow), 9);
      for (size_t i = 0; i < l.size(); i++) c.center(l[i], x, y + 2 + i * 20., 15, Col(0x14233b), BOLD, 20);
    }
  }
  g.st->structsNear(g.x, g.z, 9, [&](const Struct& s) {
    if (s.t != "sign" || s.text.empty()) return;
    const View::Dot q = view->project(s.x, s.y + 1.75, s.z);
    if (q.ok) c.center(s.text, q.x / c.scale, q.y / c.scale - 20, 15, Col(snow), BOLD, 20, true);
  });
}
void Ui::toasting(double dt) {
  double y = std::max(16., k.ease("toasty", bossY > 0 ? bossY + 4 : 16, 9));
  const double mid = open == "forge" || open == "fire" ? c.W / 2 + std::min(476., c.W * .46) / 2 : c.W / 2;
  for (size_t i = 0; i < toasts.size();) {
    Toast& t = toasts[i];
    if (intro.on && t.kind != "warn") {
      i++;
      continue;
    }
    t.t += dt;
    if (t.t > t.life + .5) {
      toasts.erase(toasts.begin() + i);
      continue;
    }
    const double a = std::min(1., t.t * 5) * clamp((t.life + .5 - t.t) * 2), mw = std::min(560., c.W * .6);
    const auto l = c.wrap(t.x, mw - 34, 17, BOLD);
    double w = 0;
    for (const Str& s : l) w = std::max(w, c.width(s, 17, BOLD));
    const double h = l.size() * 23 + 15, x = mid - (w + 34) / 2;
    const bool warn = t.kind == "warn", good = t.kind == "rune" || t.kind == "skill" || t.kind == "good",
               cold = t.kind == "storm" || t.kind == "info";
    const double al = c.alpha;
    c.alpha = a;
    const double in0 = Kit::back(t.t / .3);
    c.push(mid, y + h / 2, .86 + .14 * in0, 0, (1 - in0) * -14);
    c.shadow({x, y, w + 34, h}, 4, 12, Col(0, .4));
    c.box({x, y, w + 34, h}, Col(0x182a45, .93), Col(0x101d33, .93), 4, Col(line), 1);
    c.box({x, y, 3, h}, Col(warn ? red : good ? gold : cold ? ice : line), 1.5);
    for (size_t j = 0; j < l.size(); j++) c.center(l[j], mid, y + 7 + j * 23., 17, Col(warn ? 0xffd9d2 : good ? 0xffe9bd : snow), BOLD, 23);
    if (good && t.t < .7) {
      const double q = t.t / .7;
      c.box({x + (w + 34) * q - 30, y + 2, 60, h - 4}, Col(0xffffff, 0), Col(0xffffff, .22 * std::sin(PI * q)), 0, {}, 0, true);
    }
    c.pop();
    c.alpha = al;
    y += (h + 6) * std::min(1., t.t * 6 + .2);
    i++;
  }
  double gy = c.H - (c.W >= 1720 ? 86 : 146);
  for (size_t i = gots.size(); i-- > 0;) {
    Got& q = gots[i];
    q.t -= dt;
    if (q.t <= 0 || open == "forge") {
      gots.erase(gots.begin() + i);
      continue;
    }
    gy -= 33;
    const double al = c.alpha;
    c.alpha = clamp(q.t * 3);
    const Str s = "+" + S(q.n) + " " + ITEM(q.i).name;
    const double w = c.width(s, 16, BOLD), e = Kit::back(k.age("got" + q.i) / .28),
                 pop = q.n != q.was ? (q.was = q.n, q.popT = k.now, 1.) : 1.;
    (void)pop;
    const double z = 1 + .22 * std::sin(PI * clamp((k.now - q.popT) / .25));
    c.push(c.W - 16, gy + 15, z, (1 - e) * 90, 0);
    c.text(s, c.W - 16 - w, gy, 16, Col(snow), BOLD, 30, true);
    c.icon(ITEM(q.i).icon, c.W - 16 - w - 36, gy, 30);
    c.pop();
    c.alpha = al;
  }
}
void Ui::placeBar() {
  if (building.empty() && !modify) return;
  const double y0 = c.H - 98 - (c.W < 890 ? 52 : 0);
  if (modify) {
    const Str a = "Point at anything you built and click it", b = "Improve, paint, mend or take it down";
    double w = 40 + 14 + c.width(a, 16, BOLD) + 14 + 30;
    const std::pair<const char*, const char*> K[3] = {{"Click", "change"}, {"Del", "take down"}, {"Esc", "done"}};
    for (const auto& q : K) w += k.keyW(q.first) + 5 + c.width(q.second, 16, BOLD) + 9;
    const Rect r{(c.W - w) / 2, y0 - 58, w, 58};
    k.solid(r);
    c.box(r, Col(0x182a45, .93), Col(0x101d33, .93), 4, Col(line), 1);
    c.icon("i_hammer", r.x + 15, r.y + 9, 40);
    c.text(a, r.x + 69, r.y + 8, 16, Col(snow), BOLD, 22);
    c.text(b, r.x + 69, r.y + 30, 13.5, Col(mute), PLAIN, 19);
    double x = r.x + 83 + c.width(a, 16, BOLD);
    for (const auto& q : K) {
      x += k.key(q.first, x, r.y + 19) + 5;
      x += c.text(q.second, x, r.y + 18, 16, Col(snow), BOLD, 22) + 9;
    }
    return;
  }
  const BuildDef& d = BUILD(building);
  const auto cs = cost(price(building));
  const bool fine = placeWhy.empty();
  const Str why = fine ? placeNote : placeWhy;
  const double nw = std::max(c.width(d.name, 16, BOLD), c.width(why, 13.5, BOLD));
  double cw = 0;
  for (const Span& s : cs) cw += c.width(s.t, 13.5, BOLD) + 7;
  std::vector<std::pair<Str, Str>> K;
  const bool turns = d.kind == Kind::Free || d.kind == Kind::Entity || d.kind == Kind::Stair;
  if (turns) K.push_back({"R", "turn"});
  if (d.paint) K.push_back({"P", "paint"});
  if (building != "loft") K.push_back({"T", storey ? "storey above" : "this storey"});
  K.push_back({"Click", "place"});
  K.push_back({"Esc", "done"});
  double kw = 0;
  for (const auto& q : K) kw += k.keyW(q.first) + 5 + c.width(q.second, 15, BOLD) + 9;
  const Str pn = D.paints[paint].name;
  const double pw = d.paint ? 40 + c.width(pn, 14, BOLD) : 0, one = 54 + nw + 14 + cw + pw + 14 + kw + 26;
  const bool two = one > c.W - 40;
  const double w = two ? std::max(54 + nw + 14 + cw + pw + 30, kw + 26) : one, h = two ? 90 : 58;
  const Rect r{(c.W - w) / 2, y0 - h, w, h};
  k.solid(r);
  c.box(r, Col(0x182a45, .93), Col(0x101d33, .93), 4, Col(line), 1);
  c.icon(d.icon.empty() ? building : d.icon, r.x + 13, r.y + 9, 40);
  double x = r.x + 67;
  if (why.empty()) c.text(d.name, x, r.y + 18, 16, Col(snow), BOLD, 22);
  else {
    c.text(d.name, x, r.y + 8, 16, Col(snow), BOLD, 22);
    c.text(why, x, r.y + 30, 13.5, Col(fine ? 0xbfe0c8 : bad), BOLD, 19);
  }
  x += nw + 14;
  for (const Span& s : cs) x += c.text(s.t, x, r.y + 18, 13.5, s.c, BOLD, 22) + 7;
  if (d.paint) {
    x += 6;
    const Rect q{x, r.y + 19, 20, 20};
    if (D.paints[paint].hex.empty()) c.planks(q, 10);
    else c.box(q, Col((uint32_t)strtoul(D.paints[paint].hex.c_str(), nullptr, 16)), 10, Col(0xffffff, .4), 2);
    c.text(pn, x + 26, r.y + 18, 14, Col(snow), BOLD, 22);
    x += pw - 6;
  }
  double y = r.y + 18;
  x += 14;
  if (two) {
    x = r.x + (w - kw) / 2;
    y = r.y + 57;
  }
  for (const auto& q : K) {
    x += k.key(q.first, x, y + 1) + 5;
    x += c.text(q.second, x, y, 15, Col(q.second == "storey above" ? gold : snow), BOLD, 22) + 9;
  }
}
void Ui::jobBar(double dt) {
  if (!g.job.on) return;
  g.job.t += dt;
  const Recipe* r = D.recipe(g.job.r);
  if (!r) return;
  const Str n = ITEM(r->out).name + (g.job.n > 1 ? " ×" + S(g.job.n) : "");
  const double nw = c.width(n, 16, BOLD), w = 14 + 30 + 9 + nw + 9 + 120 + 14, y = c.H - 126 - 44 - (building.empty() && !modify ? 0 : 40);
  const Rect q{(c.W - w) / 2, y, w, 44};
  c.box(q, Col(0x182a45, .93), Col(0x101d33, .93), 4, Col(line), 1);
  c.icon(ITEM(r->out).icon, q.x + 14, y + 7, 30);
  c.text(n, q.x + 53, y, 16, Col(snow), BOLD, 44);
  k.meter({q.x + 62 + nw, y + 19, 120, 7}, g.job.t / g.job.d, Col(ember), Col(ember), Col(0, .6));
}
void Ui::fishBar(const Str& s, double at, double zone, double wd, double pr) {
  const double w = 300, h = s == "reel" ? 84 : 46, x = (c.W - w) / 2, y = c.H * .58;
  c.shadow({x, y, w, h}, 4, 12, Col(0, .4));
  c.box({x, y, w, h}, Col(0x182a45, .93), Col(0x101d33, .93), 4, Col(line), 1);
  if (s == "wait") c.center("Waiting for a bite", c.W / 2, y, 16, Col(snow), BOLD, h);
  else if (s == "bite") c.center("A bite! Click", c.W / 2, y, 20, Col(gold), BOLD, h);
  else {
    c.center("Hold to pull, ease off when it fights", c.W / 2, y + 9, 15, Col(snow), BOLD, 22);
    const Rect b{x + 16, y + 38, w - 32, 22};
    c.box(b, Col(0x0b1424), 11);
    c.box({b.x + (zone - wd / 2) * b.w, b.y, wd * b.w, 22}, Col(0x6fb580, .55), 9);
    c.box({b.x + at * b.w - 3, b.y + 2, 6, 18}, Col(snow), 3);
    k.meter({b.x, y + 67, b.w, 6}, pr, Col(gold), Col(gold), Col(0x0b1424));
  }
}
/** four strokes that fold into a cross round the cursor while the string is drawn; gold on prey, a ring when it shuts */
void Ui::crosshair(double dt) {
  Cross& q = cross;
  q.gone += dt;
  const bool out = !q.on && q.gone < .28;
  if (!q.on && !out && !q.hint) {
    q.k = q.was = q.lk = 0;
    return;
  }
  q.lk = lrp(q.lk, q.lock ? 1 : 0, 1 - std::exp(-dt * 16));
  const double kk = q.on ? q.k : out ? 1 : 0, e = 1 - std::pow(1 - clamp(kk), 2.2), z = out ? q.gone / .28 : 0;
  const double R0 = lrp(q.hint && !q.on && !out ? 30 : 46, 11, e) + z * 34, len = lrp(9, 15, e), turn = PI / 4 + (1 - e) * PI * .5,
               al = (out    ? 1 - z
                     : q.on ? .55 + .45 * e
                            : .35 + .3 * q.lk);
  const bool full = kk >= 1;
  const Col base = q.lk > .5 ? Col(full ? 0xff5a3a : gold) : Col(full ? 0xffffff : 0xdfe8f4);
  if (q.on && full && q.was < 1) {
    k.sound("lock");
    k.wave(q.x, q.y, 40, base, .35, 2.5);
  }
  q.was = q.on ? kk : 0;
  const double beat = full && q.on ? 1 + .09 * std::sin(k.now * 14) : 1;
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < 4; i++) {
      const double a = turn + i * PI / 2, r0 = R0 * beat, r1 = r0 + len, s = std::sin(a), o = std::cos(a);
      c.line(q.x + s * r0, q.y + o * r0, q.x + s * r1, q.y + o * r1, pass ? 2.6 : 5.4, pass ? base.fade(al) : Col(0x0a1220, .55 * al));
    }
  if (q.on) {
    c.ring(q.x, q.y, R0 + len + 6, 2, clamp(kk), base.fade(.8 * al), Col(0xffffff, .1));
    c.disc(q.x, q.y, 1.8 + e, base.fade(al));
  }
}
void Ui::hud(double dt) {
  if (open == "forge" || open == "fire" || open == "sauna") {
    bosses(dt);
    return toasting(dt);
  }
  sky();
  goal(135);
  chips();
  vitals();
  water();
  hotbar();
  menu();
  compass();
  placeBar();
  jobBar(dt);
  bosses(dt);
  toasting(dt);
}
void Ui::frame(double dt, const Aim& t, const Struct* hov, int fps) {
  if (popPin && k.in.hit[0]) {
    putAway();
    k.in.hit[0] = false;
  }
  overSlot = {};
  k.layer = 0;
  const double warm = g.vit(V_WARM, 90);
  c.frost(clamp((34 - warm) / 34) * .95 + (g.w.kind == Sky::Blizzard && !g.st->roofAt(g.x, g.z, g.fy) ? .16 * g.w.wind : 0));
  if (g.sleeping) c.box({0, 0, c.W, c.H}, Col(0x050a14, g.speed > 1 ? .72 : .5));
  names(dt);
  tips(t, hov);
  hud(dt);
  if (typing) {
    const Rect r{16, c.H - 128 - 36, 320, 36};
    k.solid(r);
    if (k.focus != "chat" || k.in.esc) {
      typing = false;
      said.clear();
      k.focus.clear();
    } else if (k.field("chat", r, said, 160, "Say something, Enter to send")) {
      if (!said.empty()) send(J::obj({{"c", "chat"}, {"x", said}}));
      said.clear();
      typing = false;
      k.focus.clear();
    }
  }
  if (open == "pack") pack();
  else if (open == "build") build();
  else if (open == "map") map();
  else if (open == "journal") journal();
  else if (open == "im") change();
  else if (open == "trade") trade();
  else if (open == "skills") skills();
  else if (open == "wear") wear();
  else if (open == "board") board();
  else if (open == "talk") talk();
  else if (open == "saga") saga();
  else if (open == "book") book();
  else if (open == "forge") forge();
  else if (open == "fire") fire();
  else if (open == "sauna") sauna();
  if (g.sleeping) sleeper();
  else k.restart("sleeper");
  drops();
  pageCard(dt);
  crosshair(dt);
  guide.frame(dt);
  origin();
  expT -= dt;
  if (expT < 0) {
    expT = 2;
    explore();
  }
  if (fps > 0)
    c.right(S(fps) + " fps, " + S((int)std::round((view ? view->scale : 1) * 100)) + "%", c.W - 136, 8, 14, Col(snow), BOLD, 19, true);
  for (const J& q : std::exchange(asked, {})) g.send(q);
}
