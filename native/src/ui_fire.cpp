/** Standing over a fire: which wood goes on it, what hangs above it, and when to turn it. */
#include "ui.h"
using namespace pal;
static Str S(int n) { return std::to_string(n); }
static const char* const FUELS[] = {"stick", "firewood", "log", "plank", "peat", "coal", "blubber", "resin", "tallow", "bark", "burnt"};
static Str span(double h) {
  if (h < 1) return S((int)std::max(1., std::round(h * 60 / 5) * 5)) + " min";
  const int a = (int)h, b = (int)((h - a) * 6) * 10;
  return S(a) + " h" + (b && a < 10 ? " " + S(b) + " min" : "");
}
static const char* mood(double hot) { return hot < .84 ? "gentle" : hot < 1.08 ? "steady" : hot < 1.24 ? "lively" : "fierce"; }
static Col moodC(double hot) { return hot < .84 ? Col(0x9fc4e8) : hot < 1.08 ? Col(gold) : hot < 1.24 ? Col(0xffa050) : Col(0xff6a3a); }
/** the first free place a recipe may take, or -1 */
int Ui::placeFor(const Struct& s, const Recipe& r) const {
  const auto l = places(s);
  for (int i = 0; i < (int)l.size(); i++)
    if (suits(l[i], r.how) && !(i < (int)s.ck.size() && s.ck[i])) return i;
  return -1;
}
/** turn or stir, and take off. From a key, a click on the food itself, or its little sign */
void Ui::tend(int i, bool take) {
  const Struct* s = g.st->get(fireId);
  if (!s || i < 0 || i >= (int)s->ck.size() || !s->ck[i]) return;
  const Recipe* r = D.recipe(s->ck[i].r);
  if (!r) return;
  if (!take && r->how == "oven") take = true;
  send(J::obj({{"c", "cook"}, {"id", fireId}, {"do", take ? "take" : "turn"}, {"i", i}}));
  if (onTend) onTend(take ? "take" : r->how == "pot" ? "stir" : "turn");
}
void Ui::fire() {
  const Struct* F = g.st->get(fireId);
  if (!F || dist(F->x, F->z, g.x, g.z) > 4.2 || F->ever || !view) return close();
  const Struct& s = *F;
  const BuildDef& d = *s.d;
  const double mx = d.fire.max * upMul(s, &Upg::max), rate = std::pow(600 / g.day, .58) * d.fire.burn * upMul(s, &Upg::burn),
               perH = g.day / 24 * rate;
  const auto l = places(s);
  if (k.window("fire", std::min(430., c.W * .42), c.H - 28, Kit::LeftSide, d.name, nullptr, [&](double x, double y, double w) {
        const double full = c.H - 28 - 66;
        if (c.dry) return full;
        const double y0 = y, hot = s.hot;
        const double v = clamp(s.fuel / mx), sh = k.ease("firefuel", v, 5);
        c.text(s.lit        ? "Burns for " + span(s.fuel / perH)
               : s.fuel > 0 ? "Laid, not lit. Enough for " + span(s.fuel / perH)
               : s.emb > 0  ? Str("Embers. Wood wakes them")
                            : Str("Cold"),
               x, y, 16.5, Col(s.lit ? snow : soft), BOLD, 22);
        if (s.lit) c.right(mood(hot), x + w, y, 15.5, moodC(hot), BOLD, 22);
        y += 25;
        k.meter({x, y, w, 9}, sh, Col(ember), moodC(hot), Col(0x0a1322));
        y += 21;
        if (!s.lit && (s.fuel > 0 || s.emb > 0)) {
          if (k.button("light", {x, y, w, 42}, "Light it", {true, false, 17})) {
            send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", fireId}}));
            if (onTend) onTend("light");
          }
          y += 48;
        }
        if (s.lit && s.has("kettle")) {
          if (k.button("kettle", {x, y, w, 34}, "Take hot water from the kettle", {false, false, 15}))
            send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", fireId}, {"kettle", 1}}));
          y += 41;
        }
        k.scroll("firein", {x, y, w + 8, full - (y - y0)}, [&](double x, double y, double w0) {
          const double w = w0 - 4, top = y;
          c.text("What to burn", x, y, 16, Col(gold), TITLE, 23);
          y += 29;
          std::vector<Kit::Card> cs;
          std::vector<Str> ids;
          for (const char* i : FUELS) {
            const int n = g.have(i, k.now);
            if (!n) continue;
            const ItemDef& it = ITEM(i);
            if (!it.fuel) continue;
            Kit::Card q;
            q.id = Str("fu") + i;
            q.icon = it.icon;
            q.title = it.name;
            const double f = fierce(i), add = it.fuel * (1 + g.fx(Fx::fuel));
            q.price = {{"×" + S(n), Col(snow)}, {"+" + span(add / perH), Col(soft)}, {mood(f), moodC(f)}};
            q.dim = s.fuel + it.fuel * .4 > mx;
            q.tip = q.dim ? Str("It cannot take more")
                          : Str("Click for one, Shift for five. ") + (f > 1.24   ? "Burns fierce: food browns fast, and burns fast"
                                                                      : f < .84  ? "Burns gently: slow, forgiving, good for the night"
                                                                      : f > 1.08 ? "Lively and quickly gone"
                                                                                 : "A steady heat");
            cs.push_back(q);
            ids.push_back(i);
          }
          if (cs.empty())
            y +=
                c.para("Nothing here burns. Sticks lie under the trees, and an axe does the rest.", x, y, w, 15, Col(soft), PLAIN, 20) + 10;
          else {
            int u = -1, how = 0;
            y += k.cards(cs, x, y, w, 185, 40, u, how) + 14;
            if (u >= 0) {
              if (cs[u].dim) k.sound("thud");
              else {
                send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", fireId}, {"item", ids[u]}, {"n", how == 3 || k.in.shift ? 5 : 1}}));
                if (onTend) onTend("fuel");
              }
            }
          }
          c.text("What to cook", x, y, 16, Col(gold), TITLE, 23);
          if (!s.lit) c.right("needs a flame", x + w, y, 14, Col(mute), PLAIN, 23);
          y += 29;
          std::vector<const Recipe*> rs;
          for (const Recipe& r : D.recipes)
            if (r.at == "fire" && !r.how.empty() && (r.up.empty() || s.has(r.up.c_str()))) {
              bool some = r.in.empty();
              for (const auto& [i, n] : r.in)
                if (g.have(i, k.now) > 0) some = true;
              if (some) rs.push_back(&r);
            }
          std::stable_sort(rs.begin(), rs.end(), [&](const Recipe* a, const Recipe* b) { return can(a->in) > can(b->in); });
          cs.clear();
          for (const Recipe* r : rs) {
            const ItemDef& it = ITEM(r->out);
            Kit::Card q;
            q.id = "ck" + r->id;
            q.icon = it.icon;
            q.title = it.name + (r->n > 1 ? " ×" + S(r->n) : "");
            q.price = cost(r->in);
            q.price.push_back({r->how == "spit"                                              ? "turn it"
                               : r->how == "pan"                                             ? "flip it"
                               : r->how == "oven"                                            ? "in the oven"
                               : r->look == "water" || r->look == "tea" || r->look == "dark" ? "boil it"
                                                                                             : "stir it",
                               Col(mute)});
            q.dim = !can(r->in) || !s.lit || placeFor(s, *r) < 0;
            q.tip = !s.lit                ? "Light the fire first"
                    : placeFor(s, *r) < 0 ? "No free place over the fire"
                    : r->best.empty()     ? "Done just right, it gives one portion more"
                                          : "Golden on both sides it becomes " + ITEM(r->best).name;
            cs.push_back(q);
          }
          if (cs.empty())
            y += c.para("Hunt, fish or gather something first. Snow for water is always at hand.", x, y, w, 15, Col(soft), PLAIN, 20) + 10;
          else {
            int u = -1, how = 0;
            y += k.cards(cs, x, y, w, 185, 40, u, how) + 8;
            if (u >= 0) {
              const int p = placeFor(s, *rs[u]);
              if (!s.lit || p < 0 || !can(rs[u]->in)) k.sound("thud");
              else {
                send(J::obj({{"c", "cook"}, {"id", fireId}, {"do", "put"}, {"i", p}, {"r", rs[u]->id}}));
                if (onTend) onTend("put");
              }
            }
          }
          if (g.count("pan") || g.count("copperpan"))
            y += c.para("With your pan in hand food browns evenly and forgives a late turn.", x, y, w, 14, Col(mute), PLAIN, 19) + 6;
          return y - top;
        });
        return full;
      }))
    return close();
  // a little sign at everything that cooks: how far each side is, where golden begins and ends
  int hov = -1;
  const double z = c.scale;
  int shown = 0;
  std::vector<Rect> taken;
  for (size_t i = 0; i < l.size() && i < s.ck.size(); i++) {
    const Spit& q = s.ck[i];
    const Recipe* r = q ? D.recipe(q.r) : nullptr;
    if (!r) {
      fireWas[i] = 0;
      continue;
    }
    shown++;
    const V3 at = view->dish(s, (int)i);
    const View::Dot p = view->project(at.x, at.y, at.z);
    if (!p.ok) continue;
    const double px = p.x / z, py = p.y / z;
    const bool pot = r->how == "pot", oven = r->how == "oven", thin = r->look == "water" || r->look == "tea" || r->look == "dark";
    const double ww = 118, hh = pot && !thin ? 62 : oven || pot ? 48 : 62;
    double sx = px - ww / 2, sy = py - 78 - hh;
    sx = clamp(sx, std::min(430., c.W * .42) + 22, c.W - ww - 8);
    if (l[i] == "pot") sy -= 26;
    sy = clamp(sy, 60 + (i % 2) * 6, c.H - 150);
    for (int tries = 0; tries < 8; tries++) {
      bool hit = false;
      for (const Rect& o : taken)
        if (sx < o.x + o.w + 4 && sx + ww + 4 > o.x && sy < o.y + o.h + 4 && sy + hh + 4 > o.y) {
          hit = true;
          const double right = o.x + o.w + 5 - sx, up = sy + hh - o.y + 5;
          if (right < up * 1.4) sx += right;
          else sy -= up;
        }
      if (!hit) break;
    }
    sy = std::max(sy, 8.);
    taken.push_back({sx, sy, ww, hh});
    const Rect b{sx, sy, ww, hh}, food{px - 40, py - 40, 80, 80};
    const bool ov = k.over(b) || (k.over(food) && !k.overUi());
    if (ov) hov = (int)i;
    const int V = verdict(q);
    const int side = q.s ? browned(q.b, q.pan) : browned(q.a, q.pan), face = pot    ? V == 2  ? 2
                                                                                      : V < 0 ? 4
                                                                                              : V
                                                                             : oven ? browned(q.a, true)
                                                                                    : side;
    {
      int& was = fireWas[i];
      if (face != was - 1 && was) {
        if (face == 2) k.sound("ding");
        else if (face == 3) k.sound("tooFar");
      }
      was = face + 1;
    }
    static const char* const W[5] = {"raw", "pale", "golden", "dark", "burnt"};
    static const uint32_t WC[5] = {0xd98a80, 0xd9c09a, 0xffc85a, 0xc07a40, 0x8a7a70};
    const double pulse = V == 2 ? .5 + .5 * std::sin(k.now * 6) : 0;
    if (V == 2) c.shadow(b, 6, 12 + 5 * pulse, Col(gold, .35 + .25 * pulse));
    c.line(px, py - 26, sx + ww / 2, sy + hh, 1.5, Col(0xffffff, .28));
    c.box(b, Col(0x14243d, .94), Col(0x0d182b, .94), 6, Col(V == 2 ? gold : ov ? snow : line, V == 2 ? 1 : .8), ov || V == 2 ? 2 : 1);
    const Str nm = V < 0    ? Str("Burnt")
                   : pot    ? V                   ? Str("Done")
                              : q.b > .8 && !thin ? Str("Stir!")
                              : q.a < .45 && thin ? Str("Melting")
                                                  : Str("Simmering")
                   : V == 2 ? Str("Golden")
                            : Str(W[face]);
    c.text(nm, sx + 9, sy + 4, 14, Col(V < 0 ? 0xff7a6a : V == 2 ? gold : pot && q.b > .8 && !thin ? 0xff9a5a : WC[face]), BOLD, 19);
    c.right(S((int)i + 1), sx + ww - 8, sy + 4, 12.5, Col(mute), HEAVY, 19);
    auto bar = [&](double yy, double val, bool hotSide, double lo, double hi, double most) {
      const double bx = sx + 9, bw = ww - 18;
      c.box({bx, yy, bw, 8}, Col(0x0a1220), 3);
      c.box({bx + bw * lo / most, yy, bw * (hi - lo) / most, 8}, Col(0xe2b344, .55), 2);
      c.box({bx, yy + 2, bw * std::min(1., val / most), 4}, Col(val > hi ? 0xc05030 : hotSide ? 0xffa050 : 0x9fb4cc), 2);
      c.box({bx + bw * std::min(1., val / most) - 1.5, yy - 1, 3, 10}, Col(snow), 1);
      if (hotSide) c.box({bx - 4, yy + 1, 3, 6}, Col(0xff7a2a), 1);
    };
    const double lo = q.pan ? .72 : .8, hi = q.pan ? 1.42 : 1.25;
    if (pot) {
      bar(sy + 26, q.a, true, 1, thin ? 3.2 : 2.6, thin ? 3.4 : 2.6);
      if (!thin) {
        const double bx = sx + 9, bw = ww - 18;
        c.text("sticking", bx, sy + 39, 11.5, Col(mute), PLAIN, 14);
        c.box({bx + 48, sy + 44, bw - 48, 5}, Col(0x0a1220), 2);
        c.box({bx + 48, sy + 44, (bw - 48) * clamp(q.b / 1.35), 5}, Col(q.b > .8 ? 0xff6a3a : 0x7fb0d8), 2);
      }
    } else if (oven) bar(sy + 28, q.a, true, .72, 1.42, 1.9);
    else {
      bar(sy + 27, q.s ? q.b : q.a, true, lo, hi, 1.9);
      bar(sy + 43, q.s ? q.a : q.b, false, lo, hi, 1.9);
    }
    if (k.click("tn" + S((int)i), b) || k.click("tf" + S((int)i), food)) tend((int)i, false);
    if (k.click("tk" + S((int)i), b, 2) || k.click("tg" + S((int)i), food, 2)) tend((int)i, true);
    if (ov) k.tip(oven ? "Click: take it out" : pot ? "Click: stir. Right click: take it off" : "Click: turn it. Right click: take it off");
  }
  view->hearth.hov = hov;
  {
    const double fw = std::min(560., c.W * .54), fx0 = std::min(430., c.W * .42) + (c.W - std::min(430., c.W * .42)) / 2 - fw / 2;
    const Rect b{fx0, c.H - 58, fw, 40};
    c.box(b, Col(0x101d33, .85), 6, Col(line), 1);
    double tx = b.x + 14;
    auto key = [&](const char* q, const char* t) {
      tx += k.key(q, tx, b.y + 10) + 6;
      tx += c.text(t, tx, b.y, 14.5, Col(snow), PLAIN, 40) + 14;
    };
    if (shown) {
      key("Click", "turn, stir");
      key("Right click", "take off");
      key("1 to 6", "the same by number");
    } else key("E", "step back");
    if (shown && tx + 110 < b.x + b.w) key("E", "step back");
  }
}
