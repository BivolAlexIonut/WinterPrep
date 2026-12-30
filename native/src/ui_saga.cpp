#include "ui.h"
using namespace pal;
static Str S(int n) { return std::to_string(n); }
static uint32_t hexOf(const Str& h, uint32_t d) { return h.empty() ? d : (uint32_t)strtoul(h.c_str(), nullptr, 16); }
constexpr uint32_t INK = 0x33241a, INK2 = 0x6d5440, PAGE = 0xeadfc4, PAGE2 = 0xd9c9a4, WAX = 0x9c2b25;
/** a rune drawn stroke by stroke; `part` 0..1 is how much of it is there */
void Ui::glyph(const Str& k, double x, double y, double h, Col c0, double w, double part) {
  auto i = D.strokes.find(k);
  if (i == D.strokes.end()) return;
  double all = 0;
  for (const auto& l : i->second)
    for (size_t q = 0; q + 3 < l.size(); q += 2) all += std::hypot(l[q + 2] - l[q], l[q + 3] - l[q + 1]);
  double left = all * part;
  for (const auto& l : i->second)
    for (size_t q = 0; q + 3 < l.size() && left > 0; q += 2) {
      const double n = std::hypot(l[q + 2] - l[q], l[q + 3] - l[q + 1]), t = std::min(1., left / std::max(1e-6, n));
      left -= n;
      c.line(x + l[q] * h * .92, y + (.5 - l[q + 1]) * h, x + lrp(l[q], l[q + 2], t) * h * .92, y + (.5 - lrp(l[q + 1], l[q + 3], t)) * h,
             w, c0);
    }
}
/** what stands next in the book: the first of the fifteen not yet beaten */
Str Ui::nextBoss() const {
  for (const auto& [k, b] : D.bosses.list)
    if (!b.side && !g.beaten(k)) return k;
  return "";
}

