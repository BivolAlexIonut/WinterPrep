/** The book of the valley. One half is the field book: a page for every kind of animal, written when the first one is
 *  brought down. The other half knows every thing there is: how it was made in the old days, out of what, where that
 *  is found, what becomes of it and how a smith betters it. On both the subject itself turns on the page, alive. */
#include "ui.h"
#include <set>
using namespace pal;
static Str S(int n) { return std::to_string(n); }
static Str up1(Str s) {
  if (!s.empty()) s[0] = (char)std::toupper((unsigned char)s[0]);
  return s;
}
constexpr uint32_t INK = 0x33241a, INK2 = 0x6d5440, PAGE = 0xeadfc4, PAGE2 = 0xd9c9a4, WAX = 0x9c2b25, LEAF = 0x5f7a3a, CARD = 0xf6eed8,
                   SEA = 0x2f6f86;
static const std::pair<const char*, const char*> GROUPS[] = {
    {"woods", "In the woods"}, {"meadow", "On the meadows"},  {"fell", "Up on the fell"},      {"water", "By the water"},
    {"birds", "On the wing"},  {"hunters", "Those who hunt"}, {"night", "What walks at night"}};
static Str shortName(const Str& k) {
  const Str& n = MOB(k).name;
  return n.substr(0, n.find(','));
}
static int written(const Game& g) {
  int n = 0;
  for (const Beast& b : D.beasts) n += g.knows(b.k) > 0;
  return n;
}
static const Str& iconOf(const Str& page) {
  const Str id = page.substr(2);
  if (page[0] == 'i') return ITEM(id).icon;
  const BuildDef& b = BUILD(id);
  if (!b.icon.empty()) return b.icon;
  return D.build.list[std::max(0, D.build.index(id))].first;
}
static const Str& nameOf(const Str& page) {
  const Str id = page.substr(2);
  return page[0] == 'i' ? ITEM(id).name : BUILD(id).name;
}
static bool exists(const Str& p) {
  return p.size() > 2 && p[1] == ':' && (p[0] == 'i' ? D.items.has(p.substr(2)) : p[0] == 'b' && D.build.has(p.substr(2)));
}
/** where a thing stands on the shelf */
static Str shelf(const Str& i) {
  static std::unordered_map<Str, Str> memo;
  auto q = memo.find(i);
  if (q != memo.end()) return q->second;
  const ItemDef& d = ITEM(i);
  Str s;
  if (starts(i, "rune")) s = "Runes";
  else if (d.wear == NECK) s = "Charms";
  else if (d.wear >= 0) s = "Clothing";
  else if (d.cup || d.bowl || d.sips || starts(i, "raw")) s = "Vessels";
  else
    for (const Recipe& r : D.recipes)
      if (r.out == i) {
        s = r.cat;
        break;
      }
  if (s.empty() || s == "Materials")
    s = !d.tool.empty()             ? (d.dmg > 12 && d.tool != "axe" && d.tool != "pick" ? "Weapons" : "Tools")
        : d.food || d.water || d.hp ? "Food"
                                    : "Materials";
  return memo[i] = s;
}
static const char* const SHELVES[] = {"All",     "Materials", "Tools",    "Weapons", "Clothing", "Charms",
                                      "Vessels", "Food",      "Medicine", "Camping", "Runes",    "Buildings"};

void Ui::turnPage(const Str& p) {
  if (!exists(p) || p == bkPage) return;
  bkTrail.push_back(bkPage);
  if (bkTrail.size() > 40) bkTrail.erase(bkTrail.begin());
  bkPage = p;
  bkPart.clear();
  bkTurn = .6;
  bkV = 0;
  k.restart("bkpage");
  k.offset("bkthing") = 0;
  k.sound("page");
}
void Ui::read(const Str& p) {
  if (p.size() > 2 && p[0] == 'm') {
    bkTab = "beasts";
    bkBeast = p.substr(2);
    bkAct.clear();
  } else if (exists(p)) {
    bkTab = "things";
    if (p != bkPage) {
      bkTrail.push_back(bkPage);
      bkPage = p;
      k.offset("bkthing") = 0;
    }
  }
  k.restart("bkpage");
  if (open != "book") {
    cont.clear();
    show("book");
  }
}
void Ui::read() {
  if (open == "book") return close();
  if (!pop.empty() && D.items.has(pop)) {
    const Str i = pop;
    pop.clear();
    popPin = false;
    return read("i:" + i);
  }
  if (open == "pack" || open == "forge") {
    Stack s = overSlot.i >= 0 ? at(overSlot.c, overSlot.i) : Stack{};
    if (!s && open == "pack" && sel.second >= 0) s = at(sel.first, sel.second);
    if (s) return read("i:" + s.i);
  }
  if (!freshPages.empty()) return read("m:" + freshPages.back().k);
  if (!building.empty()) {
    const Str b = building;
    return read("b:" + b);
  }
  toggle("book");
}
/** a page has just been written: a card slides in, and stays long enough to be read */
void Ui::pageCard(double dt) {
  if (freshPages.empty()) return;
  Fresh& f = freshPages.front();
  f.t += dt;
  const double T = 6.5;
  if (f.t > T || open == "book") {
    freshPages.erase(freshPages.begin());
    return;
  }
  if (!open.empty()) return;
  if (f.t <= dt * 1.5) k.sound("page");
  const double e = Kit::back(f.t / .45), o = clamp((T - f.t) / .4), w = 318, h = 96, x = c.W - 20 - w + (1 - std::min(1., e)) * 380,
               y = clamp(c.H * .24, 190, 260) - h - 10, al = c.alpha;
  c.alpha = al * o;
  c.push(x + w / 2, y + h / 2, .9 + .1 * e);
  const Rect r{x, y, w, h};
  k.solid(r);
  c.shadow(r, 7, 20, Col(0, .55));
  c.box(r, Col(PAGE), Col(PAGE2), 6, Col(INK, .45), 1.5);
  c.box({x + 7, y + 7, 82, 82}, Col(CARD), Col(0xcdbb90), 5, Col(INK, .4), 1);
  const double dev = clamp((f.t - .35) / .9);
  c.icon("a_" + f.k, x + 10, y + 10, 76, .25 + .75 * dev, 1 - dev);
  c.text("A new page in the field book", x + 101, y + 11, 13.5, Col(WAX), BOLD, 18);
  c.text(c.fit(shortName(f.k), w - 114, 23, TITLE), x + 101, y + 28, 23, Col(INK), TITLE, 30);
  if (const Beast* b = D.beast(f.k)) c.text(c.fit(b->la, w - 114, 13.5), x + 101, y + 57, 13.5, Col(INK2), PLAIN, 17);
  const double kw = k.key("N", x + 101, y + 73, 16);
  c.text("read it", x + 107 + kw, y + 73, 13, Col(INK2), PLAIN, 16);
  if (f.t > .4 && f.t - dt <= .4) k.sparks(x + 48, y + 48, 16, Col(0xffd98a), 150, 2.5, .7);
  if (k.click("fresh", r)) {
    const Str b = f.k;
    read("m:" + b);
  }
  c.pop();
  c.alpha = al;
}

