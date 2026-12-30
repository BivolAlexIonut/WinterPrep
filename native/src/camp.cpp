#include "sim.h"
#include <queue>
static bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
static Str S(int n) { return std::to_string(n); }
static const char* const BEASTS[3] = {"ghostwolf", "kingmoose", "iceking"};
static const double FROM[3] = {3.35, 6.3, 9.25};
static const char* const TROPHY[3] = {"trophy_ghost", "trophy_king", "trophy_ice"};
static const char* const SIGNS[3][3] = {
    {"A wolf’s print, as wide as your hand. No others beside it. It came out of nowhere and goes on into the trees.",
     "Here it lay down and waited. There is no warmth in the hollow, and the snow has not melted.",
     "White hair on a branch, higher than your shoulder. It is close now."},
    {"Bark torn from a pine three metres up. Something very old is hungry.",
     "A trail like a sled’s. Two trees leaned on until they gave up.", "The snow is trampled flat in a ring. A king holds court near by."},
    {"A paw print you could sleep in. It came in over the ice.", "Seal bones, cracked like twigs, and one claw mark in the rock.",
     "The wind smells of the sea and of something else. It knows you are here."}};
static Str compassWord(double dx, double dz) {
  static const char* const N[8] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
  return N[(int)m::round(wrapPi(m::atan2(dx, -dz)) / (PI / 4) + 8) % 8];
}
static Str some(const Cost& c) {
  Str t;
  for (size_t i = 0; i < c.size(); i++)
    t += (i ? i + 1 == c.size() ? " and " : ", " : "") + S(c[i].second) + " × " + lower(ITEM(c[i].first).name);
  return t;
}

// ---------------------------------------------------------------- beginnings
void Saga::settle() {
  const World& w = *s.world;
  mates.resize(D.crew.size());
  for (size_t k = 0; k < D.crew.size(); k++) {
    Mate& a = mates[k];
    if (a.state || a.mob) continue;
    const Poi& p = w.poi(D.crew[k].at.c_str());
    Vec2d o{p.x + 3, p.z + 3};
    bool ok = false;
    for (double r = p.shelter ? 1.2 : 3.2; r < 14 && !ok; r += .8)
      for (int i = 0; i < 16 && !ok; i++) {
        const double q = i * .3927 + k, x = p.x + m::sin(q) * r, z = p.z + m::cos(q) * r;
        if (w.isWater(x, z) || w.slope(x, z) > .7) continue;
        const Vec2d c = s.st.collide(x, z, .4);
        if (dist(c.x, c.z, x, z) < .02) {
          o = {x, z};
          ok = true;
        }
      }
    Mob& m = s.spawn("crew", o.x, o.z);
    m.n = (double)k;
    m.keep = true;
    m.r = m::atan2(o.x - p.x, o.z - p.z);
    m.an = "sitlow";
    a.mob = m.id;
    a.hx = o.x;
    a.hz = o.z;
    bool flag = false;
    for (int i = 0; i < 12 && !flag; i++) {
      const double q = i * .52, x = o.x + m::sin(q) * 1.7, z = o.z + m::cos(q) * 1.7;
      const Vec2d c = s.st.collide(x, z, .2);
      if (dist(c.x, c.z, x, z) < .02 && !w.isWater(x, z)) {
        Struct f;
        f.name = D.crew[k].name;
        f.ever = true;
        f.c = 1;
        s.addStruct("trailflag", x, z, q, f, true);
        flag = true;
      }
    }
  }
}
int Saga::homed() const {
  int n = 0;
  for (const Mate& a : mates) n += a.state == 2;
  return n;
}
bool Saga::open() const { return s.stat("ailu") || s.stat("b_board") || homed(); }

// ---------------------------------------------------------------- errands
void Saga::post(bool quiet) {
  if (!open() || D.errands.empty()) return;
  bool any = false;
  for (int tries = 0; tries < 40 && tasks.size() < 3; tries++) {
    const int d = ifloor(s.R() * D.errands.size());
    const ErrandDef& e = D.errands[d];
    bool no = false;
    for (const Task& t : tasks)
      if (t.def == d || (D.errands[t.def].kind == e.kind && tasks.size() > 1 && s.R() < .7)) no = true;
    if (e.kind == "go" && s.flags["went_" + e.i]) no = true;
    if (e.i == "polarbear" && s.t < 6) no = true;
    if (e.i == "ship" && s.t < 5) no = true;
    if (e.i == "steel" && !s.stat("got_iron")) no = true;
    if (no) continue;
    std::vector<Str> who{"Áilu"};
    for (size_t k = 0; k < mates.size(); k++)
      if (mates[k].state == 2) who.push_back(D.crew[k].name);
    Task t;
    t.id = nid++;
    t.def = d;
    t.from = who[ifloor(s.R() * who.size())];
    t.until = s.t + 3 + s.R();
    tasks.push_back(t);
    any = true;
  }
  if (any) {
    dirty = true;
    if (!quiet) s.toast("New errands on the board", "", "info");
  }
}
void Saga::done(size_t i, Player& p) {
  const Task t = tasks[i];
  const ErrandDef& e = D.errands[t.def];
  tasks.erase(tasks.begin() + i);
  for (const auto& [k, n] : e.give) s.give(p, k, n);
  for (Player* q : s.online()) {
    s.xp(*q, e.xp);
    q->kos = std::min(100., q->kos + 6);
  }
  s.bump("errands");
  s.toast("Errand done for " + t.from + ": " + some(e.give), "", "good");
  s.fx("gift", p.x, p.z);
  dirty = true;
}
void Saga::killed(Mob& m, Player* p) {
  for (int k = 0; k < 3; k++)
    if (legends[k].mob == m.id) {
      legends[k] = {5, m.x, m.z, 0, 0};
      s.bump("legend");
      s.toast(m.d->name + " is dead. They will not believe you, so hang it on the wall", "", "rune");
      dirty = true;
      for (Player* q : s.online())
        if (!p || q != p) s.xp(*q, 60);
    }
  const Players on = s.online();
  if (on.empty()) return;
  for (size_t i = 0; i < tasks.size(); i++)
    if (const ErrandDef& e = D.errands[tasks[i].def]; e.kind == "hunt" && e.i == m.k) {
      dirty = true;
      if (++tasks[i].have >= e.n) {
        done(i, p ? *p : *on[0]);
        return;
      }
    }
}
void Saga::made(const Str& it, int n) {
  const Players on = s.online();
  if (on.empty()) return;
  for (size_t i = 0; i < tasks.size(); i++)
    if (const ErrandDef& e = D.errands[tasks[i].def]; e.kind == "make" && e.i == it) {
      dirty = true;
      tasks[i].have += n;
      if (tasks[i].have >= e.n) {
        done(i, *on[0]);
        return;
      }
    }
}
bool Saga::handy(const Player& p) const {
  bool ok = false;
  s.st.structsNear(p.x, p.z, 5, [&](const Struct& q) {
    if (q.t == "board") ok = true;
  });
  for (const auto& [id, m] : s.mobs)
    if (in(m->k, {"sami", "crew"}) && dist(m->x, m->z, p.x, p.z) < 5) ok = true;
  return ok;
}
void Saga::errand(Player& p, const J& c) {
  for (size_t i = 0; i < tasks.size(); i++)
    if (tasks[i].id == c["id"].i()) {
      const ErrandDef& e = D.errands[tasks[i].def];
      if (c["o"].str() == "drop") {
        tasks.erase(tasks.begin() + i);
        dirty = true;
        return tell();
      }
      if (e.kind != "bring") return;
      if (!handy(p)) return s.toast("Hand it in at the camp board, or to Áilu or one of the crew", p.id, "info");
      if (!s.owns(p, {{e.i, e.n}})) return s.toast("You need " + some({{e.i, e.n}}), p.id, "warn");
      s.spend(p, {{e.i, e.n}});
      done(i, p);
      return tell();
    }
}

