/** Things on the move: slots, chests, dropping, eating, wearing, trading. */
#include "sim_in.h"
Inv Sim::loot(const Str& table, int slots) {
  Inv v(slots);
  for (const Drop& q : ::D.loot[table])
    if (R() < q.ch) addItem(v, q.i, q.lo + ifloor(R() * (q.hi - q.lo + 1)));
  return v;
}
void Sim::dropItem(const Str& i, int n, double x, double z, double d, const Str& by, const std::vector<Str>& u, const double* y, Dye c) {
  if (n <= 0) return;
  if (n > 1 && ITEM(i).stack < 2) {
    for (int k = 0; k < std::min(n, 12); k++) dropItem(i, 1, x + k * .12, z, d, by, u, y, c);
    return;
  }
  Ground g;
  if (y && *y > st.ground(x, z) + .5) {
    g.y = r2(st.stand(x, z, *y));
    g.high = g.y != 0;
  }
  g.id = next++;
  g.i = i;
  g.n = n;
  g.x = r2(x);
  g.z = r2(z);
  g.d = d;
  g.u = u;
  g.c = c;
  g.by = by;
  g.at = clock;
  send(J::obj({{"m", "it"}, {"g", g.json()}}));
  st.items[g.id] = std::move(g);
}
void Sim::give(Player& p, const Str& i, int n, double d, bool force) {
  int left = n;
  if (missile(i) && quivered(p)) left = stuff(p.qv, i, n);
  if (left) left = !force && weight(p.inv) > cap(p) * 1.5 ? left : addItem(p.inv, i, left, d);
  if (left) {
    const double x = p.x + (R() - .5), z = p.z + (R() - .5);
    dropItem(i, left, x, z, d, p.id, {}, &p.y);
    toast("Your pack is full", p.id, "warn");
  }
  if (left < n) send(J::obj({{"m", "got"}, {"i", i}, {"n", n - left}}), p.id);
  dirty.insert(p.id);
  bump("got_" + i, n);
}
/** the last of its life is gone. Plain things made by hand fall apart; what somebody worked on is only broken */
void Sim::spoil(Player& p, Stack& s) {
  const Str nm = ITEM(s.i).name;
  if (keeps(s)) {
    s.d = 0;
    toast(nm + " is broken. At a forge it can be made new, improvements and all", p.id, "warn");
  } else {
    toast(nm + " broke", p.id, "warn");
    s.clear();
  }
  fx("break", p.x, p.z);
  dirty.insert(p.id);
}
void Sim::wear(Player& p, double n) {
  Stack& s = p.inv[p.h];
  if (!s || !s.worn() || broken(s)) return;
  if (n >= 1 && gear(s).mend) return;
  if (n >= 1 && s.i != "torch" && R() < std::min(.7, fxOf(p, Fx::wear))) return;
  s.d -= n;
  if (s.d <= 0 && wears(s)) return spoil(p, s);
  if (s.d <= 0) {
    const ItemDef& q = ITEM(s.i);
    toast(q.name + (s.i == "torch" ? " burned out" : " broke"), p.id, "warn");
    if (--s.n <= 0) s.clear();
    else {
      s.d = q.dur;
      s.u.clear();
    }
    fx("break", p.x, p.z);
    dirty.insert(p.id);
  } else if (n >= 1) dirty.insert(p.id);
}
// ---------------------------------------------------------------- moving things about
bool Sim::container(Player& p, const Str& id, Store& o) {
  if (id == "i") {
    o = {&p.inv, nullptr, nullptr};
    return true;
  }
  if (id == "v") {
    if (!quivered(p)) return false;
    o = {&p.qv, nullptr, nullptr};
    return true;
  }
  if (id.size() < 2) return false;
  const int n = atoi(id.c_str() + 1);
  if (id[0] == 's') {
    Struct* s = st.get(n);
    if (!s || !s->hasInv || !near(p, s->x, s->z, 5)) return false;
    o = {&s->inv, s, nullptr};
    return true;
  }
  if (id[0] == 'e') {
    Mob* m = mob(n);
    if (!m || !m->hasInv || !near(p, m->x, m->z, 5)) return false;
    o = {&m->inv, nullptr, m};
    return true;
  }
  return false;
}
bool Sim::mayHold(Player& p, const Store& c, const Str& i) {
  if (c.inv == &p.qv && !missile(i)) return false;
  if (!c.s || fits(c.s->t, i)) return true;
  {
    const BuildDef& d = *c.s->d;
    toast(d.name + ": " + (d.acceptName.empty() ? Str("it does not belong there") : lower(d.acceptName) + " only") + ". Not for " +
              lower(ITEM(i).name),
          p.id, "warn");
  }
  return false;
}
void Sim::touched(Player& p, const Store& c) {
  if (c.s) {
    if (c.s->t == "backpack" && c.s->empty()) removeStruct(c.s->id);
    else upd(*c.s);
  } else if (c.m) send(J::obj({{"m", "cont"}, {"id", "e" + std::to_string(c.m->id)}, {"inv", invJson(c.m->inv)}}));
  dirty.insert(p.id);
}
/** drag one slot onto another */
void Sim::moveSlot(Player& p, const J& c) {
  Store A, B;
  if (!container(p, c["a"].str(), A) || !container(p, c["b"].str(), B)) return;
  const int i = c["i"].i(), j = c["j"].i();
  if (i < 0 || j < 0 || i >= (int)A.inv->size() || j >= (int)B.inv->size() || (A.inv == B.inv && i == j)) return;
  Stack &s = (*A.inv)[i], &d = (*B.inv)[j];
  if (!s || !mayHold(p, B, s.i) || (d && d.i != s.i && !mayHold(p, A, d.i))) return;
  const int n = (int)clamp(c["n"] ? c["n"].i() : s.n, 1, s.n), big = ITEM(s.i).stack;
  if (!d) {
    if (n == s.n) {
      d = s;
      s.clear();
    } else {
      d = s;
      d.n = n;
      s.n -= n;
    }
  } else if (d.i == s.i && big > 1) {
    const int k = std::min(n, big - d.n);
    d.n += k;
    s.n -= k;
    if (!s.n) s.clear();
  } else if (n == s.n) std::swap(s, d);
  const bool same = A.inv == B.inv;
  touched(p, A);
  if (!same) touched(p, B);
}
void Sim::quick(Player& p, const J& c) {
  Store A, B;
  if (!container(p, c["a"].str(), A) || !container(p, c["b"].str(), B)) return;
  Stack* s = slotAt(*A.inv, c["i"]);
  if (!s || !mayHold(p, B, s->i)) return;
  const int left = B.inv == &p.inv ? pocket(p, *s) : B.inv == &p.qv ? stuff(p.qv, s->i, s->n) : stow(*B.inv, *s);
  if (left) s->n = left;
  else s->clear();
  touched(p, A);
  touched(p, B);
}
void Sim::stash(Player& p, const J& c) {
  Store B;
  if (!container(p, c["b"].str(), B)) return;
  for (int i = HOT; i < (int)p.inv.size(); i++) {
    Stack& s = p.inv[i];
    if (!s || (c["same"] && !countItem(*B.inv, s.i)) || (B.s && !fits(B.s->t, s.i))) continue;
    const int l = stow(*B.inv, s);
    if (l) s.n = l;
    else s.clear();
  }
  touched(p, B);
}
void Sim::lootAll(Player& p, const J& c) {
  Store A;
  if (!container(p, c["a"].str(), A) || A.inv == &p.inv) return;
  for (Stack& s : *A.inv)
    if (s) {
      const int l = pocket(p, s);
      if (l) s.n = l;
      else s.clear();
    }
  touched(p, A);
}
void Sim::dropCmd(Player& p, const J& c) {
  Stack* s = slotAt(c["a"].str() == "v" && quivered(p) ? p.qv : p.inv, c["i"]);
  if (!s) return;
  const int n = (int)clamp(c["n"] ? c["n"].i() : s->n, 1, s->n);
  dropItem(s->i, n, p.x + m::sin(p.r) * 1.3, p.z + m::cos(p.r) * 1.3, s->d, p.id, s->u, &p.y, s->c);
  s->n -= n;
  if (!s->n) s->clear();
  dirty.insert(p.id);
  fx("drop", p.x, p.z);
}
/** eat, drink, wear */
void Sim::item(Player& p, const J& c) {
  Stack* s = slotAt(p.inv, c["i"]);
  if (!s) return;
  const ItemDef& d = ITEM(s->i);
  const Str id = s->i;
  auto one = [&] {
    if (!--s->n) s->clear();
    dirty.insert(p.id);
  };
  if (d.wear >= 0) {
    std::swap(*s, p.eq[d.wear]);
    refit(p);
    dirty.insert(p.id);
    send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
    return fx("cloth", p.x, p.z);
  }
  if (d.sips) {
    const bool fire = station(p, "fire");
    if (!s->worn()) s->d = d.sips;
    if (fire && s->d < d.sips) {
      s->d = d.sips;
      dirty.insert(p.id);
      fx("sip", p.x, p.z);
      return toast(d.name + " filled", p.id, "good");
    }
    if (s->d < 1) return toast("Empty. Fill it by a burning fire", p.id, "warn");
    s->d = s->d < 1.5 ? 0 : s->d - 1;
    dirty.insert(p.id);
    p.water = std::min(100., p.water + d.water);
    p.heat = std::max(p.heat, d.heat);
    p.warm = std::min(100., p.warm + 7);
    p.rest = std::min(100., p.rest + d.rest);
    bump("drank");
    return fx("sip", p.x, p.z);
  }
  if (id == "whetstone") {
    Stack* w = nullptr;
    double bk = .999;
    for (Stack& q : p.inv)
      if (q && q.worn() && !broken(q) && ITEM(q.i).stack == 1 && !ITEM(q.i).tool.empty() && !::one(q.i, {"torch", "lantern", "heartlamp"}))
        if (const double u = gear(q).dur; u && q.d / u < bk) {
          bk = q.d / u;
          w = &q;
        }
    if (!w) return toast("Nothing you carry needs it", p.id);
    const double u = gear(*w).dur;
    w->d = std::min(u, w->d + u * .34);
    toast(ITEM(w->i).name + ": sharper", p.id, "good");
    one();
    return fx("grind", p.x, p.z);
  }
  if (d.grease) {
    p.grease = clock + 240;
    one();
    fx("cloth", p.x, p.z);
    return toast("You are greased like a loaf tin. Into the water with you", p.id, "good");
  }
  if (d.balm) {
    p.balm = clock + 260;
    one();
    fx("cloth", p.x, p.z);
    return toast("You smell of resin and moss. Noses will pass you by for a while", p.id, "good");
  }
  if (!d.food && !d.water && !d.hp && !d.rest && !d.heat) return;
  if (d.food && !d.water && !d.hp && !d.rest && p.food > 97) return toast("You are full", p.id);
  double cup = 0, bowl = 0;
  bool pure = false;
  for (const Stack& q : p.inv)
    if (q) {
      const ItemDef& v = ITEM(q.i);
      cup = std::max(cup, v.cup);
      bowl = std::max(bowl, v.bowl);
      pure |= v.pure;
    }
  const bool meal = d.food >= 12 || (d.heat && d.food);
  p.food = std::min(100., p.food + d.food * (1 + fxOf(p, Fx::food) + (meal ? bowl : 0)));
  p.water = std::min(100., p.water + d.water);
  p.hp = std::min(top(p), p.hp + d.hp);
  p.rest = std::min(100., p.rest + d.rest);
  p.heat = std::max(p.heat, d.heat * (1 + (d.water && d.heat ? std::max(cup, d.food ? bowl : 0) : 0)));
  p.kos = std::min(100., p.kos + d.cozy + (d.water && d.heat ? cup * 8 : 0));
  if (d.heat) p.warm = std::min(100., p.warm + 6);
  if (d.heat && d.food && can(p, Flag::feast))
    for (Player* q : online())
      if (!q->dead && dist(q->x, q->z, p.x, p.z) < 8) {
        q->warm = std::min(100., q->warm + 10);
        q->heat = std::max(q->heat, 60.);
        if (q == &p) q->hp = std::min(top(*q), q->hp + 8);
      }
  if (d.risk && !pure && !can(p, Flag::stomach) && R() < d.risk) {
    hurt(p, 9, "raw food", true);
    p.water = std::max(0., p.water - 14);
    toast("Your stomach turns. Cook it next time", p.id, "warn");
    if (p.dead) return;
  }
  one();
  if (id == "hotstone") {
    fx("cloth", p.x, p.z);
    return toast("Warm against your ribs", p.id, "good");
  }
  bump("ate_" + id);
  if (d.water && d.heat) bump("drank");
  fx(d.water && !d.food ? "sip" : "eat", p.x, p.z, J::obj({{"p", p.id}}));
}
void Sim::trade(Player& p, const J& c) {
  const auto& T = c["set"] ? ::D.wares : ::D.trades;
  const int i = c["i"].i(-1);
  if (i < 0 || i >= (int)T.size()) return;
  const Trade& q = T[i];
  bool ok = false;
  const bool far = (bool)c["set"];
  for (auto& [id, m] : mobs)
    if (m->k == (far ? "pedlar" : "sami") && near(p, m->x, m->z, 6)) ok = true;
  if (!ok) return;
  const int ask = iceil(q.ng * (1 + fxOf(p, Fx::trade)) - .01);
  if (countItem(p.inv, q.give) < ask) return toast("You do not have enough", p.id, "warn");
  take(p.inv, q.give, ask);
  if (q.get == "dog") {
    dirty.insert(p.id);
    Mob& m = spawn("dog", p.x + 1.5, p.z + 1);
    m.own = p.id;
    m.n = hashId(p.id);
    m.st = "follow";
    m.keep = true;
    m.fed = t;
    fx("bark", m.x, m.z);
    toast("A husky of your own. E to pet it, F to tell it to stay", p.id, "good");
  } else give(p, q.get, q.nt);
  bump("trades");
  fx("trade", p.x, p.z);
}
void Sim::pickup(Player& p, int gid) {
  Ground& g = st.items[gid];
  if (weight(p.inv) > cap(p) * 1.5) return toast("You cannot carry more. Build a sled", p.id, "warn");
  const int left = pocket(p, g.stack());
  if (left == g.n) return toast("Your pack is full", p.id, "warn");
  send(J::obj({{"m", "got"}, {"i", g.i}, {"n", g.n - left}}), p.id);
  bump("got_" + g.i, g.n - left);
  dirty.insert(p.id);
  if (left) {
    g.n = left;
    send(J::obj({{"m", "it"}, {"g", g.json()}}));
  } else {
    st.items.erase(gid);
    send(J::obj({{"m", "ix"}, {"id", gid}, {"p", p.id}}));
  }
}
