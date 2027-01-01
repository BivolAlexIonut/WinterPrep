#include "game.h"
static Dye dyeFrom(const J& j) { return j.isArr() ? Dye{j.at(0).i(), j.at(1).i(), j.at(2).i()} : Dye{}; }
void Game::player(const J& p) {
  PView& q = players[p["id"].str()];
  q.id = p["id"].str();
  q.name = p["name"].str();
  q.color = p["color"].i();
  q.hair = p["hair"].i();
  q.on = (bool)p["on"];
  q.ch = p["ch"].str();
  q.pack = p["pk"].i();
  q.skis = p["sk"].str();
  for (int i = 0; i < SLOTS; i++) q.eq[i] = p["eq"].at(i).str();
  for (int i = 0; i < WORN; i++) q.dy[i] = dyeFrom(p["dy"].at(i));
  if (q.id == me) learn();
}
void Game::learn() {
  const PView* p = my();
  pw = powers(p ? p->ch : "", perks);
  dressed(pw, eq);
}
void Game::apply(const J& m) {
  const Str& k = m["m"].str();
  if (!ready && k != "init") return;
  if (k == "inv" || k == "st" || k == "cont" || k == "sx") stockT = -1;
  old.reset();
  auto skills = [&](const J& s) {
    xp = s["xp"].num();
    perks.clear();
    for (const auto& [i, n] : s["perks"].fields()) perks[i] = n.i();
    learn();
  };
  auto strs = [](const J& l) {
    std::vector<Str> o;
    for (const J& s : l.items()) o.push_back(s.str());
    return o;
  };
  if (k == "init") {
    seed = m["seed"].i();
    const int gen = m["gen"].i(25);
    if (!world || world->seed != seed || world->gen != gen) world = std::make_shared<World>(seed, gen);
    st = std::make_unique<WorldState>(world.get());
    diff = m["diff"].str();
    me = m["you"].str();
    t = m["t"].num();
    day = m["day"].num(DAY);
    force = skyFrom(m["force"].str());
    if (m["force"].isNull()) force = Sky::None;
    for (const J& n : m["nodes"].items()) st->nodes[n.at(0).i()] = NodeState::from(n.at(1));
    for (const J& s : m["structs"].items()) st->add(Struct::from(s));
    for (const J& g : m["items"].items()) {
      Ground q = Ground::from(g);
      st->items[q.id] = q;
    }
    players.clear();
    mobs.clear();
    for (const J& p : m["players"].items()) player(p);
    goals = strs(m["goals"]);
    runes = strs(m["runes"]);
    lore.clear();
    for (const J& n : m["lore"].items()) lore.push_back(n.i());
    skills(m["skills"]);
    won = (bool)m["won"];
    x = m["at"].at(0).num();
    z = m["at"].at(1).num();
    y = fy = m["at"].at(2).num();
    h = m["h"].i();
    dead = (bool)m["dead"];
    w = weatherAt(seed, t, force);
    sunk = {};
    st->snow.load(m["snow"]);
    ready = true;
  } else if (k == "pl") player(m["p"]);
  else if (k == "snow") {
    const auto& l = m["c"].items();
    for (size_t i = 0; i + 1 < l.size(); i += 2)
      if (const int q = l[i].i(-1); q >= 0 && q < SnowField::N * SnowField::N) {
        st->snow.dents[q] = {(float)(l[i + 1].num() / 100), (float)st->snow.fallen};
        st->snow.changed[q] = 1;
      }
    st->snow.version++;
  } else if (k == "sunk") {
    if (m["on"]) {
      sunk = {true, m["x"].num(), m["z"].num(), m["ex"].num(), m["ez"].num(), 0, 0};
      vx = vz = 0;
      dodge = 0;
      ski = false;
    } else sunk.on = false;
  } else if (k == "node") {
    if (m["d"].isNull()) st->nodes.erase(m["id"].i());
    else st->nodes[m["id"].i()] = NodeState::from(m["d"]);
  } else if (k == "st") {
    Struct s = Struct::from(m["s"]);
    if (const Struct* o = st->get(s.id)) old = std::make_unique<Struct>(*o);
    if (s.hasInv) conts["s" + std::to_string(s.id)] = s.inv;
    st->add(std::move(s));
  } else if (k == "sx") {
    if (const Struct* o = st->get(m["id"].i())) {
      old = std::make_unique<Struct>(*o);
      st->remove(o->id);
    }
  } else if (k == "fire") {
    if (Struct* s = st->get(m["id"].i())) {
      s->fuel = m["f"].num();
      s->hot = m["h"].num(1);
      if (m["ck"].size()) {
        std::vector<Spit> l;
        for (const J& q : m["ck"].items()) l.push_back(Spit::from(q));
        s->ck = std::move(l);
      }
    }
  } else if (k == "fuel") {
    if (Struct* s = st->get(m["id"].i())) s->fuel = m["f"].num();
  } else if (k == "it") {
    Ground g = Ground::from(m["g"]);
    oldItem = st->items.count(g.id);
    st->items[g.id] = g;
  } else if (k == "ix") {
    oldItem = st->items.erase(m["id"].i()) > 0;
  } else if (k == "im") {
    auto i = st->items.find(m["id"].i());
    if (i != st->items.end()) {
      i->second.x = m["x"].num();
      i->second.z = m["z"].num();
      i->second.y = m["y"].num();
      i->second.high = i->second.y != 0;
    }
  } else if (k == "inv") {
    inv = invFrom(m["inv"]);
    qv = invFrom(m["qv"]);
    for (int i = 0; i < 2; i++) am[i] = m["am"].at(i).str();
    invN++;
    for (int i = 0; i < SLOTS; i++) eq[i] = Stack::from(m["eq"][EQUIP[i]]);
    kg = m["kg"].num();
    cap = m["cap"].num();
    pack = m["pk"].i();
    learn();
  } else if (k == "cont" || k == "open") {
    conts[m["id"].str()] = invFrom(m["inv"]);
    if (k == "open") onlyOf = m["only"].str();
  } else if (k == "skills") skills(m["s"]);
  else if (k == "camp") {
    tasks.clear();
    marks.clear();
    mates.clear();
    for (const J& q : m["tasks"].items()) tasks.push_back({q.at(0).i(), q.at(1).i(), q.at(2).i(), q.at(3).str(), q.at(4).num()});
    for (const J& q : m["marks"].items()) marks.push_back({q.at(0).str(), q.at(1).num(), q.at(2).num(), q.at(3).num(), q.at(4).str()});
    for (const J& q : m["mates"].items()) mates.push_back({q.at(0).i(), (bool)q.at(1), (bool)q.at(2)});
  } else if (k == "job") {
    const J& j = m["j"];
    job = {};
    if (!j.isNull()) job = {true, j["r"].str(), j["d"].num(1), j["n"].i(), 0};
  } else if (k == "warp") {
    x = m["x"].num();
    z = m["z"].num();
    fy = m["y"].isNull() ? st->stand(x, z, fy) : m["y"].num();
    if (m["alive"]) {
      dead = false;
      sunk.on = false;
    }
    if (!m["soft"]) vx = vz = 0;
  } else if (k == "shove") {
    if (dodge <= 0) {
      shx = clamp(shx + m["x"].num(), -11, 11);
      shz = clamp(shz + m["z"].num(), -11, 11);
    }
  } else if (k == "field") {
    field.clear();
    for (const auto& [i, n] : m["k"].fields()) field[i] = n.i();
  } else if (k == "saga") {
    saga.clear();
    for (const auto& [i, n] : m["k"].fields()) saga[i] = n.i();
  } else if (k == "boss") {
    const int id = m["id"].i();
    if (m["on"]) foes[id] = {m["k"].str(), m["name"].str(), m["title"].str(), 1, 0, 0, false, 0, (bool)m["side"]};
    else foes.erase(id);
  } else if (k == "bossx") {
    auto i = foes.find(m["id"].i());
    if (i != foes.end()) {
      Foe& f = i->second;
      f.hp = m["h"].num();
      f.phase = m["p"].i();
      f.poise = m["s"].num();
      f.stun = (bool)m["st"];
      f.arms = m["arms"].i();
    }
  } else if (k == "sleep") {
    sleeping = (bool)m["on"];
    until = 0;
    x = m["x"].num();
    z = m["z"].num();
    if (sleeping) {
      r = m["r"].num();
      bedY = m["y"].num();
    } else fy = y = m["y"].num();
    sit = 0;
  } else if (k == "until") until = m["t"].num();
  else if (k == "sauna") {
    bath.id = m["id"].i();
    if (bath.id) bath = {bath.id, m["h"].num(), m["s"].num(), m["f"].num(), m["g"].num(), (bool)m["lit"], m["w"].i()};
  } else if (k == "dead") {
    dead = true;
    sleeping = false;
  } else if (k == "goal") goals = strs(m["done"]);
  else if (k == "lore") {
    if (!has(lore, m["n"].i())) lore.push_back(m["n"].i());
  } else if (k == "rune") {
    if (!has(runes, m["id"].str())) runes.push_back(m["id"].str());
  } else if (k == "win") won = true;
  else if (k == "fish") {
    const Str& s = m["st"].str();
    if (s == "wait") fish = {true, s, 0, m["x"].num(), m["z"].num()};
    else if (s == "bite" && fish.on) {
      fish.st = s;
      fish.t = 0;
    } else if (s == "end") fish.on = false;
  }
  tell(m);
}
void Game::snap(const J& s, double now) {
  if (!ready) return;
  t = s["t"].num();
  speed = s["v"].i(1);
  if (s["s"].isArr()) {
    st->snow.deep = s["s"].at(0).num();
    st->snow.fallen = s["s"].at(1).num();
    st->snow.gale = s["s"].at(2).num();
  }
  force = s["k"].isNull() ? Sky::None : skyFrom(s["k"].str());
  const double then = s["c"].isNull() ? now : clock.here(now, s["c"].num());
  for (const J& q : s["p"].items()) {
    auto i = players.find(q.at(0).str());
    if (i == players.end()) continue;
    PView& p = i->second;
    {
      const double x_ = q.at(1).num(), z_ = q.at(2).num(), told = q.at(7 + VITS).num();
      const bool fresh = told != p.told, far = !p.path.b.empty() && dist(p.path.b.back().x, p.path.b.back().z, x_, z_) > .02;
      if (fresh) p.path.push(p.clock.here(now, told), x_, z_, q.at(3).num());
      else if (far || p.path.b.empty()) p.path.push(now, x_, z_, q.at(3).num()); // put there by the camp, not by their own feet
      p.told = told;
    }
    p.a = q.at(4).str();
    p.heldU = q.at(5).str();
    p.held = p.heldU.substr(0, p.heldU.find(':'));
    p.f = q.at(6).i();
    for (int k = 0; k < VITS; k++) p.v[k] = q.at(7 + k).num();
    p.known = true;
    if (p.id == me && (std::fabs(stam - p.v[V_STAM]) > 14 || !moving)) stam = lrp(stam, p.v[V_STAM], .5);
  }
  for (const J& e : s["e"].items()) {
    MView& m = mobs[e.at(0).i()];
    if (!m.id) {
      m.id = e.at(0).i();
      m.k = e.at(1).str();
      m.d = D.mobs.get(m.k);
      m.x = e.at(2).num();
      m.z = e.at(3).num();
      m.r = e.at(4).num();
    }
    m.path.push(then, e.at(2).num(), e.at(3).num(), e.at(4).num());
    m.a = e.at(5).str();
    m.hp = e.at(6).num();
    m.seen = now;
    m.up_ = e.at(7).num();
    if (!m.known || !m.d || m.d->brain != "bird") m.alt = m.up_;
    m.known = true;
    m.own = m.k == "sled" || m.k == "dogsled" ? m.a : e.at(8).str();
    m.hitch = m.k == "dog" ? e.at(9).i() : 0;
    if (m.k == "sled" || m.k == "dogsled")
      if (const Str& u = e.at(9).str(); u != m.ups) {
        m.ups = u;
        m.up.clear();
        for (size_t i = 0; i < u.size();) {
          const size_t j = std::min(u.find(',', i), u.size());
          m.up.push_back(u.substr(i, j - i));
          i = j + 1;
        }
      }
    if (m.k == "dogsled") {
      if (m.a == me && !me.empty()) {
        if (!ride) glide = std::hypot(vx, vz);
        ride = m.id;
        haul = atof(e.at(8).str().c_str());
      } else if (ride == m.id) ride = 0;
    }
  }
  if (ride && !mobs.count(ride)) ride = 0;
  for (auto i = mobs.begin(); i != mobs.end();)
    if (now - i->second.seen > .7 || !i->second.d) i = mobs.erase(i);
    else ++i;
}
const std::unordered_map<Str, int>& Game::stock(double now) {
  if (stockT >= 0 && now - stockT < .22 && now >= stockT) return stockV;
  stockT = now;
  stockV.clear();
  auto add = [&](const Inv& v) {
    for (const Stack& s : v)
      if (s) stockV[s.i] += s.n;
  };
  add(inv);
  if (quivered()) add(qv);
  st->structsNear(x, z, 14, [&](const Struct& s) {
    if (s.hasInv && s.t != "crate" && s.t != "backpack") add(s.inv);
  });
  for (const auto& [id, m] : mobs)
    if ((m.k == "sled" || m.k == "dogsled") && dist(m.x, m.z, x, z) < 14) {
      auto c = conts.find("e" + std::to_string(id));
      if (c != conts.end()) add(c->second);
    }
  return stockV;
}
bool Game::station(const Str& at, const Str& up) const {
  if (at.empty()) return true;
  bool ok = false;
  st->structsNear(x, z, 4.8, [&](const Struct& s) {
    if (serves(s.d->station, at) && std::fabs(s.y - fy) < 1.6 && (at != "fire" || s.lit) && (up.empty() || has(s.up, up))) ok = true;
  });
  if (!up.empty()) return ok;
  if (at == "fire")
    st->structsNear(x, z, 7, [&](const Struct& s) {
      if (s.t == "varde" && s.lit) ok = true;
    });
  return ok;
}
void Game::simmer(double dt) {
  st->structsNear(x, z, 26, [&](Struct& s) {
    if (s.lit && !s.ck.empty()) roast(s, dt);
  });
}
/** movement: mx,mz desired world direction, run flag */
/** standing on the runners. The dogs turn when they have room to, and they do not stop at once */
void Game::sledge(double dt, double mx, double mz, bool run) {
  const double l = std::hypot(mx, mz);
  ice = st->onIce(x, z) && fy < .4;
  ski = false;
  dodge = 0;
  running = false;
  deep = 0;
  const double sn = ice ? 0 : st->drift(x, z);
  const bool snowy = ice || sn > .03;
  slick = lrp(slick, snowy ? 1 : 0, 1 - std::exp(-dt * 3));
  snowHere = sn;
  const double hw = std::sin(r), hc = std::cos(r);
  double want = 0;
  if (l > .01) {
    const double off = wrapPi(std::atan2(mx, mz) - r), rate = lrp(3.1, 1.45, clamp(glide / 11));
    r = wrapPi(r + clamp(off, -rate * dt, rate * dt));
    want = std::fabs(off) > 2.4 ? 2.2 : 1;
    double shod = 1;
    if (auto s = mobs.find(ride); s != mobs.end())
      for (const Str& u : s->second.up) shod += D.upg[u].glide;
    want = shod *
           (haul < 1.2   ? 7.6
            : haul < 2.3 ? 10.8
            : haul < 4.6 ? 12.2
                         : 13.4) *
           std::min(1., .4 + haul * .62) * (run ? 1.12 : 1) * (std::fabs(off) > 2.2 ? .35 : 1 - .25 * std::min(1., std::fabs(off) / 1.6));
  }
  {
    const double q = (st->ground(x - hw * 1.2, z - hc * 1.2) - st->ground(x + hw * 1.2, z + hc * 1.2)) / 2.4;
    want *= clamp(1 + q * 1.15, .42, 1.3);
    want *= lrp(.3, 1, slick);
    want /= 1 + std::max(0., sn - .5) * 1.1;
  }
  glide = lrp(glide, want, 1 - std::exp(-dt * (want > glide ? .95 : l > .01 ? 1.5 : 1.15)));
  if (glide < .06 && l <= .01) glide = 0;
  const double ox = x, oz = z;
  const double nx = std::sin(r), nz = std::cos(r);
  const Pos p = st->move(x, z, nx * glide * dt + shx * dt, nz * glide * dt + shz * dt, .42, false, fy);
  shx *= std::exp(-dt * 6.5);
  shz *= std::exp(-dt * 6.5);
  x = p.x;
  z = p.z;
  fy = p.y;
  {
    const double ax = x + nx * 1.5, az = z + nz * 1.5;
    const Vec2d c = st->collide(ax, az, .4, false, fy);
    const double e = dist(c.x, c.z, ax, az);
    if (e > .02) {
      const Pos q = st->move(x, z, c.x - ax, c.z - az, .42, false, fy);
      x = q.x;
      z = q.z;
      fy = q.y;
      glide *= std::exp(-dt * 6 * std::min(1., e * 4));
    }
  }
  moving = std::hypot(x - ox, z - oz) / std::max(dt, 1e-3);
  if (moving < glide * .4) glide = lrp(glide, moving, 1 - std::exp(-dt * 8));
  vx = nx * glide;
  vz = nz * glide;
  if (sn > .13) st->snow.tread(*st, x, z, .5, clamp(moving * dt * .5, 0, .6), std::max(.1, st->snow.fresh(*st, x, z) - .1));
  y = lrp(y, fy, 1 - std::exp(-dt * (ski || ride ? 60 : 16))); // quick on a slope: the eye must not be left behind in the snow
  if (std::fabs(y - fy) > 2) y = fy;
}
void Game::move(double dt, double mx, double mz, bool run, double trail, bool act) {
  if (ride && !sunk.on && !(world->open(x, z) && !st->floorAt(x, z))) return sledge(dt, mx, mz, run);
  glide = 0;
  if (sunk.on) {
    sunk.t += dt;
    const Str an = my() ? my()->a : Str();
    if (an == "climbout") sunk.climb += dt;
    const double k = smooth(.25, 1.55, sunk.climb), a0 = std::atan2(sunk.ex - sunk.x, sunk.ez - sunk.z),
                 lean = .72 * smooth(.7, 1.2, sunk.t);
    x = lrp(sunk.x + std::sin(a0) * lean, sunk.ex, k);
    z = lrp(sunk.z + std::cos(a0) * lean, sunk.ez, k);
    r += wrapPi(a0 - r) * (1 - std::exp(-dt * 9));
    y = fy = 0;
    vx = vz = 0;
    moving = 0;
    running = false;
    a = sunk.climb > 0 ? "climbout" : sunk.t < .9 ? "plunge" : "hang";
    return;
  }
  const double l = std::hypot(mx, mz), warm = vit(V_WARM, 90);
  dodge = std::max(0., dodge - dt);
  puff = std::max(0., puff - dt);
  deep = world->open(x, z) && !st->floorAt(x, z) && fy < .4 ? -world->height(x, z) : 0;
  if (swimming()) ski = false;
  ice = st->onIce(x, z) && fy < .4 && deep <= 0;
  const bool fl = st->decked(x, z, fy), step = st->climbing(x, z, fy);
  if (ski && fl) ski = false;
  {
    const bool snowy = ice || st->drift(x + vx * .12, z + vz * .12) > .035;
    slick = ski ? lrp(slick, snowy ? 1 : 0, 1 - std::exp(-dt * (snowy ? 5 : 2.6))) : 1;
  }
  double sp = 0;
  const bool can = run && stam > 3 && !act;
  sk = {};
  if (ski)
    if (const Stack* q = skisOf(inv, h)) sk = gear(*q);
  wx = l > .01 ? mx / l : 0;
  wz = l > .01 ? mz / l : 0;
  if (l > .01) {
    const double ux = mx / l, uz = mz / l;
    if (ski) {
      sp = (can ? 8.4 : 5.8) * (1 + fx(Fx::ski) + sk.glide + sk.haste);
      const double g = (st->ground(x - ux * .8, z - uz * .8) - st->ground(x + ux * .8, z + uz * .8)) / 1.6;
      const double up = std::min(.75, sk.climb);
      sp *= g > 0 ? std::min(1.75 + sk.glide, 1 + g * 1.3) : std::max(.5 + .35 * up, 1 + g * 1.3 * (1 - up));
      sp = lrp(1.55, sp, slick);
    } else {
      const double soft = std::min(1., fx(Fx::deep) + (!eq[FEET] ? 0 : eq[FEET].i == "snowshoes" ? .8 : 0));
      const double deep = fl || ice ? 1.06 : lrp(.76 + .3 * soft, 1.06, clamp(trail * 1.5));
      sp = (can ? 5.7 : 3.55) * deep * (step ? .68 : 1);
      const double g = st->ground(x + ux * .5, z + uz * .5) - st->ground(x - ux * .5, z - uz * .5);
      if (!fl) sp *= g > 0 && count("iceaxe") ? clamp(1 - g * .2, .75, 1) : clamp(1 - g * .55, .5, 1.1);
    }
    {
      const double u0 = mx / l, w0 = mz / l;
      snowHere = fl || ice || deep > 0 ? 0 : st->drift(x, z);
      snowNext = fl || ice || deep > 0 ? 0 : st->drift(x + u0 * .4, z + w0 * .4);
      const double soft = std::min(1., fx(Fx::deep) + (eq[FEET] && eq[FEET].i == "snowshoes" ? .7 : 0)),
                   d = std::max(snowNext, snowHere * .6),
                   e = ski ? std::max(0., d - .55) * (sk.buoy > 0 ? .12 : .8) : std::max(0., d * (1 - .75 * soft) - .13) * 2.3;
      sp /= 1 + e;
      if (!ski && d * (1 - .75 * soft) > 1.05) sp *= .5;
    }
    if (kg > cap) sp *= std::max(.4, .58 - (kg - cap) / std::max(20., cap) * .25);
    if (warm < 25) sp *= .85;
    if (has(runes, "raidho")) sp *= 1.08;
    if (f & F_SNEAK) sp *= .5;
    if (act) sp *= .22;
    if (swimming()) sp = (can ? 2.7 : 1.75) * (kg > cap ? .55 : 1) * (1 + fx(Fx::swim) * .2) * (vit(V_DIP, 0) > 85 ? .6 : 1);
    else if (deep > .1) sp *= lrp(.9, .5, deep / .95);
    double quick = 0;
    for (const Stack& q : eq)
      if (q) quick += gear(q).haste;
    sp *= 1 + fx(Fx::speed) + quick;
    for (const auto& [i, m] : mobs)
      if (m.k == "sled" && m.a == me)
        for (const Str& u : m.up) sp *= 1 + D.upg[u].glide * .5;
  }
  const double tx = l > .01 ? mx / l * sp : 0, tz = l > .01 ? mz / l * sp : 0,
               k = 1 -
                   std::exp(-dt *
                            (ski   ? lrp(8, 2.4 * std::max(.6, 1 + .4 * sk.carve) * (std::hypot(vx, vz) < sp ? 1 + .5 * sk.push : 1), slick)
                             : ice ? eq[FEET] && gear(eq[FEET]).carve > 0 ? 11 : 4.5
                                   : 13));
  vx = lrp(vx, tx, k);
  vz = lrp(vz, tz, k);
  double ax = vx, az = vz;
  if (dodge > 0) {
    const double T = ski ? hopTime(sk.hop) : .42, k = std::min(1., dodge / T);
    const double q = ski ? (9.4 + 1.8 * sk.hop) * (.5 + .5 * k) : 8.6 * k;
    ax = std::sin(dr) * q;
    az = std::cos(dr) * q;
    if (ski) { /* skis keep what the jump gave them */
      vx = ax * .85;
      vz = az * .85;
    }
  }
  if (std::fabs(shx) + std::fabs(shz) > .05) {
    ax += shx;
    az += shz;
    const double e = std::exp(-dt * 6.5);
    shx *= e;
    shz *= e;
  } else shx = shz = 0;
  if (l <= .01) snowHere = snowNext = fl || ice || deep > 0 ? 0 : st->drift(x, z);
  const double ox = x, oz = z;
  const Pos p = st->move(x, z, ax * dt, az * dt, .3, false, fy);
  x = p.x;
  z = p.z;
  fy = p.y;
  moving = std::hypot(x - ox, z - oz) / std::max(dt, 1e-3);
  if (snowHere > .13 && !fl) {
    const bool sh = eq[FEET] && eq[FEET].i == "snowshoes";
    st->snow.tread(*st, x, z, ski ? .35 : .48,
                   clamp(std::hypot(x - ox, z - oz) * (ski  ? .5
                                                       : sh ? .35
                                                            : 1.05),
                         0, .6),
                   ski  ? std::max(.1, st->snow.fresh(*st, x, z) - .09)
                   : sh ? .22
                        : .1);
  }
  running = can && l > .01 && moving > 1.5;
  if (ski && slick < .4) running = false;
  if (running) stam = std::max(0., stam - dt * (ski ? 4.5 * poled(sk.push) : 8.5));
  else if (swimming()) stam = std::max(0., stam - dt * (l > .01 ? 2.6 : 1.1));
  y = lrp(y, fy, 1 - std::exp(-dt * (ski || ride ? 60 : 16))); // quick on a slope: the eye must not be left behind in the snow
  if (std::fabs(y - fy) > 2) y = fy;
}
void Game::report(double now) {
  if (now - lastSend < .05 || !link) return;
  lastSend = now;
  f = (running ? F_RUN : 0) | (ski ? F_SKI : 0) | (ride ? F_RIDE : 0) | (dodge > .04 ? F_DODGE : 0) | (f & F_SNEAK);
  link->state({r2(x), r2(z), r2(fy), r2(r), a, h, f, r3(now)});
}
void Game::interp(double now) {
  const double t = now - .15;
  for (auto& [id, p] : players)
    if (p.on) p.path.sample(t, p.x, p.z, p.r);
  const double k = 1 - std::exp(-clamp(now - interpT, 0, .2) * 9);
  interpT = now;
  for (auto& [id, m] : mobs) {
    m.path.sample(t, m.x, m.z, m.r);
    if (m.alt != m.up_) { // birds rise and sink in one line, not by the steps of the messages
      m.alt = lrp(m.alt, m.up_, k);
      if (std::fabs(m.alt - m.up_) < .03) m.alt = m.up_;
    }
  }
  // dogs in harness run before the sled as it is drawn, not as it was a moment ago
  for (const auto& [sid, s] : mobs) {
    if (s.k != "dogsled" || s.a.empty()) continue;
    double px = x, pz = z, pr = r, sp = glide;
    if (s.a != me) {
      auto p = players.find(s.a);
      if (p == players.end()) continue;
      px = p->second.x;
      pz = p->second.z;
      pr = p->second.r;
      sp = 0;
    }
    std::vector<MView*> l;
    for (auto& [id, m] : mobs)
      if (m.hitch == sid) l.push_back(&m);
    const double sn = std::sin(pr), cs = std::cos(pr);
    for (size_t i = 0; i < l.size(); i++) {
      MView& m = *l[i];
      const double f = 4.1 + (i / 2) * 1.35,
                   side = (i == l.size() - 1 && l.size() % 2) ? 0
                          : i % 2                             ? .42
                                                              : -.42,
                   bend = std::sin(now * 2.1 + i * 2) * .06;
      const double tx = px + sn * f + cs * (side + bend), tz = pz + cs * f - sn * (side + bend);
      if (dist(tx, tz, m.x, m.z) > 9) continue;
      if (m.lag > 0 && now - m.lag < .25) {
        const double k = 1 - std::exp(-(now - m.lag) * 11);
        m.dx += (tx - px - m.dx) * k;
        m.dz += (tz - pz - m.dz) * k;
      } else {
        m.dx = m.x - px;
        m.dz = m.z - pz;
      }
      m.lag = now;
      m.x = px + m.dx;
      m.z = pz + m.dz;
      m.r = pr;
      if (s.a == me) m.a = sp > 4.6 ? "run" : sp > 1.9 ? "trot" : sp > .35 ? "walk" : "idle";
    }
  }
}
/** what E would act on. aim is the facing or cursor direction */
Aim Game::target(double aim, double cx, double cz) const {
  Aim best;
  double bs = 1e9;
  auto in_ = [](const Str& k) {
    return k == "sled" || k == "dogsled" || k == "cat" || k == "elkhound" || k == "forestcat" || k == "dog" || k == "sami" ||
           k == "pedlar" || k == "crew";
  };
  if (busy() || fish.on) return best;
  auto attempt = [&](Aim q, double r, double w = 0) {
    const double d = dist(x, z, q.x, q.z);
    if (d > r) return;
    const double a = std::fabs(wrapPi(std::atan2(q.x - x, q.z - z) - aim)),
                 s = d + (d > .5 ? a * .7 : 0) + std::min(2., dist(cx, cz, q.x, q.z)) * .8 + w;
    if (s < bs) {
      bs = s;
      best = std::move(q);
    }
  };
  if (fy < st->ground(x, z) + 1)
    world->near(x, z, 2.6, [&](const Node& n) {
      if (!n.d->tool.empty() || st->gone(n.id)) return;
      attempt({Aim::NodeT, n.id, "", n.x, n.z, n.y + .6, "Gather", "", n.d->name}, 2.5);
    });
  for (const auto& [id, g] : st->items) {
    if (std::fabs(g.x - x) >= 2.7 || std::fabs(g.z - z) >= 2.7) continue;
    const double gy = g.high ? g.y : st->ground(g.x, g.z);
    if (std::fabs(gy - fy) < (g.high ? 1.7 : 2.3) && dist(g.x, g.z, x, z) < 2.6 && !st->apart(x, z, fy, g.x, g.z, gy))
      attempt({Aim::ItemT, id, "", g.x, g.z, gy + .4 + (g.high ? 0 : st->drift(g.x, g.z)), "Take", "",
               ITEM(g.i).name + (g.n > 1 ? " ×" + std::to_string(g.n) : "")},
              2.6, -.25);
  }
  st->structsNear(x, z, 5.6, [&](const Struct& s) {
    if (std::fabs(s.y - fy) > 1.8) return;
    Str a, b;
    if (verb(s, a, b) && !(dist(s.x, s.z, x, z) < 5.6 && st->apart(x, z, fy, s)))
      attempt({Aim::StructT, s.id, "", s.x, s.z, s.y + (s.d->kind == Kind::Edge ? 1.5 : .9), a, b,
               s.t == "sign" && !s.text.empty() ? s.text : titleOf(s)},
              s.t == "whale"                        ? 5.4
              : s.t == "varde" || s.t == "lifeboat" ? 3.4
                                                    : 2.7,
              isDoor(s.t) ? -.3 : 0);
  });
  for (const auto& [id, m] : mobs) {
    if (dist(m.x, m.z, x, z) > 3.6 || !in_(m.k)) continue;
    const double gy = st->ground(m.x, m.z);
    if (st->apart(x, z, fy, m.x, m.z, gy)) continue;
    if (m.k == "sled") attempt({Aim::MobT, id, "", m.x, m.z, gy + .7, m.a == me ? "Let go" : "Pull", "Open", "Pulk sled"}, 2.6, .2);
    else if (m.k == "dogsled") {
      if (m.a.empty() || m.a == me)
        attempt({Aim::MobT, id, "", m.x, m.z, gy + .8, m.a == me ? "Step off" : "Drive", "Open", "Dog sled"}, 3, m.a == me ? -1 : .1);
    } else if (m.k == "cat" && (m.own.empty() || m.own == me))
      attempt({Aim::MobT, id, "", m.x, m.z, gy + .6, "Scratch behind the ear", "Stay or follow", "Forest cat"}, 2.2, .9);
    else if (m.k == "elkhound" || m.k == "forestcat") {
      if (m.a != "die")
        attempt({Aim::MobT, id, "", m.x, m.z, gy + .9, m.k == "forestcat" ? "Offer fish" : "Offer food", "", m.d->name}, 3.4, .3);
    } else if (m.k == "dog" && (m.own.empty() || m.own == me))
      attempt({Aim::MobT, id, "", m.x, m.z, gy + 1, "Pet", "Stay or follow", "Husky"}, 2.2, .9);
    else if (m.k == "sami") attempt({Aim::MobT, id, "", m.x, m.z, gy + 2, "Talk and trade", "", "Áilu"}, 3.4, -.5);
    else if (m.k == "pedlar") attempt({Aim::MobT, id, "", m.x, m.z, gy + 2, "See the wares", "", "Jon the pedlar"}, 3.2, -.5);
    else if (m.k == "crew") {
      const int c = atoi(m.own.c_str());
      if (m.a != "sleep" && c >= 0 && c < (int)D.crew.size())
        attempt(
            {Aim::MobT, id, "", m.x, m.z, gy + 2, "Talk", "", c < (int)mates.size() && mates[c].state ? D.crew[c].name : Str("A survivor")},
            2.8, .1);
    }
  }
  for (const auto& [id, p] : players)
    if (id != me && p.down() > 0)
      attempt({Aim::PlayerT, 0, id, p.x, p.z, st->ground(p.x, p.z) + .8, "Pull to their feet", "", p.name}, 3, -2);
  if (!best && ice && (tool() == "axe" || tool() == "pick")) {
    const double ix = x + std::sin(aim) * 1.3, iz = z + std::cos(aim) * 1.3;
    if (st->onIce(ix, iz) && world->ice(ix, iz, t) > .7) return {Aim::IceT, 0, "", ix, iz, .3, "Cut a fishing hole", "", "Ice"};
  }
  if (!best && !swimming())
    for (double d : {1.1, 2., 2.9}) {
      const double ix = x + std::sin(aim) * d, iz = z + std::cos(aim) * d;
      if (!world->open(ix, iz) || st->floorAt(ix, iz)) continue;
      const bool sea = world->onFjord(ix, iz);
      if (tool() == "rod") {
        const double k = d + 1.4;
        return {Aim::IceT, 2, "", x + std::sin(aim) * k, z + std::cos(aim) * k, .3, "Cast the line", "", sea ? "Open sea" : "Open water"};
      }
      if (!sea) return {Aim::IceT, 1, "", ix, iz, .3, "Drink", "", "Open water"};
      break;
    }
  return best;
}
bool Game::verb(const Struct& s, Str& a, Str& b) const {
  const BuildDef& d = *s.d;
  if (homeVerb(s, *st, inv, h, a, b)) return true;
  if (d.hasFire) {
    if (s.ever) return false;
    const bool cooks = d.station == "fire";
    if (s.lit) {
      a = cooks ? "Tend and cook" : "Add fuel";
      b = s.has("kettle") && !shift ? "Take hot water" : "Fill up";
    } else {
      a = cooks ? s.fuel > 0 || s.emb > 0 ? "Light" : "Lay a fire" : s.fuel > 0 || s.emb > 0 ? "Light" : "Lay and light";
      b = "Fill up";
    }
    if (d.cat == "Camp" && !s.lit) b = "Pack up";
    return true;
  }
  if (d.cat == "Camp" && !s.ever) {
    b = "Pack up";
    a = s.t == "beartrap" && s.full ? Str() : d.use;
    if (a.empty()) std::swap(a, b);
    return true;
  }
  if (isDoor(s.t)) {
    a = s.open ? "Close" : "Open";
    return true;
  }
  if (s.t == "fishtrap") {
    a = s.n ? fmt("Take %d fish", s.n) : "Check";
    return true;
  }
  if (s.t == "runestone") {
    a = "Read the runes";
    return !has(runes, s.rune);
  }
  if (s.t == "varde") {
    a = fmt("Stack wood (%d/8 logs, %d/2 resin)", (int)s.wood, (int)s.resin);
    return !s.lit;
  }
  if (s.t == "icehole") {
    a = tool() == "rod" ? "Fish" : "Needs a rod in hand";
    return true;
  }
  if (d.rack) {
    bool dry = false;
    for (const Hang& q : s.h)
      if (t >= q.t) dry = true;
    a = dry ? "Take dried food" : !s.h.empty() ? "Drying…" : "Hang meat or fish";
    return true;
  }
  if (s.t == "snare") {
    a = s.full ? "Take the hare" : "Check";
    return true;
  }
  if (s.hasInv || d.inv) {
    a = s.t == "crate" || s.t == "backpack" ? "Search" : "Open";
    return true;
  }
  a = d.use;
  return !a.empty();
}
bool Game::handy() const {
  bool ok = false;
  if (!st) return false;
  st->structsNear(x, z, 5, [&](const Struct& q) {
    if (q.t == "board") ok = true;
  });
  for (const auto& [id, m] : mobs)
    if ((m.k == "sami" || m.k == "crew") && dist(m.x, m.z, x, z) < 5) ok = true;
  return ok;
}
