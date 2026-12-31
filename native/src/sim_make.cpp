/** Making and changing things: crafting, building, taking down, improving, painting, the forge. */
#include "sim_in.h"
/** the player's pack plus nearby storage */
std::vector<Sim::Store> Sim::stores(const Player& p) {
  std::vector<Store> l{{const_cast<Inv*>(&p.inv), nullptr, nullptr}};
  if (quivered(p)) l.push_back({const_cast<Inv*>(&p.qv), nullptr, nullptr});
  st.structsNear(p.x, p.z, 14, [&](Struct& s) {
    if (s.hasInv && s.t != "crate" && s.t != "backpack") l.push_back({&s.inv, &s, nullptr});
  });
  for (auto& [id, m] : mobs)
    if (m->hasInv && dist(m->x, m->z, p.x, p.z) < 14) l.push_back({&m->inv, nullptr, m.get()});
  return l;
}
bool Sim::has(const Player& p, const Cost& c) {
  const auto l = stores(p);
  for (const auto& [i, n] : c) {
    int a = 0;
    for (const Store& s : l) a += countItem(*s.inv, i);
    if (a < n) return false;
  }
  return true;
}
void Sim::pay(Player& p, const Cost& c) {
  const auto l = stores(p);
  for (const auto& [i, n0] : c) {
    int n = n0;
    for (const Store& s : l) {
      if (!n) break;
      const int b = n;
      n = take(*s.inv, i, n);
      if (n != b) {
        if (s.s) upd(*s.s);
        if (s.m) send(J::obj({{"m", "cont"}, {"id", "e" + std::to_string(s.m->id)}, {"inv", invJson(s.m->inv)}}));
      }
    }
  }
  dirty.insert(p.id);
}
static bool fine(const Struct& s) {
  for (const Str& u : s.up)
    if (D.upg[u].kind == "fine") return true;
  return false;
}
/** the best working station of this kind in reach; `up` asks for an improvement it must have */
Struct* Sim::bench(const Player& p, const Str& at, const Str& up) const {
  Struct* b = nullptr;
  double bs = 0;
  st.structsNear(p.x, p.z, 4.8, [&](Struct& s) {
    if (!serves(s.d->station, at) || (at == "fire" && !s.lit) || std::fabs(s.y - p.y) > 1.6 || (!up.empty() && !::has(s.up, up)) ||
        const_cast<WorldState&>(st).apart(p.x, p.z, p.y, s))
      return;
    const double k = upMul(s, &Upg::speed) + (fine(s) ? .1 : 0);
    if (k > bs) {
      bs = k;
      b = &s;
    }
  });
  return b;
}
bool Sim::station(const Player& p, const Str& at, const Str& up) const {
  if (at.empty() || bench(p, at, up)) return true;
  if (!up.empty()) return false;
  bool ok = false;
  if (at == "fire")
    st.structsNear(p.x, p.z, 7, [&](const Struct& s) {
      if (s.t == "varde" && s.lit) ok = true;
    });
  return ok;
}
static J jobJson(const Player& p, const Recipe& r) {
  return J::obj({{"m", "job"}, {"j", p.hasJob ? J::obj({{"r", r.id}, {"d", r.t / p.job.sp}, {"n", p.job.n}}) : J()}});
}
void Sim::craft(Player& p, const J& c) {
  const Recipe* r = ::D.recipe(c["r"].str());
  if (!r || !canCraft(p, *r, true)) return;
  const Struct* b = r->at.empty() ? nullptr : bench(p, r->at, r->up);
  p.hasJob = true;
  p.job = {r->id, 0, (int)clamp(c["n"].i(), 1, 20), b ? upMul(*b, &Upg::speed) : 1, b && fine(*b) ? 1.22 : 1};
  send(jobJson(p, *r), p.id);
}
bool Sim::canCraft(Player& p, const Recipe& r, bool say) {
  auto no = [&](const Str& x) {
    if (say) toast(x, p.id, "warn");
    return false;
  };
  if (!station(p, r.at))
    return no(r.at == "loom"   ? "You need a loom"
              : r.at == "fire" ? "You need a burning fire"
                               : "You need a " + (r.at == "chop"      ? "chopping block"
                                                  : r.at == "smelt"   ? "smelting pit or a forge"
                                                  : r.at == "wheel"   ? "potter’s wheel"
                                                  : r.at == "pitkiln" ? "pit kiln"
                                                                      : r.at));
  if (!r.up.empty() && !station(p, r.at, r.up)) return no("Needs the improvement: " + ::D.upg[r.up].name);
  if (!r.needTool.empty()) {
    bool ok = false;
    for (const Stack& s : p.inv)
      if (s && ITEM(s.i).tool == r.needTool) ok = true;
    if (!ok) return no("You need an " + r.needTool);
  }
  if (!r.keep.empty() && !has(p, {{r.keep, 1}})) return no("You need a " + lower(ITEM(r.keep).name) + " at hand. It is not used up");
  if (!has(p, r.in)) return no("Missing materials");
  Inv v = p.inv;
  for (const auto& [i, n] : r.in) take(v, i, n);
  if (addItem(v, r.out, r.n)) return no("No room in your pack");
  return true;
}
void Sim::finishCraft(Player& p) {
  const Recipe& r = *::D.recipe(p.job.r);
  if (!canCraft(p, r, true)) {
    p.hasJob = false;
    return send(jobJson(p, r), p.id);
  }
  pay(p, r.in);
  const bool food = r.cat == "Food";
  int n = r.n;
  if (food) n += more(p, Fx::portion);
  const double dur = ITEM(r.out).dur;
  give(p, r.out, n, dur ? m::round(dur * p.job.fine) : -1, true);
  bump("c_" + r.out, n);
  camp.made(r.out, n);
  xp(p, food ? 3 : 2.5);
  fx("craft", p.x, p.z, J::obj({{"i", r.out}}));
  if (r.at == "forge" && r.cat != "Materials" && r.out != "lantern") bump("irontool");
  p.job.n--;
  p.job.t = 0;
  if (p.job.n <= 0 || !canCraft(p, r)) p.hasJob = false;
  send(jobJson(p, r), p.id);
}
void Sim::build(Player& p, const J& c) {
  const Str& b = c["b"].str();
  const BuildDef* dp = ::D.build.get(b);
  if (!dp || dp->hidden || !near(p, c["x"].num(), c["z"].num(), 9)) return;
  const BuildDef& d = *dp;
  const Placed pl =
      st.place(b, c["x"].num(), c["z"].num(), m::round(std::fmod(std::fmod(c["r"].num(), 8) + 8, 8) * 3) / 3, (int)clamp(c["l"].i(), 0, 2));
  if (!pl.ok) return toast(pl.why.empty() ? "Cannot build here" : pl.why, p.id, "warn");
  const double less = d.cat == "Camp" ? 0 : std::min(.6, fxOf(p, Fx::cost));
  const Cost cost = cut(d.cost, less);
  if (!has(p, cost)) return toast("Missing materials", p.id, "warn");
  if (b == "snowcave") {
    bool sh = false;
    for (const Stack& q : p.inv)
      if (q && ITEM(q.i).tool == "shovel") sh = true;
    if (!sh) return toast("Digging a cave takes a shovel", p.id, "warn");
    p.stam = std::max(0., p.stam - 40);
  }
  if (d.kind == Kind::Free && d.box[0] > .1)
    for (Player* q : online())
      if (std::fabs(q->y - pl.y) < 1.5 && dist(q->x, q->z, pl.x, pl.z) < std::min(d.box[0], d.box[1]) * .8 + .1)
        return toast("Someone is standing there", p.id, "warn");
  pay(p, cost);
  bump("b_" + b);
  if (b == "snowcave")
    for (double e : {0., 1.9, 2.8}) st.snow.dig(st, pl.x + m::sin(pl.r) * e, pl.z + m::cos(pl.r) * e, e ? .75 : 1.2, 9, .05);
  else if (!pl.l && d.kind != Kind::Entity)
    st.snow.dig(st, pl.x, pl.z, d.kind == Kind::Free ? std::min(1.6, std::max(d.box[0], d.box[1]) + .35) : 1.1, 9, .02);
  xp(p, 3);
  fx("build", pl.x, pl.z, J::obj({{"b", b}, {"y", r2(pl.y)}}));
  for (int id : pl.rm) ruin(id, 1, &p, true);
  if (d.kind == Kind::Entity) {
    Mob& m = spawn(b, pl.x, pl.z);
    m.r = pl.r;
    m.hasInv = true;
    m.inv.resize(b == "dogsled" ? 40 : 20);
    m.keep = true;
    return;
  }
  Struct s;
  if (less > 0) s.cb = r2(less);
  if (d.inv) {
    s.hasInv = true;
    s.inv.resize(d.inv);
  }
  if (b == "porridge") s.full = true;
  if (b == "beartrap") s.full = true;
  if (b == "snare" || b == "fishtrap") s.at = t;
  const int c1 = c["p"].i(), c2 = c["p2"].i(), np = (int)::D.paints.size();
  if (d.paint && c1 > 0 && c1 < np) s.c = c1;
  if (!d.trim.empty() && c2 > 0 && c2 < np) s.c2 = c2;
  const Bed at{0, 0, pl.y};
  Struct* o = addStruct(b, pl.x, pl.z, pl.r, std::move(s), true, &at, pl.l);
  o->hp = sturdy(p, *o);
  upd(*o);
  if (d.kind == Kind::Edge || d.kind == Kind::Cell) aside();
}
void Sim::aside() {
  for (Player* q : online()) {
    Vec2d v = st.collide(q->x, q->z, .3, false, q->y);
    if (dist(v.x, v.z, q->x, q->z) > .05) {
      if (!st.roomy(v.x, v.z, q->y)) v = st.freeSpot(q->x, q->z, q->y);
      q->x = v.x;
      q->z = v.z;
      send(J::obj({{"m", "warp"}, {"x", v.x}, {"z", v.z}, {"soft", 1}}), q->id);
    }
  }
}
/** a whole room, a storey, a veranda: planned by the same rules the ghost was drawn with, paid for at once */
void Sim::growHouse(Player& p, const J& c) {
  const double x = c["x"].num(), z = c["z"].num();
  if (!std::isfinite(x) || !std::isfinite(z) || !near(p, x, z, 16)) return;
  const GrowSpec s = GrowSpec::from(c["s"]);
  const Growth g = grow(st, s, x, z, p.y);
  if (!g.ok) return toast(g.why, p.id, "warn");
  const double less = std::min(.6, fxOf(p, Fx::cost));
  const Cost price = cut(g.cost, less);
  if (!has(p, price)) return toast("Missing materials", p.id, "warn");
  pay(p, price);
  for (int id : g.rm) {
    if (const Struct* q = st.get(id); q && !q->empty()) continue;
    ruin(id, 1, &p, true);
  }
  int n = 0;
  for (const GrowPiece& q : g.add) {
    const BuildDef& d = BUILD(q.t);
    Struct o;
    if (less > 0) o.cb = r2(less);
    if (d.paint) o.c = q.c;
    if (!d.trim.empty()) o.c2 = q.c2;
    const Bed at{0, 0, q.p.y};
    Struct* a = addStruct(q.t, q.p.x, q.p.z, q.p.r, std::move(o), true, &at, q.p.l);
    a->hp = sturdy(p, *a);
    upd(*a);
    if (!q.p.l) st.snow.dig(st, q.p.x, q.p.z, 1.1, 9, .02);
    bump("b_" + q.t);
    n++;
  }
  aside();
  bump("grown");
  xp(p, 8 + n * .8);
  fx("grown", g.x, g.z, J::obj({{"n", n}, {"y", r2(g.y)}, {"b", s.wall}}));
  for (const GrowPlan& q : GROWS)
    if (s.plan == q.id) toast(fmt("%s: %d pieces in place", q.name, std::max(1, n)), p.id, "good");
}
/** a wall that becomes a window, a floor that becomes parquet, without anything above it coming down */
void Sim::recastPiece(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  const Str to = c["to"].str();
  if (!s || !near(p, s->x, s->z, 9) || s->t == to || !::has(recast(s->t), to)) return;
  const bool fine = starts(to, "floor") || !st.stairs.size() || holds(to);
  if (!fine) return;
  std::vector<int> l{s->id};
  if (c["all"] && starts(s->t, "floor")) l = alike(*s);
  int n = 0;
  for (int id : l) {
    const Struct old = *st.get(id);
    if (old.t == to || !::has(recast(old.t), to)) continue;
    const Cost price = cut(BUILD(to).cost, std::min(.6, fxOf(p, Fx::cost)));
    if (!has(p, price)) {
      toast(n ? fmt("%d done, then the materials ran out", n) : Str("Missing materials"), p.id, "warn");
      break;
    }
    // stairs that end or begin here need an opening
    if (isWall(to) && !isDoor(to)) {
      const Placed q = [&] {
        WorldState t(world.get());
        for (const auto& [i, o] : st.structs)
          if (i != id && std::fabs(o->x - old.x) < 5 && std::fabs(o->z - old.z) < 5 && o->d->kind != Kind::Free && o->d->kind != Kind::Wall)
            t.add(*o);
        return t.place(to, old.x + (old.r ? .06 : 0), old.z + (old.r ? 0 : .06), 0, old.l);
      }();
      if (!q.ok && starts(q.why, "That would block")) {
        toast(q.why, p.id, "warn");
        break;
      }
    }
    pay(p, price);
    refund(old, .8, &p);
    std::vector<int> hung;
    if (to == "wall_door" || to == "wall_arch" || to == "wall_glass")
      for (int o : st.orphans(old))
        if (st.get(o)->d->kind == Kind::Wall && (to != "wall_glass")) hung.push_back(o);
    for (int o : hung) ruin(o, 1, &p, true);
    removeStruct(id);
    Struct q;
    if (BUILD(to).paint) q.c = old.c;
    if (!BUILD(to).trim.empty()) q.c2 = old.c2;
    for (const Str& u : old.up)
      if (::has(::D.upg[u].fits, to)) q.up.push_back(u);
    const Bed at{0, 0, old.y};
    Struct* a = addStruct(to, old.x, old.z, old.r, std::move(q), true, &at, old.l);
    a->hp = sturdy(p, *a);
    upd(*a);
    send(J::obj({{"m", "recast"}, {"was", id}, {"id", a->id}}), p.id);
    if (!n++) fx("build", old.x, old.z, J::obj({{"b", to}, {"y", r2(old.y)}}));
  }
  if (n) {
    aside();
    xp(p, 2 + n);
    bump("recast");
  }
}
void Sim::demolish(Player& p, const J& c) {
  if (c["k"].str() == "mob") {
    Mob* m = mob(c["id"].i());
    if (m && (m->k == "sled" || m->k == "dogsled") && near(p, m->x, m->z, 5)) {
      if (m->k == "dogsled" && !m->own.empty()) return;
      if (anyIn(m->inv)) return toast("Empty it first", p.id, "warn");
      const bool big = m->k == "dogsled";
      for (const Str& u : m->up)
        for (const auto& [i, n] : ::D.upg[u].cost) give(p, i, iceil(n * .5));
      mobs.erase(m->id);
      if (big) {
        give(p, "plank", 5);
        give(p, "leather", 2);
        give(p, "rope", 2);
      } else give(p, "log", 2);
    }
    return;
  }
  Struct* s = st.get(c["id"].i());
  if (!s || !near(p, s->x, s->z, 9)) return;
  if (s->d->hidden || s->ever) return toast("Leave it be", p.id);
  if (!s->empty()) return toast("Empty it first", p.id, "warn");
  for (int o : st.orphans(*s))
    if (st.get(o)->d->kind != Kind::Wall) return toast("Take down what stands on it first", p.id, "warn");
  spill(p, *s);
  const Str bt = s->t;
  const double x = s->x, z = s->z, y = r2(s->y);
  ruin(s->id, s->d->cat == "Camp" ? 1 : std::min(.9, .6 + fxOf(p, Fx::refund)), &p);
  fx("demolish", x, z, J::obj({{"y", y}, {"b", bt}}));
}
void Sim::refund(const Struct& s, double k, Player* p) {
  auto pay = [&](const Cost& cost, double k) {
    for (const auto& [i, n] : cost) {
      const int q = ifloor(n * k + (k < 1 ? .35 : 0));
      if (q <= 0) continue;
      if (p) give(*p, i, q);
      else {
        const double x = s.x + R() - .5, z = s.z + R() - .5;
        dropItem(i, q, x, z, -1, "", {}, &s.y);
      }
    }
  };
  pay(cut(s.d->cost, s.cb), k);
  for (const Str& u : s.up)
    if (const Upg* q = ::D.upg.get(u)) pay(q->cost, k * .6);
}
/** remove a piece, and let whatever it carried come down with it */
void Sim::ruin(int id, double back, Player* p, bool swap) {
  Struct* q = st.get(id);
  if (!q) return;
  const Struct s = *q;
  const std::vector<int> l = swap ? std::vector<int>{} : st.orphans(s);
  if (back) refund(s, back, p);
  for (const Spit& k : s.ck)
    if (k)
      if (const Recipe* q = ::D.recipe(k.r))
        for (const auto& [i, n] : q->in) {
          const double x = s.x + R() - .5, z = s.z + R() - .5;
          dropItem(i, n, x, z, -1, "", {}, &s.y);
        }
  for (const Stack& i : s.inv)
    if (i) {
      const double x = s.x + R() - .5, z = s.z + R() - .5;
      dropItem(i.i, i.n, x, z, i.d, "", i.u, &s.y, i.c);
    }
  removeStruct(id);
  for (int o : l) {
    const Struct* w = st.get(o);
    if (!w) continue;
    if (!p) fx("demolish", w->x, w->z, J::obj({{"y", r2(w->y)}, {"b", w->t}, {"f", 1}}));
    ruin(o, back, p);
  }
}
/** a beast or a troll hits a building; true when it falls */
bool Sim::batter(int sid, double n, Mob& m) {
  Struct* s = st.get(sid);
  if (!s) return false;
  if (s->has("spikes")) hurtMob(m, 26, nullptr, m.r + PI);
  s->hp -= n;
  fx("thud", s->x, s->z);
  if (s->hp <= 0) {
    fx("demolish", s->x, s->z, J::obj({{"y", r2(s->y)}, {"b", s->t}, {"f", 1}}));
    ruin(sid, .4);
    return true;
  }
  upd(*s);
  return false;
}
// ---------------------------------------------------------------- improving, painting, mending
/** the pieces an "everything in this house" order touches */
std::vector<int> Sim::alike(const Struct& s) {
  const Kind k = s.d->kind;
  if (k == Kind::Free || k == Kind::Wall) return {s.id};
  const Room* r = st.roomAt(s.x + .3, s.z + .3, s.y);
  if (!r) r = st.roomAt(s.x - .3, s.z - .3, s.y);
  std::vector<int> l;
  for (const auto& [id, q] : st.structs) {
    if (!(q->t == s.t || (isWall(q->t) && isWall(s.t))) || dist(q->x, q->z, s.x, s.z) >= 26) continue;
    bool in = !r;
    if (r)
      for (int c : r->cells) {
        const Cell u = unck(c);
        if (std::fabs(u.x + .5 - q->x / 2) <= .55 && std::fabs(u.z + .5 - q->z / 2) <= .55) {
          in = true;
          break;
        }
      }
    if (in) l.push_back(id);
  }
  return l;
}
Str Sim::improve(Player& p, Struct& s, const Str& u) {
  const Upg* U = ::D.upg.get(u);
  if (!U || !::has(U->fits, s.t)) return "That does not fit here";
  if (::has(s.up, u)) return "Already done";
  if (!U->need.empty() && !::has(s.up, U->need)) return "Needs " + lower(::D.upg[U->need].name) + " first";
  const Cost price = cut(U->cost, fxOf(p, Fx::upg));
  if (!has(p, price)) return "Missing materials";
  pay(p, price);
  const double was = maxHp(s);
  std::vector<Str> up;
  for (const Str& o : s.up)
    if (::D.upg[o].slot != U->slot || o == U->need) up.push_back(o);
  up.push_back(u);
  s.up = up;
  s.hp = s.hp * maxHp(s) / was;
  if (U->inv && s.hasInv) s.inv.resize(s.inv.size() + (int)U->inv);
  upd(s);
  return "";
}
/** what a sled may be given: more room, better runners, a light, a face */
void Sim::fitOut(Player& p, Mob& m, const Str& u) {
  const Upg* U = ::D.upg.get(u);
  auto no = [&](const Str& x) { toast(x, p.id, "warn"); };
  if (!U || !::has(U->fits, m.k) || !near(p, m.x, m.z, 5)) return;
  if (::has(m.up, u)) return no("Already done");
  if (!U->need.empty() && !::has(m.up, U->need)) return no("Needs " + lower(::D.upg[U->need].name) + " first");
  const Cost price = cut(U->cost, fxOf(p, Fx::upg));
  if (!has(p, price)) return no("Missing materials");
  pay(p, price);
  std::vector<Str> l;
  for (const Str& o : m.up)
    if (::D.upg[o].slot != U->slot) l.push_back(o);
  l.push_back(u);
  m.up = l;
  if (U->inv) {
    m.inv.resize(m.inv.size() + (int)U->inv);
    send(J::obj({{"m", "cont"}, {"id", "e" + std::to_string(m.id)}, {"inv", invJson(m.inv)}}));
  }
  fx("build", m.x, m.z, J::obj({{"b", m.k}, {"y", r2(st.ground(m.x, m.z))}}));
  xp(p, 6);
  bump("upgraded");
  bump("sledup");
  toast(m.d->name + ": " + lower(U->name) + (U->inv ? fmt(", %d places in all", (int)m.inv.size()) : ""), p.id, "good");
}
void Sim::upgrade(Player& p, const J& c) {
  if (c["id"].i() < 0) {
    if (Mob* m = mob(-c["id"].i())) fitOut(p, *m, c["u"].str());
    return;
  }
  Struct* s = st.get(c["id"].i());
  const Str& u = c["u"].str();
  if (!s || !near(p, s->x, s->z, 9) || s->d->hidden) return;
  const Upg* U = ::D.upg.get(u);
  std::vector<int> l;
  if (c["all"]) {
    for (int id : alike(*s)) {
      const Struct& q = *st.get(id);
      if (U && ::has(U->fits, q.t) && !::has(q.up, u)) l.push_back(id);
    }
    std::stable_sort(l.begin(), l.end(), [&](int a, int b) {
      const Struct &A = *st.get(a), &B = *st.get(b);
      return dist(A.x, A.z, p.x, p.z) < dist(B.x, B.z, p.x, p.z);
    });
  } else l.push_back(s->id);
  int n = 0;
  Str why;
  for (int id : l) {
    why = improve(p, *st.get(id), u);
    if (!why.empty()) break;
    n++;
  }
  if (n) {
    fx("build", s->x, s->z, J::obj({{"b", s->t}, {"y", r2(s->y)}}));
    xp(p, 3 + n);
    bump("upgraded", n);
    if (n > 1) toast(fmt("%s: %d pieces", U->name.c_str(), n), p.id, "good");
  }
  if (!why.empty() && (!n || why != "Already done")) toast(n ? fmt("%d done. %s for the rest", n, why.c_str()) : why, p.id, "warn");
}
void Sim::paint(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  const int k = c["col"].i();
  if (!s || !near(p, s->x, s->z, 9) || !s->d->paint || k < 0 || k >= (int)::D.paints.size()) return;
  const bool trim = c["part"].i() == 2;
  for (int id : c["all"] ? alike(*s) : std::vector<int>{s->id}) {
    Struct& q = *st.get(id);
    int& f = trim ? q.c2 : q.c;
    if ((trim ? !q.d->trim.empty() : q.d->paint) && f != k) {
      f = k;
      upd(q);
    }
  }
  bump("painted");
  fx("paint", s->x, s->z, J::obj({{"c", k}, {"y", r2(s->y)}}));
}
void Sim::mend(Player& p, const J& c) {
  Struct* s = st.get(c["id"].i());
  if (!s || !near(p, s->x, s->z, 9)) return;
  std::vector<int> l;
  for (int id : c["all"] ? alike(*s) : std::vector<int>{s->id})
    if (const Struct& q = *st.get(id); q.hp < maxHp(q)) l.push_back(id);
  if (l.empty()) return toast("Nothing to mend", p.id);
  int n = 0;
  const bool free = can(p, Flag::mend);
  for (int id : l) {
    Struct& q = *st.get(id);
    const Cost cost{{q.t == "wall_stone" ? "stone" : "stick", 2}};
    if (!free && !has(p, cost)) {
      toast("Mending takes sticks, or stone for stone", p.id, "warn");
      break;
    }
    if (!free) pay(p, cost);
    q.hp = sturdy(p, q);
    upd(q);
    n++;
  }
  if (n) {
    fx("hammer", s->x, s->z);
    xp(p, n);
  }
}
/** fit an improvement to something you carry or wear */
void Sim::mod(Player& p, const J& c) {
  const Str& u = c["u"].str();
  const Mod* M = ::D.mods.get(u);
  Stack* s = pick(p, c);
  if (!M || !s || !::has(M->on, classOf(s->i)) || ITEM(s->i).stack != 1) return;
  const bool rn = M->slot == "rune";
  auto no = [&](const Str& x) { toast(x, p.id, "warn"); };
  if (!station(p, M->at)) return no("You need a " + M->at);
  if (!M->up.empty() && !station(p, M->at, M->up)) return no("Needs the improvement: " + ::D.upg[M->up].name);
  if (::has(s->u, u)) return no(rn ? "That rune is already set in it" : "Already done");
  if (!M->need.empty() && !::has(s->u, M->need)) return no("Needs " + lower(::D.mods[M->need].name) + " first");
  if (rn && runesIn(*s) >= sockets(*s)) return no("No free socket");
  if (!has(p, M->cost)) return no("Missing materials");
  pay(p, M->cost);
  const double was = gear(*s).dur;
  std::vector<Str> l;
  for (const Str& o : s->u)
    if (rn || ::D.mods[o].slot != M->slot) l.push_back(o);
  l.push_back(u);
  s->u = l;
  const double now = gear(*s).dur;
  if (s->worn() && now != was) s->d = std::max(1., s->d + now - was);
  dirty.insert(p.id);
  bump("modded");
  if (classOf(s->i) == "skis") {
    bump("skimod");
    refit(p);
  }
  if (rn) bump("runeset");
  if (M->slot == "temper") bump("tempered");
  xp(p, M->slot == "temper" ? 14 : 6);
  fx(M->at == "forge" ? "forged" : "craft", p.x, p.z, J::obj({{"i", s->i}, {"p", p.id}, {"u", u}}));
  toast(ITEM(s->i).name + ": " + lower(M->name), p.id, "good");
}
/** take a rune out again, whole */
void Sim::unset(Player& p, const J& c) {
  const Str& u = c["u"].str();
  Stack* s = pick(p, c);
  if (!s || !::has(s->u, u) || ::D.mods[u].slot != "rune") return;
  if (!station(p, "forge")) return toast("You need a forge", p.id, "warn");
  s->u.erase(std::find(s->u.begin(), s->u.end(), u));
  give(p, "rune_" + ::D.mods[u].rune, 1, -1, true);
  dirty.insert(p.id);
  fx("grind", p.x, p.z);
}
/** a grindstone gives worn tools their life back */
void Sim::whet(Player& p, const J& c) {
  Stack* s = pick(p, c);
  if (!s || !s->worn() || s->i == "torch") return;
  const Gear g = gear(*s);
  if (!g.dur) return;
  if (!station(p, "grind")) return toast("You need a grindstone", p.id, "warn");
  if (broken(*s)) return toast("Broken through. Only a forge can make it new", p.id, "warn");
  if (s->d >= g.dur) return toast("Good as new already", p.id);
  const int n = std::max(1, iceil((1 - s->d / g.dur) * 4));
  if (!has(p, {{"stone", n}})) return toast(fmt("Takes %d stones", n), p.id, "warn");
  pay(p, {{"stone", n}});
  s->d = g.dur;
  dirty.insert(p.id);
  fx("grind", p.x, p.z);
}
/** a forge makes worn and broken things new. Runes, temper and grips stay where they are */
void Sim::renew(Player& p, const J& c) {
  if (!station(p, "forge")) return toast("You need a forge", p.id, "warn");
  std::vector<Stack*> l;
  if (c["all"]) {
    for (Stack& s : p.inv) l.push_back(&s);
    for (Stack& s : p.eq) l.push_back(&s);
  } else if (Stack* s = pick(p, c)) l.push_back(s);
  int n = 0;
  bool any = false;
  Str last;
  for (Stack* s : l) {
    if (!wears(*s) || !s->worn()) continue;
    const double top = gear(*s).dur;
    if (s->d >= top) continue;
    any = true;
    const Cost q = renewCost(*s);
    if (!has(p, q)) continue;
    pay(p, q);
    s->d = top;
    n++;
    last = ITEM(s->i).name;
  }
  if (!any) return toast("Good as new already", p.id);
  if (!n) return toast("Missing materials", p.id, "warn");
  dirty.insert(p.id);
  bump("renewed", n);
  xp(p, 2. * n);
  fx("forged", p.x, p.z, J::obj({{"p", p.id}}));
  toast(n == 1 ? last + ": as good as new" : fmt("%d things as good as new", n), p.id, "good");
}
/** more room on the back */
void Sim::bigger(Player& p) {
  if (p.pack >= (int)::D.packs.size()) return toast("No rucksack gets bigger than this", p.id);
  if (!station(p, "workbench")) return toast("You need a workbench", p.id, "warn");
  const PackDef& q = ::D.packs[p.pack];
  if (!has(p, q.cost)) return toast("Missing materials", p.id, "warn");
  pay(p, q.cost);
  p.pack++;
  p.inv.resize(packSlots(p.pack));
  dirty.insert(p.id);
  bump("bag");
  xp(p, 12);
  fx("craft", p.x, p.z, J::obj({{"i", "canvas"}}));
  send(J::obj({{"m", "pl"}, {"p", looks(p)}}));
  toast(fmt("%s: %d more places, %d kg more", q.name.c_str(), q.slots, (int)q.kg), p.id, "good");
}
