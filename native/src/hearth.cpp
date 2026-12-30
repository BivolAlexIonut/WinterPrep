/** Cooking by hand. What hangs over a fire browns on the side that faces it, pots catch when nobody stirs, and the choice
 *  of wood decides how fierce it all is. Host and players run the same few lines, so what one sees is what one gets. */
#include "sim.h"
double fierce(const Str& i) {
  static const std::unordered_map<Str, double> K{{"stick", 1.18},   {"firewood", 1}, {"log", .9},    {"plank", 1.02},
                                                 {"coal", 1.3},     {"peat", .72},   {"resin", 1.5}, {"tallow", 1.25},
                                                 {"blubber", 1.35}, {"bark", 1.4},   {"burnt", .9}};
  const auto k = K.find(i);
  return k == K.end() ? 1 : k->second;
}
/** what can be done at this fire, place by place: food on sticks or pans, one pot, and an oven where one is built */
std::vector<Str> places(const Struct& s) {
  std::vector<Str> l;
  if (!s.d || s.d->station != "fire") return l;
  if (!s.d->dish.empty()) {
    const auto& q = s.d->dish;
    if (auto i = q.find("spit"); i != q.end()) l.assign(i->second.size(), "spit");
    if (q.count("pot")) l.push_back("pot");
    if (s.d->oven || s.has("oven")) l.push_back("oven");
    return l;
  }
  const int n = s.d->as == "hearth"                                                                                   ? 4
                : s.d->as == "campstove" || s.d->as == "brazier" || s.d->as == "bronzebrazier" || s.d->as == "kakkel" ? 2
                                                                                                                      : 3;
  for (int i = 0; i < n; i++) l.push_back("spit");
  l.push_back("pot");
  if (s.has("oven")) l.push_back("oven");
  return l;
}
bool suits(const Str& place, const Str& how) { return !how.empty() && (place == how || (place == "spit" && how == "pan")); }
/** 0 raw, 1 pale, 2 golden, 3 dark, 4 burnt */
int browned(double v, bool pan) {
  return v < .45 ? 0 : v < (pan ? .72 : .8) ? 1 : v <= (pan ? 1.42 : 1.25) ? 2 : v <= (pan ? 1.8 : 1.6) ? 3 : 4;
}
double blaze(const Struct& s) { return s.lit ? clamp(.62 + s.fuel / 420, .62, 1) * s.hot : 0; }
static bool thin(const Recipe& r) { return r.look == "water" || r.look == "tea" || r.look == "dark"; }
void roast(Struct& s, double dt) {
  const double k = blaze(s);
  if (k <= 0) return;
  for (Spit& q : s.ck) {
    if (!q) continue;
    const Recipe* r = D.recipe(q.r);
    if (!r) {
      q = {};
      continue;
    }
    if (r->how == "pot") {
      q.a += k * dt / (10 * r->t);
      if (!thin(*r)) {
        q.b += k * dt / 8.5;
        q.w = std::max(q.w, q.b);
      }
    } else if (r->how == "oven") q.a += k * dt / (10 * r->t);
    else {
      const double e = k * dt / (6 * r->t);
      (q.s ? q.b : q.a) += e;
      (q.s ? q.a : q.b) += e * .13;
    }
  }
}
/** -1 ruined, 0 not done, 1 good, 2 golden */
int verdict(const Spit& q) {
  const Recipe* r = D.recipe(q.r);
  if (!r) return 0;
  if (r->how == "pot") return thin(*r) ? q.a < 1 ? 0 : 2 : q.w > 1.35 ? -1 : q.a < 1 ? 0 : q.w <= .8 ? 2 : 1;
  if (r->how == "oven") {
    const int b = browned(q.a, true);
    return b > 3 ? -1 : b < 2 ? 0 : b == 2 ? 2 : 1;
  }
  const int a = browned(q.a, q.pan), b = browned(q.b, q.pan);
  return std::max(a, b) > 3 ? -1 : std::min(a, b) < 1 ? 0 : a == 2 && b == 2 ? 2 : 1;
}

