/** What stays on the screen: sky, vitals, belt, compass, names, tips, messages. */
#include "ui_in.h"
static Str deg(double v) { return S((int)m::round(v)) + "°"; }
void Ui::toast(const Str& x, const char* kind) {
  for (const Toast& t : toasts)
    if (t.x == x && t.t < t.life) return;
  const Str q = kind;
  if (q == "warn" || q == "storm") k.sound("warn");
  toasts.push_back({x, q, 0, 2.6 + x.size() * .045});
  if (toasts.size() > 4) toasts.erase(toasts.begin());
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
  const double f = g.vit(V_SHOW, 0), e = g.vit(V_TREND, 0);
  double x = tx + c.text("Feels ", tx, ty, 15, Col(mute), PLAIN, 19);
  x += c.text(deg(f), x, ty, 15, Col(f < -10 ? 0x8fd0f0 : f < 8 ? 0xcfe6f5 : 0xffc78a), BOLD, 19);
  // what the ring is really doing, not what the clothes ought to do
  const bool full = g.vit(V_WARM, 90) > 98.5 && e > -2;
  c.text(full      ? ", you are warm"
         : e > 2   ? ", warming up"
         : e > -2  ? ", holding"
         : e > -14 ? ", cooling"
                   : ", freezing",
         x, ty, 15,
         Col(e > -2    ? mute
             : e > -14 ? 0xa8cbe8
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
  const Str s = !G                   ? ""
                : g.won || left <= 0 ? "The sun is back."
                : isPolarNight(g.t)  ? "Polar night. The sun returns in " + S(left) + " days."
                : g.t < 6            ? "The days are shrinking."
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
  aimed = t;
  if (!building.empty() || !open.empty() || !view) return;
  Str name;
  std::vector<std::pair<Str, Str>> l;
  View::Dot p;
  if (hov) {
    const Kind q = hov->d->kind;
    p = view->project(hov->x, hov->y + (q == Kind::Edge ? 1.6 : hov->t == "roof" ? .8 : q == Kind::Cell ? .4 : 1.1), hov->z);
    name = titleOf(*hov);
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
    if (t.k == Aim::MobT)
      if (auto m = g.mobs.find(t.id); m != g.mobs.end() && (m->second.k == "sled" || m->second.k == "dogsled"))
        l.push_back({"U", "Improve"});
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
    if (canName(s) && !s.name.empty() && open.empty() && dist(s.x, s.z, g.x, g.z) < 5 && !(aimed.k == Aim::StructT && aimed.id == s.id) &&
        std::fabs(s.y - g.fy) < 1.5 && !g.st->apart(g.x, g.z, g.fy, s)) {
      const View::Dot q = view->project(s.x, s.y + 1.15, s.z);
      if (q.ok) c.center(s.name, q.x / c.scale, q.y / c.scale - 16, 13.5, Col(0xf0dcae, .92), BOLD, 18, true);
    }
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
