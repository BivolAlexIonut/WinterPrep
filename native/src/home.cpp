/** The homestead: what grows, brews, smoulders, turns in the wind and lays eggs while you are away, and what a house
 *  with water in the wall can do for you. Everything here is described in game.json; this file only keeps it going. */
#include "sim.h"
static Str pct(double v) { return std::to_string((int)clamp(v * 100, 0, 99)) + "%"; }
const Crop* cropOf(const Str& k) {
  for (const Crop& c : D.crops)
    if (c.id == k) return &c;
  return nullptr;
}
/** the seed somebody would plant: the one in hand, or the first in the pack */
static const Crop* seedIn(const Inv& v, int h) {
  if (h >= 0 && h < (int)v.size() && v[h])
    for (const Crop& c : D.crops)
      if (c.seed == v[h].i) return &c;
  for (const Stack& q : v)
    if (q)
      for (const Crop& c : D.crops)
        if (c.seed == q.i) return &c;
  return nullptr;
}
static bool wellNear(const WorldState& st, double x, double z) {
  bool by = false;
  st.structsNear(x, z, 20, [&](const Struct& q) {
    if (q.t == "well") by = true;
  });
  return by;
}
/** what E and F would do here. Told to the player's side as well as to the rules, so words and deeds agree */
bool homeVerb(const Struct& s, const WorldState& st, const Inv& inv, int held, Str& a, Str& b) {
  const BuildDef& d = *s.d;
  if (d.beds_) {
    const Crop* c = cropOf(s.text);
    if (!c) {
      const Crop* k = seedIn(inv, held);
      a = k ? "Plant " + lower(k->name) : "Needs seeds";
      if (!s.full && countItem(inv, "compost")) b = "Dig in compost";
      return true;
    }
    if (s.res >= 1) {
      a = "Harvest " + lower(c->name);
      return true;
    }
    a = s.resin < .12 ? "Water (" + lower(c->name) + ", " + pct(s.res) + ")" : c->name + ", " + pct(s.res) + " grown";
    if (!s.full && countItem(inv, "compost")) b = "Dig in compost";
    return true;
  }
  if (d.herd.most) {
    const HerdDef& h = d.herd;
    const Str nm = lower(ITEM(h.beast).name);
    if (s.n > 0) a = fmt("Take %d ", s.n) + lower(ITEM(h.out).name);
    else if ((int)s.wood < h.most && countItem(inv, h.beast)) a = "Let the " + nm + " in";
    else if (!(int)s.wood) a = "Needs a " + nm;
    else a = s.resin < .3 ? "Feed them" : "Look in on them";
    if (s.wood > 0) b = "Feed";
    return true;
  }
  if (d.work.days > 0) {
    const WorkDef& w = d.work;
    if (s.n > 0) a = fmt("Take %d ", s.n) + lower(ITEM(w.out).name);
    else if (!w.batch) a = "Nothing yet";
    else a = s.wood > 0 ? fmt("Working, %d waiting", (int)s.wood) : "Fill";
    if (w.batch && (s.n > 0 || s.wood > 0)) b = "Add more";
    return true;
  }
  if (s.t == "well" || s.t == "sink") {
    a = s.t == "sink" && !wellNear(st, s.x, s.z) ? "Dry. No well within 20 m" : "Drink";
    b = "Fill bottles";
    return true;
  }
  if (d.seat.sauna) {
    a = d.use;
    b = s.lit ? "Fill up" : s.fuel > 0 || s.emb > 0 ? "Light" : "Lay and light";
    if (d.cat == "Camp") b = "Pack up";
    return true;
  }
  return false;
}
void Sim::homeUse(Player& p, Struct& s, bool alt) {
  const BuildDef& d = *s.d;
  auto no = [&](const Str& x) { toast(x, p.id, "warn"); };
  const auto l = stores(p);
  auto have = [&](const Str& i) {
    int n = 0;
    for (const Store& q : l) n += countItem(*q.inv, i);
    return n;
  };
  if (d.beds_) {
    if (alt) {
      if (s.full) return no("This earth is as rich as it gets");
      if (!has(p, {{"compost", 1}})) return no("Needs compost");
      pay(p, {{"compost", 1}});
      s.full = true;
      fx("sow", s.x, s.z);
      toast("The bed will give half as much again", p.id, "good");
      return upd(s);
    }
    const Crop* c = cropOf(s.text);
    if (!c) {
      const Crop* k = seedIn(p.inv, p.h);
      if (!k)
        for (const Crop& q : ::D.crops)
          if (have(q.seed)) {
            k = &q;
            break;
          }
      if (!k) return no("You need seeds. The abandoned farm has some, and Jon and Áilu trade them");
      const int n = std::min(d.beds_, have(k->seed));
      pay(p, {{k->seed, n}});
      s.text = k->id;
      s.res = 0;
      s.resin = std::max(s.resin, .15);
      s.n = n;
      fx("sow", s.x, s.z);
      bump("sown");
      xp(p, 4);
      if (d.indoor && !(st.roomAt(s.x, s.z, s.y) && st.roomAt(s.x, s.z, s.y)->closed)) no("It needs a closed, warm room to grow in");
      return upd(s);
    }
    if (s.res >= 1) {
      const double k = (s.full ? 1.5 : 1) * std::max(1, s.n);
      const int n = std::max(1, (int)m::round((c->lo + R() * (c->hi - c->lo)) * k));
      give(p, c->out, n);
      give(p, c->seed, 1 + (R() < .6) + (s.n > 1));
      s.text.clear();
      s.res = 0;
      s.full = false;
      s.n = 0;
      fx("pick", s.x, s.z, J::obj({{"k", "lingon"}}));
      bump("harvest");
      xp(p, 14);
      return upd(s);
    }
    if (s.resin > .45) return toast(c->name + ": " + pct(s.res) + " grown, and well watered", p.id, "info");
    if (have("coldwater")) pay(p, {{"coldwater", 1}});
    else if (have("water")) pay(p, {{"water", 1}}); // snow does as well, it only takes longer to sink in
    else if (st.snow.deep < .05) return no("Needs water");
    s.resin = .8;
    fx("water", s.x, s.z);
    xp(p, 2);
    return upd(s);
  }
  if (d.herd.most) {
    const HerdDef& h = d.herd;
    const Str nm = lower(ITEM(h.beast).name);
    if (!alt && s.n > 0) {
      give(p, h.out, s.n);
      if (!h.also.empty() && R() < .5) give(p, h.also, 1 + (int)(R() * 2));
      s.n = 0;
      bump("farmed");
      xp(p, 6);
      fx(h.beast == "hen" ? "hen" : "goat", s.x, s.z);
      return upd(s);
    }
    if (!alt && s.wood < h.most && have(h.beast)) {
      pay(p, {{h.beast, 1}});
      s.wood += 1;
      s.resin = std::max(s.resin, .4);
      fx(h.beast == "hen" ? "hen" : "goat", s.x, s.z);
      toast("She looks round, and stays", p.id, "good");
      xp(p, 8);
      return upd(s);
    }
    if (s.wood < 1)
      return no("It is empty. A " + nm + " can be had from Jon the pedlar or Áilu" + (h.beast == "hen" ? ", or found at the farm" : ""));
    if (s.resin > 1.6) return toast("They have plenty to eat", p.id, "info");
    for (const Str& i : h.feed)
      if (have(i)) {
        const int n = std::min(have(i), std::max(1, (int)s.wood));
        pay(p, {{i, n}});
        s.resin = std::min(3., s.resin + .9 * n / s.wood);
        fx(h.beast == "hen" ? "hen" : "goat", s.x, s.z);
        xp(p, 3);
        return upd(s);
      }
    Str o;
    for (const Str& i : h.feed) o += (o.empty() ? "" : ", ") + lower(ITEM(i).name);
    return no("They eat " + o);
  }
  if (d.work.days > 0) {
    const WorkDef& w = d.work;
    if (!alt && s.n > 0) {
      give(p, w.out, s.n);
      s.n = 0;
      fx("take", s.x, s.z);
      bump("made_" + w.out);
      xp(p, 4);
      return upd(s);
    }
    if (!w.batch) return no(w.need == "fire" ? "Nothing yet. It needs a burning fire beside it" : "Nothing yet. Give it time");
    const int room = w.batch - (int)std::ceil(s.wood);
    if (room <= 0) return toast("It is full", p.id, "info");
    int n = 0;
    if (!w.any.empty()) {
      int k = 0;
      for (const Str& i : w.any) k += have(i);
      n = std::min(room, k / w.count);
      for (int left = n * w.count; left > 0;)
        for (const Str& i : w.any) {
          const int q = std::min(left, have(i));
          if (q > 0) {
            pay(p, {{i, q}});
            left -= q;
          }
        }
    } else {
      n = room;
      for (const auto& [i, k] : w.in) n = std::min(n, have(i) / k);
      if (n > 0) {
        Cost c;
        for (const auto& [i, k] : w.in) c.push_back({i, k * n});
        pay(p, c);
      }
    }
    if (n <= 0) {
      Str o;
      if (w.any.empty())
        for (const auto& [i, k] : w.in) o += (o.empty() ? "" : " and ") + std::to_string(k) + " " + lower(ITEM(i).name);
      else o = std::to_string(w.count) + " of anything that rots: reeds, moss, bark, old food";
      return no("It takes " + o);
    }
    s.wood += n;
    fx(s.t == "kiln" ? "ignite" : "fuel", s.x, s.z,
       J::obj({{"i", w.any.empty() ? w.in[0].first : Str("moss")}, {"p", p.id}, {"y", r2(s.y)}, {"id", s.id}, {"n", n}}));
    if (const Str why = idle(s); !why.empty()) no(why);
    return upd(s);
  }
  if (s.t == "well" || s.t == "sink") {
    if (s.t == "sink" && !wellNear(st, s.x, s.z)) return no("The tap is dry. It needs a well within 20 metres");
    if (alt) {
      give(p, "coldwater", 4);
      fx("splash", s.x, s.z);
      return;
    }
    if (p.water > 97) return toast("Not thirsty", p.id, "info");
    p.water = std::min(100., p.water + 45);
    if (!boilerNear(s)) p.warm = std::max(0., p.warm - 2);
    fx("sip", s.x, s.z);
    return;
  }
  if (s.t == "shower") {
    if (!wellNear(st, s.x, s.z)) return no("No water. It needs a well within 20 metres");
    if (!boilerNear(s)) return no("Only cold water comes. A copper boiler beside a burning fire warms it");
    if (p.warned["shower"] > clock) return toast("You are as clean as anybody has ever been", p.id, "info");
    p.warned["shower"] = clock + 180;
    p.warm = std::min(100., p.warm + 40);
    p.wet = 0;
    p.rest = std::min(100., p.rest + 12);
    p.kos = std::min(100., p.kos + 15);
    p.heat = std::max(p.heat, 120.);
    p.hp = std::min(top(p), p.hp + 10);
    wash(p);
    fx("splash", s.x, s.z);
    fx("steam", s.x, s.z);
    toast("Hot water. You had forgotten", p.id, "good");
    bump("shower");
    return;
  }
  if (s.t == "clothesline") {
    if (p.wet < 8) return toast("Your clothes are dry", p.id, "info");
    if (heatAt(s.x, s.z, s.y) < 9 && !(w.snow < .05 && dayLight(t) > .3))
      return no("Nothing dries here. Stand it near a fire, or wait for a clear day");
    p.wet *= .12;
    fx("cloth", s.x, s.z);
    toast("Dry wool. There is nothing like it", p.id, "good");
    return;
  }
  if (s.t == "watchbell") {
    fx("bell", s.x, s.z);
    for (Player* q : online())
      if (q != &p) toast(p.name + " rings the bell", q->id, "warn");
    return;
  }
}
/** why a thing stands still, or nothing when it works */
Str Sim::idle(const Struct& s) {
  const WorkDef& q = s.d->work;
  if (q.need == "fire") {
    bool by = false;
    st.structsNear(s.x, s.z, 2.9, [&](const Struct& f) {
      if (f.d->hasFire && f.lit && std::fabs(f.y - s.y) < 1) by = true;
    });
    return by ? "" : "It needs a burning fire beside it";
  }
  if (q.need == "wind") return w.wind > .06 ? "" : "Not a breath of wind. The sails wait";
  if (q.need == "river") {
    for (int i = 0; i < 12; i++)
      if (world->open(s.x + m::sin(i * .5236) * 4.2, s.z + m::cos(i * .5236) * 4.2) ||
          world->open(s.x + m::sin(i * .5236) * 2.4, s.z + m::cos(i * .5236) * 2.4))
        return "";
    return "The wheel hangs dry. It must stand beside open water";
  }
  if (q.need == "warm") return heatAt(s.x, s.z, s.y) > 6 ? "" : "Too cold to ferment. Keep it in a heated room";
  return "";
}
bool Sim::boilerNear(const Struct& s) {
  bool by = false;
  st.structsNear(s.x, s.z, 20, [&](const Struct& q) {
    if (q.t == "boiler" && idle(q).empty()) by = true;
  });
  return by;
}
/** how fast a bed grows where it stands, 1 being a good warm room */
double Sim::growth(const Struct& s) {
  const BuildDef& d = *s.d;
  double k = d.rate;
  if (d.indoor) {
    const Room* r = st.roomAt(s.x, s.z, s.y);
    const double h = heatAt(s.x, s.z, s.y);
    k *= r && r->closed ? clamp(.1 + h / 16, .1, 1) : .08;
  } else k *= 1 + .7 * thawAt(seed, t) * (d.beds_ > 1 ? .3 : 1);
  bool crow = false;
  st.structsNear(s.x, s.z, 15, [&](const Struct& q) {
    if (q.t == "scarecrow") crow = true;
  });
  return k * (crow ? 1.12 : 1) * (s.resin > 0 ? 1.45 : .55);
}
/** once a second for everything that works by itself. `days` have gone by */
void Sim::stepHome(double days) {
  std::vector<Struct*> kennels;
  for (auto& [id, q] : st.structs) {
    Struct& s = *q;
    const BuildDef& d = *s.d;
    if (s.ever) continue;
    if (d.beds_) {
      if (s.resin > 0) {
        s.resin = std::max(0., s.resin - days);
        if (s.resin <= 0) {
          if (!d.indoor && wellNear(st, s.x, s.z)) s.resin = .5;
          else upd(s);
        }
      }
      if (const Crop* c = cropOf(s.text); c && s.res < 1) {
        const int was = ifloor(s.res * 12);
        s.res = std::min(1., s.res + days / c->days * growth(s));
        if (ifloor(s.res * 12) != was) upd(s);
      }
      continue;
    }
    if (d.herd.most) {
      if (s.wood < 1) continue;
      const bool fed = s.resin > 0;
      s.resin = std::max(0., s.resin - days * (s.wood > 0 ? 1 : 0));
      if (fed && s.resin <= 0) upd(s);
      if (s.n < d.herd.most * 3) {
        s.res += days / d.herd.days * s.wood * (fed ? 1 : .12);
        if (s.res >= 1) {
          s.res -= 1;
          s.n++;
          upd(s);
        }
      }
      continue;
    }
    if (d.work.days > 0) {
      const WorkDef& k = d.work;
      if (s.n >= k.most || (k.batch && s.wood <= 0)) continue;
      if (!idle(s).empty()) continue;
      s.res += days / k.days * (k.need == "wind" ? .4 + 1.8 * w.wind : 1);
      int did = 0;
      while (s.res >= 1 && s.n < k.most && (!k.batch || s.wood > 0)) {
        s.res -= 1;
        if (k.batch) s.wood = std::max(0., s.wood - 1);
        s.n = std::min(k.most, s.n + k.n);
        did++;
      }
      if (s.n >= k.most || (k.batch && s.wood <= 0)) s.res = 0;
      if (did) upd(s);
      continue;
    }
    if (s.t == "feeder") feed(s);
    else if (s.t == "doghouse") kennels.push_back(&s);
    else if (s.t == "watchbell" && clock > s.at) {
      for (const auto& [i, m] : mobs)
        if (m->d->dmg > 0 && m->st != "dead" && m->st != "sleep" && m->k != "dog" &&
            (m->d->raid || m->k == "troll" || m->d->mood == "hunt") && dist(m->x, m->z, s.x, s.z) < 50) {
          s.at = clock + 75;
          fx("bell", s.x, s.z);
          static const char* const W[8] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
          const double a = m::atan2(m->x - s.x, -(m->z - s.z));
          const Str nm = m->d->name;
          for (Player* p : online())
            if (dist(p->x, p->z, s.x, s.z) < 160) {
              toast("The bell! " + nm + " to the " + W[((int)m::round(a / (PI / 4)) + 8) % 8], p->id, "warn");
              if (p->sleep) wake(*p);
            }
          break;
        }
    }
  }
  // two fed dogs at home beside a kennel
  if (!kennels.empty() && today != pupDay && ifloor(t) > 0) {
    pupDay = today;
    std::vector<Mob*> l;
    for (auto& [i, m] : mobs)
      if (m->k == "dog" && !m->own.empty())
        for (Struct* k : kennels)
          if (dist(k->x, k->z, m->x, m->z) < 28 && t - m->fed < 1.4) {
            l.push_back(m.get());
            break;
          }
    if (l.size() >= 2 && l.size() < 4 && R() < .4)
      if (Player* p = player(l[0]->own)) {
        Struct* k = kennels[0];
        Mob& n = spawn("dog", k->x + 1, k->z + 1);
        n.own = p->id;
        n.n = hashId(p->id);
        n.st = "follow";
        n.keep = true;
        n.fed = t;
        fx("bark", n.x, n.z);
        toast("Something small barks in the kennel. You have another husky", p->id, "good");
        bump("pup");
      }
  }
}
/** a log rolls down when the flames sink */
void Sim::feed(Struct& s) {
  Struct* f = nullptr;
  st.structsNear(s.x, s.z, 2.9, [&](Struct& q) {
    if (!f && q.d->hasFire && !q.ever && q.d->as != "torchpost" && std::fabs(q.y - s.y) < 1 &&
        (q.lit ? q.fuel < q.d->fire.max * upMul(q, &Upg::max) * .3 : q.emb > 0) && !st.apart(s.x, s.z, s.y, q))
      f = &q;
  });
  if (!f) return;
  const double mx = f->d->fire.max * upMul(*f, &Upg::max);
  for (const char* i : {"log", "firewood", "peat", "plank", "coal", "stick", "bark"}) {
    const double u = ITEM(i).fuel;
    if (!u || !countItem(s.inv, i) || f->fuel + u * .4 > mx) continue;
    int n = 0;
    while (countItem(s.inv, i) && f->fuel + u * .4 <= mx && n < 12 && f->fuel < mx * .7) {
      take(s.inv, i, 1);
      f->hot = lrp(f->fuel > 0 ? f->hot : 1, fierce(i), f->fuel > 0 ? u / (u + f->fuel) : 1);
      f->fuel = std::min(mx, f->fuel + u);
      n++;
    }
    if (!n) continue;
    if (!f->lit) {
      f->lit = true;
      f->emb = 0;
      fx("ignite", f->x, f->z);
    }
    fx("fuel", f->x, f->z, J::obj({{"i", i}, {"y", r2(f->y)}, {"id", f->id}, {"n", n}}));
    upd(*f);
    upd(s);
    return;
  }
}
/** what is still in a thing when it is taken down */
void Sim::spill(Player& p, const Struct& s) {
  const BuildDef& d = *s.d;
  if (d.beds_) {
    if (const Crop* c = cropOf(s.text)) give(p, c->seed, std::max(1, s.n));
    return;
  }
  if (d.herd.most) {
    if (s.n) give(p, d.herd.out, s.n);
    if (s.wood >= 1) give(p, d.herd.beast, (int)s.wood);
  }
  if (d.work.days > 0) {
    if (s.n) give(p, d.work.out, s.n);
    if (d.work.any.empty() && s.wood >= 1)
      for (const auto& [i, k] : d.work.in) give(p, i, k * (int)s.wood);
  }
}