void Sim::cook(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  if (!s || !near(p, s->x, s->z, 4.2) || std::fabs(s->y - p.y) > 2 || s->ever || st.apart(p.x, p.z, p.y, *s)) return;
  const std::vector<Str> l = places(*s);
  const int i = c["i"].i(-1);
  if (i < 0 || i >= (int)l.size()) return;
  if (s->ck.size() < l.size()) s->ck.resize(l.size());
  Spit& q = s->ck[i];
  const Str& k = c["do"].str();
  auto no = [&](const Str& x) { toast(x, p.id, "warn"); };
  if (k == "put") {
    const Recipe* r = ::D.recipe(c["r"].str());
    if (!r || r->at != "fire" || !suits(l[i], r->how) || q) return;
    if (!s->lit) return no("Light it first");
    if (!r->up.empty() && !s->has(r->up.c_str())) return no("Needs the improvement: " + ::D.upg[r->up].name);
    if (!has(p, r->in)) return no("Missing materials");
    pay(p, r->in);
    q = {};
    q.r = r->id;
    q.by = p.id;
    q.pan = countItem(p.inv, "pan") > 0 || countItem(p.inv, "copperpan") > 0 || r->how == "pan";
    fx("sizzle", s->x, s->z, J::obj({{"y", r2(s->y)}, {"n", i}, {"h", r->how}}));
    return upd(*s);
  }
  if (!q) return;
  const Recipe& r = *::D.recipe(q.r);
  if (k == "turn") {
    if (r.how == "oven") return;
    if (r.how == "pot") {
      q.b = std::max(0., q.b - .75);
      fx("stir", s->x, s->z, J::obj({{"id", s->id}, {"n", i}}));
    } else {
      q.s = !q.s;
      fx("flip", s->x, s->z, J::obj({{"id", s->id}, {"n", i}, {"y", r2(s->y)}}));
    }
    return upd(*s);
  }
  if (k == "take") {
    const int v = verdict(q);
    if (!v && r.how != "spit" && r.how != "pan") return no(r.how == "pot" ? "Not done yet" : "Still raw inside");
    const Spit was = q;
    q = {};
    if (!v) {
      for (const auto& [e, n] : r.in) give(p, e, n);
      return upd(*s);
    }
    if (v < 0) {
      give(p, "burnt", 1);
      toast("Charcoal. Turn it sooner next time", p.id, "warn");
      bump("burnt");
      fx("scorch", s->x, s->z, J::obj({{"y", r2(s->y)}, {"n", i}}));
      return upd(*s);
    }
    int n = r.n;
    Str out = r.out;
    if (v == 2) {
      if (!r.best.empty()) out = r.best;
      else n++;
      bump("golden");
      xp(p, 4);
    }
    n += more(p, Fx::portion);
    give(p, out, n, -1, true);
    bump("c_" + r.out, n);
    camp.made(r.out, n);
    xp(p, 3);
    fx("served", s->x, s->z, J::obj({{"y", r2(s->y)}, {"n", i}, {"v", v}, {"p", p.id}}));
    if (v == 2)
      toast(r.best.empty() ? thin(r) ? Str("Off the fire at the right moment") : Str("Perfectly done. One portion more")
                           : ITEM(out).name + ". Both sides alike",
            p.id, "good");
    return upd(*s);
  }
}
/** what hangs over the fires gets a little further, and those who stand by hear how it goes */
void Sim::stepCook(Struct& s, double g) {
  bool any = false;
  if (!s.ck.empty()) {
    roast(s, g);
    for (size_t i = 0; i < s.ck.size(); i++) {
      Spit& q = s.ck[i];
      if (!q) continue;
      any = true;
      const Recipe& r = *::D.recipe(q.r);
      if (r.how == "pot" && thin(r) && q.a > 3.2) {
        toast("The pot has boiled dry", q.by, "warn");
        fx("scorch", s.x, s.z, J::obj({{"y", r2(s.y)}, {"n", (int)i}}));
        q = {};
        upd(s);
        continue;
      }
      if (verdict(q) < 0 && !q.told) {
        q.told = true;
        fx("scorch", s.x, s.z, J::obj({{"y", r2(s.y)}, {"n", (int)i}}));
        toast("Something is burning on the fire", q.by, "warn");
      }
    }
  }
  if (tick % 15 != s.id % 15) return;
  bool by = any;
  if (!by && s.lit)
    for (Player* p : online())
      if (dist(p->x, p->z, s.x, s.z) < 5) by = true;
  if (by) {
    J l = J::arr();
    if (any)
      for (const Spit& q : s.ck) l.push(q.json());
    send(J::obj({{"m", "fire"}, {"id", s.id}, {"f", r1(s.fuel)}, {"h", r2(s.hot)}, {"ck", l}}));
  }
}
/** a horn blown in winter carries far */
void Sim::horn(Player& p) {
  const ItemDef* h = held(p);
  const double far = h && h->reach ? 2 : 1;
  double& w = p.warned["horn"];
  if (w > clock) return toast(fmt("Get your breath back first. %d seconds", iceil(w - clock)), p.id, "info");
  w = clock + 45;
  fx("warhorn", p.x, p.z, J::obj({{"p", p.id}}));
  for (Player* q : online())
    if (!q->dead && dist(q->x, q->z, p.x, p.z) < 34 * far) {
      q->stam = std::max(q->stam, maxStam(*q));
      if (far > 1) q->rest = std::min(100., q->rest + 6);
      if (q != &p) toast(p.name + " blows the horn. Your blood is up", q->id, "good");
    }
  for (auto& [id, m] : mobs) {
    const double d = dist(m->x, m->z, p.x, p.z);
    if (d > 34 * far || m->st == "dead" || m->st == "sleep" || m->d->mood == "boss" || m->d->legend || m->d->mood == "none") continue;
    if (m->k == "dog" && m->own == p.id) {
      m->st = "follow";
      continue;
    }
    if (m->k == "wolf") wild.shaken(*m, .5 * far);
    else if (m->k != "troll" && m->k != "dog" && m->k != "cat" && d < 26 * far && m->d->dmg < 30) {
      m->st = m->d->brain == "bird" ? "fly" : "flee";
      m->tm = 6;
      m->tgt = p.id;
    }
  }
}
