/** What flies: the quiver that never fills, and the weapons that come back to the hand that threw them. */
#include "sim.h"
static bool drained(const Inv& v) {
  for (const Stack& s : v)
    if (s) return false;
  return true;
}
bool Sim::quivered(const Player& p) const { return p.eq[NECK] && ITEM(p.eq[NECK].i).quick > 0; }
/** one place for each kind, and 999 in it. Returns what did not fit */
int stuff(Inv& q, const Str& i, int n) {
  const int big = ITEM(i).stack;
  for (Stack& s : q)
    if (s && s.i == i) {
      const int k = std::min(n, big - s.n);
      s.n += k;
      return n - k;
    }
  for (Stack& s : q)
    if (!s) {
      s.i = i;
      s.n = std::min(n, big);
      return n - s.n;
    }
  return n;
}
/** into the quiver if it is an arrow and there is one, otherwise into the pack. Returns what did not fit */
int Sim::pocket(Player& p, const Stack& s) {
  if (missile(s.i) && quivered(p)) {
    const int n = stuff(p.qv, s.i, s.n);
    if (!n) return 0;
    Stack q = s;
    q.n = n;
    return addItem(p.inv, q.i, q.n, q.d, q.u);
  }
  if (ITEM(s.i).stack > 1) return addItem(p.inv, s.i, s.n, s.d, s.u);
  for (Stack& q : p.inv)
    if (!q) {
      q = s;
      return 0;
    }
  return s.n;
}
/** arrows find their own way in, and out again when the quiver is taken off */
void Sim::fletch(Player& p) {
  bool moved = false;
  if (quivered(p)) {
    for (Stack& s : p.inv)
      if (s && missile(s.i)) {
        const int n = stuff(p.qv, s.i, s.n);
        if (n == s.n) continue;
        if (n) s.n = n;
        else s.clear();
        moved = true;
      }
  } else if (!drained(p.qv))
    for (Stack& s : p.qv)
      if (s) {
        const int n = addItem(p.inv, s.i, s.n);
        if (n == s.n) continue;
        if (n) s.n = n;
        else s.clear();
        moved = true;
      }
  if (moved) dirty.insert(p.id);
}
int Sim::shafts(const Player& p, const Str& i) const { return countItem(p.inv, i) + (quivered(p) ? countItem(p.qv, i) : 0); }
void Sim::loose(Player& p, const Str& i) {
  if (!(quivered(p) && !take(p.qv, i, 1))) take(p.inv, i, 1);
  dirty.insert(p.id);
}
/** which arrow, or which bolt, goes on the string from now on */
void Sim::chooseShot(Player& p, const Str& i) {
  if (!missile(i)) return;
  for (const auto& [k, d] : ::D.items.list)
    if ((d.tool == "bow" || d.tool == "crossbow") && ::has(d.ammo, i)) {
      p.am[d.tool == "bow" ? 0 : 1] = i;
      dirty.insert(p.id);
      return;
    }
}