// ---------------------------------------------------------------- the saga book
void Ui::saga() {
  const Struct* stone = riteId ? g.st->get(riteId) : nullptr;
  if (riteId && (!stone || dist(stone->x, stone->z, g.x, g.z) > 7)) {
    riteId = 0;
    stone = nullptr;
  }
  if (!stone)
    g.st->structsNear(g.x, g.z, 5, [&](const Struct& q) {
      if (q.t == "ritestone") {
        stone = &q;
        riteId = q.id;
      }
    });
  const Str next = nextBoss();
  if (sagaSel.empty() || !D.bosses.has(sagaSel)) sagaSel = next.empty() ? D.bosses.list[0].first : next;
  int won = 0, of = 0;
  for (const auto& [k, b] : D.bosses.list)
    if (!b.side) {
      of++;
      won += g.beaten(k);
    }
  const double W = std::min(1120., c.W - 30), HH = std::min(740., c.H - 40);
  if (k.window(
          "saga", W, HH + 2, Kit::Middle, "The Saga Book",
          [&](double x, double y, double w) {
            const double end = x + w;
            static const std::pair<const char*, const char*> T[3] = {
                {"great", "The great ones"}, {"side", "Roaming beasts"}, {"runes", "Runes"}};
            for (const auto& t : T)
              if (k.tab(Str("sg") + t.first, x, y + 6, t.second, sagaTab == t.first)) {
                sagaTab = t.first;
                k.sound("page");
                if (sagaTab != "runes")
                  for (const auto& [i, b] : D.bosses.list)
                    if (b.side == (sagaTab == "side")) {
                      sagaSel = sagaTab == "great" && !next.empty() ? next : i;
                      break;
                    }
              }
            if (w > 560) c.right(fmt("%d of %d", won, of), end, y + 6, 15, Col(gold), BOLD, 33);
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
            c.box(B, Col(PAGE), Col(PAGE2), 6);
            const double lw = sagaTab == "runes" ? w : std::min(330., w * .36);
            if (sagaTab == "runes") {
              runePage(x, y, w, h);
              return h;
            }
            c.box({x + lw, y + 8, 1, h - 16}, Col(INK, .25));
            for (int i = 0; i < 9; i++) c.box({x + lw - 9 + i, y, 1, h}, Col(INK, .02 * i));
            for (int i = 0; i < 12; i++) c.box({x + lw + 1 + i, y, 1, h}, Col(INK, .13 * (1 - i / 12.)));
            std::vector<const BossDef*> l;
            for (const auto& [i, b] : D.bosses.list)
              if (b.side == (sagaTab == "side")) l.push_back(&b);
            int n = 0;
            k.scroll("sagal" + sagaTab, {x + 8, y + 8, lw - 18, h - 16}, [&](double a, double b0, double cw) {
              double q = 0;
              const double born = k.age("sagalist" + sagaTab);
              n = 0;
              for (const BossDef* b : l) {
                n++;
                const bool beat = g.beaten(b->id), met = g.met(b->id), cur = b->id == next, open = beat || met || cur || b->side;
                const Rect r{a, b0 + q, cw, 50};
                const bool sel = sagaSel == b->id, o = k.over(r);
                const double hv = k.ease("sg" + b->id, sel ? 1 : o ? .55 : 0, 16), e = Kit::out((born - n * .022) / .22), al = c.alpha;
                c.alpha = al * e;
                c.push(0, 0, 1, (1 - e) * -26 + hv * 5, 0);
                if (hv > .01) c.box(r, Col(0xfff8e4, .75 * hv), 5, Col(WAX, sel ? .8 : 0), 1.5);
                if (cur && !b->side) c.box({r.x, r.y + 4, 3, r.h - 8}, Col(WAX, .6 + .4 * std::sin(k.now * 4)), 1.5);
                c.disc(r.x + 28, r.y + 25, 21, Col(beat ? 0xc9b88c : 0xb9a67c), Col(INK, .35), 1);
                c.icon("b_" + b->id, r.x + 7, r.y + 4, 42, open ? 1 : .0, beat ? 0 : met || (cur && !b->side) || (b->side && met) ? 0 : 1);
                if (!open) c.sign("lock", r.x + 18, r.y + 15, 20, Col(INK, .5));
                const Str nm = open ? MOB(b->id).name.substr(0, MOB(b->id).name.find(',')) : Str("Not yet spoken of");
                c.text(nm, r.x + 60, r.y + 6, 17, Col(open ? INK : INK2), open ? TITLE : PLAIN, 22);
                c.text(c.fit(open ? b->title : fmt("Day %d", dayOf(b->from + .49)), cw - 100, 13), r.x + 60, r.y + 27, 13, Col(INK2), PLAIN,
                       17);
                if (beat) {
                  c.disc(r.x + cw - 20, r.y + 25, 11, Col(WAX));
                  c.sign("check", r.x + cw - 27, r.y + 18, 14, Col(0xfff0d8));
                }
                c.pop();
                c.alpha = al;
                if (k.click("sgc" + b->id, r) && !sel) {
                  sagaSel = b->id;
                  k.sound("page");
                  k.restart("sagapage");
                }
                q += 54;
              }
              return q;
            });
            const double turn = Kit::out(k.age("sagapage" + sagaSel) / .28), al = c.alpha;
            c.alpha = al * turn;
            c.clip({x + lw + 1, y, w - lw - 1, h});
            c.push(x + lw, y, 1, (1 - turn) * 46, 0);
            if (const BossDef* b = D.bosses.get(sagaSel)) bossPage(*b, stone, x + lw + 26, y + 16, w - lw - 48, h - 30);
            c.pop();
            c.unclip();
            c.alpha = al;
            return h;
          }))
    close();
}
void Ui::bossPage(const BossDef& b, const Struct* stone, double x, double y, double w, double h) {
  const bool beat = g.beaten(b.id), met = g.met(b.id), cur = b.id == nextBoss(), open = beat || met || cur || b.side;
  const MobDef& m = MOB(b.id);
  const double foot = 66, pic = std::min(150., w * .27);
  k.scroll("sagap", {x, y, w + 14, h - foot}, [&](double X, double Y, double W) {
    double q = 0;
    const double tx = X + pic + 20, tw = W - pic - 20;
    c.box({X, Y, pic, pic}, Col(0xc6b385), Col(0xad9763), 6, Col(INK, .5), 1.5);
    if (open) {
      const double br = 1 + .015 * std::sin(k.now * 1.6);
      c.icon("b_" + b.id, X + 5 - pic * (br - 1) / 2, Y + 5 - pic * (br - 1) / 2, (pic - 10) * br, 1, beat || met ? 0 : .85);
    } else c.sign("lock", X + pic / 2 - 24, Y + pic / 2 - 24, 48, Col(INK, .4));
    if (beat) {
      c.push(X + pic - 20, Y + pic - 16, 1);
      c.disc(X + pic - 18, Y + pic - 18, 25, Col(WAX), Col(0x7a1f1a), 2);
      if (!b.rune.empty()) glyph(b.rune, X + pic - 18, Y + pic - 18, 24, Col(0xfff0d8), 2.6);
      else c.sign("check", X + pic - 28, Y + pic - 28, 20, Col(0xfff0d8));
      c.pop();
    }
    const Str nm = open ? m.name.substr(0, m.name.find(',')) : Str("A name nobody says");
    c.text(nm, tx, Y - 2, 31, Col(INK), TITLE, 38);
    q = 36;
    c.text(open ? b.title : Str("The ones before it come first"), tx, Y + q, 16.5, Col(WAX), BOLD, 22);
    q += 26;
    if (open) q += c.para(b.lore, tx, Y + q, tw, 15.5, Col(INK2), PLAIN, 21);
    q = std::max(q, pic) + 14;
    auto head = [&](const Str& t) {
      c.text(t, X, Y + q, 17.5, Col(INK), TITLE, 24);
      c.box({X + c.width(t, 17.5, TITLE) + 10, Y + q + 13, W - c.width(t, 17.5, TITLE) - 10, 1}, Col(INK, .22));
      q += 28;
    };
    if (!open) {
      q +=
          c.para(fmt("Beat what stands before it, and this page will write itself. It will not answer before day %d.", dayOf(b.from + .49)),
                 X, Y + q, W, 16, Col(INK2), PLAIN, 22);
      return q;
    }
    head(b.side ? "To find it, or to lure it" : "To call it");
    q += c.para(b.where + fmt(" From day %d.", dayOf(b.from + .49)), X, Y + q, W, 15.5, Col(INK), PLAIN, 21) + 6;
    double ix = X;
    for (const auto& [i, n] : b.offer) {
      const int have = g.have(i, k.now);
      const Str t = S(std::min(have, 999)) + " / " + S(n);
      const double bw = std::max(122., c.width(ITEM(i).name, 13.5, BOLD) + 62);
      if (ix + bw > X + W && ix > X) {
        ix = X;
        q += 52;
      }
      const Rect r{ix, Y + q, bw, 46};
      const bool ok_ = have >= n;
      c.box(r, Col(ok_ ? 0xdfe6bd : 0xf3ead0), 5, Col(ok_ ? 0x5f8a45 : INK, ok_ ? .9 : .25), 1);
      c.icon(ITEM(i).icon, r.x + 5, r.y + 4, 38);
      c.text(ITEM(i).name, r.x + 48, r.y + 5, 13.5, Col(INK), BOLD, 18);
      c.text(t, r.x + 48, r.y + 23, 13.5, Col(ok_ ? 0x3f6b2c : WAX), BOLD, 18);
      if (k.over(r)) k.tip(ITEM(i).desc);
      ix += bw + 7;
    }
    q += 60;
    head("How it fights");
    if (met || beat)
      for (const Str& t : b.how) {
        glyph("tiwaz", X + 9, Y + q + 11, 14, Col(WAX), 1.8);
        q += c.para(t, X + 26, Y + q, W - 26, 15.5, Col(INK), PLAIN, 21) + 5;
      }
    else
      q += c.para("Nobody has come back to say. This part fills in when you have stood in front of it.", X, Y + q, W, 15.5, Col(INK2),
                  PLAIN, 21) +
           5;
    q += 6;
    if (!b.prep.empty()) {
      head("Go with");
      q += c.para(b.prep, X, Y + q, W, 15.5, Col(INK), PLAIN, 21) + 12;
    }
    head("What it leaves");
    ix = X;
    std::vector<std::pair<Str, bool>> gifts;
    for (const Drop& d : m.drops) gifts.push_back({d.i, true});
    for (const Str& i : b.gives)
      if (starts(i, "rune")) gifts.push_back({i, true});
    for (const Str& i : b.gives)
      if (!starts(i, "rune")) gifts.push_back({i, false});
    bool made = false;
    for (const auto& [i, drop] : gifts) {
      if (!drop && !made) {
        made = true;
        ix = X;
        q += 52;
        c.text("and at the forge you can make", X, Y + q, 14, Col(INK2), BOLD, 20);
        q += 24;
      }
      if (ix + 46 > X + W) {
        ix = X;
        q += 50;
      }
      const Rect r{ix, Y + q, 44, 44};
      const bool see = beat || drop;
      c.box(r, Col(0xf3ead0), 5, Col(k.over(r) ? WAX : INK, k.over(r) ? .9 : .25), 1);
      c.icon(ITEM(i).icon, r.x + 3, r.y + 3, 38, see ? 1 : .55, see ? 0 : 1);
      if (k.over(r)) k.tip(ITEM(i).name + ". " + ITEM(i).desc);
      ix += 49;
    }
    q += 56;
    return q;
  });
  const double fy = y + h - foot + 14;
  if (!open) return;
  if (stone) {
    const Str why = riteWhy(b, *g.world, *g.st, g.t, stone->x, stone->z);
    bool all = true;
    for (const auto& [i, n] : b.offer) all &= g.have(i, k.now) >= n;
    const Str no = !g.foes.empty() ? Str("Something is already awake")
                   : !why.empty()  ? why
                   : !all          ? Str("The offering is not complete")
                                   : Str();
    const Rect r{x, fy, w, 44};
    if (!no.empty()) {
      c.box(r, Col(INK, .1), 6, Col(INK, .3), 1);
      c.center(no, r.x + r.w / 2, r.y, 16, Col(INK2), BOLD, 44);
    } else {
      bool done;
      const bool o = k.over(r);
      const double p = k.hold("rite" + b.id, o, 1.5, done), sh = p * 2.5;
      c.push(r.x + r.w / 2, r.y + 22, 1 + p * .02, std::sin(k.now * 70) * sh, 0);
      c.shadow(r, 6, 10 + 22 * p, Col(0xff5a30, .35 + .5 * p));
      c.box(r, Col(0x6a1c18), Col(0x4a120f), 6, Col(p > 0 ? 0xffc070 : 0xb0483a), 1.5);
      if (p > 0) c.box({r.x, r.y, r.w * p, r.h}, Col(0xff8a40, .9), Col(0xd0401f, .9), 6);
      c.center(p > 0 ? "Hold..." : "Hold to begin the ritual", r.x + r.w / 2, r.y, 18, Col(0xfff0d8), BOLD, 44);
      if (p > 0 && !b.rune.empty())
        for (int s : {-1, 1}) glyph(b.rune, r.x + r.w / 2 + s * (r.w * .36), r.y + 22, 28, Col(0xfff0c0), 3, p);
      c.pop();
      if (p > .1 && std::fmod(k.now, .05) < k.dt) k.sparks(r.x + r.w * p, r.y + 22, 3, Col(0xffb060), 120, 2.5, .5);
      if (done) {
        send(J::obj({{"c", "rite"}, {"id", stone->id}, {"b", b.id}}));
        k.sparks(r.x + r.w / 2, r.y + 22, 60, Col(0xffb060), 380, 4, 1);
        k.wave(r.x + r.w / 2, r.y + 22, 260, Col(0xffb060), .7, 6);
        close();
      }
    }
  } else
    c.para(b.side ? "It walks the valley by itself. An offering stone brings it to you."
           : beat ? "Lay the offering again on an offering stone, if you want more of what it leaves."
                  : "Carry an offering stone to a fitting place, set it up under Build, Camp, and open the book beside it.",
           x, fy + 6, w, 15, Col(INK2), PLAIN, 20);
}
/** the signs that can be set in things, and where each comes from */
void Ui::runePage(double x, double y, double w, double h) {
  k.scroll("sagar", {x + 18, y + 12, w - 32, h - 24}, [&](double X, double Y, double W) {
    double q =
        c.para(
            "Every blade, tool, coat and shield has a socket or two. Cut a sign in a blank stone at the forge, or take one from a great beast, then set it at the forge. It can be taken out again whole.",
            X, Y, W, 15.5, Col(INK2), PLAIN, 21) +
        12;
    const int per = std::max(1, (int)(W / 330));
    const double cw = (W - (per - 1) * 8) / per;
    int n = 0;
    const double born = k.age("sagarunes");
    for (const auto& [id, m] : D.mods.list) {
      if (m.slot != "rune") continue;
      const Str item = "rune_" + m.rune;
      Str from = "Cut it yourself: a blank stone and amber";
      bool known = true;
      for (const auto& [bk, b] : D.bosses.list)
        if (b.rune == m.rune) {
          known = g.beaten(bk);
          from = known ? "From " + MOB(bk).name : Str("Someone in this book carries it");
        }
      const Rect r{X + (n % per) * (cw + 8), Y + q + n / per * 92., cw, 84};
      const double e = Kit::out((born - n * .02) / .25), al = c.alpha, hv = k.ease("rn" + id, k.over(r) ? 1 : 0, 16);
      c.alpha = al * e;
      c.push(r.x + cw / 2, r.y + 42, .9 + .1 * e + .015 * hv);
      c.box(r, Col(0xf3ead0), 6, Col(hv > .1 ? WAX : INK, .25 + .6 * hv), 1);
      c.box({r.x + 8, r.y + 10, 54, 64}, Col(0x3c4048), Col(0x2a2d34), 10);
      const Col gc(hexOf(m.glow, 0xffd070));
      if (known) c.shadow({r.x + 20, r.y + 24, 30, 36}, 14, 14 + 8 * hv, gc.fade(.45));
      glyph(m.rune, r.x + 35, r.y + 42, 38, known ? gc : Col(0x6d7480), 4, Kit::out((born - n * .02) / .8));
      c.text(m.name.substr(0, m.name.find(',')), r.x + 74, r.y + 7, 16.5, Col(INK), TITLE, 21);
      const int have = g.have(item, k.now);
      if (have) c.right("×" + S(have), r.x + cw - 10, r.y + 8, 14.5, Col(0x3f6b2c), BOLD, 20);
      const double dh = c.para(m.desc, r.x + 74, r.y + 28, cw - 84, 13.5, Col(INK), PLAIN, 17);
      if (dh < 36) c.text(c.fit(from, cw - 84, 12.5), r.x + 74, r.y + 63, 12.5, Col(INK2), BOLD, 16);
      if (k.over(r)) k.tip(from);
      c.pop();
      c.alpha = al;
      n++;
    }
    return q + (n + per - 1) / per * 92.;
  });
}

