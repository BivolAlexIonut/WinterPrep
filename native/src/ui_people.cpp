/** Skills, journal, errands, people, clothes and looks. */
#include "ui_in.h"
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
  static const char* const N[WORN] = {"Hat", "Coat", "Mittens", "Boots", "Scarf", "Pack", "Trousers", "Cloak", "Mask"};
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
              if ((i == W_HEAD && !g.eq[HEAD] && H.look.hat.empty()) || (i == W_HANDS && !g.eq[HANDS]) ||
                  (WEARS[i] >= 0 && i >= W_LEGS && !g.eq[WEARS[i]])) {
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
              const int at = WEARS[e];
              const bool worn = at >= 0 && g.eq[at];
              c.text(worn                          ? ITEM(g.eq[at].i).name
                     : at >= 0 && !H.title.empty() ? H.name + "’s own"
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