// ---------------------------------------------------------------- parts of a page
static void ruled(Canvas& c, const Str& t, double x, double& y, double w, uint32_t col = INK) {
  c.text(t, x, y, 18, Col(col), TITLE, 25);
  const double tw = c.width(t, 18, TITLE);
  c.box({x + tw + 11, y + 14, std::max(0., w - tw - 11), 1}, Col(INK, .22));
  c.disc(x + w, y + 14.5, 2.2, Col(INK, .35));
  y += 30;
}
/** the subject itself on a mounted plate. It turns when it is dragged, and by itself when it is left alone */
void Ui::plate(const Str& key, const Str& icon, Rect r, double ink) {
  if (c.dry) return;
  c.shadow({r.x + 2, r.y + 4, r.w, r.h}, 6, 9, Col(INK, .35));
  c.box(r, Col(0xf4ead0), Col(0xc9b88e), 6, Col(INK, .5), 1.5);
  c.box(r.in(6), Col(0, 0), 4, Col(INK, .2), 1);
  for (int s : {0, 1})
    for (int t : {0, 1}) {
      const double X = r.x + (s ? r.w - 13 : 13), Y = r.y + (t ? r.h - 13 : 13);
      c.line(X - 5, Y, X + 5, Y, 1, Col(INK, .3));
      c.line(X, Y - 5, X, Y + 5, 1, Col(INK, .3));
    }
  const bool o = k.over(r);
  if (o && k.in.hit[0]) {
    bkDrag = true;
    bkMX = k.in.mx;
    bkMY = k.in.my;
  }
  if (bkDrag) {
    if (!k.in.down[0]) bkDrag = false;
    else {
      const double dx = k.in.mx - bkMX;
      bkTurn -= dx * .012;
      bkV = k.dt > 1e-4 ? -dx * .012 / k.dt : 0;
      bkTilt = clamp(bkTilt + (k.in.my - bkMY) * .008, -.35, 1.25);
      bkMX = k.in.mx;
      bkMY = k.in.my;
    }
  } else {
    bkV = lrp(bkV, ink > 0 ? 0 : .35, 1 - std::exp(-k.dt * 1.8));
    bkTurn += bkV * k.dt;
  }
  const double s = std::min(r.w, r.h) - 12, X = r.x + (r.w - s) / 2, Y = r.y + (r.h - s) / 2, in = Kit::out((k.age("bkpage") - .05) / .3);
  c.shadow({r.x + r.w * .27, r.y + r.h * .84, r.w * .46, 5}, 3, 13, Col(INK, .34));
  GLuint tex = 0;
  if (view) {
    Stack q;
    if (key[0] == 'i') {
      q.i = key.substr(2);
      q.n = 1;
      if (!bkPart.empty() && D.mods.has(bkPart)) q.u = {bkPart};
    }
    tex = view->show(key, q, bkPart, k.dt, bkTurn, bkTilt, bkAct, std::clamp((int)(s * c.scale), 96, 1024));
  }
  c.push(X + s / 2, Y + s / 2, .86 + .14 * in);
  const double al = c.alpha;
  c.alpha = al * in;
  if (tex) c.photo({X, Y, s, s}, tex, ink, Col(0x4a382a));
  else c.icon(icon, X + s * .1, Y + s * .1, s * .8, 1, ink);
  c.alpha = al;
  c.pop();
  if (o && !ink) k.tip("Drag to turn it");
}
/** a thing on a small card, how many, and whether one has it. True when it is clicked: every thing leads to its own page */
bool Ui::ware(const Str& id, const Str& key, double x, double y, double s, int n, int have) {
  const Rect r{x, y, s, s};
  const double hv = k.ease("bw" + id, k.over(r) ? 1 : 0, 18);
  c.push(x + s / 2, y + s / 2, 1 + .06 * hv);
  if (hv > .01) c.shadow(r, 5, 8 * hv, Col(WAX, .4 * hv));
  c.box(r, Col(CARD), Col(0xe6d9b6), 5, Col(hv > .3 ? WAX : INK, .28 + .6 * hv), 1);
  c.icon(iconOf(key), x + 4, y + 4, s - 8);
  if (n > 0) {
    const Str t = "×" + S(n);
    const double w = c.width(t, 13, BOLD) + 8;
    c.box({x + s - w - 1, y + s - 17, w, 16}, Col(have < 0 ? INK : have >= n ? LEAF : INK2, .88), 4);
    c.text(t, x + s - w + 3, y + s - 17, 13, Col(0xfff6e0), BOLD, 16);
  }
  c.pop();
  if (k.over(r)) k.tip(nameOf(key) + (have > 0 ? ". You have " + S(have) : Str()));
  return k.click("bw" + id, r);
}

// ---------------------------------------------------------------- the window
void Ui::book() {
  const double W = std::min(1180., c.W - 24), HH = std::min(780., c.H - 28);
  const int n = written(g), all = (int)D.beasts.size();
  if (bkBeast.empty() || !D.beast(bkBeast)) {
    bkBeast = D.beasts.empty() ? Str() : D.beasts[0].k;
    for (const Beast& b : D.beasts)
      if (g.knows(b.k)) {
        bkBeast = b.k;
        break;
      }
  }
  if (!exists(bkPage)) bkPage = "i:stoneaxe";
  if (k.window(
          "book", W, HH + 2, Kit::Middle, "The Book of the Valley",
          [&](double x, double y, double w) {
            const double end = x + w;
            if (k.tab("bkt1", x, y + 6, "Animals", bkTab == "beasts") && bkTab != "beasts") {
              bkTab = "beasts";
              k.restart("bkpage");
              k.sound("page");
            }
            if (k.tab("bkt2", x, y + 6, "Things", bkTab == "things") && bkTab != "things") {
              bkTab = "things";
              k.restart("bkpage");
              k.sound("page");
            }
            if (w > 520) {
              if (bkTab == "beasts") {
                c.right(fmt("%d of %d pages written", n, all), end, y + 6, 15, Col(gold), BOLD, 33);
                k.meter({end - 330, y + 19, 150, 7}, n / (double)std::max(1, all), Col(0xd9a441), Col(gold));
              } else c.right(fmt("%d things", (int)D.items.size() + (int)D.build.size()), end, y + 6, 15, Col(gold), BOLD, 33);
            }
          },
          [&](double x, double y, double w) {
            const double h = HH - 82;
            if (c.dry) return h;
            k.barC = 0xb09a70;
            struct Back {
              Kit& k;
              ~Back() { k.barC = 0x33496b; }
            } back{k};
            const Rect B{x, y, w, h};
            c.shadow(B, 6, 12, Col(0, .5));
            c.box({x + 5, y + 4, w - 2, h}, Col(0xb7a57c), 6);
            c.box({x + 2, y + 2, w - 1, h}, Col(0xcdbd95), 6);
            c.box(B, Col(PAGE), Col(PAGE2), 6);
            const double lw = std::min(388., w * .39);
            for (int i = 0; i < 14; i++) {
              c.box({x + lw - 14 + i, y, 1, h}, Col(INK, .016 * i));
              c.box({x + lw + i, y, 1, h}, Col(INK, .15 * (1 - i / 14.)));
            }
            for (int i = 0; i < 5; i++) {
              const double Y = y + h * (.12 + .19 * i);
              c.line(x + lw - 5, Y, x + lw + 5, Y + 7, 1.6, Col(0xf3e8c8, .8));
            }
            {
              c.clip({x, y, lw - 4, h});
              if (bkTab == "beasts") beastList(x + 12, y + 10, lw - 26, h - 20);
              else thingList(x + 12, y + 10, lw - 26, h - 20);
              c.unclip();
            }
            const double turn = Kit::out(k.age("bkpage") / .3), al = c.alpha;
            c.clip({x + lw + 1, y, w - lw - 1, h});
            c.alpha = al * (.15 + .85 * turn);
            c.push(x + lw, y + h / 2, 1, (1 - turn) * 54, 0);
            if (bkTab == "beasts") beastPage(x + lw + 28, y + 18, w - lw - 50, h - 30);
            else thingPage(x + lw + 28, y + 18, w - lw - 50, h - 30);
            c.pop();
            if (turn < 1) c.box({x + lw + (w - lw) * turn, y, 40, h}, Col(INK, .16 * (1 - turn)), Col(INK, 0), 0, {}, 0, true);
            c.alpha = al;
            c.unclip();
            return h;
          }))
    close();
}