// ---------------------------------------------------------------- the forge
static Str pct(double a, double b) {
  if (a < 1e-6) return Str();
  const int d = (int)m::round((b / std::max(1e-6, a) - 1) * 100);
  return d ? fmt("%+d%%", d) : Str();
}
void Ui::forge() {
  const Struct* F = g.st->get(forgeId);
  if (!F || dist(F->x, F->z, g.x, g.z) > 6) return close();
  auto worn_ = [](const Stack& q) { return wears(q) && q.worn() && q.d < gear(q).dur; };
  auto work = [&](const Stack& q) { return !modsFor(q).empty() || worn_(q); };
  std::vector<std::pair<Str, int>> l;
  int tired = 0;
  for (int i = 0; i < (int)g.inv.size(); i++) {
    tired += worn_(g.inv[i]);
    if (work(g.inv[i])) l.push_back({"i", i});
  }
  for (int i = 0; i < SLOTS; i++) {
    tired += worn_(g.eq[i]);
    if (work(g.eq[i])) l.push_back({"q", i});
  }
  if (!l.empty() && !has(l, gsel)) {
    gsel = l[0];
    for (const auto& q : l)
      if (q.first == "i" && q.second == g.h) gsel = q;
    pickMod.clear();
  }
  const Stack s = l.empty() ? Stack{} : at(gsel.first, gsel.second);
  const J where = gsel.first == "q" ? J::obj({{"e", EQUIP[std::max(0, gsel.second)]}}) : J::obj({{"i", gsel.second}});
  auto to = [&](J q) {
    for (const auto& [a, b] : where.fields()) q.set(a, b);
    send(q);
  };
  Str hov;
  Stack show = s;
  if (view) {
    view->bench.s = s;
    view->bench.look.clear();
  }
  if (k.window("forge", std::min(476., c.W * .46), c.H - 28, Kit::LeftSide, "Forge", nullptr, [&](double x, double y, double w) {
        const double full = c.H - 28 - 66, foot = 88;
        if (!l.empty() && c.dry) return full;
        const double X0 = x, Y0 = y, W0 = w;
        double h = 2, statA = 0;
        // bars and nails first: this is what most people come to a forge for
        auto smelt = [&](double x, double y, double w) {
          double h = 2;
          c.text("Smelt and cast", x, y + h, 15.5, Col(gold), TITLE, 22);
          if (g.job.on) c.right("working", x + w, y + h, 13.5, Col(ember), BOLD, 22);
          h += 27;
          std::vector<Kit::Card> cs;
          std::vector<const Recipe*> rs;
          for (const char* id : {"iron", "steel", "nails", "glass"})
            if (const Recipe* r = D.recipe(id); r && r->at == "forge") {
              const ItemDef& d = ITEM(r->out);
              Kit::Card q;
              q.id = Str("sm") + id;
              q.icon = d.icon;
              q.title = d.name + (r->n > 1 ? " ×" + S(r->n) : "");
              q.price = cost(r->in);
              if (!r->up.empty() && !g.station("forge", r->up)) q.price.push_back({"needs " + lower(D.upg[r->up].name), Col(bad)});
              q.dim = !can(r->in) || (!r->up.empty() && !g.station("forge", r->up));
              q.tip = "Click for one, Shift for five";
              cs.push_back(q);
              rs.push_back(r);
            }
          int u = -1, how = 0;
          h += k.cards(cs, x, y + h, w, 190, 42, u, how) + 12;
          if (u >= 0) {
            k.sound("clank");
            send(J::obj({{"c", "craft"}, {"r", rs[u]->id}, {"n", how == 3 || k.in.shift ? 5 : 1}}));
          }
          return h;
        };
        auto upper = [&](double x, double y, double w) {
          double h = smelt(x, y, w);
          const double sz0 = 50;
          const int per = std::max(1, (int)((w + 5) / (sz0 + 5)));
          for (size_t i = 0; i < l.size(); i++) {
            const Rect r{x + (i % per) * (sz0 + 5), y + h + (i / per) * (sz0 + 5), sz0, sz0};
            const Stack q = at(l[i].first, l[i].second);
            const bool on = l[i] == gsel;
            const double hv = k.ease("fg" + S((int)i), on ? 1 : k.over(r) ? .5 : 0, 16);
            if (on) c.shadow(r, 5, 8, Col(ember, .4));
            c.box(r, Col(on ? 0x2b3f5e : 0x101d33), 5, Col(hv > .1 ? gold : line, .5 + .5 * hv), on ? 2 : 1);
            const double z = (sz0 - 8) * (1 + .12 * hv);
            c.icon(ITEM(q.i).icon, r.x + (sz0 - z) / 2, r.y + (sz0 - z) / 2 - 2 * hv, z);
            int rn = 0;
            for (const Str& u : q.u)
              if (D.mods[u].slot == "rune") c.disc(r.x + 8 + 9 * rn++, r.y + sz0 - 8, 3.4, Col(hexOf(D.mods[u].glow, gold)));
            if (worn_(q)) {
              const double v = clamp(q.d / gear(q).dur);
              if (broken(q)) c.box(r.in(1), Col(0x8a1c14, .4), 4);
              const Rect b{r.x + 5, r.y + sz0 - 6, sz0 - 10, 3};
              c.box(b, Col(0, .6), 1.5);
              c.box({b.x, b.y, b.w * v, 3}, Col(v < .25 ? ember : ok), 1.5);
            }
            if (k.over(r)) k.tip(ITEM(q.i).name + (broken(q) ? ", broken" : ""));
            if (k.click("fgs" + S((int)i), r)) {
              gsel = l[i];
              pickMod.clear();
              k.sound("clank");
            }
          }
          h += (l.size() + per - 1) / per * (sz0 + 5) + 8;
          const auto ms = modsFor(s);
          auto rowMods = [&](const char* sl) {
            std::vector<Str> o;
            for (const Str& u : ms)
              if (D.mods[u].slot == sl) o.push_back(u);
            return o;
          };
          c.text(ITEM(s.i).name, x, y + h, 20, Col(snow), TITLE, 27);
          const double tx = x + c.width(ITEM(s.i).name, 20, TITLE) + 10;
          int lv = 0;
          for (const Str& u : s.u)
            if (D.mods[u].slot == "temper") lv = std::max(lv, u[1] - '0');
          if (lv) c.text("+" + S(lv), tx, y + h, 18, Col(gold), TITLE, 27);
          h += 30;
          statA = y + h;
          h += 46;
          if (worn_(s)) {
            const Gear G = gear(s);
            const Cost rc = renewCost(s);
            const bool may = can(rc), br = broken(s);
            const Rect r{x, y + h, w, tired > 1 ? 92. : 58.};
            const double pu = br ? .5 + .5 * std::sin(k.now * 4) : 0;
            if (br) c.shadow(r, 5, 8, Col(0xff6a50, .25 + .25 * pu));
            c.box(r, Col(br ? 0x3a1714 : 0x16263f), 5, Col(br ? 0xc9543f : line), 1);
            c.text(br ? Str("Broken") : fmt("%d%% left", std::max(1, (int)m::round(clamp(s.d / G.dur) * 100))), x + 12, y + h + 6, 16.5,
                   Col(br ? 0xffb0a0 : snow), BOLD, 21);
            k.meter({x + 105, y + h + 14, 80, 6}, clamp(s.d / G.dur), Col(br ? 0xc23b32 : 0xd98a3a), Col(0xe8b04a));
            k.flow(cost(rc), x + 12, y + h + 31, w - 170, 13.5);
            auto fresh = [&](Rect b) {
              k.sound("temper");
              if (onBlow) onBlow();
              k.sparks(b.x + b.w / 2, b.y + b.h / 2, 34, Col(0xffb050), 280, 3, .8);
              k.wave(b.x + b.w / 2, b.y + b.h / 2, 120, Col(0xffb050), .5, 4);
              if (view) {
                view->bench.heat = 1;
                view->bench.blow = 1;
              }
            };
            const Rect b{x + w - 148, y + h + 11, 136, 36};
            if (k.button("renew", b, "Make it new", {may, !may})) {
              to(J::obj({{"c", "renew"}}));
              fresh(b);
            }
            if (tired > 1) {
              c.text(fmt("%d things are worn", tired), x + 12, y + h + 56, 14, Col(soft), BOLD, 30);
              const Rect a{x + w - 148, y + h + 54, 136, 30};
              if (k.button("renewall", a, "Renew them all", {false, false, 14.5})) {
                send(J::obj({{"c", "renew"}, {"all", 1}}));
                fresh(a);
              }
            }
            h += r.h + 10;
          }
          // numbers are filled in last, when it is known what is being looked at
          auto pickable = [&](const Str& u, Rect r, bool on) {
            if (k.over(r)) { hov = u; }
            if (k.click("fgm" + u, r)) {
              pickMod = on ? "" : u;
              k.sound("clank");
            }
          };
          if (const auto t = rowMods("temper"); !t.empty()) {
            c.text("Temper", x, y + h, 15.5, Col(gold), TITLE, 22);
            h += 34;
            const double step = w / t.size(), R = 17;
            for (size_t i = 0; i < t.size(); i++) {
              const double cx = x + step * (i + .5), cy = y + h + R;
              const bool got = has(s.u, t[i]) || (int)i < lv, nxt = (int)i == lv;
              if (i) {
                const double p = k.ease("tl" + S((int)i) + s.i, got ? 1 : 0, 6);
                c.line(cx - step + R, cy, cx - R, cy, 3, Col(0x2b3d5c));
                if (p > .01) c.line(cx - step + R, cy, cx - step + R + (step - 2 * R) * p, cy, 4, Col(ember));
              }
              const Rect r{cx - R, cy - R, 2 * R, 2 * R};
              const bool sel = pickMod == t[i];
              const double hv = k.ease("th" + t[i], sel || k.over(r) ? 1 : 0, 16);
              if (got || nxt) c.shadow(r, R, got ? 9 : 6 + 5 * std::sin(k.now * 4), Col(got ? ember : gold, got ? .5 : .35));
              c.push(cx, cy, 1 + .12 * hv);
              c.disc(cx, cy, R, Col(got ? 0x7a3315 : 0x16263f),
                     Col(got   ? 0xffb060
                         : sel ? 0xffffff
                         : nxt ? gold
                               : 0x3c5275),
                     got || sel ? 2.5 : 1.5);
              c.center(S((int)i + 1), cx, cy - 11, 16, Col(got ? 0xffe8c0 : nxt ? snow : mute), HEAVY, 22);
              c.pop();
              c.center(D.mods[t[i]].name, cx, cy + R + 3, 12, Col(got ? 0xffd9a0 : mute), BOLD, 15);
              if (nxt) pickable(t[i], r, sel);
              else if (k.over(r)) k.tip(D.mods[t[i]].desc);
            }
            h += 2 * R + 26;
          }
          if (const int n = sockets(s)) {
            c.text("Runes", x, y + h, 15.5, Col(gold), TITLE, 22);
            std::vector<Str> set;
            for (const Str& u : s.u)
              if (D.mods[u].slot == "rune") set.push_back(u);
            c.text(fmt("%d of %d set", (int)set.size(), n), x + 58, y + h, 13.5, Col(mute), PLAIN, 22);
            h += 28;
            for (int i = 0; i < n; i++) {
              const Rect r{x + i * 62., y + h, 54, 54};
              const bool full = i < (int)set.size();
              const Mod* m = full ? &D.mods[set[i]] : nullptr;
              const Col gc(m ? hexOf(m->glow, gold) : 0x3c5275);
              const double born = k.age("sock" + s.i + S(i) + (full ? set[i] : ""));
              const double e = full ? Kit::back(born / .35) : 1;
              if (full) c.shadow(r.in(8), 20, 12 + 3 * std::sin(k.now * 3 + i), gc.fade(.55));
              c.disc(r.x + 27, r.y + 27, 26, Col(0x0c1626), Col(full ? 0xe2b344 : 0x5a6f92), 2.5);
              if (full) {
                glyph(m->rune, r.x + 27, r.y + 27, 30 * e, gc, 3.2, Kit::out(born / .6));
                if (born < .05 && born > 0 && k.dt > 0) {}
                if (k.over(r)) { k.tip(m->name + ". " + m->desc + ". Click to take it out"); }
                if (k.click("unr" + S(i), r)) {
                  to(J::obj({{"c", "unset"}, {"u", set[i]}}));
                  k.sound("runeout");
                  k.sparks(r.x + 27, r.y + 27, 14, gc, 140, 2.5, .5);
                }
              } else c.ring(r.x + 27, r.y + 27, 20, 1.5, 1, Col(0x33496b), Col(0x33496b));
            }
            if (const auto b = rowMods("hole"); !b.empty() && !has(s.u, b[0])) {
              const Rect r{x + n * 62., y + h, 54, 54};
              const bool sel = pickMod == b[0];
              c.ring(r.x + 27, r.y + 27, 24, 2, 1, Col(sel || k.over(r) ? gold : 0x4a6088), Col(0));
              c.center("+", r.x + 27, r.y + 8, 28, Col(sel || k.over(r) ? gold : 0x6f86ae), BOLD, 36);
              if (k.over(r)) k.tip("Bore another socket");
              pickable(b[0], r, sel);
            }
            h += 62;
            std::vector<Str> own;
            for (const Str& u : rowMods("rune"))
              if (!has(s.u, u) && g.have("rune_" + D.mods[u].rune, k.now) > 0) own.push_back(u);
            if (own.empty())
              h += c.para("No loose runes that fit. Blank stones are cut at a workbench, signs here at the forge.", x, y + h, w, 13.5,
                          Col(mute), PLAIN, 18) +
                   6;
            else {
              const int pr = std::max(1, (int)((w + 5) / 47));
              for (size_t i = 0; i < own.size(); i++) {
                const Rect r{x + (i % pr) * 47., y + h + i / pr * 47., 42, 42};
                const Mod& m = D.mods[own[i]];
                const bool sel = pickMod == own[i];
                const double hv = k.ease("ro" + own[i], sel || k.over(r) ? 1 : 0, 16);
                const Col gc(hexOf(m.glow, gold));
                if (hv > .02) c.shadow(r, 8, 10, gc.fade(.5 * hv));
                c.push(r.x + 21, r.y + 21, 1 + .1 * hv);
                c.box(r, Col(0x454b56), Col(0x2c313a), 9, Col(sel ? 0xffffff : 0x5a6474), sel ? 2 : 1);
                glyph(m.rune, r.x + 21, r.y + 21, 25, gc, 2.8);
                c.pop();
                pickable(own[i], r, sel);
              }
              h += (own.size() + pr - 1) / pr * 47. + 6;
            }
          }
          std::vector<Str> parts;
          for (const Str& u : ms)
            if (const Str& q = D.mods[u].slot; q != "temper" && q != "rune" && q != "hole" && D.mods[u].at == "forge") parts.push_back(u);
          if (!parts.empty()) {
            c.text("Parts", x, y + h, 15.5, Col(gold), TITLE, 22);
            h += 27;
            const int pr = w > 380 ? 2 : 1;
            const double cw = (w - (pr - 1) * 6) / pr;
            for (size_t i = 0; i < parts.size(); i++) {
              const Mod& m = D.mods[parts[i]];
              const bool on = has(s.u, parts[i]), sel = pickMod == parts[i];
              const Rect r{x + i % pr * (cw + 6), y + h + i / pr * 46., cw, 41};
              const double hv = k.ease("pt" + parts[i], sel || (k.over(r) && !on) ? 1 : 0, 16);
              if (hv > .02) c.shadow(r, 4, 7, Col(gold, .2 * hv));
              c.box(r, on ? Col(0x1c3324) : Col(dark), 5, Col(on ? 0x3f6b4c : hv > .1 ? gold : line, on ? 1 : .4 + .6 * hv), sel ? 2 : 1);
              c.icon(ITEM(m.cost[0].first).icon, r.x + 5, r.y + 5, 31);
              c.text(m.name, r.x + 42, r.y + 3, 15, Col(snow), BOLD, 19);
              c.text(c.fit(m.desc, cw - 50, 12.5), r.x + 42, r.y + 21, 12.5, Col(mute), PLAIN, 16);
              if (on) c.sign("check", r.x + cw - 22, r.y + 5, 14, Col(ok));
              else pickable(parts[i], r, sel);
            }
            h += (parts.size() + pr - 1) / pr * 46. + 4;
          }
          return h;
        };
        if (l.empty()) {
          const double q = smelt(x, y, w) + 8;
          return q +
                 c.para(
                     "Bring a tool, a weapon, a shield or a coat. What you choose lies on the anvil, and you see every change before you pay for it.",
                     x, y + q, w, 16, Col(soft));
        }
        k.scroll("forgein", {x, y, w + 8, full - foot}, [&](double a, double b, double cw) { return upper(a, b, cw - 4); });
        const auto ms = modsFor(s);
        x = X0;
        y = Y0;
        w = W0;
        h = full - foot;
        if (!pickMod.empty() && (!has(ms, pickMod) || has(s.u, pickMod))) pickMod.clear();
        const Str u = !hov.empty() && !has(s.u, hov) ? hov : pickMod;
        if (!u.empty()) {
          std::vector<Str> v;
          const Mod& m = D.mods[u];
          for (const Str& q : s.u)
            if (m.slot == "rune" || D.mods[q].slot != m.slot) v.push_back(q);
          v.push_back(u);
          show.u = v;
        }
        if (view) {
          view->bench.s = show;
          view->bench.look = u.empty() ? Str() : D.mods[u].slot == "hole" ? Str("sockets") : u;
          view->bench.k = u.empty() ? 0 : 1;
        }
        {
          const Gear a = gear(s), b = gear(show);
          double sx = x;
          auto stat = [&](const char* n, double p, double q, const Str& t) {
            if (!p && !q) return;
            const bool up = q > p + 1e-6, dn = q < p - 1e-6;
            const Str e = pct(p, q);
            const double tw = std::max({c.width(n, 12.5, BOLD), c.width(t, 17, BOLD) + (e.empty() ? 0 : c.width(e, 12.5, BOLD) + 5)}) + 14;
            if (sx + tw > x + w) return;
            c.text(n, sx, statA, 12.5, Col(mute), BOLD, 16);
            const double pop = up || dn ? 1 + .04 * std::sin(k.now * 8) : 1;
            c.push(sx, statA + 28, pop);
            c.text(t, sx, statA + 16, 17, Col(up ? ok : dn ? bad : snow), BOLD, 23);
            if (!e.empty()) c.text(e, sx + c.width(t, 17, BOLD) + 5, statA + 18, 12.5, Col(up ? ok : bad), BOLD, 20);
            c.pop();
            sx += tw;
          };
          auto r0 = [](double v) { return S((int)m::round(v)); };
          if (a.def->tool.size()) stat("Damage", a.dmg, b.dmg, r0(b.dmg));
          if (a.power) stat("Power", a.power, b.power, r0(b.power));
          if (a.def->tool.size() && a.dmg > 9 && a.spd) stat("Strikes / s", 1 / a.spd, 1 / b.spd, num(r1(1 / b.spd)));
          if (a.guard || b.guard) stat("Blocks", a.guard, b.guard, r0(b.guard * 100) + "%");
          if (a.armor || b.armor) stat("Armour", a.armor, b.armor, r0(b.armor * 100) + "%");
          if (a.warm || b.warm) stat("Warmth", a.warm, b.warm, "+" + num(r1(b.warm)) + "°");
          if (a.crit || b.crit) stat("Luck", a.crit, b.crit, r0(b.crit * 100) + "%");
          if (a.dur) stat("Lasts", a.dur, b.dur, r0(b.dur));
        }
        h += 4;
        const Rect r{x, y + h, w, 78};
        c.box(r, Col(0x0d1a2e, .85), 6, Col(u.empty() ? line : gold, u.empty() ? 1 : .6), 1);
        if (u.empty()) {
          c.para("Point at something to see it on the anvil. Click to choose it.", x + 12, y + h + 18, w - 24, 15, Col(soft), PLAIN, 20);
          if (const Gear G = gear(s); G.dur && s.worn() && s.d < G.dur && g.station("grind"))
            if (k.button("whet", {x + w - 160, y + h + 22, 148, 34}, "Sharpen and mend")) to(J::obj({{"c", "whet"}}));
          return h + 84;
        }
        const Mod& m = D.mods[u];
        const bool here = m.at.empty() || g.station(m.at, m.up);
        c.text(m.name, x + 12, y + h + 6, 16.5, Col(snow), BOLD, 21);
        auto cs = cost(m.cost);
        if (!here) cs.push_back({m.up.empty() ? "needs a " + m.at : "needs the " + lower(D.upg[m.up].name), Col(bad)});
        k.flow(cs, x + 12, y + h + 28, w * .52, 13.5);
        const bool may = here && can(m.cost) && (m.slot != "rune" || runesIn(s) < sockets(s));
        const Rect b{x + w - 178, y + h + 14, 166, 50};
        if (pickMod != u) {
          c.center("click to choose", b.x + b.w / 2, b.y, 14, Col(mute), BOLD, 50);
          return h + 84;
        }
        if (!may) {
          c.box(b, Col(0x1a2740), 6, Col(line), 1);
          c.center(m.slot == "rune" && runesIn(s) >= sockets(s) ? "No free socket" : "Not yet", b.x + b.w / 2, b.y, 15, Col(mute), BOLD,
                   50);
          return h + 84;
        }
        bool done;
        const double p = k.hold("forge" + u, k.over(b), 1.15, done);
        const int beat = (int)(p * 3.4);
        if (p > 0 && beat > forgeBeat) {
          if (view) {
            view->bench.heat = std::max(view->bench.heat, .35 + .2 * beat);
            view->bench.blow = 1;
          }
          if (onBlow) onBlow();
          k.sparks(b.x + b.w * p, b.y + 25, 12, Col(0xffc060), 210, 2.6, .5);
        }
        forgeBeat = p > 0 ? beat : 0;
        c.push(b.x + b.w / 2, b.y + 25, 1 + .02 * std::sin(k.now * 5) + .03 * p, std::sin(k.now * 80) * p * 1.6, 0);
        c.shadow(b, 6, 9 + 16 * p, Col(ember, .35 + .45 * p));
        c.box(b, Col(0x8a3a16), Col(0x5e2410), 6, Col(0xffb060), 1.5);
        if (p > 0) c.box({b.x, b.y, b.w * p, b.h}, Col(0xffc060, .95), Col(0xff7a2a, .95), 6);
        c.center(m.slot == "rune" ? "Hold to set" : "Hold to forge", b.x + b.w / 2, b.y, 17, Col(p > .5 ? 0x3a1508 : 0xfff0d8), BOLD, 50);
        c.pop();
        if (done) {
          to(J::obj({{"c", "mod"}, {"u", u}}));
          k.sound(m.slot == "rune" ? "runeset" : "temper");
          const Col gc(m.slot == "rune" ? hexOf(m.glow, gold) : 0xffb050);
          k.sparks(b.x + b.w / 2, b.y + 25, 46, gc, 330, 3.6, .9);
          k.wave(b.x + b.w / 2, b.y + 25, 170, gc, .55, 5);
          if (view) {
            const View::Dot q = view->project(view->bench.at.x, view->bench.at.y + .95, view->bench.at.z);
            k.wave(q.x / c.scale, q.y / c.scale, 240, gc, .8, 7);
            k.sparks(q.x / c.scale, q.y / c.scale, 60, gc, 420, 3.4, 1);
            view->bench.heat = m.slot == "rune" ? .35 : 1;
          }
          pickMod.clear();
          forgeBeat = 0;
        }
        return h + 84;
      }))
    close();
}