// ---------------------------------------------------------------- dogs in harness
/** the huskies that would pull for somebody, nearest first: four at most, six in a long harness */
std::vector<Mob*> Sim::team(const Player& p, const Mob& sled) {
  const size_t most = ::has(sled.up, "longharness") ? 6 : 4;
  std::vector<std::pair<double, Mob*>> l;
  for (auto& [i, m] : mobs)
    if (m->k == "dog" && m->own == p.id && m->st != "hurt" && m->st != "dead")
      if (const double e = dist(m->x, m->z, p.x, p.z); e < 22) l.push_back({m->hitch ? -1. / m->id : e, m.get()});
  std::sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first < b.first; });
  std::vector<Mob*> o;
  for (auto& q : l)
    if (o.size() < most) o.push_back(q.second);
  return o;
}
void Sim::mount(Player& p, Mob& m) {
  if (m.own == p.id) return dismount(m);
  if (!m.own.empty()) return toast("Somebody else holds the reins", p.id, "warn");
  const auto l = team(p, m);
  if (l.empty())
    return toast("No dog to pull it. Áilu trades a husky for eight dried meats, and a lost one may be won with food", p.id, "warn");
  if (st.floorAt(p.x, p.z)) return toast("Not indoors", p.id, "warn");
  for (auto& [i, q] : mobs)
    if (q->k == "dogsled" && q->own == p.id) dismount(*q);
  m.own = p.id;
  int hungry = 0;
  for (Mob* d : l) {
    d->hitch = m.id;
    d->st = "follow";
    hungry += t - d->fed > 1.3;
  }
  fx("bark", m.x, m.z);
  bump("sledge");
  if (hungry)
    toast(hungry == 1 ? "One of the dogs is hungry, and pulls with half a heart" : "The dogs are hungry, and pull with half a heart", p.id,
          "warn");
  else if (l.size() == 1) toast("One dog does its best. With two it flies", p.id, "info");
}
void Sim::dismount(Mob& m) {
  m.own.clear();
  for (auto& [i, q] : mobs)
    if (q->hitch == m.id) q->hitch = 0;
  fx("drop", m.x, m.z);
}
/** 0 nobody pulls; about 1 for each willing dog */
double Sim::pull(const Mob& m) {
  double k = 0;
  for (const auto& [i, q] : mobs)
    if (q->hitch == m.id && q->st != "hurt") k += t - q->fed > 1.3 ? .55 : 1;
  return k;
}
void Sim::stepSled(Mob& m) {
  Player* p = m.own.empty() ? nullptr : player(m.own);
  if (!p) {
    if (!m.own.empty()) dismount(m);
    return;
  }
  const double k = pull(m);
  if (!p->on || p->dead || p->down || p->sunk > 0 || p->swim || p->sleep || k <= 0 || dist(p->x, p->z, m.x, m.z) > 12 ||
      st.floorAt(p->x, p->z)) {
    if (k <= 0 && p->on && !p->dead) toast("The harness is empty", p->id, "warn");
    return dismount(m);
  }
  m.r = p->r;
  const Vec2d c = st.collide(p->x + m::sin(p->r) * 1.0, p->z + m::cos(p->r) * 1.0, .3);
  m.x = c.x;
  m.z = c.z;
}
/** true while a dog runs in harness: it keeps its place ahead of the sled */
bool Sim::harness(Mob& d, double dt) {
  if (!d.hitch) return false;
  Mob* s = mob(d.hitch);
  Player* p = s && !s->own.empty() ? player(s->own) : nullptr;
  if (!p) {
    d.hitch = 0;
    return false;
  }
  int i = 0;
  for (const auto& [k, q] : mobs)
    if (q->hitch == d.hitch && k < d.id) i++;
  int n = 0;
  for (const auto& [k, q] : mobs) n += q->hitch == d.hitch;
  const double f = 4.1 + (i / 2) * 1.35, side = n == 1 ? 0 : (i % 2 ? .42 : -.42) * (i == n - 1 && n % 2 ? 0 : 1), sn = m::sin(p->r),
               cs = m::cos(p->r), tx = p->x + sn * f + cs * side, tz = p->z + cs * f - sn * side, sp = m::hypot(p->vx, p->vz),
               u = 1 - std::exp(-dt * (dist(tx, tz, d.x, d.z) > 6 ? 3 : 12));
  d.x += (tx - d.x) * u;
  d.z += (tz - d.z) * u;
  d.r = turn(d.r, p->r, dt * 9);
  d.v = sp;
  d.an = sp > 4.6 ? "run" : sp > 1.9 ? "trot" : sp > .35 ? "walk" : "idle";
  if (sp > 5 && R() < dt * .06) fx("bark", d.x, d.z);
  return true;
}
/** petting, feeding, winning a lost one over */
void Sim::befriend(Player& p, Mob& m) {
  static const char* const TREAT[] = {"meat", "fish", "bone", "dfish", "dmeat", "bird", "cfish", "cmeat"};
  auto treat = [&]() -> Str {
    const Stack& h = p.inv[p.h];
    if (h)
      for (const char* i : TREAT)
        if (h.i == i) return i;
    for (const char* i : TREAT)
      if (countItem(p.inv, i)) return i;
    return "";
  };
  if (m.k == "elkhound" || m.k == "forestcat") {
    const bool cat = m.k == "forestcat";
    const Str i = cat ? countItem(p.inv, "fish") ? Str("fish") : countItem(p.inv, "cfish") ? Str("cfish") : Str() : treat();
    if (i.empty())
      return toast(
          cat ? "It looks at you, and at your empty hands. Fish might help" : "It wants to come closer. Something to eat might help", p.id,
          "info");
    take(p.inv, i, 1);
    dirty.insert(p.id);
    m.n += 1;
    m.st = "idle";
    m.tm = 6;
    fx("pet", m.x, m.z);
    if (m.n < 3 && R() > .3 + .2 * m.n)
      return toast(cat ? "It eats, and lets you look at it" : "It eats, and its tail moves, once", p.id, "info");
    const double x = m.x, z = m.z;
    const int id = m.id;
    mobs.erase(id);
    Mob& n = spawn(cat ? "cat" : "dog", x, z);
    n.own = p.id;
    n.n = hashId(p.id);
    n.st = "follow";
    n.keep = true;
    n.fed = t;
    fx(cat ? "purr" : "bark", x, z);
    toast(cat ? "A forest cat has decided that you belong to it" : "It has been alone long enough. A husky of your own", p.id, "good");
    bump("tamed");
    xp(p, 25);
    return;
  }
  const Str i = t - m.fed > .55 ? m.k == "cat" ? (countItem(p.inv, "fish") ? Str("fish") : treat()) : treat() : Str();
  if (!i.empty()) {
    take(p.inv, i, 1);
    dirty.insert(p.id);
    m.fed = t;
    toast("Gone in one bite", p.id, "good");
  } else if (t - m.fed > 1.3)
    toast(m.k == "cat" ? "It complains about the service" : "Its ribs show. It needs meat, fish or a bone", p.id, "warn");
  fx(m.k == "cat" ? "purr" : "pet", m.x, m.z);
  p.kos = std::min(100., p.kos + (m.k == "cat" ? 5 : 3));
  m.tm = 3;
}
/** a hungry dog finds the trough by itself */
void Sim::troughs() {
  for (auto& [i, m] : mobs)
    if (m->k == "dog" && !m->own.empty() && t - m->fed > .8) {
      Struct* b = nullptr;
      st.structsNear(m->x, m->z, 26, [&](Struct& s) {
        if (!b && s.t == "dogbowl" && !s.empty()) b = &s;
      });
      if (!b) continue;
      for (Stack& q : b->inv)
        if (q) {
          if (--q.n <= 0) q.clear();
          break;
        }
      m->fed = t;
      upd(*b);
      fx("bark", m->x, m->z);
    }
}
/** no wolf follows soap */
void Sim::wash(Player& p) { p.balm = std::max(p.balm, clock + 420); }