// ---------------------------------------------------------------- happenings
bool Saga::spotFor(const Str& k, const Players& on, double& ox, double& oz) {
  const World& w = *s.world;
  for (int i = 0; i < 500; i++) {
    const Player& p = *on[ifloor(s.R() * on.size())];
    const double a = s.R() * 6.283, d = (k == "pedlar" ? 60 : 75) + s.R() * (120 + i * .2), x = p.x + m::sin(a) * d,
                 z = p.z + m::cos(a) * d;
    if (std::fabs(x) > 340 || std::fabs(z) > 340) continue;
    const double y = w.height(x, z), sl = w.slope(x, z), sea = w.sea(x, z);
    if (y < .3 || sl > .5) continue;
    if (in(k, {"drift", "whale"}) ? !(sea > 1.5 && sea < 13 && y < 3.4)
        : k == "star"             ? y < 2 || w.forest(x, z) > .5
        : k == "pedlar"           ? y > 14 || w.forest(x, z) > .5
                                  : false)
      continue;
    bool no = s.st.floorAt(x, z);
    for (const Poi& q : w.pois)
      if (dist(q.x, q.z, x, z) < std::max(q.flat, 8.) + 4) no = true;
    for (Player* q : on)
      if (dist(q->x, q->z, x, z) < 50) no = true;
    if (no) continue;
    const Vec2d c = s.st.collide(x, z, k == "whale" ? 2.2 : 1.2);
    if (dist(c.x, c.z, x, z) > .05) continue;
    ox = x;
    oz = z;
    return true;
  }
  return false;
}
void Saga::happen(const Players& on) {
  std::vector<Str> kinds{"drift", "drift", "pedlar", "whale"};
  if (isNight(s.t) && s.w.cloud < .6) kinds = {"star", "star", "star", "drift"};
  for (const Event& e : events) kinds.erase(std::remove(kinds.begin(), kinds.end(), e.k), kinds.end());
  if (kinds.empty()) return;
  Event e;
  e.k = kinds[ifloor(s.R() * kinds.size())];
  if (!wish.empty()) e.k = std::exchange(wish, {});
  if (!spotFor(e.k, on, e.x, e.z)) {
    nextEvent = s.t + .08;
    return;
  }
  const double q = s.R() * 6.283, r = 6 + s.R() * 16;
  e.mx = r2(e.x + m::sin(q) * r);
  e.mz = r2(e.z + m::cos(q) * r);
  e.id = nid++;
  e.until = s.t + (e.k == "pedlar" ? .7 : 1.25);
  const Player& p = *on[0];
  const Str way = compassWord(e.x - p.x, e.z - p.z);
  Struct b;
  const double turn = s.R() * 6;
  if (e.k == "drift") {
    b.hasInv = true;
    b.inv = s.loot("drift", 16);
    e.sid = s.addStruct("lifeboat", e.x, e.z, turn, b)->id;
    s.toast("A boat has come ashore to the " + way + ". The ice will have it back tomorrow", "", "info");
  } else if (e.k == "star") {
    b.n = 4 + ifloor(s.R() * 3);
    e.sid = s.addStruct("fallenstar", e.x, e.z, turn, b)->id;
    s.toast("A star fell, to the " + way + ". It is still glowing", "", "rune");
    s.fx("streak", e.x, e.z);
  } else if (e.k == "whale") {
    b.n = 14;
    e.sid = s.addStruct("whale", e.x, e.z, turn, b)->id;
    s.toast("Gulls, hundreds, to the " + way + ". A whale lies on the shore, and you are not the only one who can smell it", "", "info");
  } else {
    Mob& m = s.spawn("pedlar", e.x, e.z);
    m.keep = true;
    e.mob = m.id;
    b.fuel = 1e6;
    b.lit = b.ever = true;
    b.die = e.until;
    e.sid = s.addStruct("campfire", e.x + 1.8, e.z + .8, 0, b)->id;
    s.toast("Smoke to the " + way + ". Jon the pedlar has made camp for the day", "", "info");
  }
  events.push_back(e);
  nextEvent = s.t + .85 + s.R() * .75;
  dirty = true;
}
void Saga::end(size_t i) {
  const Event e = events[i];
  events.erase(events.begin() + i);
  if (e.sid && s.st.get(e.sid)) s.takeAway(e.sid);
  if (e.mob) s.mobs.erase(e.mob);
  dirty = true;
}
/** the next sign of an old beast, somewhere between two distances */
void Saga::trackAt(int k, double x, double z, double a0, double a1) {
  const World& w = *s.world;
  Legend& L = legends[k];
  for (int i = 0; i < 400; i++) {
    const double a = s.R() * 6.283, d = a0 + s.R() * (a1 - a0 + i * .1), u = x + m::sin(a) * d, v = z + m::cos(a) * d;
    if (std::fabs(u) > 335 || std::fabs(v) > 335 || w.height(u, v) < .5 || w.slope(u, v) > .55 || s.st.floorAt(u, v)) continue;
    const Vec2d c = s.st.collide(u, v, .8);
    if (dist(c.x, c.z, u, v) > .05) continue;
    bool no = false;
    for (const Poi& q : w.pois)
      if (dist(q.x, q.z, u, v) < q.flat + 3) no = true;
    if (no) continue;
    L.x = r2(u);
    L.z = r2(v);
    if (L.stage < 4) {
      Struct t;
      t.n = k;
      L.sid = s.addStruct("tracks", u, v, s.R() * 6, t)->id;
    } else {
      L.sid = 0;
      Mob& m = s.spawn(BEASTS[k], u, v);
      m.keep = true;
      L.mob = m.id;
    }
    dirty = true;
    return;
  }
}

