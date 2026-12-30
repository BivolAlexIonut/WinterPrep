/** Building, changing what is built, and trading. */
#include "ui_in.h"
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