// ---------------------------------------------------------------- the field book
void Ui::beastList(double x, double y, double w, double h) {
  k.scroll("bkbeasts", {x, y, w, h}, [&](double X, double Y, double W) {
    double q = 0;
    const Rect see = c.clipped();
    const double born = k.age("bklistb");
    int n = 0;
    for (const auto& [gid, gname] : GROUPS) {
      std::vector<const Beast*> l;
      int got = 0;
      for (const Beast& b : D.beasts)
        if (b.grp == gid) {
          l.push_back(&b);
          got += g.knows(b.k) > 0;
        }
      if (l.empty()) continue;
      c.text(gname, X + 2, Y + q, 16.5, Col(INK), TITLE, 23);
      c.right(S(got) + " / " + S((int)l.size()), X + W - 2, Y + q, 13.5, Col(got == (int)l.size() ? LEAF : INK2), BOLD, 23);
      q += 26;
      const int per = std::max(3, (int)((W + 6) / 88));
      const double s = (W - (per - 1) * 6) / per, H = s + 21;
      for (size_t i = 0; i < l.size(); i++, n++) {
        const Beast& b = *l[i];
        const Rect r{X + (i % per) * (s + 6), Y + q + (i / per) * (H + 6), s, H};
        if (r.y > see.y + see.h || r.y + r.h < see.y) continue;
        const int kn = g.knows(b.k);
        const bool on = bkBeast == b.k;
        const double e = Kit::out((born - n * .012) / .25), hv = k.ease("bb" + b.k, on ? 1 : k.over(r) ? .6 : 0, 16), al = c.alpha;
        c.alpha = al * e;
        c.push(r.x + s / 2, r.y + H / 2, .92 + .08 * e + .03 * hv);
        if (hv > .02) c.shadow(r, 5, 9 * hv, Col(WAX, .38 * hv));
        c.box(r, Col(kn ? CARD : 0xd3c49e), Col(kn ? 0xe9dcb9 : 0xc3b288), 5, Col(on ? WAX : INK, on ? .95 : .25), on ? 2 : 1);
        if (kn) c.icon("a_" + b.k, r.x + 5, r.y + 3, s - 10);
        else {
          c.icon("a_" + b.k, r.x + 5, r.y + 3, s - 10, .10, 1);
          c.center("?", r.x + s / 2, r.y + s / 2 - 22, 32, Col(INK, .42), TITLE, 40);
        }
        c.center(c.fit(kn ? shortName(b.k) : Str("Not yet met"), s - 6, 12.5, kn ? BOLD : PLAIN), r.x + s / 2, r.y + s - 2, 12.5,
                 Col(kn ? INK : INK2), kn ? BOLD : PLAIN, 19);
        if (kn >= KNOWN) {
          const Col cc(kn >= BY_HEART ? 0xc9952b : LEAF);
          c.disc(r.x + s - 11, r.y + 11, 8.5, cc, Col(0xfff0d0, .7), 1);
          c.sign(kn >= BY_HEART ? "star" : "check", r.x + s - 16.5, r.y + 5.5, 11, Col(0xfff8e4));
        }
        c.pop();
        c.alpha = al;
        if (k.click("bbc" + b.k, r) && !on) {
          bkBeast = b.k;
          bkAct.clear();
          bkTurn = .6;
          k.restart("bkpage");
          k.offset("bkbeast") = 0;
          k.sound("page");
        }
      }
      q += (l.size() + per - 1) / per * (H + 6) + 9;
    }
    return q;
  });
}
void Ui::beastPage(double x, double y, double w, double h) {
  const Beast* bp = D.beast(bkBeast);
  if (!bp) return;
  const Beast& b = *bp;
  const MobDef& m = MOB(b.k);
  const int kn = g.knows(b.k);
  const Str key = "m:" + b.k;
  k.scroll("bkbeast", {x, y, w + 14, h}, [&](double X, double Y, double W) {
    double q = 0;
    const double pic = std::min(318., W * .46), tx = X + pic + 24, tw = W - pic - 24;
    plate(key, "a_" + b.k, {X, Y, pic, pic}, kn ? 0 : 1);
    if (!kn) {
      c.text("An empty page", tx, Y + 2, 31, Col(INK), TITLE, 38);
      double yy = Y + 46;
      yy +=
          c.para(
              "You have seen the shape of it at most. Bring one down, and the page will write itself: how it lives, how it hunts, and what to do when you meet it.",
              tx, yy, tw, 16, Col(INK2), PLAIN, 22) +
          14;
      Str gn;
      for (const auto& [a, n] : GROUPS)
        if (b.grp == a) gn = n;
      c.text("Where to look", tx, yy, 15, Col(WAX), BOLD, 21);
      yy += 22;
      yy += c.para(up1(gn) + ".", tx, yy, tw, 16, Col(INK), PLAIN, 22);
      return std::max(pic, yy - Y) + 10;
    }
    double yy = Y - 4;
    c.text(c.fit(shortName(b.k), tw, 33, TITLE), tx, yy, 33, Col(INK), TITLE, 41);
    yy += 41;
    c.text(b.la, tx, yy, 16, Col(INK2), PLAIN, 21);
    yy += 29;
    const Habitat* H = nullptr;
    for (const Habitat& a : D.habitats)
      if (a.k == b.k) H = &a;
    if (H) {
      static const std::unordered_map<Str, Str> WH{{"any", "everywhere"},        {"forest", "forest"},     {"deep", "the deep forest"},
                                                   {"fell", "bare heights"},     {"ice", "sea ice"},       {"shore", "the shore"},
                                                   {"open", "open snow"},        {"edge", "forest edges"}, {"meadow", "meadows"},
                                                   {"pond", "lakes and ponds"},  {"water", "open water"},  {"grave", "old graves"},
                                                   {"burnt", "the burnt forest"}},
          WN{{"any", "day and night"}, {"night", "by night"}, {"day", "by day"}, {"dusk", "at dusk and dawn"}};
      auto a = WH.find(H->where), z = WN.find(H->hours);
      auto chip = [&](const char* sg, const Str& t, double& cx, double cy) {
        const double cw = c.width(t, 13.5, BOLD) + 32;
        c.box({cx, cy, cw, 25}, Col(INK, .1), 12.5);
        c.sign(sg, cx + 8, cy + 6, 13, Col(INK2));
        c.text(t, cx + 25, cy, 13.5, Col(INK), BOLD, 25);
        cx += cw + 6;
      };
      double cx = tx;
      chip("hills", a == WH.end() ? H->where : a->second, cx, yy);
      if (cx + 130 > X + W) {
        cx = tx;
        yy += 30;
      }
      chip(H->hours == "night" ? "rest" : "aurora", z == WN.end() ? H->hours : z->second, cx, yy);
      if (H->n > 1) {
        if (cx + 110 > X + W) {
          cx = tx;
          yy += 30;
        }
        chip("paw", "herds of " + S(H->n), cx, yy);
      }
      yy += 36;
    }
    auto bar = [&](const char* t, double v, const Str& s, uint32_t cc) {
      c.text(t, tx, yy, 14, Col(INK2), BOLD, 21);
      const Rect r{tx + 76, yy + 7, tw - 76 - 62, 7};
      const double e = Kit::out((k.age("bkpage") - .15) / .6);
      c.box(r, Col(INK, .14), 3.5);
      if (v > .01) c.box({r.x, r.y, std::max(7., r.w * clamp(v) * e), r.h}, Col(cc), 3.5);
      c.right(s, X + W, yy, 13.5, Col(INK), BOLD, 21);
      yy += 22;
    };
    bar("Speed", m.run / 9, m.run > 6.7 ? "fast" : m.run > 5 ? "quick" : "slow", SEA);
    bar("Life", std::sqrt(m.hp / 480), num(m.hp), LEAF);
    bar("Bite", std::sqrt(std::max(0., m.dmg) / 40), m.dmg ? num(m.dmg) : Str("none"), WAX);
    bar("Eyes", m.sight / 26, num(m.sight) + " m", 0x8a6a2c);
    bar("Nose", std::sqrt(m.nose / 95), m.nose ? num(m.nose) + " m" : Str("none"), 0x7a4b86);
    {
      const double sy = std::max(yy + 6, Y + pic - 58);
      const int to = kn < KNOWN ? KNOWN : BY_HEART;
      const Str rank = kn >= BY_HEART ? "Known by heart" : kn >= KNOWN ? "Well known" : "First notes";
      c.disc(tx + 27, sy + 27, 26, Col(WAX), Col(0x7a1f1a), 2);
      c.center(S(kn), tx + 27, sy + 12, kn > 99 ? 17 : 22, Col(0xfff0d8), TITLE, 30);
      c.text(rank, tx + 64, sy + 2, 17, Col(INK), TITLE, 23);
      const Str nx = kn >= BY_HEART ? "Blows land a tenth harder, and one piece more of everything"
                     : kn >= KNOWN  ? fmt("Blows land a tenth harder. %d more: one piece more of everything", BY_HEART - kn)
                                    : fmt("%d more and you know its ways: blows land a tenth harder", KNOWN - kn);
      if (kn < BY_HEART)
        k.meter({tx + 66 + c.width(rank, 17, TITLE) + 6, sy + 11, std::max(20., X + W - tx - 84 - c.width(rank, 17, TITLE)), 6},
                kn / (double)to, Col(0xc05040), Col(WAX), Col(INK, .16));
      yy = sy + 25 + c.para(nx, tx + 64, sy + 25, tw - 66, 13.5, Col(INK2), PLAIN, 17) + 4;
    }
    {
      double ax = X;
      static const std::pair<const char*, const char*> ACT[] = {{"", "Stand"},        {"walk", "Walk"},  {"run", "Run"},
                                                                {"fly", "Fly"},       {"eat", "Feed"},   {"howl", "Call"},
                                                                {"attack", "Strike"}, {"sleep", "Sleep"}};
      if (view && view->stage.a && view->stage.key == key)
        for (const auto& [a, t] : ACT) {
          const Str A_ = a;
          if (!A_.empty() && view->stage.a->rig.clip(a) < 0) continue;
          if (A_ == "attack" && !m.dmg) continue;
          const double aw = c.width(t, 13.5, BOLD) + 17;
          if (ax + aw > X + pic + 2) break;
          const Rect r{ax, Y + pic + 9, aw, 25};
          const bool on = bkAct == a;
          k.labels[t] = r;
          c.box(r, Col(on ? WAX : INK, on ? 1 : k.over(r) ? .2 : .1), 12.5);
          c.center(t, r.x + aw / 2, r.y, 13.5, Col(on ? 0xfff0d8 : INK), BOLD, 25);
          if (k.click(Str("bka") + a, r)) {
            bkAct = a;
            k.sound("ui");
          }
          ax += aw + 5;
        }
    }
    q = std::max(pic + 46, yy - Y + 10);
    auto part = [&](const char* sg, const Str& t, const Str& s, uint32_t cc) {
      double at = Y + q;
      c.disc(X + 13, at + 13, 13, Col(cc));
      c.sign(sg, X + 6, at + 6, 14, Col(0xfff4dc));
      c.text(t, X + 36, at + 1, 18, Col(INK), TITLE, 24);
      q += 26 + c.para(s, X + 36, at + 26, W - 36, 16, Col(INK), PLAIN, 22.5) + 13;
    };
    if (b.life.size()) part("person", "How it lives", b.life, 0x6d7f3a);
    if (b.food.size())
      part("food", m.dmg > 0 && (b.grp == "hunters" || b.grp == "night") ? "How it hunts" : "How it finds food", b.food, 0xa8702c);
    if (b.signs.size()) part("paw", "Its signs", b.signs, 0x55657a);
    if (b.you.size()) part("me", "If you meet it", b.you, WAX);
    if (b.fact.size()) {
      const double fh = c.paraH(b.fact, W - 52, 16, PLAIN, 22) + 44;
      const Rect r{X, Y + q, W, fh};
      c.box(r, Col(0xf7efd9, .85), 6, Col(INK, .2), 1);
      c.box({X, r.y, 4, fh}, Col(gold), 2);
      c.sign("spark", X + 16, r.y + 13, 15, Col(0xb8862a));
      c.text("Few people know", X + 38, r.y + 9, 15, Col(0x94691c), BOLD, 22);
      c.para(b.fact, X + 38, r.y + 32, W - 54, 16, Col(INK), PLAIN, 22);
      q += fh + 16;
    }
    if (!m.drops.empty()) {
      double at = Y + q;
      ruled(c, "What it leaves", X, at, W);
      double ix = X;
      int n = 0;
      for (const Drop& d : m.drops) {
        if (!D.items.has(d.i)) continue;
        const Str t = ITEM(d.i).name,
                  a = (d.lo == d.hi ? S(d.lo) : S(d.lo) + " to " + S(d.hi)) + (d.ch < 1 ? fmt(", %d%%", (int)m::round(d.ch * 100)) : Str());
        const double cw = std::max(c.width(t, 14.5, BOLD), c.width(a, 13)) + 72;
        if (ix + cw > X + W && ix > X) {
          ix = X;
          at += 58;
        }
        if (ware("bd" + S(n++), "i:" + d.i, ix, at, 48, 0, g.have(d.i, k.now))) read("i:" + d.i);
        c.text(t, ix + 56, at + 5, 14.5, Col(INK), BOLD, 19);
        c.text(a, ix + 56, at + 24, 13, Col(INK2), PLAIN, 17);
        ix += cw;
      }
      q = at - Y + 62;
    }
    return q;
  });
}

