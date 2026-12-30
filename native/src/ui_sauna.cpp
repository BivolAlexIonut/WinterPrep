/** In the sauna: heat, steam, and a birch whisk that wants to be swung in time. Also the small row of arrows over the
 *  belt, the quiver in the pack, and the hour a sleeper chooses to wake at. */
#include "ui.h"
using namespace pal;
static Str S(int n) { return std::to_string(n); }
static Str span(double h) {
  if (h < 1) return S((int)std::max(1., std::round(h * 60 / 5) * 5)) + " min";
  return S((int)h) + " h";
}
constexpr double COOL = 74, HOT_ = 104, TOO = 112, TOPT = 130;
/** a stroke of the whisk, a ladle of water: from a key, a button or a click on the ring */
void Ui::swat() {
  if (saunaId == 0 || !bathing()) return;
  if (k.now < whiskWait) return;
  const double r = whiskR(), q = clamp(1 - std::fabs(r - 1) / .62);
  whiskWait = k.now + .42;
  whiskT0 = k.now + .42;
  whiskGap = 1.55 - .3 * std::min(1., whiskRun / 8.) + .18 * (R() - .5);
  send(J::obj({{"c", "sauna"}, {"do", "whisk"}, {"q", r2(q)}}));
  whiskRun = q > .55 ? whiskRun + 1 : 0;
  whiskSay = q > .86 ? "Perfect" : q > .55 ? "Good" : r > 1 ? "Too soon" : "Too late";
  whiskSayT = k.now;
  whiskQ = q;
  k.sound(q > .86 ? "ding" : q > .55 ? "ui" : "tooFar");
  if (onBath) onBath("whisk", q);
}
void Ui::ladle() {
  if (saunaId == 0 || !bathing() || k.now < ladleT) return;
  ladleT = k.now + 1.15;
  send(J::obj({{"c", "sauna"}, {"do", "ladle"}}));
  if (onBath) onBath("ladle", 1);
}
bool Ui::bathing() const { return open == "sauna" && g.sit == saunaId && saunaId; }
/** the shrinking ring: 2.4 when it starts, 1 when it lies on the still one, then on inward */
double Ui::whiskR() const {
  const double t = (k.now - whiskT0) / std::max(.4, whiskGap);
  return 2.4 - 1.4 * t;
}
void Ui::sauna() {
  const Struct* F = g.st->get(saunaId);
  if (!F || g.sit != saunaId || !view) return close();
  const Struct& s = *F;
  const BuildDef& d = *s.d;
  const auto& b = g.bath;
  const bool told = b.id == saunaId;
  const double T = told ? 14 + 66 * b.stones + 40 * b.steam : 14, most = d.steam.most, glow = told ? b.glow : 0;
  const double perH = g.day / 24 * std::pow(600 / g.day, .58) * d.fire.burn, fuel = told ? b.fuel : s.fuel;
  const bool lit = told ? b.lit : s.lit;
  if (k.window("sauna", std::min(400., c.W * .38), c.H - 28, Kit::LeftSide, d.name, nullptr, [&](double x, double y, double w) {
        const double y0 = y;
        const double sh = k.ease("bathT", T, 3);
        const Col tc = sh < 50 ? Col(0x8fc4e8) : sh < COOL ? Col(0xe8d6a0) : sh <= HOT_ ? Col(gold) : Col(0xff7a4a);
        c.text(S((int)std::round(sh)) + "°", x, y - 4, 46, tc, TITLE, 52);
        const Str say = !lit && b.stones < .3 ? "The stones are cold"
                        : sh < 50             ? "Warming up"
                        : sh < COOL           ? "Pleasant. It wants steam"
                        : sh <= HOT_          ? "Just right"
                        : sh <= TOO           ? "Fierce"
                                              : "Too hot! Let it settle";
        c.text(say, x + 104, y + 4, 17, Col(snow), BOLD, 22);
        c.text(b.steam > .5    ? "Thick with steam"
               : b.steam > .15 ? "Steam in the air"
                               : "Dry air",
               x + 104, y + 26, 14.5, Col(soft), PLAIN, 19);
        y += 58;
        {
          const Rect r{x, y, w, 14};
          auto at = [&](double t) { return r.x + r.w * clamp(t / TOPT); };
          c.box(r, Col(0x0a1322), 7);
          c.box({at(COOL), y, at(HOT_) - at(COOL), 14}, Col(0xe2b344, .55), 4);
          c.box({at(TOO), y, r.x + r.w - at(TOO), 14}, Col(0xc8402a, .5), 6);
          c.box({at(sh) - 2, y - 4, 4, 22}, Col(snow), 2);
          y += 28;
        }
        auto bar = [&](const Str& n, double v, Col a, Col z) {
          c.text(n, x, y, 14, Col(mute), BOLD, 18);
          k.meter({x + 74, y + 5, w - 74, 8}, clamp(v), a, z);
          y += 23;
        };
        bar("Stones", k.ease("bathS", b.stones, 4), Col(ember), Col(gold));
        bar("Steam", k.ease("bathF", b.steam, 6), Col(0x8fb4d8), Col(0xeaf4ff));
        bar("Water", g.vit(V_WATER, 80) / 100, Col(0x74bfe8), Col(0x74bfe8));
        c.text(lit                     ? "The stove burns for " + span(fuel / perH)
               : fuel > 0 || s.emb > 0 ? Str("The stove is laid, not lit")
                                       : Str("The stove is empty"),
               x, y + 2, 15, Col(lit ? soft : bad), BOLD, 20);
        y += 30;
        if (!lit && (fuel > 0 || s.emb > 0)) {
          if (k.button("blight", {x, y, w, 40}, "Light the stove", {true, false, 16})) {
            send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", saunaId}, {"alt", 1}}));
          }
          y += 47;
        }
        {
          double fx = x;
          bool any = false;
          for (const char* i : {"log", "firewood", "stick", "coal"}) {
            const int n = g.have(i, k.now);
            if (!n) continue;
            any = true;
            const Rect r{fx, y, 58, 50};
            if (r.x + r.w > x + w) break;
            fx += 64;
            const bool o = k.over(r);
            c.box(r, Col(0x101d33), 5, Col(o ? gold : line), o ? 2 : 1);
            c.icon(ITEM(i).icon, r.x + 11, r.y + 2, 36);
            c.right("×" + S(n), r.x + r.w - 4, r.y + 31, 13, Col(snow), BOLD, 17, true);
            if (o) k.tip("Put " + lower(ITEM(i).name) + " in the stove. Shift for five");
            if (k.click(Str("bf") + i, r)) {
              send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", saunaId}, {"item", i}, {"n", k.in.shift ? 5 : 1}}));
              if (onBath) onBath("fuel", 1);
            }
          }
          if (!any) {
            y += c.para("Nothing to burn at hand.", x, y, w, 14.5, Col(mute), PLAIN, 19) + 6;
          } else y += 60;
        }
        c.text("How deep the warmth has gone", x, y, 15.5, Col(gold), TITLE, 22);
        y += 30;
        {
          const int n = (int)most;
          const double gap = std::min(66., (w - 10) / n), v = k.ease("bathG", glow, 5);
          for (int i = 0; i < n; i++) {
            const double cx = x + 26 + i * gap, cy = y + 22, part = clamp(v - i);
            const bool full = v >= i + .995;
            if (full) c.shadow({cx - 20, cy - 20, 40, 40}, 20, 10 + 3 * std::sin(k.now * 3 + i), Col(ember, .5));
            c.disc(cx, cy, 20, Col(0x0c1626));
            c.ring(cx, cy, 20, 5, part, full ? Col(gold) : Col(ember), Col(0x1c2b45));
            c.sign("spark", cx - 9, cy - 9, 18, full ? Col(gold) : Col(0x4a5f82));
            if (full && !bathPop[std::min(i, 7)]) {
              bathPop[std::min(i, 7)] = true;
              k.sound("learned");
              k.sparks(cx, cy, 34, Col(gold), 210, 3, .9, 60);
              k.wave(cx, cy, 70, Col(gold), .6, 4);
            }
          }
          y += 56;
        }
        static const char* const W[5] = {"Stay a while. The first step makes the winter a little kinder",
                                         "More breath, faster healing, warmer in the wind", "Twice that, and you learn faster",
                                         "Three times that, for a whole day and more",
                                         "The old deep warmth. Nothing out there can reach you"};
        y += c.para(W[std::min(4, (int)(glow + 1e-6))], x, y, w, 14.5, Col(soft), PLAIN, 19) + 8;
        if (b.whisks) y += c.para("Your birch whisk makes every good stroke count double.", x, y, w, 14, Col(ok), PLAIN, 18) + 6;
        else
          y += c.para("A birch whisk, tied by hand from sticks and bark, makes every stroke count double.", x, y, w, 14, Col(mute), PLAIN,
                      18) +
               6;
        if (glow >= 1)
          y +=
              c.para(
                  "Afterwards run straight out and roll in the snow, or jump in the water. That is the other half of it, and worth a step more.",
                  x, y, w, 14, Col(ice), PLAIN, 18) +
              6;
        y += 4;
        if (k.button("bladle", {x, y, (w - 8) / 2, 44}, "Throw water", {true, k.now < ladleT || b.stones < .1, 16})) ladle();
        if (k.button("bwhisk", {x + (w + 8) / 2, y, (w - 8) / 2, 44}, "Whisk", {false, false, 16})) swat();
        y += 52;
        return y - y0;
      }))
    return close();
  // the ring over the shoulders: strike when the falling one lies on the still one
  const double z = c.scale, left = std::min(400., c.W * .38);
  V3 at(g.x, g.fy + d.seat.h + .42, g.z);
  const View::Dot p = view->project(at.x, at.y, at.z);
  double px = p.ok ? p.x / z : (c.W + left) / 2, py = p.ok ? p.y / z : c.H / 2;
  px = clamp(px, left + 130, c.W - 130);
  py = clamp(py, 150, c.H - 170);
  const double R0 = 46;
  double r = whiskR();
  if (r < .22) {
    whiskT0 = k.now;
    whiskGap = 1.55 + .18 * (R() - .5);
    whiskRun = 0;
    r = 2.4;
  }
  const Rect hit{px - 90, py - 90, 180, 180};
  const bool ov = k.over(hit) && !k.overUi(), wait = k.now < whiskWait, near = std::fabs(r - 1) < .2;
  const double born = k.age("whisk"), al = clamp(born / .5);
  c.ring(px, py, R0 + 2.5, 5, 1, Col(near && !wait ? gold : 0xffffff, (near && !wait ? .95 : .55) * al), Col(0, 0));
  if (!wait) {
    c.shadow({px - R0 * r, py - R0 * r, 2 * R0 * r, 2 * R0 * r}, R0 * r, 6, Col(gold, near ? .35 : .1));
    c.ring(px, py, std::max(4., R0 * r) + 1.5, 3, 1, Col(near ? 0xffe9a8 : 0x9fd8a8, al * clamp((2.5 - r) * 2)), Col(0, 0));
  }
  if (ov || near) c.disc(px, py, 5, Col(gold, al));
  if (const double t = k.now - whiskSayT; t < .9 && !whiskSay.empty()) {
    const double e = Kit::back(t / .25);
    c.push(px, py - 78 - 26 * t, .7 + .3 * e, 0, 0);
    c.center(whiskSay + (whiskRun > 2 ? " ×" + S(whiskRun) : ""), px, py - 90 - 26 * t, 22,
             Col(whiskQ > .86   ? gold
                 : whiskQ > .55 ? 0xbfe8b0
                                : 0xf0a08a,
                 clamp((.9 - t) * 4)),
             TITLE, 28, true);
    c.pop();
  }
  if (k.click("whiskring", hit)) {
    if (whiskQ >= 0) swat();
    if (whiskQ > .55) {
      k.sparks(px, py, 26, Col(0x8fc46a), 230, 3, .7, 160);
      k.wave(px, py, 110, Col(whiskQ > .86 ? gold : 0xbfe8b0), .45, 4);
    }
  }
  {
    const double fw = std::min(620., c.W * .56), fx0 = left + (c.W - left) / 2 - fw / 2;
    const Rect q{fx0, c.H - 58, fw, 40};
    c.box(q, Col(0x101d33, .85), 6, Col(line), 1);
    double tx = q.x + 14;
    auto key = [&](const char* a, const char* t) {
      tx += k.key(a, tx, q.y + 10) + 6;
      tx += c.text(t, tx, q.y, 14.5, Col(snow), PLAIN, 40) + 14;
    };
    key("Space", "whisk when the rings meet");
    key("F", "throw water");
    key("E", "step out");
  }
}
/** what may go on the string: a row of small slots over the belt. Z goes round, a click chooses */
std::vector<Str> Ui::shotKinds() const {
  std::vector<Str> l;
  const Str i = g.heldItem();
  if (i.empty()) return l;
  const ItemDef& d = ITEM(i);
  if (d.tool != "bow" && d.tool != "crossbow") return l;
  for (const Str& a : d.ammo)
    if (missile(a) && g.count(a) > 0) l.push_back(a);
  std::reverse(l.begin(), l.end());
  return l;
}
void Ui::nextShot(int dir) {
  const auto l = shotKinds();
  if (l.size() < 2) {
    if (!l.empty()) k.sound("thud");
    return;
  }
  const Str now = g.shaft();
  size_t i = 0;
  while (i < l.size() && l[i] != now) i++;
  const Str to = l[(i + l.size() + (size_t)(dir > 0 ? 1 : l.size() - 1)) % l.size()];
  g.send(J::obj({{"c", "ammo"}, {"i", to}}));
  shotT = k.now;
  k.sound("ui");
}
void Ui::shafts(double top) {
  const Str held = g.heldItem();
  if (held.empty() || !building.empty() || modify || g.swimming()) return;
  const ItemDef& d = ITEM(held);
  if ((d.tool != "bow" && d.tool != "crossbow") || d.ammo.empty() || !missile(d.ammo[0])) return;
  const auto l = shotKinds();
  const double s = 44, gap = 5, in = Kit::out(k.age("shafts" + held) / .22);
  if (l.empty()) {
    c.center(d.tool == "bow" ? "No arrows" : "No bolts", c.W / 2, top - 30, 15, Col(bad), BOLD, 20, true);
    return;
  }
  const Str now = g.shaft();
  const double w = l.size() * (s + gap) - gap, x0 = c.W / 2 - w / 2, y = top - s - 8 + 12 * (1 - in);
  const double al = c.alpha;
  c.alpha = al * in;
  k.solid({x0 - 4, y - 4, w + 8 + (l.size() > 1 ? 30 : 0), s + 8});
  for (size_t i = 0; i < l.size(); i++) {
    const Rect r{x0 + i * (s + gap), y, s, s};
    const bool on = l[i] == now, o = k.over(r);
    const double e = k.ease("sh" + l[i], on ? 1 : o ? .4 : 0, 16);
    const Rect q{r.x, r.y - 5 * e, s, s};
    if (on) c.shadow(q, 6, 9 + 8 * clamp(1 - (k.now - shotT) * 2.5), Col(gold, .45));
    c.box(q, Col(on ? 0x2b3f5e : 0x101d33, .94), 6, Col(on ? gold : o ? 0x9fb4cc : line), on ? 2 : 1);
    const double z = (s - 8) * (1 + .08 * e);
    c.icon(ITEM(l[i]).icon, q.x + (s - z) / 2, q.y + (s - z) / 2 - 3, z);
    const int n = g.count(l[i]);
    c.right(S(n), q.x + s - 4, q.y + s - 17, 12.5, Col(n < 6 ? 0xf0a08a : snow), BOLD, 16, true);
    if (o) {
      const ItemDef& a = ITEM(l[i]);
      Str t = a.name;
      if (a.mul && a.mul != 1) t += ", ×" + Str(fmt("%.2g", a.mul)) + " damage";
      if (a.burn) t += ", burns";
      if (a.troll > 1) t += ", ×" + Str(fmt("%.2g", a.troll)) + " to trolls";
      k.tip(t);
    }
    if (k.click("shot" + l[i], r) && !on) {
      send(J::obj({{"c", "ammo"}, {"i", l[i]}}));
      shotT = k.now;
      k.sound("ui");
    }
  }
  if (l.size() > 1) k.key("Z", x0 + w + 9, y + 12);
  c.alpha = al;
}
/** the hour to wake at, chosen lying down */
void Ui::sleeper() {
  static const std::pair<const char*, const char*> W[5] = {
      {"rest", "When rested"}, {"morning", "Morning"}, {"noon", "Midday"}, {"night", "Nightfall"}, {"midnight", "Midnight"}};
  const double w = std::min(640., c.W - 40), x = (c.W - w) / 2, h = 132, y = c.H * .60 + 20 * (1 - Kit::out(k.age("sleeper") / .4));
  const double al = c.alpha;
  c.alpha = al * Kit::out(k.age("sleeper") / .4);
  k.solid({x, y, w, h});
  c.box({x, y, w, h}, Col(0x14243d, .93), Col(0x0c1728, .93), 8, Col(line), 1);
  const int hh = (int)hourOf(g.t), mm = (int)(std::fmod(hourOf(g.t), 1) * 60);
  c.text(fmt("Asleep, %02d:%02d", hh, mm), x + 18, y + 12, 21, Col(gold), TITLE, 28);
  Str say;
  if (g.until > g.t) say = fmt("You will wake at %02d:%02d", (int)hourOf(g.until), (int)(std::fmod(hourOf(g.until), 1) * 60));
  else say = "You will wake rested, after sunrise";
  c.right(say, x + w - 18, y + 14, 16, Col(snow), BOLD, 24);
  c.text("Wake me", x + 18, y + 47, 14.5, Col(mute), BOLD, 34);
  double bx = x + 84;
  for (const auto& [id, l] : W) {
    const bool on = (id == Str("rest") && !(g.until > g.t)) || (g.until > g.t && wakeAt == id);
    const double bw = c.width(l, 15, BOLD) + 22;
    if (bx + bw > x + w - 10) break;
    if (k.button(Str("wk") + id, {bx, y + 47, bw, 34}, l, {on, false, 15})) {
      wakeAt = id;
      k.sound("ui");
      send(J::obj({{"c", "until"}, {"k", id}}));
    }
    bx += bw + 7;
  }
  double tx = x + 18;
  tx += k.key("E", tx, y + 98) + 7;
  c.text(g.speed > 1 ? "get up now" : "get up now. Time runs fast once everybody sleeps", tx, y + 91, 14.5, Col(soft), PLAIN, 30);
  if (g.until > g.t) {
    const double from = g.t;
    (void)from;
    c.right("in " + span((g.until - g.t) * 24), x + w - 18, y + 91, 14.5, Col(soft), PLAIN, 30);
  }
  c.alpha = al;
}