// ---------------------------------------------------------------- when someone touches one of these
bool Saga::use(Player& p, Struct& q) {
  const Stack& h = p.inv[p.h];
  const Str tool = h ? ITEM(h.i).tool : "";
  if (q.t == "board") {
    s.send(J::obj({{"m", "board"}}), p.id);
    if (tasks.empty()) post(true);
    return true;
  }
  if (q.t == "radio") {
    s.fx("radio", q.x, q.z);
    for (size_t k = 0; k < mates.size(); k++)
      if (!mates[k].state && !mates[k].known) {
        mates[k].known = dirty = true;
        s.toast("“...anyone... " + s.world->poi(D.crew[k].at.c_str()).name + "... please...” Marked on your map", p.id, "rune");
        return true;
      }
    for (Event& e : events) {
      e.mx = e.x;
      e.mz = e.z;
      dirty = true;
    }
    if (!events.empty()) {
      s.toast("A voice reads out a position. The mark on your map is exact now", p.id, "info");
      return true;
    }
    const double st = stormIn(s.seed, s.t);
    s.toast(st > 0 ? fmt("Weather for the coast: storm in %d hours", (int)std::max(1., m::round(st)))
                   : Str("Music, far away. Somebody is dancing somewhere"),
            p.id, "info");
    p.kos = std::min(100., p.kos + 4);
    return true;
  }
  if (q.t == "tracks") {
    const int k = std::max(0, std::min(2, q.n));
    Legend& L = legends[k];
    if (L.sid != q.id) {
      s.takeAway(q.id);
      return true;
    }
    const double x = q.x, z = q.z;
    s.toast(SIGNS[k][std::max(0, std::min(2, L.stage - 1))], p.id, "rune");
    s.xp(p, 12);
    s.bump("tracks");
    s.takeAway(q.id);
    L.stage++;
    trackAt(k, x, z, L.stage < 4 ? 75 : 60, L.stage < 4 ? 120 : 95);
    if (L.x || L.z)
      s.toast((L.stage < 4 ? "The trail goes " : "Its lair lies ") + compassWord(L.x - x, L.z - z) +
                  fmt(", about %d m", (int)m::round(dist(L.x, L.z, x, z) / 10) * 10),
              p.id, "info");
    return true;
  }
  if (q.t == "fallenstar") {
    if (tool != "pick") {
      s.toast("It is fused to the rock. Bring a pick", p.id, "warn");
      return true;
    }
    s.fx("mine", q.x, q.z, J::obj({{"k", "star"}, {"a", m::atan2(q.x - p.x, q.z - p.z)}}));
    s.wear(p, 4);
    s.give(p, "stariron", 1);
    s.bump("star");
    s.xp(p, 10);
    if (--q.n <= 0) {
      for (size_t i = 0; i < events.size(); i++)
        if (events[i].sid == q.id) {
          end(i);
          break;
        }
    } else s.upd(q);
    return true;
  }
  if (q.t == "whale") {
    if (tool != "knife") {
      s.toast("You need a knife in hand for this", p.id, "warn");
      return true;
    }
    s.wear(p, 2);
    s.fx("blood", q.x, q.z);
    s.give(p, "blubber", 1 + (s.R() < .5));
    if (s.R() < .55) s.give(p, "meat", 2);
    if (s.R() < .35) s.give(p, "bone", 1);
    s.bump("whale");
    s.xp(p, 4);
    q.n--;
    if (q.n == 10 || q.n == 4) {
      const char* k = q.n == 10 ? "wolverine" : s.t > 6 ? "polarbear" : "bear";
      for (int i = 0; i < (q.n == 10 ? 2 : 1); i++) {
        const double a = s.R() * 6.283;
        double x = q.x + m::sin(a) * 26, z = q.z + m::cos(a) * 26;
        if (s.world->isWater(x, z)) {
          x = q.x - m::sin(a) * 26;
          z = q.z - m::cos(a) * 26;
        }
        Mob& m = s.spawn(k, x, z);
        m.st = "chase";
        m.tm = 16;
        m.tgt = p.id;
      }
      s.toast(q.n == 10 ? "Something else is hungry" : "The gulls lift all at once. Look behind you", p.id, "warn");
    }
    if (q.n <= 0) {
      for (size_t i = 0; i < events.size(); i++)
        if (events[i].sid == q.id) {
          end(i);
          break;
        }
    } else s.upd(q);
    return true;
  }
  if (q.t == "beartrap") {
    if (q.full) s.toast("It is set. Mind your own feet", p.id, "info");
    else {
      q.full = true;
      s.fx("snap", q.x, q.z);
      s.upd(q);
    }
    return true;
  }
  return false;
}
void Saga::traps() {
  for (auto& [id, q] : s.st.structs) {
    if (q->t != "beartrap" || !q->full) continue;
    for (auto& [i, m] : s.mobs)
      if (m->st != "dead" && m->st != "fly" && std::fabs(m->alt) < .5 && m->d->mood != "none" &&
          dist(m->x, m->z, q->x, q->z) < .4 + m->d->r * .5) {
        q->full = false;
        s.fx("snap", q->x, q->z);
        s.upd(*q);
        Mob& M = *m;
        s.hurtMob(M, M.d->mood == "boss" ? 160 : 58, nullptr, M.r);
        if (M.st != "dead" && M.d->mood != "boss") {
          M.st = "recover";
          M.tm = 4.5;
          M.v = 0;
          M.bleed = std::max(M.bleed, 6.);
        }
        return;
      }
  }
}