// ---------------------------------------------------------------- face to face
void Ui::heardBoss(const J& m) {
  if (m["on"]) {
    if (m["quiet"]) return;
    next = {m["name"].str().substr(0, m["name"].str().find(',')), m["title"].str(), m["k"].str(), "", 0, false, true};
    nextId = m["id"].i();
    return;
  }
  if (nextId == m["id"].i()) nextId = 0;
  if (!m["won"] || m["id"].i() != faced) return;
  intro = {m["name"].str().substr(0, m["name"].str().find(',')),
           m["first"] && !m["side"] ? "is dead. Its page in the saga book is yours" : "is dead",
           m["k"].str(),
           m["rune"].str(),
           0,
           true,
           true};
  k.sound("triumph");
  k.sparks(c.W / 2, c.H * .3, 120, Col(gold), 520, 4, 1.6);
  k.wave(c.W / 2, c.H * .3, 420, Col(gold), 1, 8);
}
void Ui::bosses(double dt) {
  if (nextId && g.facing(nextId)) {
    intro = next;
    nextId = 0;
    k.sound("gong");
    if (open == "saga") close();
  }
  double y = 16;
  for (const auto& [id, f] : g.foes) {
    if (!g.facing(id)) continue;
    faced = id;
    const BossDef* b = D.bosses.get(f.k);
    const double born = k.age("boss" + S(id)), e = Kit::out((born - (f.side ? .2 : 1.2)) / .5),
                 w = std::min(560., c.W - 620 > 340 ? c.W - 620 : 340.) * (f.side ? .72 : 1), x = c.W / 2 - w / 2, al = c.alpha;
    if (e <= 0) continue;
    c.alpha = al * e;
    c.push(c.W / 2, y, .8 + .2 * e, 0, (1 - e) * -30);
    const Str nm = f.name.substr(0, f.name.find(','));
    c.center(nm, c.W / 2, y, f.side ? 19 : 23, Col(0xffe9d0), TITLE, 28, true);
    if (!f.side) {
      const double nw = c.width(nm, 23, TITLE) / 2 + 14;
      if (b && !b->rune.empty())
        for (int s : {-1, 1}) glyph(b->rune, c.W / 2 + s * (nw + 10), y + 15, 19, Col(hexOf(b->glow, gold)), 2.4);
    }
    const Rect r{x, y + 32, w, f.side ? 11. : 15.};
    const double lag = k.ease("bl" + S(id), f.hp, 2.4, 1), now_ = k.ease("bh" + S(id), f.hp, 16, 1), hitT = k.ease("bf" + S(id), 0, 7, 0);
    (void)hitT;
    c.shadow(r, 4, 10, Col(0, .6));
    c.box(r.in(-3), Col(0x120a0c, .85), 5, Col(0x8a6a3a), 1.5);
    if (lag > now_ + .002) c.box({r.x, r.y, r.w * lag, r.h}, Col(0xffe0a0, .85), 3);
    c.box({r.x, r.y, std::max(2., r.w * now_), r.h}, Col(f.phase ? 0xe0452c : 0xc23b32), Col(f.phase > 1 ? 0x8a1a4a : 0x7a1a18), 3);
    c.box({r.x, r.y, r.w * now_, r.h * .4}, Col(0xffffff, .16), 3);
    if (b)
      for (double p : b->phases) c.box({r.x + r.w * p - 1, r.y - 2, 2, r.h + 4}, Col(0x120a0c));
    const Rect q{x + w * .2, r.y + r.h + 6, w * .6, 4};
    c.box(q, Col(0x120a0c, .8), 2);
    const double po = k.ease("bp" + S(id), f.stun ? 1 : f.poise, 10);
    c.box({q.x, q.y, q.w * po, 4}, Col(f.stun ? (std::fmod(k.now, .2) < .1 ? 0xffffff : 0xffe070) : 0xe8c040), 2);
    if (f.stun) c.center("Staggered", c.W / 2, q.y + 6, 14, Col(0xffe070), BOLD, 18, true);
    if (f.arms) c.center(fmt("%d arms", f.arms), c.W / 2, q.y + 6, 14, Col(0xe0b0c0), BOLD, 18, true);
    c.pop();
    c.alpha = al;
    y += f.side ? 62 : 74;
  }
  bossY = y <= 17 && !g.facing() ? 0 : std::max(y, 78.);
  if (intro.on) {
    intro.t += dt;
    const double T = intro.won ? 5 : 3.6, t = intro.t;
    if (t > T) intro.on = false;
    else {
      const double a = std::min(1., t * 2.4) * clamp((T - t) * 1.6), cy = c.H * .27, al = c.alpha, e = Kit::out(t / .9);
      const BossDef* b = D.bosses.get(intro.k);
      const Col gc(intro.won ? 0xffd98a : b ? hexOf(b->glow, 0xffb090) : 0xffb090);
      c.alpha = al * a;
      c.box({0, cy - 90, c.W, 110}, Col(0x05080f, 0), Col(0x05080f, .5), 0);
      c.box({0, cy + 20, c.W, 110}, Col(0x05080f, .5), Col(0x05080f, 0), 0);
      const Str rn = intro.won ? intro.rune : b ? b->rune : Str();
      if (!rn.empty()) {
        glyph(rn, c.W / 2, cy - 34, 76, gc.fade(.25), 13, Kit::out(t / 1.4));
        glyph(rn, c.W / 2, cy - 34, 76, gc, 5, Kit::out(t / 1.4));
      }
      const double fs = std::min(62., c.W / 15.), gap = 26 * (1 - e) + 5;
      double tw = 0;
      std::vector<Str> ls;
      for (size_t i = 0; i < intro.name.size();) {
        const size_t s0 = i;
        nextChar(intro.name, i);
        ls.push_back(intro.name.substr(s0, i - s0));
        tw += c.width(ls.back(), fs, TITLE) + gap;
      }
      double x = c.W / 2 - (tw - gap) / 2;
      for (size_t i = 0; i < ls.size(); i++) {
        const double q = Kit::out((t - i * .03) / .5);
        c.alpha = al * a * q;
        c.text(ls[i], x, cy + 8 + (1 - q) * 18, fs, Col(0xfff4e4), TITLE, fs * 1.2, true);
        x += c.width(ls[i], fs, TITLE) + gap;
      }
      c.alpha = al * a * clamp((t - .5) * 2);
      const double lw = std::min(c.W * .6, 520.) * Kit::out((t - .3) / .8);
      c.box({c.W / 2 - lw / 2, cy + 14 + fs * 1.2, lw, 1.5}, gc);
      c.center(intro.title, c.W / 2, cy + 22 + fs * 1.2, 20, gc, BOLD, 28, true);
      c.alpha = al;
    }
  }
  if (view)
    for (const View::Number& n : view->numbers) {
      const View::Dot q = view->project(n.x, n.y + n.t * 1.1, n.z);
      if (!q.ok) continue;
      const double T = n.big ? 1.3 : .95, a = clamp((T - n.t) * 3), e = Kit::back(n.t / .16), z = (n.big ? 27 : 17) * (.5 + .5 * e),
                   al = c.alpha;
      c.alpha = al * a;
      c.center(S(n.n), q.x / c.scale, q.y / c.scale, z, Col(n.big ? 0xffd24a : 0xfff0e0), HEAVY, z * 1.3, true);
      c.alpha = al;
    }
}