// ---------------------------------------------------------------- the book of things
void Ui::thingList(double x, double y, double w, double h) {
  if (seeker("seekbk", {x, y, w, 34}, bkSeek, "Search: steel pick, copper, blana...")) k.offset("bkthings") = 0;
  double top = 42;
  const Str find = plainText(bkSeek);
  if (find.empty()) {
    double tx = x;
    for (const char* s : SHELVES) {
      const double tw = c.width(s, 13.5, BOLD) + 15;
      if (tx + tw > x + w) {
        tx = x;
        top += 27;
      }
      const Rect r{tx, y + top, tw, 23};
      const bool on = bkCat == s;
      c.box(r, Col(on ? WAX : INK, on ? 1 : k.over(r) ? .2 : .09), 11.5);
      c.center(s, r.x + tw / 2, r.y, 13.5, Col(on ? 0xfff0d8 : INK), BOLD, 23);
      if (k.click(Str("bks") + s, r) && !on) {
        bkCat = s;
        k.offset("bkthings") = 0;
        k.sound("ui");
      }
      tx += tw + 5;
    }
    top += 33;
  }
  const Str want_ = find + "|" + (find.empty() ? bkCat : Str());
  if (bkListFor != want_) {
    bkListFor = want_;
    bkList.clear();
    std::vector<std::pair<int, Str>> l;
    auto add = [&](const Str& key, const Str& nm, const Str& cat) {
      if (find.empty()) {
        if (bkCat == "All" || bkCat == cat) l.push_back({0, key});
        return;
      }
      const Str p = plainText(nm);
      const int r = p == find                         ? 0
                    : p.rfind(find, 0) == 0           ? 1
                    : p.find(" " + find) != Str::npos ? 2
                    : p.find(find) != Str::npos       ? 3
                    : within(find, nm)                ? 4
                    : within(find, cat)               ? 6
                                                      : -1;
      if (r >= 0) l.push_back({r, key});
    };
    for (const auto& [i, d] : D.items.list)
      if (!d.hidden && !d.name.empty()) add("i:" + i, d.name, shelf(i));
    for (const auto& [i, d] : D.build.list)
      if (!d.hidden && !d.name.empty()) add("b:" + i, d.name, "Buildings");
    std::stable_sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& q : l) bkList.push_back(q.second);
    k.restart("bklist");
  }
  if (!find.empty()) {
    c.text(bkList.empty() ? Str("Nothing in the valley goes by that name.")
                          : S((int)bkList.size()) + (bkList.size() == 1 ? " thing" : " things"),
           x + 2, y + top - 2, 14, Col(INK2), PLAIN, 20);
    top += 23;
    if (k.in.enter && !bkList.empty()) turnPage(bkList[0]);
  }
  k.scroll("bkthings", {x, y + top, w, h - top}, [&](double X, double Y, double W) {
    const Rect see = c.clipped();
    const int per = std::max(3, (int)((W + 6) / 86));
    const double s = (W - (per - 1) * 6) / per, H = s + 15, born = k.age("bklist");
    for (size_t i = 0; i < bkList.size(); i++) {
      const Rect r{X + (i % per) * (s + 6), Y + (i / per) * (H + 6), s, H};
      if (r.y > see.y + see.h || r.y + r.h < see.y) continue;
      const Str& key = bkList[i];
      const bool on = bkPage == key;
      const double e = Kit::out((born - (r.y - see.y) * .0004 - (i % per) * .02) / .22),
                   hv = k.ease("bt" + key,
                               on          ? 1
                               : k.over(r) ? .6
                                           : 0,
                               18),
                   al = c.alpha;
      c.alpha = al * e;
      c.push(r.x + s / 2, r.y + H / 2, .94 + .06 * e + .03 * hv);
      if (hv > .02) c.shadow(r, 5, 8 * hv, Col(WAX, .36 * hv));
      const bool house = key[0] == 'b';
      c.box(r, Col(house ? 0xe9e6d2 : CARD), Col(house ? 0xd2d3b8 : 0xe9dcb9), 5, Col(on ? WAX : INK, on ? .95 : .22), on ? 2 : 1);
      const double z = s - 26;
      c.icon(iconOf(key), r.x + 13, r.y + 4, z);
      const auto t = c.wrap(nameOf(key), s - 6, 12.5, BOLD);
      const double ty = r.y + z + 7;
      if (t.size() < 2) c.center(c.fit(nameOf(key), s - 5, 12.5, BOLD), r.x + s / 2, ty + 7, 12.5, Col(INK), BOLD, 15);
      else {
        c.center(c.fit(t[0], s - 5, 12.5, BOLD), r.x + s / 2, ty, 12.5, Col(INK), BOLD, 15);
        Str rest;
        for (size_t j = 1; j < t.size(); j++) rest += (j > 1 ? " " : "") + t[j];
        c.center(c.fit(rest, s - 5, 12.5, BOLD), r.x + s / 2, ty + 14, 12.5, Col(INK), BOLD, 15);
      }
      if (!house && g.have(key.substr(2), k.now) > 0) c.disc(r.x + s - 9, r.y + 9, 4, Col(LEAF), Col(0xfff6e0), 1);
      c.pop();
      c.alpha = al;
      if (k.click("btc" + key, r) && !on) {
        const Str p = key;
        turnPage(p);
      }
    }
    return (bkList.size() + per - 1) / per * (H + 6) + 4.;
  });
}
/** down to what lies on the ground: every recipe on the way opened, except where that would go in a circle */
static void roots(const Str& i, double n, std::map<Str, double>& out, std::set<Str>& way, int depth) {
  const Recipe* R = nullptr;
  for (const Recipe& r : D.recipes)
    if (r.out == i && !r.in.empty()) {
      R = &r;
      break;
    }
  static const std::set<Str> RAW{"plank", "firewood", "meat", "fish", "hide", "coal", "bone", "log", "stick", "stone"};
  bool node = false;
  for (const auto& [k, q] : D.nodes.list)
    for (const Drop& d : q.drops) node |= d.i == i;
  if (!R || node || (RAW.count(i) && i != "plank") || depth > 7 || way.count(i)) {
    out[i] += n;
    return;
  }
  way.insert(i);
  for (const auto& [j, q] : R->in) roots(j, n * q / R->n, out, way, depth + 1);
  way.erase(i);
}
void Ui::thingPage(double x, double y, double w, double h) {
  const Str key = bkPage, id = key.substr(2);
  const bool house = key[0] == 'b';
  const ItemDef* d = house ? nullptr : &ITEM(id);
  const BuildDef* b = house ? &BUILD(id) : nullptr;
  Stack st;
  if (!house) {
    st.i = id;
    st.n = 1;
  }
  Str go;
  auto to = [&](const Str& p) { go = p; };
  k.scroll("bkthing", {x, y, w + 14, h}, [&](double X, double Y, double W) {
    double q = 0;
    const double pic = std::min(270., W * .42), tx = X + pic + 22, tw = W - pic - 22;
    plate(key, iconOf(key), {X, Y, pic, pic}, 0);
    double yy = Y - 4;
    if (!bkTrail.empty()) {
      const Rect r{X + W - 66, yy + 6, 66, 26};
      c.box(r, Col(INK, k.over(r) ? .2 : .09), 13);
      c.center("Back", r.x + 33, r.y, 14, Col(INK), BOLD, 26);
      if (k.click("bkback", r)) {
        bkPage = bkTrail.back();
        bkTrail.pop_back();
        bkPart.clear();
        k.restart("bkpage");
        k.offset("bkthing") = 0;
        k.sound("page");
        return q;
      }
    }
    {
      const auto t = c.wrap(nameOf(key), tw - (bkTrail.empty() ? 0 : 74), 28, TITLE);
      for (const Str& l : t) {
        c.text(l, tx, yy, 28, Col(INK), TITLE, 34);
        yy += 34;
      }
    }
    c.text(house ? "To build, " + lower(b->cat)
                 : up1(lower(shelf(id))) + (d->kg ? ", " + num(d->kg) + " kg" : Str()) +
                       (d->stack > 1 ? ", " + S(d->stack) + " to a stack" : ""),
           tx, yy, 14.5, Col(WAX), BOLD, 20);
    yy += 24;
    const Str& ds = house ? b->desc : d->desc;
    if (!ds.empty()) yy += c.para(ds, tx, yy, tw, 15.5, Col(INK2), PLAIN, 21) + 8;
    { // what it can do, measured against the best there is
      auto bar = [&](const Str& t, double v, double most, const Str& s, uint32_t cc) {
        c.text(t, tx, yy, 14, Col(INK2), BOLD, 21);
        const Rect r{tx + 92, yy + 7, std::max(20., tw - 92 - 66), 7};
        const double e = Kit::out((k.age("bkpage") - .12) / .5);
        c.box(r, Col(INK, .14), 3.5);
        c.box({r.x, r.y, std::max(7., r.w * clamp(v / most) * e), r.h}, Col(cc), 3.5);
        c.right(s, X + W, yy, 13.5, Col(INK), BOLD, 21);
        yy += 22;
      };
      auto pc = [](double v) { return S((int)m::round(v * 100)) + "%"; };
      if (!house) {
        if (!d->tool.empty() && d->dmg > 2) bar("Damage", d->dmg, 100, num(d->dmg), WAX);
        if (d->power)
          bar(d->tool == "pick" ? "Mining" : d->tool == "shovel" ? "Digging" : "Chopping", d->power, 48, num(d->power), 0xa8702c);
        if (d->dur && (!d->tool.empty() || d->wear >= 0)) bar("Lasts", d->dur, 1500, num(d->dur) + " uses", LEAF);
        if (d->wear >= 0 && d->warm) bar("Warmth", d->warm, 14, "+" + num(d->warm) + "°", 0xc9702c);
        if (d->armor) bar("Armour", d->armor, .45, pc(d->armor), SEA);
        if (d->guard) bar("Blocks", d->guard, .7, pc(d->guard), SEA);
        if (d->food) bar("Food", d->food, 70, "+" + num(d->food), 0xa8702c);
        if (d->water) bar("Drink", d->water, 60, "+" + num(d->water), SEA);
        if (d->hp) bar("Healing", d->hp, 60, "+" + num(d->hp), WAX);
        if (d->heat) bar("Warms for", d->heat, 260, num(d->heat) + " s", 0xc9702c);
        if (d->rest) bar("Rest", d->rest, 30, "+" + num(d->rest), 0x7a4b86);
        if (d->cup) bar("Hot drinks", d->cup, .75, "+" + pc(d->cup), 0xc9702c);
        if (d->bowl) bar("Meals", d->bowl, .34, "+" + pc(d->bowl), 0xa8702c);
        if (d->sips) bar("Holds", d->sips, 6, S(d->sips) + " cups", SEA);
        if (d->mul) bar("Arrow", d->mul, 2, "×" + fmt("%.2f", d->mul), WAX);
        if (d->fuel) bar("Burns", d->fuel, 400, num(d->fuel) + " s", 0xc9702c);
        if (d->luck) bar("Luck", d->luck, .25, "+" + pc(d->luck), 0xb8862a);
        if (d->might) bar("Might", d->might, .15, "+" + pc(d->might), WAX);
        if (d->swim) bar("In water", d->swim, .8, "+" + pc(d->swim), SEA);
      } else {
        if (b->hasFire) {
          bar("Heat", b->fire.heat, 60, num(b->fire.heat) + "°", 0xc9702c);
          bar("Fuel", b->fire.max, 2400, num(b->fire.max) + " s", 0xa8702c);
        }
        if (b->kos) bar("Cosiness", b->kos, 46, "+" + num(b->kos), 0xb8862a);
        if (b->light) bar("Light", b->light, 1.3, num(b->light), 0xd9a441);
        if (b->inv) bar("Room for", b->inv, 48, S(b->inv) + " stacks", SEA);
        if (b->hp) bar("Strength", b->hp, 600, num(b->hp), LEAF);
      }
    }
    const int have = house ? 0 : g.have(id, k.now);
    {
      const bool wanted_ = want == (house ? "b:" + id : Str());
      double bx = tx;
      auto bt = [&](const char* i, const Str& l, bool hot) {
        const double bw = c.width(l, 14, BOLD) + 24;
        const Rect r{bx, yy + 6, bw, 28};
        bx += bw + 7;
        const bool o = k.over(r);
        k.labels[l] = r;
        c.box(r, Col(hot ? WAX : INK, hot ? o ? 1 : .88 : o ? .22 : .11), 6);
        c.center(l, r.x + bw / 2, r.y, 14, Col(hot ? 0xfff0d8 : INK), BOLD, 28);
        return k.click(i, r);
      };
      const Recipe* R = nullptr;
      if (!house)
        for (const Recipe& r : D.recipes)
          if (r.out == id) {
            R = &r;
            break;
          }
      bool drew = false;
      if (house && b->kind != Kind::Entity) {
        drew = true;
        if (bt("bkplace", can(price(id)) ? "Place it" : "See it in place", true)) {
          const Str i = id;
          close();
          building = i;
          return q;
        }
        if (bt("bkwant", wanted_ ? "Forget it" : "Keep in sight", false)) {
          want = wanted_ ? Str() : "b:" + id;
          if (onKeep) onKeep();
        }
      } else if (R) {
        drew = true;
        const bool w_ = want == "r:" + R->id;
        if (bt("bkwant", w_ ? "Forget it" : "Keep in sight", false)) {
          want = w_ ? Str() : "r:" + R->id;
          k.sound("ui");
          if (onKeep) onKeep();
        }
      }
      if (have) {
        c.text("You have " + S(have), bx + 4, yy + 6, 14.5, Col(LEAF), BOLD, 28);
        drew = true;
      }
      if (drew) yy += 40;
    }
    q = std::max(pic, yy - Y) + 20;
    // ---- how it is made: a row of things, a place, and what comes out
    auto flow = [&](const Str& pre, const Cost& in, const Str& at, const Str& upg, const Str& keep, int out, const Str& way) {
      const double s = 58;
      double ix = X, at_ = Y + q;
      int n = 0;
      for (const auto& [i, c_] : in) {
        if (ix + s > X + W - 190 && ix > X) {
          ix = X;
          at_ += s + 24;
        }
        if (ware(pre + S(n++), "i:" + i, ix, at_, s, c_, g.have(i, k.now))) to("i:" + i);
        c.center(c.fit(ITEM(i).name, s + 12, 12.5, BOLD), ix + s / 2, at_ + s + 2, 12.5, Col(INK2), BOLD, 16);
        ix += s + 8;
        if (n < (int)in.size()) {
          c.text("+", ix, at_, 20, Col(INK, .5), BOLD, s);
          ix += 19;
        }
      }
      if (in.empty()) {
        c.text("snow", ix, at_, 17, Col(INK2), TITLE, s);
        ix += 52;
      }
      const double e = std::fmod(k.now * .7, 1);
      auto arrow = [&] {
        c.line(ix + 3, at_ + s / 2, ix + 30, at_ + s / 2, 2, Col(INK, .4));
        c.line(ix + 24, at_ + s / 2 - 5, ix + 31, at_ + s / 2, 2, Col(INK, .4));
        c.line(ix + 24, at_ + s / 2 + 5, ix + 31, at_ + s / 2, 2, Col(INK, .4));
        c.disc(ix + 3 + 26 * e, at_ + s / 2, 2.6, Col(WAX, std::sin(PI * e)));
        ix += 40;
      };
      if (!at.empty() || out > 0) {
        if (ix + 40 + s > X + W) {
          ix = X;
          at_ += s + 24;
        }
        arrow();
      }
      static const std::unordered_map<Str, Str> PL{
          {"fire", "campfire"}, {"chop", "choppingblock"}, {"smelt", "smeltpit"}, {"wheel", "potwheel"}};
      if (!at.empty()) {
        const Str bl = PL.count(at) ? PL.at(at) : at;
        if (D.build.has(bl)) {
          if (ware(pre + "at", "b:" + bl, ix, at_, s, 0, 0)) to("b:" + bl);
          c.center(c.fit(BUILD(bl).name, s + 26, 12.5, BOLD), ix + s / 2, at_ + s + 2, 12.5, Col(INK2), BOLD, 16);
          ix += s + 8;
          if (out > 0) {
            if (ix + 40 + s > X + W) {
              ix = X;
              at_ += s + 24;
            }
            arrow();
          }
        }
      } else if (out > 0) {
        c.sign("me", ix, at_ + 12, 24, Col(INK2));
        c.text("by hand", ix - 6, at_ + 38, 12.5, Col(INK2), BOLD, 16);
        ix += 48;
        arrow();
      }
      if (out > 0) {
        const Rect r{ix, at_, s, s};
        c.shadow(r, 6, 10 + 3 * std::sin(k.now * 2), Col(gold, .7));
        c.box(r, Col(0xfff8e4), Col(0xf0e0b0), 5, Col(0xb8862a), 1.5);
        c.icon(iconOf(key), ix + 4, at_ + 4, s - 8);
        if (out > 1) {
          const Str t = "×" + S(out);
          const double bw = c.width(t, 13, BOLD) + 8;
          c.box({ix + s - bw - 1, at_ + s - 17, bw, 16}, Col(0x94691c), 4);
          c.text(t, ix + s - bw + 3, at_ + s - 17, 13, Col(0xfff6e0), BOLD, 16);
        }
      }
      q = at_ - Y + s + 24;
      auto side = [&](const Str& ic, const Str& t, const Str& link) {
        c.icon(ic, X, Y + q, 26);
        c.text(t, X + 34, Y + q, 14.5, Col(INK), BOLD, 26);
        if (!link.empty() && k.click(pre + "s" + link, {X, Y + q, 34 + c.width(t, 14.5, BOLD), 26})) to(link);
        q += 30;
      };
      if (!keep.empty()) side(ITEM(keep).icon, "Needs a " + lower(ITEM(keep).name) + " at hand. It is not used up.", "i:" + keep);
      if (!upg.empty()) side("i_hammer", "The place needs an improvement: " + lower(D.upg[upg].name) + ".", "");
      if (!way.empty()) {
        const double lh = 22.5, ph = c.paraH(way, W - 26, 16, PLAIN, lh);
        c.box({X, Y + q + 2, 3, ph - 2}, Col(WAX, .7), 1.5);
        c.para(way, X + 16, Y + q, W - 26, 16, Col(INK), PLAIN, lh);
        q += ph + 10;
      }
      q += 6;
    };
    std::vector<const Recipe*> made;
    if (!house)
      for (const Recipe& r : D.recipes)
        if (r.out == id || r.best == id) made.push_back(&r);
    if (!made.empty()) {
      double at = Y + q;
      ruled(c, made.size() > 1 ? "How it is made, " + S((int)made.size()) + " ways" : Str("How it is made"), X, at, W);
      q = at - Y;
      int n = 0;
      for (const Recipe* r : made)
        flow("bf" + S(n++), r->in, r->at, r->up, r->keep, r->n,
             !r->way.empty()    ? r->way
             : r->how == "pot"  ? Str("Hang a pot over the flames and stir until it is done. Take it off before it burns.")
             : r->how == "pan"  ? Str("In a pan or on a flat stone, golden on both sides. Turn it once.")
             : r->how == "spit" ? Str("On a spit over the embers. Keep turning it.")
             : r->how == "oven" ? Str("In the oven of a stove, until it is brown and smells ready.")
                                : Str());
    }
    if (house) {
      double at = Y + q;
      ruled(c, "What it takes", X, at, W);
      q = at - Y;
      flow("bh", price(id), "", "", "", 0, "");
    }
    {
      std::map<Str, double> r;
      std::set<Str> way;
      const Cost in = house ? price(id) : made.empty() ? Cost{} : made[0]->in;
      const int per = house || made.empty() ? 1 : made[0]->n;
      bool deep = false;
      for (const auto& [i, n] : in) {
        const size_t was = r.size();
        (void)was;
        std::map<Str, double> one;
        roots(i, n / (double)1, one, way, 0);
        if (one.size() != 1 || !one.count(i)) deep = true;
        for (const auto& [a, z] : one) r[a] += z;
      }
      if (deep && r.size() < 14) {
        double at = Y + q;
        ruled(c, per > 1 ? "From the very beginning, for " + S(per) : Str("From the very beginning"), X, at, W);
        double ix = X;
        int n = 0;
        for (const auto& [i, z] : r) {
          if (ix + 46 > X + W) {
            ix = X;
            at += 52;
          }
          const int cn = std::max(1, (int)std::ceil(z - .01));
          if (ware("br" + S(n++), "i:" + i, ix, at, 46, cn, g.have(i, k.now))) to("i:" + i);
          ix += 52;
        }
        q = at - Y + 62;
      }
    }
    if (!house) {
      std::vector<std::pair<Str, Str>> l;
      for (const auto& s : sources(id))
        if (!starts(s.second, "Make ")) l.push_back(s);
      if (!l.empty() && !(l.size() == 1 && !made.empty() && starts(l[0].second, "Nobody"))) {
        double at = Y + q;
        ruled(c, "Where it comes from", X, at, W);
        for (const auto& [ic, t] : l) {
          const double ph = std::max(30., c.paraH(t, W - 44, 15.5, PLAIN, 21));
          c.icon(ic, X + 1, at, 30);
          c.para(t, X + 42, at + 4, W - 44, 15.5, Col(INK), PLAIN, 21);
          at += ph + 10;
        }
        q = at - Y + 6;
      }
    }
    if (house) {
      std::vector<const Recipe*> l;
      if (!b->station.empty())
        for (const Recipe& r : D.recipes)
          if (serves(b->station, r.at) && !r.at.empty()) l.push_back(&r);
      if (!l.empty()) {
        double at = Y + q;
        ruled(c, "What can be made here", X, at, W);
        double ix = X;
        int n = 0;
        std::set<Str> had;
        for (const Recipe* r : l) {
          if (!had.insert(r->out).second) continue;
          if (ix + 46 > X + W) {
            ix = X;
            at += 52;
          }
          if (ware("bm" + S(n++), "i:" + r->out, ix, at, 46, 0, g.have(r->out, k.now))) to("i:" + r->out);
          ix += 52;
        }
        q = at - Y + 62;
      }
      if (b->work.days > 0) {
        double at = Y + q;
        ruled(c, "What it does by itself", X, at, W);
        Str t = "Gives " + qty(b->work.n, b->work.out);
        if (!b->work.in.empty()) t += " for " + listed(b->work.in);
        if (!b->work.any.empty()) {
          std::vector<Str> a;
          for (const Str& i : b->work.any) a.push_back(lower(ITEM(i).name));
          t += " for " + S(b->work.count) + " of these: " + joined(a, 12);
        }
        if (ware("bwk", "i:" + b->work.out, X, at, 46, 0, 0)) to("i:" + b->work.out);
        at += std::max(46., c.para(t + ".", X + 58, at + 4, W - 60, 15.5, Col(INK), PLAIN, 21)) + 12;
        q = at - Y + 4;
      }
      std::vector<const Upg*> ups;
      for (const auto& [u, z] : D.upg.list)
        if (has(z.fits, id)) ups.push_back(&z);
      if (!ups.empty()) {
        double at = Y + q;
        ruled(c, "How it is improved", X, at, W);
        int n = 0;
        for (const Upg* z : ups) {
          const double dh = c.paraH(z->desc, W - 190, 14.5, PLAIN, 19);
          c.text(z->name, X, at, 15.5, Col(INK), BOLD, 21);
          c.para(z->desc, X, at + 21, W - 190, 14.5, Col(INK2), PLAIN, 19);
          double ix = X + W;
          for (const auto& [i, a] : z->cost) {
            ix -= 44;
            if (ware("bu" + S(n) + i, "i:" + i, ix, at, 40, a, g.have(i, k.now))) to("i:" + i);
          }
          n++;
          at += std::max(48., 21 + dh) + 9;
        }
        c.para("Point at it with U, once it stands.", X, at, W, 14, Col(INK2), PLAIN, 19);
        q = at - Y + 30;
      }
    }
    if (!house) {
      const auto ms = modsFor(st);
      const int so = sockets(st);
      if (!ms.empty() || so) {
        double at = Y + q;
        ruled(c, "How it is improved", X, at, W);
        int n = 0;
        bool any = false;
        for (const Str& u : ms) {
          const Mod& z = D.mods[u];
          if (z.slot == "rune") continue;
          any = true;
          const double dh = c.paraH(z.desc, W - 200, 14.5, PLAIN, 19), rh = std::max(46., 22 + dh) + 6;
          const Rect r{X - 6, at - 3, W + 12, rh};
          const bool o = k.over(r);
          if (o) {
            bkPart = u;
            c.box(r, Col(0xfff8e4, .7), 5, Col(WAX, .35), 1);
          }
          c.text(z.name, X, at, 15.5, Col(INK), BOLD, 21);
          c.text((z.at == "forge" ? "forge" : z.at) + (z.up.empty() ? Str() : ", " + lower(D.upg[z.up].name)),
                 X + c.width(z.name, 15.5, BOLD) + 9, at + 1, 13, Col(WAX), BOLD, 20);
          c.para(z.desc, X, at + 21, W - 200, 14.5, Col(INK2), PLAIN, 19);
          double ix = X + W;
          for (const auto& [i, a] : z.cost) {
            ix -= 44;
            if (ware("bi" + S(n) + i, "i:" + i, ix, at, 40, a, g.have(i, k.now))) to("i:" + i);
          }
          n++;
          at += rh + 2;
          if (!o && bkPart == u) bkPart.clear();
        }
        if (so) {
          for (int i = 0; i < so; i++) {
            c.box({X + 26. * i, at + 2, 20, 24}, Col(0x3c4048), Col(0x2a2d34), 6);
            glyph(D.runes.empty() ? Str("tiwaz") : D.runes[(size_t)i % D.runes.size()].id, X + 26. * i + 10, at + 14, 13, Col(0xffd070, .8),
                  1.7);
          }
          c.text(so == 1 ? "One rune can be set in it, at the forge." : "Runes can be set in it at the forge: " + S(so) + ".",
                 X + 26. * so + 8, at + 2, 15, Col(INK), PLAIN, 24);
          at += 34;
        }
        if (any) {
          c.text("Rest the mouse on one to see it in place.", X, at, 13.5, Col(INK2), PLAIN, 18);
          at += 22;
        }
        q = at - Y + 8;
      }
      if (wears(st)) {
        double at = Y + q;
        ruled(c, "When it wears out", X, at, W);
        Stack old = st;
        old.d = 0;
        const Cost rc = renewCost(old);
        Str t = keeps(st) ? "It stays with you when it breaks. A forge makes it new" + (rc.empty() ? Str(".") : " for " + listed(rc) + ".")
                          : Str("It falls apart in the end. Make another.");
        if (!d->tool.empty()) t += " A grindstone or a whetstone keeps it going for longer.";
        q = at - Y + c.para(t, X, at, W, 15.5, Col(INK), PLAIN, 21) + 16;
      }
      std::vector<Str> uses;
      for (const Recipe& r : D.recipes) {
        bool in = r.keep == id;
        for (const auto& a : r.in) in |= a.first == id;
        if (in && !has(uses, "i:" + r.out)) uses.push_back("i:" + r.out);
      }
      for (const auto& [i, z] : D.build.list)
        if (!z.hidden)
          for (const auto& a : z.cost)
            if (a.first == id) {
              uses.push_back("b:" + i);
              break;
            }
      if (!uses.empty()) {
        double at = Y + q;
        ruled(c, "What it is good for", X, at, W);
        double ix = X;
        int n = 0;
        const size_t most = 60;
        for (const Str& u : uses) {
          if ((size_t)n >= most) break;
          if (ix + 46 > X + W) {
            ix = X;
            at += 52;
          }
          if (ware("bg" + S(n++), u, ix, at, 46, 0, 0)) to(u);
          ix += 52;
        }
        q = at - Y + 58;
      }
    }
    return q + 10;
  });
  if (!go.empty()) turnPage(go);
}