// ---------------------------------------------------------------- the crew
std::vector<Struct*> Saga::boxes(double x, double z) const {
  std::vector<Struct*> l;
  s.st.structsNear(x, z, 18, [&](Struct& q) {
    if (q.hasInv && !in(q.t, {"crate", "backpack", "lifeboat"})) l.push_back(&q);
  });
  std::stable_sort(l.begin(), l.end(), [&](Struct* a, Struct* b) { return dist(a->x, a->z, x, z) < dist(b->x, b->z, x, z); });
  return l;
}
int Saga::beds(double x, double z) const {
  int n = 0;
  s.st.structsNear(x, z, 16, [&](const Struct& q) {
    if (q.d->cat != "Camp" || q.t == "sleepbag") n += (int)q.d->beds.size();
  });
  return n;
}
/** a room, a bed nobody else needs, and that is that */
bool Saga::settleIn(int k, Mate& a, Mob& m, Player& p) {
  Room* r = nullptr;
  double bd = 13;
  for (auto& q : s.st.allRooms())
    if (q->closed && !q->doors.empty())
      for (int c : q->cells) {
        const Cell u = unck(c);
        if (u.l) continue;
        const double d = dist(u.x * 2 + 1, u.z * 2 + 1, m.x, m.z);
        if (d < bd) {
          bd = d;
          r = q.get();
        }
      }
  if (!r) return false;
  double cx = 0, cz = 0, b = 1e9;
  for (int c : r->cells) {
    const Cell u = unck(c);
    if (u.l) continue;
    const double x = u.x * 2 + 1, z = u.z * 2 + 1;
    const Vec2d q = s.st.collide(x, z, .35, false, s.st.ground(x, z));
    const double d = dist(q.x, q.z, x, z) * 9 + dist(x, z, r->x, r->z);
    if (d < b) {
      b = d;
      cx = q.x;
      cz = q.z;
    }
  }
  if (b > 1e8) return false;
  int there = 0;
  for (const Mate& o : mates)
    if (o.state == 2 && dist(o.hx, o.hz, cx, cz) < 16) there++;
  const int free = beds(cx, cz) - (int)s.online().size() - there;
  if (free < 1) {
    if (a.told != 1) {
      a.told = 1;
      s.toast(D.crew[k].name + ": “Warm in here. Is there a bed I could have?”", p.id, "info");
    }
    return false;
  }
  a.state = 2;
  a.hx = cx;
  a.hz = cz;
  a.lead.clear();
  a.wait = 0;
  a.path.clear();
  a.fed = true;
  m.hx = cx;
  m.hz = cz;
  m.own = "home";
  s.bump("homed");
  s.toast(D.crew[k].name + " hangs up a wet coat. This is home now. " + D.crew[k].work, "", "rune");
  for (Player* q : s.online()) {
    s.xp(*q, 40);
    q->kos = std::min(100., q->kos + 15);
  }
  dirty = true;
  if (tasks.empty()) post(true);
  return true;
}
void Saga::talk(Player& p, Mob& m) {
  if (m.k == "pedlar")
    return s.send(J::obj({{"m", "trade"},
                          {"line", "Cold feet, warm wares. I leave when the wind turns, so do not haggle long."},
                          {"who", "Jon the pedlar"},
                          {"set", 1}}),
                  p.id);
  const int k = (int)m.n;
  if (k < 0 || k >= (int)mates.size()) return;
  Mate& a = mates[k];
  const CrewDef& c = D.crew[k];
  J need = J::obj(), opts = J::arr();
  Str x;
  if (!a.state) {
    x = c.lost;
    for (const auto& [i, n] : c.need) need.set(i, n);
    opts.push(J::arr({"give", "Hand it over"}));
    if (!a.known) {
      a.known = true;
      dirty = true;
    }
  } else if (a.state == 1) {
    x = a.lead == p.id ? "Lead the way. I walk slower than I used to, but I walk."
                       : "I am with " + (s.player(a.lead) ? s.player(a.lead)->name : Str("you")) + ".";
    if (a.lead != p.id) opts.push(J::arr({"follow", "Come with me instead"}));
    else opts.push(J::arr({"stay", "Wait here"}));
  } else {
    x = a.fed ? c.lines[(size_t)(dayOf(s.t) + k) % c.lines.size()] : Str("I would work, if there were anything to eat in the chests.");
    opts.push(J::arr({"follow", "Come along, we are moving"}));
  }
  s.send(
      J::obj({{"m", "talk"}, {"id", m.id}, {"name", c.name}, {"job", c.work}, {"look", c.look}, {"x", x}, {"need", need}, {"opts", opts}}),
      p.id);
  m.r = m::atan2(p.x - m.x, p.z - m.z);
}
void Saga::answer(Player& p, const J& j) {
  Mob* m = s.mob(j["id"].i());
  if (!m || m->k != "crew" || dist(m->x, m->z, p.x, p.z) > 6) return;
  const int k = (int)m->n;
  Mate& a = mates[k];
  const CrewDef& c = D.crew[k];
  const Str& o = j["o"].str();
  if (o == "give" && !a.state) {
    if (!s.owns(p, c.need)) return s.toast("Bring " + some(c.need), p.id, "warn");
    s.spend(p, c.need);
    a.state = 1;
    a.lead = p.id;
    a.known = true;
    a.told = 0;
    m->st = "follow";
    m->own = p.id;
    s.bump("crew");
    s.xp(p, 30);
    s.fx("revive", m->x, m->z);
    s.toast(c.name + " gets up. Lead the way home: a closed room, and a bed to spare", "", "rune");
    dirty = true;
  } else if (o == "follow" && a.state) {
    a.state = 1;
    a.lead = p.id;
    m->own = p.id;
    a.told = 2;
    a.path.clear();
    dirty = true;
    s.toast(c.name + " comes with you. They settle by the next house with a free bed", p.id, "info");
    a.wait = 25;
  } else if (o == "stay" && a.state == 1) {
    a.lead.clear();
    m->own.clear();
  }
}
/** a short way round walls and trees, half a metre at a time. Doors open for people */
bool Saga::walkTo(Mate& a, Mob& m, double tx, double tz) {
  constexpr int N = 96;
  constexpr double E = .5;
  const double x0 = m.x - N / 2 * E, z0 = m.z - N / 2 * E;
  auto id = [&](int i, int j) { return j * N + i; };
  std::vector<float> cost(N * N, 1e9f);
  std::vector<int> from(N * N, -1);
  std::vector<signed char> ok(N * N, -1);
  const int si = N / 2, sj = N / 2, gi = ifloor((tx - x0) / E + .5), gj = ifloor((tz - z0) / E + .5);
  if (gi < 0 || gj < 0 || gi >= N || gj >= N) return false;
  s.st.ajar = true;
  auto free = [&](int i, int j) {
    signed char& o = ok[id(i, j)];
    if (o < 0) {
      const double x = x0 + i * E, z = z0 + j * E, y = s.st.ground(x, z);
      const Vec2d c = s.st.collide(x, z, .24, true, y);
      o = dist(c.x, c.z, x, z) < .03 && !(s.world->isWater(x, z) && s.world->ice(x, z, s.t) < .8 && !s.st.floorAt(x, z));
    }
    return o == 1;
  };
  using Q = std::pair<float, int>;
  std::priority_queue<Q, std::vector<Q>, std::greater<Q>> q;
  cost[id(si, sj)] = 0;
  q.push({0, id(si, sj)});
  int end = -1, n = 0;
  while (!q.empty() && n++ < 5200) {
    const int c = q.top().second;
    q.pop();
    const int i = c % N, j = c / N;
    if (std::abs(i - gi) <= 1 && std::abs(j - gj) <= 1) {
      end = c;
      break;
    }
    for (int d = 0; d < 8; d++) {
      static const int X[8] = {1, -1, 0, 0, 1, 1, -1, -1}, Z[8] = {0, 0, 1, -1, 1, -1, 1, -1};
      const int u = i + X[d], v = j + Z[d];
      if (u < 0 || v < 0 || u >= N || v >= N || !free(u, v) || (d > 3 && (!free(i, v) || !free(u, j)))) continue;
      const double y0 = s.st.ground(x0 + i * E, z0 + j * E), y1 = s.st.ground(x0 + u * E, z0 + v * E);
      if (std::fabs(y1 - y0) > .62) continue;
      const float g = cost[c] + (d > 3 ? 1.414f : 1.f);
      if (g < cost[id(u, v)]) {
        cost[id(u, v)] = g;
        from[id(u, v)] = c;
        q.push({g + (float)m::hypot(u - gi, v - gj), id(u, v)});
      }
    }
  }
  s.st.ajar = false;
  if (end < 0) return false;
  a.path.clear();
  for (int c = end; c >= 0; c = from[c]) a.path.push_back({x0 + c % N * E, z0 + c / N * E});
  std::reverse(a.path.begin(), a.path.end());
  a.stuck = 0;
  return true;
}
void Saga::move(Mate& a, Mob& m, double sp, double dt) {
  if (a.door) {
    a.doorT -= dt;
    Struct* d = s.st.get(a.door);
    if (!d) a.door = 0;
    else if (a.doorT <= 0 && dist(d->x, d->z, m.x, m.z) > 1.3) {
      if (d->open) {
        d->open = false;
        s.fx("door", d->x, d->z);
        s.upd(*d);
      }
      a.door = 0;
    }
  }
  if (a.path.empty()) {
    m.v = 0;
    return;
  }
  Vec2d t = a.path.front();
  while (dist(t.x, t.z, m.x, m.z) < .34) {
    a.path.erase(a.path.begin());
    if (a.path.empty()) {
      m.v = 0;
      return;
    }
    t = a.path.front();
  }
  const double an = m::atan2(t.x - m.x, t.z - m.z);
  m.r = turn(m.r, an, dt * 9);
  m.v = std::min(sp, m.v + dt * 6);
  const double l = std::min(m.v * dt, dist(t.x, t.z, m.x, m.z));
  s.st.structsNear(m.x, m.z, 1.5, [&](Struct& d) {
    if (isDoor(d.t) && !d.open && dist(d.x, d.z, t.x, t.z) < 1.3) {
      d.open = true;
      s.fx("door", d.x, d.z);
      s.upd(d);
      a.door = d.id;
      a.doorT = 1.6;
    }
  });
  s.st.ajar = true;
  const Pos o = s.st.move(m.x, m.z, m::sin(an) * l, m::cos(an) * l, .22, true, s.st.ground(m.x, m.z));
  s.st.ajar = false;
  if (dist(o.x, o.z, m.x, m.z) < l * .3) {
    if ((a.stuck += dt) > 1.2) {
      a.path.clear();
      a.stuck = 0;
      a.wait = 1;
    }
  } else a.stuck = std::max(0., a.stuck - dt);
  m.x = o.x;
  m.z = o.z;
  m.an = m.v > 2.6 ? "run" : "walk";
}
/** stands inside something solid: a bed, a bench, a wall somebody built just now */
bool Saga::wedged(const Mob& m) const {
  const Vec2d v = s.st.collide(m.x, m.z, .22, true, s.st.ground(m.x, m.z));
  return dist(v.x, v.z, m.x, m.z) > .04;
}
/** gets to their feet beside whatever they lay or sat on: the nearest free spot of the same room */
void Saga::rise(Mate& a, Mob& m) {
  a.path.clear();
  a.stuck = 0;
  if (!wedged(m)) return;
  const double y0 = s.st.ground(m.x, m.z);
  Room* r = s.st.roomAt(m.x, m.z);
  for (int strict = 1; strict >= 0; strict--)
    for (double q = .35; q < 4.2; q += .2)
      for (int i = 0; i < 20; i++) {
        const double u = m.r + i * .3142, x = m.x + m::sin(u) * q, z = m.z + m::cos(u) * q;
        if (strict && (s.st.roomAt(x, z) != r || !s.st.sight(m.x, m.z, x, z))) continue;
        const double y = s.st.ground(x, z);
        if (std::fabs(y - y0) > .7 || (s.world->isWater(x, z) && !s.st.floorAt(x, z))) continue;
        const Vec2d v = s.st.collide(x, z, .24, true, y);
        if (dist(v.x, v.z, x, z) < .02) {
          m.x = x;
          m.z = z;
          m.an = "idle";
          return;
        }
      }
  m.x = a.hx;
  m.z = a.hz;
}
void Saga::makeRoom(int bed) {
  for (Mate& a : mates)
    if (a.state == 2 && a.spot.sid == bed)
      if (Mob* m = s.mob(a.mob)) {
        a.spot = {};
        rise(a, *m);
        a.wait = 3;
        m->an = "idle";
      }
}
/** what to do next around the house */
void Saga::plan(int k, Mate& a, Mob& m) {
  const Str& job = D.crew[k].job;
  const double h = hourOf(s.t);
  const bool night = h > 21.5 || h < 6.2;
  std::vector<Mate::Spot> l;
  auto taken = [&](int sid) {
    for (const Mate& o : mates)
      if (&o != &a && o.state == 2 && o.spot.sid == sid) return true;
    return false;
  };
  auto front = [&](const Struct& q, const Str& an) {
    const double w = (q.d->hasBox ? q.d->box[1] : .3) + .48, u = (q.d->hasBox ? q.d->box[0] : .3) + .48;
    const double O[4][2] = {{0, w}, {u, 0}, {-u, 0}, {0, -w}};
    for (const auto& o : O) {
      const double c = m::cos(q.r), n = m::sin(q.r), x = q.x + o[0] * c + o[1] * n, z = q.z - o[0] * n + o[1] * c, y = s.st.ground(x, z);
      const Vec2d v = s.st.collide(x, z, .26, true, y);
      if (dist(v.x, v.z, x, z) < .03 && std::fabs(y - q.y) < .5) {
        l.push_back({x, z, m::atan2(q.x - x, q.z - z), an, q.id});
        return;
      }
    }
  };
  if (night) {
    s.st.structsNear(a.hx, a.hz, 16, [&](const Struct& q) {
      if (q.d->beds.empty() || q.l || (q.d->cat == "Camp" && q.t != "sleepbag") || taken(q.id)) return;
      for (const auto& [id, p] : s.players)
        if (p->sleep == q.id || (p->hasBed && dist(p->bed.x, p->bed.z, q.x, q.z) < 1.9)) return;
      l.push_back({q.x, q.z, q.r, "sleep", q.id});
    });
  }
  if (l.empty())
    s.st.structsNear(a.hx, a.hz, 15, [&](const Struct& q) {
      if (q.l || taken(q.id)) return;
      if (q.d->hasSeat && !q.d->seat.bath) {
        for (const auto& [id, p] : s.players)
          if (dist(p->x, p->z, q.x, q.z) < .7) return;
        l.push_back({q.x, q.z, q.r, q.d->seat.lean ? "sitback" : "sit", q.id});
        if (night) l.push_back(l.back());
      }
      if (night) return;
      const Str& t = q.t;
      if (job == "stoker"   ? in(t, {"choppingblock"})
          : job == "smith"  ? in(t, {"workbench", "forge", "grindstone"})
          : job == "cook"   ? in(t, {"hearth", "stove", "kakkel", "longfire", "kitchen", "campfire"})
          : job == "hunter" ? in(t, {"dryingrack", "smokehouse", "skirack"})
                            : in(t, {"desk", "table", "washstand", "cupboard", "longtable"}))
        for (int i = 0; i < 3; i++) front(q, job == "stoker" ? "chop" : job == "smith" ? "hammer" : "work");
      if (q.d->hasFire && q.lit) front(q, "idle");
    });
  if (!night)
    for (int i = 0; i < (job == "hunter" ? 4 : 2); i++) {
      const double q = s.R() * 6.283, r = 6 + s.R() * 10, x = a.hx + m::sin(q) * r, z = a.hz + m::cos(q) * r;
      if (s.wild.free(x, z, .4)) l.push_back({x, z, q, "idle", 0});
    }
  for (int tries = 0; tries < 4 && !l.empty(); tries++) {
    const size_t i = ifloor(s.R() * l.size());
    const Mate::Spot w = l[i];
    double gx = w.x, gz = w.z;
    if (in(w.an, {"sleep", "sit", "sitback"}) && w.sid) {
      const Struct& q = *s.st.get(w.sid);
      const double c = m::cos(q.r), n = m::sin(q.r), b = (q.d->hasBox ? q.d->box[0] : .4) + .5, f = (q.d->hasBox ? q.d->box[1] : .4) + .5;
      const double O[4][2] = {{0, f}, {b, 0}, {-b, 0}, {0, -f}};
      bool ok = false;
      for (const auto& o : O) {
        const double x = q.x + o[0] * c + o[1] * n, z = q.z - o[0] * n + o[1] * c;
        const Vec2d v = s.st.collide(x, z, .24, true, s.st.ground(x, z));
        if (dist(v.x, v.z, x, z) < .05) {
          gx = x;
          gz = z;
          ok = true;
          break;
        }
      }
      if (!ok) {
        l.erase(l.begin() + i);
        continue;
      }
    }
    if (dist(gx, gz, m.x, m.z) < .5 || walkTo(a, m, gx, gz)) {
      a.spot = w;
      a.wait = night ? 60 : 14 + s.R() * 26;
      return;
    }
    l.erase(l.begin() + i);
  }
  a.spot = {};
  a.wait = 6;
}
void Saga::crew(int k, double dt) {
  Mate& a = mates[k];
  Mob* q = s.mob(a.mob);
  if (!q) return;
  Mob& m = *q;
  m.hp = m.d->hp;
  if (!a.state) {
    m.an = "sitlow";
    if (Player* p = s.target(m, 5)) m.r = turn(m.r, m::atan2(p->x - m.x, p->z - m.z), dt * 2);
    return;
  }
  if (a.state == 1) {
    a.wait -= dt;
    Player* p = a.lead.empty() ? nullptr : s.player(a.lead);
    if (!p || !p->on || p->dead) {
      m.an = "idle";
      m.v = 0;
      return;
    }
    const double l = dist(p->x, p->z, m.x, m.z);
    if (l > 48) {
      m.x = p->x - m::sin(p->r) * 2;
      m.z = p->z - m::cos(p->r) * 2;
      return;
    }
    m.move = m.move ? l > 2 : l > 3.4;
    if (m.move) {
      if (l < 9 && !s.st.sight(m.x, m.z, p->x, p->z)) {
        if (a.path.empty()) walkTo(a, m, p->x, p->z);
        if (!a.path.empty()) {
          move(a, m, 3, dt);
          return;
        }
      }
      a.path.clear();
      s.wild.drive(m, p->x, p->z, l > 9 ? 5.6 : l > 5 ? std::max(3.4, m::hypot(p->vx, p->vz) * 1.05) : 2.4, dt);
      m.an = m.v > 4.4 ? "run" : m.v > .3 ? "walk" : "idle";
    } else {
      m.an = "idle";
      m.v = 0;
      m.r = turn(m.r, m::atan2(p->x - m.x, p->z - m.z), dt * 3);
    }
    return;
  }
  if (!a.path.empty()) {
    move(a, m, 1.9, dt);
    return;
  }
  move(a, m, 0, dt);
  a.wait -= dt;
  const Mate::Spot& w = a.spot;
  if (w.an.empty()) m.an = "idle";
  else {
    const bool on = in(w.an, {"sleep", "sit", "sitback"});
    if (on && !s.st.get(w.sid)) {
      a.spot = {};
      a.wait = 0;
      rise(a, m);
      m.an = "idle";
    } else {
      if (on) {
        m.x = w.x;
        m.z = w.z;
      }
      m.r = on ? w.r : turn(m.r, w.r, dt * 5);
      m.an = w.an;
    }
  }
  if (a.wait < 0) {
    const double h = hourOf(s.t);
    if (m.an == "sleep" && s.st.get(w.sid) && (h > 21.5 || h < 6.2)) {
      a.wait = 30;
      return;
    }
    if (in(m.an, {"sleep", "sit", "sitback"}) || wedged(m)) {
      rise(a, m);
      m.an = "idle";
    }
    a.spot = {};
    plan(k, a, m);
  }
}
void Saga::step(double dt) {
  for (size_t k = 0; k < mates.size(); k++) crew((int)k, dt);
  if (s.tick % 2 == 0) traps();
  if (dirty) tell();
}