// ---------------------------------------------------------------- out and home
void Sim::hurl(Player& p, const J& c) {
  const Stack& s = p.inv[p.h];
  const Gear G = gear(s);
  if (!G || !G.def->home || p.away || clock < p.cd - .1) return;
  if (broken(s)) {
    p.cd = clock + .6;
    return toast("It is broken. A forge can make it new", p.id, "warn");
  }
  p.cd = clock + .5;
  p.stam = std::max(0., p.stam - 7 * G.stam);
  const double far = G.def->home * (1 + .35 * std::min(1., fxOf(p, Fx::bow)));
  double a = c["a"].num(), D = far * .8, ty = NAN;
  if (!std::isfinite(a)) return;
  const Mob* q = c["id"] ? mob(c["id"].i()) : nullptr;
  if (q && q->st != "dead" && dist(q->x, q->z, p.x, p.z) < far + 3) {
    const double T = dist(q->x, q->z, p.x, p.z) / 21, u = q->move || q->v > .4 ? std::min(q->v, 9.) : 0, tx = q->x + m::sin(q->r) * u * T,
                 tz = q->z + m::cos(q->r) * u * T, b = m::atan2(tx - p.x, tz - p.z);
    if (std::fabs(wrapPi(b - a)) < .7) a = b;
    D = dist(tx, tz, p.x, p.z) + 1.4;
    ty = st.ground(tx, tz) + q->alt + std::min(2.2, q->d->r + .3);
  } else if (c["x"].isNum()) {
    const double d = dist(c["x"].num(), c["z"].num(), p.x, p.z);
    if (std::isfinite(d)) D = std::max(3., d);
  }
  Hurl h;
  h.id = next++;
  h.by = p.id;
  h.i = s.i;
  h.g = G;
  h.x = p.x + m::sin(a) * .5;
  h.z = p.z + m::cos(a) * .5;
  h.h0 = std::max(p.y, st.ground(p.x, p.z)) + 1.25;
  h.h = h.h0;
  h.a = a;
  h.D = std::min(D, far);
  h.h1 = std::isfinite(ty) ? ty : st.ground(p.x + m::sin(a) * h.D, p.z + m::cos(a) * h.D) + 1;
  h.left = G.def->sweep ? (int)G.def->sweep : 1;
  p.away = h.id;
  hurls.push_back(h);
  fx("hurl", p.x, p.z, J::obj({{"id", h.id}, {"p", p.id}, {"i", h.i}, {"a", r2(a)}, {"d", r2(h.D)}, {"h", r2(h.h0)}, {"h1", r2(h.h1)}}));
  wear(p);
}
static constexpr double OUT = 21, BACK = 25;
void Sim::stepHurls(double dt) {
  for (size_t i = 0; i < hurls.size();) {
    Hurl& h = hurls[i];
    Player* by = player(h.by);
    h.t += dt;
    if (!by || !by->on || by->dead || h.t > 6) {
      if (by) by->away = 0;
      fx("caught", h.x, h.z, J::obj({{"id", h.id}, {"p", h.by}}));
      hurls.erase(hurls.begin() + (long)i);
      continue;
    }
    double nx, nz, nh;
    bool turn = false, wood = false;
    if (!h.home) {
      h.s += OUT * dt;
      const double k = clamp(h.s / std::max(.5, h.D));
      nx = h.x + m::sin(h.a) * OUT * dt;
      nz = h.z + m::cos(h.a) * OUT * dt;
      nh = std::max(lrp(h.h0, h.h1, k), st.ground(nx, nz) + .5);
      if (k >= 1) turn = true;
    } else {
      const double d = dist(by->x, by->z, h.x, h.z), v = std::min(d, BACK * dt);
      nx = h.x + (d > 1e-6 ? (by->x - h.x) / d * v : 0);
      nz = h.z + (d > 1e-6 ? (by->z - h.z) / d * v : 0);
      nh = lrp(h.h, by->y + 1.25, std::min(1., v / std::max(.3, d)));
    }
    std::vector<std::pair<double, int>> met;
    for (auto& [id, m] : mobs)
      if (m->st != "dead" && m->d->mood != "none" && m->alt > -.9 && !court.hidden(*m) && !h.hit.count(id)) {
        double hx, hz;
        const double gp = court.gap(*m, (h.x + nx) / 2, (h.z + nz) / 2, hx, hz);
        if (std::min(gp, segDist(m->x, m->z, h.x, h.z, nx, nz).d - m->d->r) > .55) continue;
        const double base = st.ground(m->x, m->z) + m->alt,
                     top = base + (m->d->mood == "boss" || m->d->r > 1.1 ? m->d->r * 4 + 1.8 : m->d->r * 2.4 + 1.3);
        if (nh < base - .7 || nh > top) continue;
        met.push_back({dist(m->x, m->z, h.x, h.z), id});
      }
    std::sort(met.begin(), met.end());
    for (const auto& [d, id] : met) {
      Mob* m = mob(id);
      if (!m || (!h.home && !h.left)) continue;
      h.hit.insert(id);
      double n = h.g.dmg * (1.06 + std::max(fxOf(*by, Fx::bow), fxOf(*by, Fx::melee)) + charm(*by, &ItemDef::might)) * (.9 + R() * .2) *
                 (h.home ? .6 : 1);
      if (m->k == "troll") n *= h.g.troll;
      else if (uncanny(*m)) n *= 1 + (h.g.troll - 1) * .7;
      if (m->is({"idle", "eat", "walk", "sleep"}) && m->aw < .5) n *= 1.5;
      Gear G = h.g;
      if (h.home) G.knock = 0;
      const double mx = m->x, mz = m->z;
      sting(*by, *m, n, G);
      if (!h.home) {
        h.left--;
        if (h.g.def->storm) spark(*by, h, id, mx, mz, n * h.g.def->storm);
      }
      if (!h.home && !h.left) turn = true;
    }
    if (!h.home && !turn) {
      world->near(nx, nz, 3, [&](const Node& n) {
        if (n.d->block && !st.gone(n.id) && segDist(n.x, n.z, h.x, h.z, nx, nz).d < n.d->r * n.s && (n.d->tree || nh < n.y + 1.5 * n.s))
          turn = wood = true;
      });
      if (!turn && !st.sight(h.x, h.z, nx, nz, nh - 1.1)) turn = wood = true;
    }
    if (turn && !h.home) {
      if (wood) {
        nx = h.x;
        nz = h.z;
        fx("arrowend", h.x, h.z, J::obj({{"a", r2(h.a)}, {"w", 1}, {"f", 0}, {"q", 1}}));
      }
      h.home = true;
      h.hit.clear();
      fx("homeward", nx, nz, J::obj({{"id", h.id}, {"p", h.by}, {"h", r2(nh)}}));
    }
    h.x = nx;
    h.z = nz;
    h.h = nh;
    if (h.home && dist(by->x, by->z, h.x, h.z) < .75) {
      by->away = 0;
      by->cd = std::min(by->cd, clock + .12);
      fx("caught", by->x, by->z, J::obj({{"id", h.id}, {"p", h.by}, {"i", h.i}}));
      hurls.erase(hurls.begin() + (long)i);
      continue;
    }
    i++;
  }
}
/** lightning leaps from what was struck to those who stand close */
void Sim::spark(Player& by, const Hurl& h, int from, double x, double z, double n) {
  (void)h;
  std::vector<std::pair<double, int>> l;
  for (auto& [id, m] : mobs)
    if (id != from && m->st != "dead" && m->d->mood != "none" && m->k != "dog" && m->k != "cat" && m->alt > -.9 && !court.hidden(*m)) {
      const double d = dist(m->x, m->z, x, z);
      if (d < 5.5 + m->d->r) l.push_back({d, id});
    }
  std::sort(l.begin(), l.end());
  J q = J::arr({J::arr({r2(x), r2(z)})});
  int k = 0;
  for (const auto& [d, id] : l) {
    if (k++ >= 3) break;
    Mob* m = mob(id);
    if (!m) continue;
    q.push(J::arr({r2(m->x), r2(m->z)}));
    hurtMob(*m, n, &by, m::atan2(m->x - x, m->z - z), .4);
  }
  fx("spark", x, z, J::obj({{"l", q}}));
}
