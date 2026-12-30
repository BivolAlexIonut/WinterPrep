/** Badstue. Wood heats the stones, water on the stones makes steam, a birch whisk gets the blood up, and whoever goes
 *  straight out into the snow afterwards carries the warmth for a day. */
#include "sim.h"
/** degrees on the upper bench */
double saunaHeat(double stones, double steam) { return 14 + 66 * stones + 40 * steam; }
static bool kept(const Struct& s, WorldState& st) {
  if (!s.d->seat.low) return true;
  const Room* r = st.roomAt(s.x, s.z, s.y);
  return r && r->closed && r->cells.size() <= 12;
}
double Sim::afterglow(const Player& p) const { return p.blissT > t ? p.bliss : 0; }
/** stones warm up while it burns and give it back slowly; steam is gone in half a minute */
void Sim::stepStones(Struct& s, double g) {
  const SteamDef& d = s.d->steam;
  if (s.lit) {
    const double to = clamp(.72 + .3 * s.hot * std::min(1., .4 + s.fuel / 160));
    s.res += (to - s.res) * (1 - std::exp(-g * d.quick / 34));
  } else s.res = std::max(0., s.res - g / (210 * d.hold));
  s.resin *= std::exp(-g / (kept(s, st) ? 13. : 3.));
  if (s.resin < .004) s.resin = 0;
}
/** step in and sit down, step out, a ladle of water, a stroke of the whisk */
void Sim::sauna(Player& p, const J& c) {
  const Str& k = c["do"].str();
  if (k == "out") {
    if (p.bath) riseFrom(p);
    return;
  }
  if (k == "in") {
    Struct* s = st.get(c["id"].i());
    if (!s || !s->d->seat.sauna || !near(p, s->x, s->z, 4) || std::fabs(s->y - p.y) > 2 || st.apart(p.x, p.z, p.y, *s)) return;
    if (court.busy()) return toast("Not with that thing out there", p.id, "warn");
    int n = 0;
    for (Player* q : online())
      if (q != &p && q->bath == s->id) n++;
    if (n >= (int)s->d->seat.at.size()) return toast("There is no room on the bench", p.id, "info");
    if (p.bath != s->id) {
      p.bath = s->id;
      p.glow = 0;
      p.sweat = 0;
      p.beat = 0;
      p.settle = clock + 2; /* the walk to the bench */
    }
    p.hasJob = p.fishing = false;
    if (!s->lit && s->res < .3) toast("The stones are cold. Lay a fire first", p.id, "info");
    return;
  }
  Struct* s = p.bath ? st.get(p.bath) : nullptr;
  if (!s) return;
  if (k == "ladle") {
    double& next = p.warned["ladle"];
    if (next > clock) return;
    next = clock + 1.1;
    if (s->res < .32) {
      fx("steam", s->x, s->z, J::obj({{"id", s->id}, {"n", .15}, {"y", r2(s->y)}}));
      return toast("The water only trickles down. The stones are not hot enough", p.id, "warn");
    }
    const double n = .32 * std::min(1., s->res * 1.15);
    s->resin = std::min(1.25, s->resin + n);
    s->res = std::max(0., s->res - .055);
    fx("steam", s->x, s->z, J::obj({{"id", s->id}, {"n", r2(n)}, {"y", r2(s->y)}}));
    if (!kept(*s, st)) {
      double& w = p.warned["leaky"];
      if (w < clock) {
        w = clock + 40;
        toast("The steam is gone before you feel it. A sauna is a small closed room", p.id, "warn");
      }
    }
    bump("ladles");
    return;
  }
  if (k == "whisk") {
    if (p.beat > clock) return;
    p.beat = clock + 1.0;
    const double q = clamp(c["q"].num()), T = saunaHeat(s->res, s->resin);
    fx("whisk", p.x, p.z, J::obj({{"p", p.id}, {"q", r2(q)}}));
    if (T < 58) return;
    Stack* w = nullptr;
    for (Stack& i : p.inv)
      if (i && i.i == "birchwhisk") w = &i;
    if (q > .4) p.glow = std::min(s->d->steam.most, p.glow + .062 * q * (w ? 2 : 1) * (T > 108 ? .5 : 1));
  }
}
/** what it did to you, and the invitation to do the other half */
void Sim::riseFrom(Player& p) {
  const Struct* s = st.get(p.bath);
  p.bath = 0;
  const int n = ifloor(p.glow + 1e-6);
  if (n < 1) {
    if (p.glow > .3) toast("Too short. The heat only got as far as the skin", p.id, "info");
    p.glow = 0;
    return;
  }
  p.glow = 0;
  p.bliss = std::max(afterglow(p), (double)n);
  p.blissT = std::max(p.blissT, t + (.3 + .22 * n) * (s ? std::max(1., .6 + .4 * s->d->steam.hold) : 1));
  p.heat = std::max(p.heat, 300. + 160 * n);
  p.balm = std::max(p.balm, clock + 90);
  p.rest = std::min(100., p.rest + 5 * n);
  p.kos = std::min(100., p.kos + 9 * n);
  p.stam = maxStam(p);
  p.wet = 0;
  p.ready = clock + 40;
  static const char* const W[4] = {"Warm all the way in", "Your shoulders have come down from your ears",
                                   "Every bone is soft and every thought is slow", "You could walk to the pole in your shirt"};
  toast(Str(W[std::min(3, n - 1)]) + ". Now quickly, into the snow", p.id, "good");
  bump("sauna");
  bump("bliss" + std::to_string(std::min(4, n)));
  xp(p, 8 * n);
  fx("bliss", p.x, p.z, J::obj({{"p", p.id}, {"n", n}}));
}
void Sim::stepBath(Player& p, double dt, double g) {
  if (p.ready > clock && !p.bath && ((p.f & F_DODGE && !st.floorAt(p.x, p.z) && st.snow.deep > .04) || p.swim || p.sunk > 0)) {
    p.ready = 0;
    p.bliss = std::min(5., afterglow(p) + 1);
    p.blissT = std::max(p.blissT, t) + .25;
    p.warm = std::max(p.warm, 70.);
    p.hp = std::min(top(p), p.hp + 20);
    toast("Fire, then ice. You have never been so awake", p.id, "good");
    fx("poofsnow", p.x, p.z);
    fx("bliss", p.x, p.z, J::obj({{"p", p.id}, {"n", (int)p.bliss}}));
    bump("plunged");
    xp(p, 12);
  }
  if (!p.bath) return;
  Struct* s = st.get(p.bath);
  if (!s || (p.settle < clock && dist(p.x, p.z, s->x, s->z) > 2.6) || p.down || p.dead || p.sleep) return riseFrom(p);
  const double T = saunaHeat(s->res, s->resin);
  p.show = lrp(p.show, T, std::min(1., g * .9));
  p.felt = std::max(p.felt, T * .4);
  p.warm = clamp(p.warm + (T > 50 ? 4 : T > 30 ? 1.5 : .2) * dt, 0, 100);
  p.wet = std::max(0., p.wet - 14 * dt * (T > 45));
  p.water = std::max(0., p.water - (T > 70 ? .22 : .05) * dt);
  p.rest = std::min(100., p.rest + .1 * dt);
  if (T >= 74 && T <= 104) p.glow = std::min(s->d->steam.most, p.glow + dt * (.011 + .008 * std::min(1., s->resin * 2)));
  if (T > 112) {
    p.sweat += dt;
    p.glow = std::max(0., p.glow - dt * .03);
    if (p.sweat > 7) {
      p.sweat = 3;
      hurt(p, 2, "the heat", true);
      if (p.dead) return;
      toast("Too hot. Your ears are burning. Let it settle", p.id, "warn");
    }
  } else p.sweat = std::max(0., p.sweat - dt);
  if (p.water < 8) {
    toast("Your head swims. You need water before you can stay", p.id, "warn");
    send(J::obj({{"m", "sauna"}, {"id", 0}}), p.id);
    return riseFrom(p);
  }
  if (tick % 4 == 0)
    send(J::obj({{"m", "sauna"},
                 {"id", s->id},
                 {"h", r3(s->res)},
                 {"s", r3(s->resin)},
                 {"f", r1(s->fuel)},
                 {"lit", s->lit ? 1 : 0},
                 {"g", r3(p.glow)},
                 {"w", countItem(p.inv, "birchwhisk")}}),
         p.id);
}