// ---------------------------------------------------------------- once a second, once a day
void Saga::second(const Players& on) {
  for (int k = 0; k < 3; k++) {
    bool up = false;
    for (const auto& [id, q] : s.st.structs)
      if (q->t == TROPHY[k]) up = true;
    if (up != boon[k]) {
      boon[k] = up;
      for (Player* p : on) s.refresh(*p);
    }
  }
  doctor = false;
  for (size_t k = 0; k < mates.size(); k++)
    if (mates[k].state == 2 && D.crew[k].job == "doctor") doctor = true;
  for (size_t k = 0; k < mates.size(); k++) {
    Mate& a = mates[k];
    Mob* m = s.mob(a.mob);
    if (!m) {
      Mob& n = s.spawn("crew", a.hx, a.hz);
      n.n = (double)k;
      n.keep = true;
      a.mob = n.id;
      continue;
    }
    if (a.state == 1 && a.wait <= 0)
      if (Player* p = s.player(a.lead)) {
        settleIn((int)k, a, *m, *p);
        a.hx = m->x;
        a.hz = m->z;
      }
    if (!a.state && !a.known)
      for (Player* p : on)
        if (dist(p->x, p->z, m->x, m->z) < 16) {
          a.known = dirty = true;
          s.toast("Someone is alive over there", p->id, "rune");
        }
  }
  for (size_t i = 0; i < events.size();) {
    Event& e = events[i];
    bool by = false;
    for (Player* p : on)
      if (dist(p->x, p->z, e.x, e.z) < 22) by = true;
    if (by && !e.seen) {
      e.seen = true;
      e.mx = e.x;
      e.mz = e.z;
      dirty = true;
      s.bump("ev_" + e.k);
      for (Player* p : on) s.xp(*p, 8);
    }
    if (s.t > e.until && !by) {
      s.toast(e.k == "pedlar"  ? "Jon the pedlar has moved on"
              : e.k == "star"  ? "The fallen star has gone cold and broken up"
              : e.k == "whale" ? "The tide took the whale"
                               : "The ice took the boat back",
              "", "info");
      end(i);
    } else i++;
  }
  if (s.t > nextEvent && events.size() < 2 && s.speed == 1) happen(on);
  for (size_t i = 0; i < tasks.size();) {
    const ErrandDef& e = D.errands[tasks[i].def];
    if (s.t > tasks[i].until) {
      s.toast("Too late for an errand: " + lower(e.say), "", "info");
      tasks.erase(tasks.begin() + i);
      dirty = true;
      continue;
    }
    if (e.kind == "go") {
      const Poi& q = s.world->poi(e.i.c_str());
      Player* w = nullptr;
      for (Player* p : on)
        if (dist(p->x, p->z, q.x, q.z) < std::max(9., q.flat * .8)) w = p;
      if (w) {
        s.flags["went_" + e.i] = 1;
        done(i, *w);
        continue;
      }
    }
    i++;
  }
  for (int k = 0; k < 3; k++) {
    Legend& L = legends[k];
    if (!L.stage && s.t > FROM[k] && s.speed == 1) {
      const Player& p = *on[0];
      L.stage = 1;
      trackAt(k, p.x, p.z, 65, 125);
      if (!L.sid) L.stage = 0;
      else s.toast("Strange tracks have been seen. The map shows where", "", "rune");
    }
    if (L.stage == 4 && !s.mob(L.mob)) {
      Mob& m = s.spawn(BEASTS[k], L.x, L.z);
      m.keep = true;
      L.mob = m.id;
    }
  }
}
void Saga::newDay() {
  const int d = ifloor(s.t);
  for (Task& t : tasks) (void)t;
  post();
  if (d >= 2 && d % 2 == 0)
    for (size_t k = 0; k < mates.size(); k++)
      if (Mate& a = mates[k]; !a.state && !a.known) {
        a.known = dirty = true;
        s.toast("Smoke by " + s.world->poi(D.crew[k].at.c_str()).name + ". Someone from the Havørna, maybe. It is on your map", "", "rune");
        break;
      }
  for (size_t k = 0; k < mates.size(); k++) {
    Mate& a = mates[k];
    if (a.state != 2) continue;
    const CrewDef& c = D.crew[k];
    const auto l = boxes(a.hx, a.hz);
    Struct* from = nullptr;
    int at = -1;
    double best = 0;
    for (Struct* q : l)
      for (int i = 0; i < (int)q->inv.size(); i++)
        if (q->inv[i]) {
          const ItemDef& e = ITEM(q->inv[i].i);
          const double v = e.food ? (e.risk ? 1 : 10) + 9 / (1 + e.food * .1) : 0;
          if (v > best) {
            best = v;
            from = q;
            at = i;
          }
        }
    const bool was = a.fed;
    a.fed = from;
    if (!from) {
      if (was) s.toast(c.name + " found nothing to eat in your chests, and does no work today", "", "warn");
      continue;
    }
    if (!--from->inv[at].n) from->inv[at].clear();
    s.upd(*from);
    Str got;
    Struct* box = nullptr;
    for (const Drop& q : c.make)
      if (s.R() < q.ch) {
        int n = q.lo + ifloor(s.R() * (q.hi - q.lo + 1));
        const int all = n;
        for (Struct* b : l) {
          if (!n) break;
          if (!fits(b->t, q.i)) continue;
          const int left = addItem(b->inv, q.i, n);
          if (left != n) {
            box = b;
            s.upd(*b);
          }
          n = left;
        }
        if (n) s.dropItem(q.i, n, a.hx + s.R() - .5, a.hz + s.R() - .5);
        got += (got.empty() ? "" : ", ") + S(all) + " " + lower(ITEM(q.i).name);
      }
    (void)box;
    int fixed = 0;
    if (c.job == "smith") {
      for (auto& [id, q] : s.st.structs)
        if (!q->d->hidden && q->hp < maxHp(*q) && dist(q->x, q->z, a.hx, a.hz) < 24) {
          q->hp = maxHp(*q);
          fixed++;
        }
      for (Struct* b : l) {
        bool any = false;
        for (Stack& q : b->inv)
          if (q && q.worn() && q.i != "torch") {
            const double g = gear(q).dur;
            if (q.d < g) {
              q.d = std::min(g, q.d + g * .4);
              any = true;
            }
          }
        if (any) s.upd(*b);
      }
    }
    s.toast(c.name + ": " + got + (fixed ? fmt(", and %d repairs", fixed) : Str()), "", "good");
  }
}
/** what everyone may know: errands, marks for the map, who is home */
void Saga::tell(const Str& to) {
  if (to.empty()) dirty = false;
  J t = J::arr(), k = J::arr(), c = J::arr();
  for (const Task& q : tasks) t.push(J::arr({q.id, q.def, q.have, q.from, r2(q.until)}));
  auto mark = [&](const Str& kind, double x, double z, double r, const Str& name) { k.push(J::arr({kind, r1(x), r1(z), r, name})); };
  for (const Event& e : events)
    mark(e.k, e.mx, e.mz, e.seen || (e.mx == e.x && e.mz == e.z) ? 0 : 26,
         e.k == "drift"   ? "Lifeboat"
         : e.k == "star"  ? "Fallen star"
         : e.k == "whale" ? "Whale"
                          : "Pedlar");
  for (int i = 0; i < 3; i++)
    if (legends[i].stage > 0 && legends[i].stage < 5)
      mark(legends[i].stage < 4 ? "tracks" : "lair", legends[i].x, legends[i].z, legends[i].stage < 4 ? 16 : 20,
           legends[i].stage < 4 ? Str("Strange tracks") : MOB(BEASTS[i]).name);
  for (size_t i = 0; i < mates.size(); i++) {
    const Mate& a = mates[i];
    if (!a.state && a.known) {
      const Mob* m = s.mob(a.mob);
      mark("crew", m ? m->x : a.hx, m ? m->z : a.hz, 12, "Survivor");
    }
    c.push(J::arr({a.state, a.fed ? 1 : 0, a.known ? 1 : 0}));
  }
  s.send(J::obj({{"m", "camp"}, {"tasks", t}, {"marks", k}, {"mates", c}}), to);
}
J Saga::json() const {
  J t = J::arr(), e = J::arr(), l = J::arr(), c = J::arr();
  for (const Task& q : tasks) t.push(J::arr({q.id, q.def, q.have, q.from, q.until}));
  for (const Event& q : events) e.push(J::arr({q.id, q.k, q.x, q.z, q.mx, q.mz, q.until, q.sid, q.mob, q.seen}));
  for (const Legend& q : legends) l.push(J::arr({q.stage, q.x, q.z, q.sid, q.mob}));
  for (const Mate& q : mates) c.push(J::arr({q.state, q.mob, q.hx, q.hz, q.known, q.fed, q.lead}));
  return J::obj({{"tasks", t}, {"events", e}, {"legends", l}, {"mates", c}, {"next", nextEvent}, {"nid", nid}});
}
void Saga::load(const J& j) {
  if (!j.isObj()) {
    nextEvent = s.t + .3;
    return settle();
  }
  for (const J& q : j["tasks"].items()) {
    Task t;
    t.id = q.at(0).i();
    t.def = q.at(1).i();
    t.have = q.at(2).i();
    t.from = q.at(3).str();
    t.until = q.at(4).num();
    if (t.def >= 0 && t.def < (int)D.errands.size()) tasks.push_back(t);
  }
  for (const J& q : j["events"].items()) {
    Event e;
    e.id = q.at(0).i();
    e.k = q.at(1).str();
    e.x = q.at(2).num();
    e.z = q.at(3).num();
    e.mx = q.at(4).num();
    e.mz = q.at(5).num();
    e.until = q.at(6).num();
    e.sid = q.at(7).i();
    e.mob = q.at(8).i();
    e.seen = (bool)q.at(9);
    events.push_back(e);
  }
  for (int k = 0; k < 3; k++) {
    const J& q = j["legends"].at(k);
    legends[k] = {q.at(0).i(), q.at(1).num(), q.at(2).num(), q.at(3).i(), q.at(4).i()};
  }
  for (const J& q : j["mates"].items()) {
    Mate a;
    a.state = q.at(0).i();
    a.mob = q.at(1).i();
    a.hx = q.at(2).num();
    a.hz = q.at(3).num();
    a.known = (bool)q.at(4);
    a.fed = (bool)q.at(5);
    a.lead = q.at(6).str();
    mates.push_back(a);
  }
  nextEvent = j["next"].num(s.t + .3);
  nid = j["nid"].i(1);
  if (mates.size() < D.crew.size()) settle();
}
