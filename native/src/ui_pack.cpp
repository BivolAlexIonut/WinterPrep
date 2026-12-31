/** The pack: slots, dragging, what a thing is, recipes, worn things. */
#include "ui_in.h"
static uint32_t hashStr(const Str& s) {
  uint32_t h = 7;
  for (unsigned char ch : s) h = h * 31 + ch;
  return h;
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
  k.ptr = std::max(k.ptr, 1);
  for (int b : {0, 2})
    if (k.in.hit[b] && !hand.held) {
      hand = {cn, i, b, k.in.mx, k.in.my, false, true};
      ask = {"slot", k.now, false};
    }
  if (cn == "h" && open.empty() && !hand.on) k.tip(ITEM(s.i).name);
}
/** what can be made with a thing in it: recipes first, then buildings */
const std::vector<Ui::Use>& Ui::usesOf(const Str& i) {
  auto [at, fresh] = usedIn.try_emplace(i);
  if (!fresh) return at->second;
  std::vector<Use>& l = at->second;
  std::set<Str> seen{i};
  for (const Recipe& r : D.recipes)
    if (std::any_of(r.in.begin(), r.in.end(), [&](const auto& q) { return q.first == i; }) && !ITEM(r.out).name.empty() &&
        seen.insert(r.out).second)
      l.push_back({ITEM(r.out).icon, ITEM(r.out).name, &r.in});
  for (const auto& [id, b] : D.build.list)
    if (!b.hidden && !b.name.empty() && std::any_of(b.cost.begin(), b.cost.end(), [&](const auto& q) { return q.first == i; }) &&
        seen.insert(id).second)
      l.push_back({b.icon.empty() ? id : b.icon, b.name, &b.cost});
  return l;
}
/** the name of what lies under the mouse, and what may become of it */
void Ui::slotCard() {
  const Stack s = open.empty() || overSlot.i < 0 || hand.on || ask.shown || !pop.empty() ? Stack{} : at(overSlot.c, overSlot.i);
  const Str key = s ? overSlot.c + "/" + S(overSlot.i) + s.i : Str();
  if (key != cardOf) {
    cardOf = key;
    cardT = k.now;
  }
  if (!s || k.now - cardT < .14) return;
  const ItemDef& d = ITEM(s.i);
  const double w = 316, in = w - 24, pop_ = clamp((k.now - cardT - .14) / .12);
  std::vector<std::pair<bool, const Use*>> l;
  for (const Use& u : usesOf(s.i)) l.push_back({can(*u.price), &u});
  std::stable_sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  const int most = 12, n = std::min(most, (int)l.size());
  Str line;
  for (const Str& f : facts(s)) line += (line.empty() ? "" : ", ") + f;
  Str sub = s.n > 1 ? S(s.n) + " pieces, " + num(r1(s.n * d.kg)) + " kg" : num(d.kg) + " kg";
  const double fh = line.empty() ? 0 : c.paraH(line, in, 14, BOLD, 18) + 2,
               uh = n ? 25 + (n + 1) / 2 * 29. + (l.size() > (size_t)n ? 19 : 0) : 22, h = 58 + fh + uh + 8;
  double x = k.in.mx + 26, y = k.in.my + 14;
  if (x + w > c.W - 6) x = k.in.mx - w - 14;
  x = std::max(6., x);
  y = clamp(y, 6, std::max(6., c.H - h - 6));
  const double al = std::exchange(c.alpha, c.alpha * pop_);
  c.shadow({x, y, w, h}, 6, 14, Col(0, .6));
  c.box({x, y, w, h}, Col(0x16263f, .985), Col(0x0b1526, .985), 6, Col(gold, .55), 1.2);
  c.icon(d.icon, x + 9, y + 8, 42);
  c.text(c.fit(d.name, in - 50, 17.5, TITLE), x + 60, y + 9, 17.5, Col(snow), TITLE, 23);
  c.text(sub, x + 60, y + 32, 13.5, Col(mute), BOLD, 18);
  double q = y + 58;
  if (fh > 0) {
    c.para(line, x + 12, q, in, 14, Col(gold), BOLD, 18);
    q += fh;
  }
  c.box({x + 12, q, in, 1}, Col(0x42608f, .8), 0);
  if (!n)
    c.text(d.food || d.water || d.hp || d.rest ? "Not used to make anything else" : "Nothing is made from it", x + 12, q + 4, 13.5,
           Col(mute), PLAIN, 18);
  else {
    c.text("You can make", x + 12, q + 4, 13.5, Col(mute), BOLD, 18);
    if (l[0].first) c.right("green: you have it all", x + w - 12, q + 4, 12.5, Col(ok), PLAIN, 18);
    q += 25;
    for (int i = 0; i < n; i++) {
      const double u = x + 10 + i % 2 * (in / 2 + 2), v = q + i / 2 * 29.;
      const bool now_ = l[i].first;
      c.box({u, v, in / 2, 27}, Col(now_ ? 0x1f3d33 : 0x122138, .9), 4);
      c.icon(l[i].second->icon, u + 2, v + 1, 25);
      c.text(c.fit(l[i].second->name, in / 2 - 34, 13.5, BOLD), u + 30, v, 13.5, Col(now_ ? 0xbfeccb : 0xc3cfe0), BOLD, 27);
    }
    q += (n + 1) / 2 * 29.;
    if (l.size() > (size_t)n) c.text("and " + S((int)l.size() - n) + " more", x + 12, q, 13, Col(mute), PLAIN, 19);
  }
  c.alpha = al;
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
/** what a thing is worth, in a few words */
std::vector<Str> Ui::facts(const Stack& s) const {
  std::vector<Str> f;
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
  return f;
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
  f = facts(s);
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
  const Struct* own = box && cont[0] == 's' ? g.st->get(std::atoi(cont.c_str() + 1)) : nullptr;
  const Str title = !box ? Str("Pack") : own ? titleOf(*own) : contName;
  const bool shut = k.window(
      "pack", 980, c.H - 110, Kit::Middle, title,
      [&](double x, double y, double w) {
        if (box) return;
        double tx = x + w - c.width("Craft", 16, BOLD) - c.width("Clothes and skis", 16, BOLD) - c.width("Dye clothes", 16, BOLD) -
                    c.width("Rucksack", 16, BOLD) - 110;
        if (k.tab("pt0", tx, y + 6, "Craft", ptab == "craft")) ptab = "craft";
        if (k.tab("pt1", tx, y + 6, "Clothes and skis", ptab == "gear")) ptab = "gear";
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
        double shield = 0;
        for (const Stack& q : g.eq)
          if (q) shield += gear(q).armor;
        c.right("+" + num(warm) + "° warmth" + (shield > 0 ? fmt("   %d%% less hurt", (int)m::round(std::min(.5, shield) * 100)) : Str()),
                x + lw, y + h, 14.5, Col(snow), BOLD);
        h += 25;
        static const char* const N[SLOTS] = {"head", "coat", "hands", "feet", "shield", "charm", "legs", "under", "cloak", "face"};
        static const int ORDER[SLOTS] = {HEAD, FACE, BODY, CLOAK, UNDER, HANDS, LEGS, FEET, OFF, NECK};
        const double e = std::min(58., (lw - 4 * 5) / 5);
        for (int i = 0; i < SLOTS; i++)
          slot(g.eq[ORDER[i]], "q", ORDER[i], {x + i % 5 * (e + 5), y + h + i / 5 * (e + 5), e, e}, 0, false, N[ORDER[i]]);
        attire(x + 5 * (e + 5) + 4, y + h, lw - 5 * (e + 5) - 4);
        h += 2 * (e + 5) + 6;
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
          }
          h += qi.empty() ? 0 : (qi.size() + 9) / 10 * (qs + 4) + 6;
        }
        h += info(x, y + h, lw);
        const double rx = x + lw + 18, rw = w - lw - 18;
        double rh = 0;
        if (box) {
          const Inv& v = arr(cont);
          rh = 9;
          const int nid = cont[0] == 's' ? std::atoi(cont.c_str() + 1) : 0;
          const Struct* ns = nid ? g.st->get(nid) : nullptr;
          const bool nameable = ns && canName(*ns);
          if (naming != nid) naming = 0;
          if (nameable && naming) {
            if (k.in.esc || (k.focus != "boxname" && !k.ringing)) naming = 0;
            const Rect fr{rx, y + rh - 4, std::min(rw - 178, 270.), 32};
            const bool go = k.field("boxname", fr, nameF, 28, ns->d->name);
            if (k.button("boxok", {fr.x + fr.w + 6, fr.y, 74, 32}, "Keep", {true, false, 15}) || go) {
              send(J::obj({{"c", "name"}, {"id", nid}, {"x", nameF}}));
              k.sound("page");
              k.focus.clear();
              naming = 0;
            }
            rh += 10;
          } else {
            c.text(contName, rx, y + rh, 14.5, Col(mute), BOLD);
            if (nameable) {
              const Rect br{rx + c.width(contName, 14.5, BOLD) + 10, y + rh - 3, c.width("Rename", 13.5, BOLD) + 18, 24};
              if (k.button("rename", br, "Rename", {false, false, 13.5})) {
                naming = nid;
                nameF = ns->name;
                k.focus = "boxname";
                k.ringing = true;
              }
              if (k.over(br)) k.tip("Give it a name of its own: Food, Ore, Ann’s things");
            }
          }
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
          { // what this box may still become
            const int cid = std::atoi(cont.c_str() + 1);
            const MView* mv = cont[0] == 'e' && g.mobs.count(cid) ? &g.mobs.at(cid) : nullptr;
            const Struct* sv = cont[0] == 's' ? g.st->get(cid) : nullptr;
            const Str what = mv ? mv->k : sv ? sv->t : Str();
            int most = 0, may = 0;
            for (const auto& [id, u] : D.upg.list)
              if (u.inv && has(u.fits, what)) {
                most += (int)u.inv;
                if (!has(mv ? mv->up : sv->up, id)) may += (int)u.inv;
              }
            if (most) {
              const Str l = may ? "Improve: room for " + S(may) + " more" : Str("Improve");
              if (bt("boxup", l, may > 0)) {
                const int id = mv ? -cid : cid;
                close();
                improve(id);
                return std::max(h, rh);
              }
            }
          }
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
/** which clothes belong together, and how far one has come: a small badge for each kit one has begun on */
double Ui::attire(double x, double y, double w) {
  double h = 0;
  std::vector<std::pair<double, const Attire*>> l;
  for (const Attire& a : D.kits)
    if (const int n = wornOf(a, g.eq)) l.push_back({-n / (double)a.need, &a});
  std::stable_sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  if (w < 90) return 0;
  if (l.empty()) return c.para("Clothes that belong together do more. Wear three of a kind.", x, y, w, 12.5, Col(mute), PLAIN, 16);
  for (size_t i = 0; i < l.size() && i < 3; i++) {
    const Attire& a = *l[i].second;
    const int n = wornOf(a, g.eq);
    const bool on = n >= a.need;
    const Rect r{x, y + h, w, 38};
    const double hv = k.ease("kt" + a.id, on ? 1 : 0, 6);
    if (on) c.shadow(r, 5, 7, Col(gold, .25));
    c.box(r, Col(on ? 0x2c3d2a : 0x111e34), 5, Col(on ? gold : line, .5 + .5 * hv), 1);
    c.icon(a.icon, r.x + 3, r.y + 4, 30, on ? 1 : .6);
    c.text(c.fit(a.name, w - 42, 12.5, BOLD), r.x + 37, r.y + 3, 12.5, Col(on ? 0xffe2a0 : soft), BOLD, 17);
    for (int j = 0; j < a.need; j++) c.box({r.x + 37 + j * 15., r.y + 24, 12, 6}, Col(j < n ? on ? 0x8fd08a : 0xe0a93a : 0x24344f), 3);
    if (k.over(r)) {
      Str t = a.name + ", " + S(n) + " of " + S(a.need) + ". " + a.text + ". ";
      std::vector<Str> names;
      for (const Str& q : a.of) names.push_back(lower(ITEM(q).name));
      k.tip(t + "Any " + S(a.need) + " of: " + joined(names, 12));
    }
    h += 42;
  }
  return h;
}
/** the picture for an improvement: its own when it has one, or what it is mostly made of */
Str pictureOf(const Str& id) {
  static const std::vector<Str> own{"sole", "skin", "bind", "pole", "tip"};
  const Mod& m = D.mods[id];
  return has(own, m.slot) || id == "steeledge" ? "m_" + id : ITEM(m.cost[0].first).icon;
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
          "Weapons, tools, shields and runes: stand by a forge and press E. Clothes are lined, quilted and waxed here, at a workbench, and skis get their soles, skins and poles.",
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
    k2.icon = pictureOf(q);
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
