/** People and animals: where they are, what they do, their steps, fires. */
#include "view_in.h"
static double pickN(const Str& k, std::initializer_list<std::pair<const char*, double>> l, double d) {
  for (const auto& q : l)
    if (k == q.first) return q.second;
  return d;
}
// ---------------------------------------------------------------- people and animals
void View::foot(const Str& key, double x, double z, double r0, double moved, const Str& kind, bool run, double y, const Actor* body) {
  WorldState& st = *g.st;
  double& a = steps[key];
  auto say = [&](const char* s) {
    if (onStep) onStep(s, x, z, run);
  };
  const bool beat = kind == "human" && body && body->stepping();
  if (beat) {
    double& last = steps[key + "f"];
    const double f = body->footfall() + 1;
    a = f != last && last ? 9 : 0;
    last = f;
    moved = 0;
  }
  const bool load = beat && body->burden > .5;
  if (st.decked(x, z, y)) {
    a += moved;
    if (a > .8) {
      a = 0;
      say(load ? "woodheavy" : "wood");
    }
    return;
  }
  const double c = std::cos(r0), s0 = std::sin(r0);
  a += moved;
  if (kind == "ski") {
    for (int s : {-1, 1}) tracks.stamp(x + c * .12 * s, z - s0 * .12 * s, .06, .5, r0, 170);
    tracks.tread(x, z, 2);
    if (a > 2.6) {
      a = 0;
      say("ski");
    }
    return;
  }
  if (kind == "clomp") {
    if (a > .5) {
      a = 0;
      say("clomp");
    }
    return;
  }
  if (kind == "sled") {
    for (int s : {-1, 1}) tracks.stamp(x + c * .33 * s, z - s0 * .33 * s, .07, .4, r0, 190);
    tracks.tread(x, z, 2);
    return;
  }
  const double stride = pickN(
      kind, {{"hare", .5},      {"fox", .4},        {"wolf", .5},       {"troll", 1.6}, {"moose", .8}, {"bear", .7},  {"reindeer", .6},
             {"polarbear", .8}, {"arcticfox", .36}, {"roedeer", .55},   {"stoat", .3},  {"otter", .3}, {"lynx", .5},  {"wolverine", .4},
             {"muskox", .7},    {"dog", .42},       {"ptarmigan", .16}, {"raven", .2},  {"seal", .3},  {"walrus", .4}},
      body ? body->speed < 2     ? .5
             : body->speed < 4.4 ? .88
                                 : 1.25
           : .9);
  if (a < stride) return;
  a = 0;
  if (kind != "human" && onTread && dist(x, z, g.x, g.z) < 40) onTread(kind, x, z, body ? body->speed > 4 : false);
  double& sd = steps[key + "s"];
  sd = sd > 0 ? -1 : 1;
  const bool man = kind == "human", tr = kind == "troll";
  const double w = tr ? .34 : man ? .13 : .1;
  double sx = .07, sz = .1;
  if (tr) {
    sx = .3;
    sz = .42;
  } else if (man) {
    sx = .1;
    sz = .17;
  } else if (kind == "seal" || kind == "walrus") sx = sz = .3;
  else if (in(kind, {"hare", "stoat", "ptarmigan", "raven", "arcticfox"})) {
    sx = .05;
    sz = .08;
  } else if (kind == "polarbear" || kind == "bear") {
    sx = .12;
    sz = .16;
  }
  {
    double px = x + c * w * sd, pz = z - s0 * w * sd;
    if (man && body) {
      const V3 L = body->at("footL"), Rr = body->at("footR"), q = L.y < Rr.y ? L : Rr;
      px = q.x;
      pz = q.z;
    }
    tracks.stamp(px, pz, sx, sz, r0, 235);
  }
  tracks.tread(x, z, tr ? 90 : 26);
  const double sn = st.onIce(x, z) ? 0 : st.drift(x, z);
  if (sn > .2 && (man || sx > .1)) {
    const V3 dir(std::sin(r0), 0, std::cos(r0));
    for (int i = 0; i < (man ? run ? 9 : 5 : 7); i++) {
      Spark q{.8, 1.1 + sn, .10, .22, .6, 0xf4f8fd, .75, 5, 1};
      q.dx = dir.x * 1.4;
      q.dz = dir.z * 1.4;
      fx.emit(i % 3 ? Fx3::Soft : Fx3::Chip, x + dir.x * .25 + (R() - .5) * .4, st.ground(x, z) + sn, z + dir.z * .25 + (R() - .5) * .4, q);
    }
  }
  if (man) {
    const bool ice = st.onIce(x, z);
    const char* ground = "snow";
    if (sn < .035 && !ice) {
      const Soil o = g.world->soil(x, z);
      ground = o.bog > .35                                  ? "mud"
               : o.gravel > .4                              ? "gravel"
               : o.slab > .45                               ? "stone"
               : o.leaf > .4 || g.world->forest(x, z) > .45 ? "leaves"
                                                            : "grass";
    }
    say(ice ? "ice" : sn < .035 ? ground : load ? "heavy" : sn > .28 ? "deep" : "snow");
    if (!ice)
      for (int i = 0; i < (run ? 5 : 2); i++) fx.emit(Fx3::Soft, x, st.ground(x, z) + .06, z, {.6, .6, .1, .28, .5, 0xf2f7fd, .5, 2});
  }
}
static const char* const BLOWS[] = {"chop",    "mine",  "stab", "hammer", "slash", "slash2", "sweep", "thrust",
                                    "thrust2", "throw", "hurl", "fire",   "load",  "hurt",   "dig",   "scoop"};
/** arms: what is carried and how, blows on top, the bow as far as it is drawn */
void View::limbs(Actor& a, const Str& an, const Str& held, int f, double v, double vx, double vz, double dt, const Str& key, bool me,
                 bool pulls) {
  a.moved(vx, vz, dt);
  const Str& t = held.empty() ? Str() : ITEM(held).tool;
  const bool free =
      in(an, {"idle", "walk", "run", "wade", "bow", "aim", "cold"}) || has(std::vector<Str>(std::begin(BLOWS), std::end(BLOWS)), an);
  Str c;
  if (free && !held.empty() && an != "cold") {
    if (t == "spear") c = "h_spear";
    else if (t == "maul" || (t == "axe" && ITEM(held).sweep)) c = "h_two";
    else if (held == "sling") c = v < .4 ? "h_tool" : "";
    else if (t == "bow") c = "h_bow";
    else if (t == "crossbow") c = an == "aim" ? "aim" : "h_xbow";
    else if (t == "torch") c = "h_torch";
    else if (t == "lantern") c = "h_lamp";
    else if (t.empty()) c = "h_item";
    else if (v < 3) c = "h_tool";
  }
  if (free && pulls && c.empty()) c = "h_pull";
  const bool guard = free && (c.empty() || in(c, {"h_tool", "h_torch", "h_lamp", "h_item"})) && a.guarded();
  a.carry(c, guard);
  Strike& s = strikes[key];
  s.t += dt;
  if (!me) {
    bool blow = false;
    for (const char* q : BLOWS)
      if (an == q) blow = true;
    if (blow && (s.a != an || !a.striking())) {
      const double sp = held.empty() ? .48 : ITEM(held).spd ? ITEM(held).spd : .5;
      a.strike(an, std::max(.34, sp + .06));
      s.t = 0;
    }
    if (an == "bow") {
      if (s.a != "bow") s.t = 0;
      a.drawTo(std::min(1., s.t / .8));
    } else if (s.a == "bow") a.drawTo(-1);
    if (f & F_DODGE && !(s.f & F_DODGE)) {
      rollT[key] = f & F_SKI ? -.55 : .46;
      if (!(f & F_SKI)) a.play("roll", .05, 1, true);
    }
  } else {
    if (drawK >= 0) a.drawTo(drawK);
    else if (s.a == "bow") a.drawTo(-1);
    if (g.dodge > 0 && rollT[key] == 0) {
      rollT[key] = g.ski ? -.55 : .46;
      if (!g.ski) a.play("roll", .05, 1, true);
    }
  }
  s.a = me ? (drawK >= 0 ? Str("bow") : an) : an;
  s.f = f;
}
Actor* View::who(PView& p, double dt, bool me) {
  auto& up = actors[p.id];
  if (!up) up = std::make_unique<Actor>("human");
  Actor& a = *up;
  WorldState& st = *g.st;
  const double x = me ? g.x : p.x, z = me ? g.z : p.z;
  const bool ski = me ? g.ski : p.f & F_SKI;
  const Str an = me ? (g.dead ? "dead" : g.sleeping ? "sleep" : g.down() ? "downed" : g.a) : p.a;
  double ro = me ? g.r : p.r;
  const V3 o = a.pos;
  const bool sits = an == "sit" || an == "sitback", lies = an == "sleep", low = an == "sitlow";
  // where they were a moment ago is known, how high that is the land itself says: what they say of their height is newer than where they are seen
  double feet = me ? g.y : p.known ? p.v[V_Y] : st.ground(x, z);
  if (!me && p.known && !lies)
    if (const double h = st.stand(x, z, feet + .9); std::fabs(h - feet) < 3) feet = h;
  const double moved = std::hypot(x - o.x, z - o.z);
  a.seated = sits || low;
  double y = me || std::fabs(feet - o.y) > 2 ? feet : lrp(o.y - steps[p.id + "up"], feet, 1 - std::exp(-dt * (ski ? 60 : 16)));
  if (an == "dead") {
    auto d = dolls.find(p.id);
    if (d == dolls.end() && a.visible && a.seen) {
      const int k =
          phys.limp(a, V3(std::sin(a.yaw), 0, std::cos(a.yaw)) * (float)std::min(3., a.speed), {(R() - .5) * 2, .6, (R() - .5) * 2});
      d = dolls.insert({p.id, k}).first;
    }
    if (d != dolls.end() && d->second) {
      a.held.clear();
      phys.pose(d->second, a);
      a.seen = true;
      return nullptr;
    }
    a.visible = false;
    a.pos = {x, y, z};
    return nullptr;
  }
  if (auto d = dolls.find(p.id); d != dolls.end()) {
    phys.remove(d->second);
    dolls.erase(d);
    a.limp = false;
    a.pos = {x, y, z};
    a.play("idle", 0, 1, true);
  }
  a.visible = p.on && (me || st.level(x, z, feet) <= vl);
  if (!lies)
    if (auto b = blankets.find(p.id); b != blankets.end()) {
      pools.del(b->second);
      blankets.erase(b);
    }
  if (!a.visible) {
    a.pos = {x, y, z};
    return nullptr;
  }
  a.seen = true;
  const double sp = a.pace(moved, dt);
  a.lod(zoom);
  Outfit fit;
  fit.ch = p.ch;
  fit.color = p.color;
  fit.hair = p.hair;
  fit.pack = p.pack;
  fit.skis = p.skis;
  if (me)
    if (const Stack* q = skisOf(g.inv, g.h)) fit.skis = tag(*q);
  for (int i = 0; i < SLOTS; i++) fit.eq[i] = p.eq[i];
  for (int i = 0; i < WORN; i++) fit.dy[i] = p.dy[i];
  a.dress(fit, sits || lies || low ? 0 : (int)p.v[V_LOGS], ski, lies ? 2 : sits || low ? 1 : 0);
  a.burden = lrp(a.burden, me && g.kg > g.cap ? 1 : 0, 1 - std::exp(-dt * 4));
  const bool afloat = an == "swim" || an == "tread";
  const Str hold =
      in(an, {"swim", "tread", "plunge", "hang", "climbout", "scoop", "sleep", "downed", "kneel", "sit", "sitback", "sitlow", "play"}) ||
              (me &&
               (bench.on || hearth.on || bath.on || g.ride || (g.gone > 0 && !g.heldItem().empty() && ITEM(g.heldItem()).home > 0))) ||
              p.f & F_RIDE
          ? Str()
      : me ? g.heldItem()
           : p.held;
  a.hold(hold.empty() ? me && bench.on ? Str("hammer") : hold : me ? g.heldTag() : p.heldU);
  if (lies) {
    y = me ? g.bedY : feet;
    const Struct* b = nullptr;
    st.structsNear(x, z, 1.2, [&](const Struct& s) {
      if (!s.d->beds.empty() && y - s.y > -.1 && y - s.y < 1.8 && (!b || dist(s.x, s.z, x, z) < dist(b->x, b->z, x, z))) b = &s;
    });
    if (b) {
      ro = b->r;
      if (!blankets.count(p.id) && b->t != "bedroll" && b->d->cat != "Camp") {
        Look3 k;
        k.snow = 0;
        k.p1 = b->c ? b->c : b->t == "doublebed" || b->t == "bunkbed" ? 4 : 0;
        blankets[p.id] = pools.add("blanket", x, y - .42, z, ro, b->t == "bunkbed" ? .92 : 1, k);
      }
    }
  }
  if (sits) {
    const Struct* b = nullptr;
    double bd = 1.1;
    st.structsNear(x, z, 1.2, [&](const Struct& s) {
      if (!s.d->hasSeat || std::fabs(s.y - feet) > .8) return;
      const double e = dist(s.x, s.z, x, z);
      if (e < bd) {
        bd = e;
        b = &s;
      }
    });
    if (b) {
      y = b->y + b->d->seat.h + (b->d->seat.rock ? .02 + std::sin(time * 1.7) * .008 : 0);
      ro = b->r;
    } else y = feet + .03;
  }
  if (!lies && !sits && y < .4 && g.world->open(x, z) && !st.floorAt(x, z)) {
    const double bed = g.world->height(x, z), H = 1.13 * a.scale * std::max(.8, a.tall);
    y = afloat ? -H + std::sin(time * 2.1 + x) * .045 : std::max(bed, -.95);
  }
  const bool ice0 = in(an, {"plunge", "hang", "climbout"});
  double raise = 0;
  if (ice0) {
    double& T = steps[p.id + "ice" + an];
    if (a.cur != an) T = 0;
    T += dt;
    if (me) T = an == "climbout" ? g.sunk.climb : g.sunk.t;
    const double H = 1.13 * a.scale * std::max(.8, a.tall);
    y = an == "plunge" ? (T < .2    ? lrp(.05, -H * .75, T / .2)
                          : T < .48 ? lrp(-H * .75, -H - .42, smooth(.2, .48, T))
                                    : lrp(-H - .42, -H, smooth(.48, .9, T)))
        : an == "hang" ? -H + std::sin(time * 2.4) * .03
                       : lrp(-H, 0, smooth(.18, .74, T / 1.7));
  } else if (!lies && !sits && !low && !st.decked(x, z, feet)) {
    const double sn = st.drift(x, z);
    if (ski) {
      const double sx = std::sin(ro), cx = std::cos(ro);
      double top = sn;
      for (double q : {-.75, -.4, .45, .9}) top = std::max(top, st.drift(x + sx * q, z + cx * q) - .03 - (q > .8 ? .05 : 0));
      raise = std::max(0., top - .035);
    } else raise = std::max(0., sn - (ski ? .05 : fit.eq[FEET] == "snowshoes" ? .16 : .62));
    double& e = steps[p.id + "up"];
    e = lrp(e, raise, 1 - std::exp(-dt * (ski ? 26 : 9)));
    raise = e;
    y += raise;
  }
  {
    double& h = hatSnow[p.id];
    const bool roof = st.roofAt(x, z, feet) || st.tentAt(x, z);
    h = clamp(h + dt * (g.w.snow > .1 && !roof && !afloat && !ice0 ? g.w.snow * .022 * std::max(1, g.speed) : roof ? -.12 : -.012));
    a.snowy = afloat || ice0 ? 0 : h * .95;
  }
  a.pos = {x, y, z};
  a.yaw = me || std::fabs(wrapPi(ro - a.yaw)) > 2.4 || lies || sits ? ro : a.yaw + wrapPi(ro - a.yaw) * (1 - std::exp(-dt * 16));
  const bool run = an == "run", go = in(an, {"walk", "run", "wade"});
  double& roll = rollT[p.id];
  if (roll < 0) { // a jump on skis: up, a twist into the new line, and a spray where they come down
    const double k = clamp(1 + roll / .55), up = std::sin(PI * k);
    a.pos.y += (float)(up * (me ? .3 + .1 * g.sk.hop : .4));
    a.yaw += std::sin(PI * std::min(1., k * 1.4)) * .5 * (std::fmod(std::floor(a.slide), 2) ? 1 : -1);
    const bool land = k > .86 && k - dt / .55 <= .86;
    if (land || k < .06)
      for (int i = 0; i < (land ? 26 : 10); i++)
        fx.emit(Fx3::Soft, x + (R() - .5) * 1.1, y + .06, z + (R() - .5) * 1.1, {1.6, 1.5, .16, .8, .8, 0xf2f7fd, .7, 2.2});
    roll = std::min(0., roll + dt);
  } else roll = std::max(0., roll - dt);
  if (ski) a.slide += moved < 2 ? moved : 0;
  double vx = 0, vz = 0;
  if (me) {
    vx = g.moving > .1 ? g.vx : 0;
    vz = g.moving > .1 ? g.vz : 0;
  } else if (moved < 1.5 && dt > 1e-4) {
    vx = (x - o.x) / dt;
    vz = (z - o.z) / dt;
  }
  if (o.x == 0 && o.z == 0) vx = vz = 0;
  bool pulls = false, reins = false;
  for (const auto& [id, m] : g.mobs) {
    if (m.k == "sled" && m.a == p.id) pulls = true;
    if (m.k == "dogsled" && m.a == p.id) reins = true;
  }
  if (reins) {
    a.moved(vx * .35, vz * .35, dt);
    a.carry("h_xbow", false);
  } else limbs(a, an, hold, me ? g.f : p.f, sp, vx, vz, dt, p.id, me, pulls);
  bool blow = in(an, {"bow", "aim"});
  for (const char* q : BLOWS)
    if (an == q) blow = true;
  const bool sneak = (me ? g.f : p.f) & F_SNEAK;
  if (roll <= 0) {
    if (go || (blow && sp > .5)) a.play(an == "wade" ? "wade" : sneak ? "sneak" : run ? "run" : "walk", .18);
    else if (blow) a.play("idle", .18);
    else a.play(an == "downed" && a.cur != "downed" ? "fall" : an, .18, 1);
  }
  const double fy = y;
  a.ground = ski || lies || sits || low || afloat || ice0 || y < -.05
                 ? nullptr
                 : std::function<double(double, double)>([&st, fy, raise](double u, double v) { return st.stand(u, v, fy) + raise; });
  {
    double ly = 0;
    if (me) ly = looks && !ski ? wrapPi(lookA - ro) : 0;
    else
      for (const auto& [id, q] : g.players)
        if (id != p.id && q.on) {
          const double qx = id == g.me ? g.x : q.x, qz = id == g.me ? g.z : q.z;
          if (dist(qx, qz, x, z) < 4) ly = wrapPi(std::atan2(qx - x, qz - z) - ro);
        }
    if (std::fabs(ly) > 2) ly = 0;
    a.lookAt(in(an, {"idle", "walk", "sit", "wade", "run"}) ? ly : 0, 0);
  }
  a.update(dt);
  phys.walker(-1 - (int)std::distance(g.players.begin(), g.players.find(p.id)), {x, y, z}, .3, 1.5, dt);
  if (afloat || (y < -.12 && !ice0)) {
    double& w = steps[p.id + "w"];
    if ((w += dt * (afloat && moved < .01 ? .5 : 1) + moved * .3) > .8) {
      w = 0;
      ripple(x, z, afloat ? 1 : .6);
      if (me && onStep) onStep(afloat ? "swim" : "wade", x, z, run);
    }
  } else if (!reins && moved > .002 && moved < 3 && !ice0 && !in(an, {"sleep", "downed", "sit", "sitback"}))
    foot(p.id, x, z, ro, moved, an == "ski" ? "ski" : ski ? "clomp" : "human", run, me ? g.fy : feet, &a);
  if (hold.size() && ITEM(hold).tool == "bow" && hold != "sling") { // the string, and the arrow on it
    const M4 B = a.grab();
    const double L = hold == "longbow" ? .72 : .62;
    const V3 A0 = B.at({0, L, .15}), A1 = B.at({0, -L, .15});
    const bool pull = a.cur != "roll" && (me ? drawK > .03 : strikes[p.id].a == "bow" && strikes[p.id].t > .05);
    const V3 m = pull ? a.at("handR") + (a.at("handR") - a.at("foreR")) * .16f : (A0 + A1) * .5f;
    r.under.line(A0, m, .011, hexc(0xe8dcc0), 1, eye);
    r.under.line(m, A1, .011, hexc(0xe8dcc0), 1, eye);
    if (pull) {
      const V3 to = B.at({0, .06, 0}), d = norm(to - m);
      const Str ar = [&] {
        if (me)
          if (const Str i = g.shaft(); !i.empty()) return i;
        return Str("arrow");
      }();
      const V3 ax = norm(cross(V3(0, 1, 0), d));
      pools.once(A.model(ITEM(ar).icon), M4::trs(m + d * .36f, axis(ax, std::acos(clamp(d.y, -1, 1))), V3(1)));
    }
  }
  if ((p.known ? p.v[V_SHOW] : -5) < 7 && !lies && R() < dt * (run ? 3 : 1.1)) {
    Spark s{.12, .25, .08, .5, 1.4, 0xffffff, .3};
    const V3 h = a.at("head");
    s.dx = std::sin(ro) * .5;
    s.dz = std::cos(ro) * .5;
    fx.emit(Fx3::Soft, h.x + std::sin(ro) * .24, h.y + .16, h.z + std::cos(ro) * .24, s);
  }
  return &a;
}
void View::sync(double dt) {
  WorldState& st = *g.st;
  if (nearK > .05) {
    const double y = yaw - .5;
    lamps.push_back({g.x + std::sin(y) * 2.4, g.y + 2.1, g.z + std::cos(y) * 2.4, 0xffd9b0, 9 * nearK, 9, 0, true});
  }
  for (auto& [id, p] : g.players) {
    Actor* a = who(p, dt, id == g.me);
    if (!a || a->held.empty()) continue;
    const Str h = id == g.me ? g.heldItem() : p.held;
    if (h.empty()) continue;
    const Str& t = ITEM(h).tool;
    if (t == "torch") {
      const V3 v = a->tip(.66);
      flame(v.x, v.y, v.z, .32, dt);
      lamps.push_back({v.x, v.y + .4, v.z, 0xffa648, 9, 15, .22, true});
    } else if (t == "lantern" && !(id == g.me && g.h < (int)g.inv.size() && broken(g.inv[g.h]))) {
      const V3 v = a->tip(-.25);
      lamps.push_back({v.x, v.y + .6, v.z, h == "heartlamp" ? 0xff6a58u : 0xffc070u, 9, 16, .04, true});
    }
  }
  for (auto i = actors.begin(); i != actors.end();)
    if (!g.players.count(i->first)) i = actors.erase(i);
    else ++i;
  auto lean = [&](double x, double z, double r0, double e) {
    const double sx = std::sin(r0) * e, sz = std::cos(r0) * e;
    return -std::atan2(st.ground(x + sx, z + sz) - st.ground(x - sx, z - sz), e * 2);
  };
  for (auto& [id, m] : g.mobs) {
    if (m.k == "dogsled") {
      sledge(id, m, dt);
      continue;
    }
    const double y = st.ground(m.x, m.z) + (m.k == "sled" ? afloatOn(id, m.x, m.z, m.r, dt) : 0);
    if (m.k == "sled") {
      Look3 o;
      o.snow = .4;
      o.rx = lean(m.x, m.z, m.r, .7);
      int& h = sled[id];
      if (!h) {
        h = pools.add("sled", m.x, y, m.z, m.r);
        sled[-id] = pools.add("sled_load", 0, -50, 0);
      }
      pools.put(h, m.x, y, m.z, m.r, 1, o);
      bool full = false;
      if (auto c = g.conts.find("e" + std::to_string(id)); c != g.conts.end())
        for (const Stack& s : c->second)
          if (s) full = true;
      o.snow = .3;
      pools.put(sled[-id], m.x, full && !::has(m.up, "sledcover") ? y : -50, m.z, m.r, 1, o);
      sledParts(id, m, m.x, y, m.z, m.r, o, dt);
      const Str pk = "m" + std::to_string(id);
      double &px = steps[pk + "x"], &pz = steps[pk + "z"];
      const double mv = px ? std::hypot(m.x - px, m.z - pz) : 0;
      if (mv > .004) foot(pk, m.x, m.z, m.r, mv, "sled", false, y);
      px = m.x;
      pz = m.z;
      if (!m.a.empty())
        if (auto o2 = actors.find(m.a); o2 != actors.end())
          r.under.line({m.x + std::sin(m.r) * .95, y + .35, m.z + std::cos(m.r) * .95}, o2->second->pos + V3(0, .85, 0), .035,
                       hexc(0x8a7350), 1, eye);
      continue;
    }
    if (onBeast && m.d) {
      Str& w = wasDoing[id];
      if (w != m.a) {
        if (!w.empty()) onBeast(m, w);
        w = m.a;
      }
    }
    if (gone.count(id)) continue;
    if (pieces(id, m, dt)) continue;
    auto& up = mobs[id];
    const BossDef* bd = D.bosses.get(m.k);
    const Str kin = bd && !bd->npc.empty()  ? bd->npc
                    : m.k == "drowned"      ? "npc_draug"
                    : m.k == "haugling"     ? "npc_haugbui"
                    : m.k == "huldraskygge" ? "npc_huldra"
                    : m.k == "gjenganger"   ? "npc_draug"
                                            : "";
    const bool crew = m.k == "crew" || m.k == "pedlar", npc = m.k == "sami" || m.k == "nisse" || crew || !kin.empty();
    const Str rg = m.d->rig.empty() ? m.k : m.d->rig;
    if (!up) {
      if (!npc && !A.hasRig(rg)) {
        mobs.erase(id);
        continue;
      }
      up = std::make_unique<Actor>(npc ? Str("human") : rg, !kin.empty() ? kin : npc && !crew ? "npc_" + m.k : Str());
      if (crew) {
        Outfit o;
        const int c = atoi(m.own.c_str());
        o.ch = m.k == "pedlar" ? Str("roald") : c >= 0 && c < (int)D.crew.size() ? D.crew[c].look : Str("eirik");
        up->dress(o, 0, false);
      }
      if (!m.d->tint.empty()) up->tint = hexc(m.d->tint) * (m.k == "ghostwolf" ? 5.f : 1.25f);
      up->pos = {m.x, y, m.z};
      up->yaw = m.r;
      up->scale = m.k == "nisse" ? .5 : m.d->size;
    }
    Actor& a = *up;
    const V3 was = a.pos;
    const double mv = std::hypot(m.x - was.x, m.z - was.z), sp = a.pace(mv, dt), yw = a.yaw;
    a.scale = m.k == "nisse" ? .5 : m.d->size;
    if (m.a == "die" && dist(m.x, m.z, g.x, g.z) < 30 && corpses.size() < 8) {
      const auto h = blows.find(id);
      const double ba = h == blows.end() ? m.r : h->second.first, bn = h == blows.end() ? 10 : h->second.second,
                   k = clamp(1.2 + bn * .045, 1.2, 4.2) / std::max(.6, m.d->r * 1.6);
      if (const int doll = phys.limp(a, V3(std::sin(yw), 0, std::cos(yw)) * (float)std::min(7., sp),
                                     {std::sin(ba) * k, .8 + k * .3, std::cos(ba) * k})) {
        gone[id] = time;
        corpses.push_back({std::move(up), doll, 0, was});
        mobs.erase(id);
        continue;
      }
    }
    const bool afloat = m.d->feet() > 1 && !m.alt && g.world->open(m.x, m.z);
    a.sink = afloat ? m.k == "beaver" ? .3 : m.k == "swan" ? .1 : .06 : 0;
    if (afloat && mv > .002 && R() < dt * (1.2 + sp * 2)) ripple(m.x, m.z, .3);
    if (dist(m.x, m.z, g.x, g.z) < 30 && m.d->mood != "boss" && R() < dt / 14 && m.a != "die" && m.a != "sleep" && onWork) {
      static const std::unordered_map<Str, const char*> C{{"sheep", "callsheep"},
                                                          {"reddeer", "callreddeer"},
                                                          {"boar", "callboar"},
                                                          {"duck", "callduck"},
                                                          {"swan", "callswan"},
                                                          {"grouse", "callgrouse"},
                                                          {"eagle", "calleagle"},
                                                          {"squirrel", "callsquirrel"},
                                                          {"raven", "callraven"},
                                                          {"seal", "callseal"},
                                                          {"moose", "callmoose"},
                                                          {"fox", "callfox"},
                                                          {"gjenganger", "callgjenganger"},
                                                          {"frostspider", "callfrostspider"}};
      if (const auto q = C.find(m.k); q != C.end()) onWork(q->second, m.x, m.z);
    }
    double hi = 0;
    const bool bird = m.d->brain == "bird", aloft = bird && (m.alt > 0 || m.a == "fly");
    if (!afloat && (!m.alt || bird) && !st.decked(m.x, m.z, y)) {
      const double sn = std::max(0., (st.onIce(m.x, m.z) ? 0 : st.drift(m.x, m.z)) - (npc ? .5 : std::min(.34, m.d->r * .5)));
      double& e = steps["u" + std::to_string(id)];
      e = lrp(e, sn, 1 - std::exp(-dt * 8));
      hi = e;
    }
    a.visible = m.alt > -.9;
    a.pos = {m.x, y + m.alt + hi, m.z};
    a.yaw = yw + wrapPi(m.r - yw) * (1 - std::exp(-dt * 14));
    if (aloft) { // nose up when it climbs, wings into the turn, a last flare before the feet touch
      double &vy = steps["vy" + std::to_string(id)], &tr = steps["tr" + std::to_string(id)];
      if (dt > 1e-4) {
        vy = lrp(vy, clamp((a.pos.y - was.y) / dt, -6, 6), 1 - std::exp(-dt * 6));
        tr = lrp(tr, clamp(wrapPi(a.yaw - yw) / dt, -3, 3), 1 - std::exp(-dt * 5));
      }
      const double flare = m.alt < 1.1 && vy < -.15 ? .5 * (1 - m.alt / 1.1) : 0;
      a.pitch = lrp(a.pitch, -std::atan2(vy, std::max(2.5, sp)) * .75 - flare, 1 - std::exp(-dt * 7));
      a.roll = lrp(a.roll, clamp(-tr * .42, -.65, .65), 1 - std::exp(-dt * 6));
      a.tuck = lrp(a.tuck, m.alt > 1.3 ? 1 : 0, 1 - std::exp(-dt * 5));
      const bool soars = in(m.k, {"eagle", "raven", "crane", "snowyowl", "swan"});
      a.glide = (vy < -.45 && m.alt > 1.2) || (soars && std::fabs(vy) < .5 && m.alt > 2 && std::sin(time * .9 + id * 1.7) > -.1);
    } else if (bird && (std::fabs(a.roll) > .001 || a.tuck > 0)) {
      a.roll = lrp(a.roll, 0, 1 - std::exp(-dt * 9));
      a.glide = false;
      a.tuck = 0;
    }
    if (aloft) {
    } else if (m.alt) a.pitch = 0;
    else if (m.k != "troll" && !npc) a.pitch = lrp(a.pitch, lean(m.x, m.z, m.r, .5), 1 - std::exp(-dt * 9));
    const bool near0 = dist(m.x, m.z, g.x, g.z) < 24;
    const double fy = y;
    a.ground = near0 && !m.alt && !npc
                   ? std::function<double(double, double)>([&st, fy, hi](double u, double v) { return st.stand(u, v, fy) + hi; })
                   : nullptr;
    if (dt > 1e-4) a.moved(mv < 2 ? (m.x - was.x) / dt : 0, mv < 2 ? (m.z - was.z) / dt : 0, dt);
    a.lod(zoom);
    {
      double ly = 0;
      if (in(m.a, {"idle", "look", "walk", "sit"}) && dist(m.x, m.z, g.x, g.z) < 14 && (m.k == "dog" || m.a == "look" || npc))
        ly = wrapPi(std::atan2(g.x - m.x, g.z - m.z) - a.yaw);
      a.lookAt(std::fabs(ly) < 1.9 ? ly : 0, 0);
    }
    if (crew) { // people of the camp sit, sleep and work like anyone
      const bool lies = m.a == "sleep", sits = m.a == "sit" || m.a == "sitback";
      const Struct* b = nullptr;
      if (lies || sits)
        st.structsNear(m.x, m.z, 1.4, [&](const Struct& q) {
          if ((lies ? !q.d->beds.empty() : q.d->hasSeat) && (!b || dist(q.x, q.z, m.x, m.z) < dist(b->x, b->z, m.x, m.z))) b = &q;
        });
      if (b) {
        a.pos.y = b->y + (lies ? b->d->lie + (b->d->beds.empty() ? 0 : b->d->beds[0][2]) : b->d->seat.h);
        a.yaw = b->r;
        a.ground = nullptr;
      }
      a.hold(m.a == "chop" ? "ironaxe" : m.a == "hammer" ? "hammer" : m.a == "walk" && isNight(g.t) ? "lantern" : "");
      a.carry(a.held == "lantern" ? "h_lamp" : "", false);
      if (m.a == "chop" || m.a == "hammer") {
        if (!a.striking()) {
          a.strike(m.a, m.a == "chop" ? .95 : .62);
          if (dist(m.x, m.z, g.x, g.z) < 16) {
            fx.emit(Fx3::Chip, m.x + std::sin(m.r) * .6, y + .7, m.z + std::cos(m.r) * .6, {1.4, 2, .07, .04, .6, 0xb98b5c, 1, 9});
            if (onWork) onWork(m.a == "chop" ? "chop" : "hammer", m.x, m.z);
          }
        }
      }
      if (a.held == "lantern") {
        const V3 v = a.tip(-.25);
        lamps.push_back({v.x, v.y + .6, v.z, 0xffc070, 7, 13, .04, true});
      }
    } else if (npc) a.carry("", false);
    if (m.d->mood == "boss") bossPose(a, id, m, bd, dt);
    else if (m.k == "gjenganger") {
      a.lift = 1 + night;
      const V3 h = a.at("head");
      lamps.push_back({h.x, h.y + .3, h.z, 0x7af0d0, 3, 5, .15, true});
      if (R() < dt * 4)
        fx.emit(Fx3::Glow, m.x + (R() - .5) * .6, y + R() * 1.6, m.z + (R() - .5) * .6, {.1, .4, .05, .01, 1.2, 0x7af0d0, .8, 0, .5});
      if (m.a == "attack") {
        if (!a.striking()) a.strike("slash2", 1.1);
        a.play("idle", .15);
      } else
        a.play(m.a == "howl" || m.a == "roar" ? "roar" : in(m.a, {"walk", "trot", "run"}) ? "walk" : m.a == "die" ? "fall" : "idle", .2, 1);
    } else if (m.a == "limp") {
      const double v = A.gait(rg, "limp");
      a.play("limp", .25, v > 0 ? clamp(sp / v, .45, 2.2) : 1);
    } else if (
        !npc &&
        m.a ==
            "idle") { // nobody stands still for long: snow is shaken off, an ear scratched, moss dug out; herds lie down when all is quiet
      Idle& q = idles[id];
      q.t -= dt;
      const double me = dist(m.x, m.z, g.x, g.z);
      if (q.t < 0) {
        if (q.a.empty()) {
          static const char* const HUNT[] = {"shake", "scratch", "stretch", "look", "bed"};
          static const char* const GRAZE[] = {"scrape", "shake", "look", "bed", "scrape"};
          const Str c =
              (m.d->dmg > 0 && m.d->brain != "guard") || a.rig.clip("scratch") >= 0 ? HUNT[(int)(R() * 5)] : GRAZE[(int)(R() * 5)];
          if (a.rig.clip(c) >= 0 && !(c == "bed" && (me < 15 || m.d->r < .2))) {
            q.a = c;
            q.t = c == "bed" ? 9 + R() * 12 : c == "scrape" ? a.dur(c) * (1 + (int)(R() * 2)) : a.dur(c);
          } else q.t = 1 + R() * 3;
        } else {
          q.a.clear();
          q.t = 2.5 + R() * 6;
        }
      }
      if (q.a == "bed" && me < 11) {
        q.a.clear();
        q.t = 3;
      }
      a.play(q.a.empty() ? Str("idle") : q.a, q.a == "bed" ? .7 : .28, 1);
      if (q.a == "shake" && R() < dt * 34 && me < 26)
        fx.emit(Fx3::Soft, m.x + (R() - .5) * m.d->r, y + hi + m.d->r * 1.7, m.z + (R() - .5) * m.d->r,
                {1.5, .9, .07, .2, .7, 0xf4f8fd, .7, 3});
      if (q.a == "scrape" && R() < dt * 9 && me < 26)
        fx.emit(Fx3::Chip, m.x + std::sin(m.r) * m.d->r, y + hi + .08, m.z + std::cos(m.r) * m.d->r,
                {.9, 1.3, .06, .04, .5, 0xf4f8fd, .9, 7});
    } else {
      idles.erase(id);
      // small birds beat their wings fast, large ones slowly; harder when they climb
      static const std::unordered_map<Str, double> BEAT{{"eagle", .72}, {"crane", .8}, {"swan", .95},   {"snowyowl", .8},   {"raven", 1.05},
                                                        {"duck", 2.3},  {"grouse", 2}, {"puffin", 2.8}, {"ptarmigan", 1.15}};
      const auto bt = BEAT.find(m.k);
      a.play(m.a == "chop" || m.a == "hammer" ? "idle" : m.a,
             m.a == "attack" ? .1
             : m.a == "down" ? .45
             : aloft         ? .14
                             : .22,
             aloft && bt != BEAT.end() ? bt->second * (1 + .35 * clamp(steps["vy" + std::to_string(id)] / 2)) : 1);
    }
    if (!npc && m.d->r > .3 && m.a != "die" && dist(m.x, m.z, g.x, g.z) < 20 && (m.k != "troll") &&
        R() < dt * (m.a == "run"                     ? 2.6
                    : m.a == "weak" || m.a == "down" ? 1.6
                                                     : .8)) {
      const V3 h = a.at("head");
      Spark s{.1, .22, .09, .42 + m.d->r * .3, 1.3, 0xffffff, .26};
      s.dx = std::sin(m.r) * .5;
      s.dz = std::cos(m.r) * .5;
      fx.emit(Fx3::Soft, h.x + std::sin(m.r) * m.d->r * .55, h.y, h.z + std::cos(m.r) * m.d->r * .55, s);
    }
    a.update(dt);
    if (near0 && !m.alt) phys.walker(id, a.pos, clamp(m.d->r * a.scale, .12, .8), std::max(.3, m.d->r * 2.4 * a.scale), dt);
    if (mv > .002 && mv < 3 && !m.alt && !afloat)
      foot("m" + std::to_string(id), m.x, m.z, m.r, mv,
           m.d->r > 1.2       ? "troll"
           : npc              ? "human"
           : m.d->rig.empty() ? m.k
                              : m.d->rig,
           false, y, npc && m.d->r < .6 ? &a : nullptr);
    if (a.flash > 0) a.flash = std::max(0., a.flash - dt * 6);
  }
  phys.walkersDone();
  for (auto i = gone.begin(); i != gone.end();)
    if (time - i->second > 6 && !g.mobs.count(i->first)) i = gone.erase(i);
    else ++i;
  for (size_t i = 0; i < corpses.size();) {
    Corpse& c = corpses[i];
    c.t += dt;
    phys.pose(c.doll, *c.a);
    const V3 at = phys.middle(c.doll);
    c.a->sink = (c.t > 7 ? (c.t - 7) * .45 : 0) - (st.decked(at.x, at.z, at.y) ? 0 : std::max(0., st.drift(at.x, at.z) - .10));
    c.a->lod(zoom);
    if (c.t > 7 && R() < dt * 20) fx.emit(Fx3::Soft, at.x + (R() - .5), at.y, at.z + (R() - .5), {.4, .3, .2, .7, .9, 0xeef3fa, .5});
    if (c.t > 9 || dist(at.x, at.z, g.x, g.z) > 45) {
      phys.remove(c.doll);
      corpses.erase(corpses.begin() + i);
    } else i++;
  }
  for (auto i = mobs.begin(); i != mobs.end();)
    if (!g.mobs.count(i->first)) i = mobs.erase(i);
    else ++i;
  for (auto i = wasDoing.begin(); i != wasDoing.end();)
    if (!g.mobs.count(i->first)) i = wasDoing.erase(i);
    else ++i;
  for (auto i = sledUp.begin(); i != sledUp.end();)
    if (!g.mobs.count(i->first)) {
      for (const auto& [u, h] : i->second) pools.del(h);
      i = sledUp.erase(i);
    } else ++i;
  for (auto i = sled.begin(); i != sled.end();)
    if (!g.mobs.count(std::abs(i->first))) {
      pools.del(i->second);
      i = sled.erase(i);
    } else ++i;
}
void View::flame(double x, double y, double z, double k, double dt) {
  const double s = std::fmod(x * 7.3 + z * 3.1, 1);
  fx.flame(x, y - .12 * k, z, k * 1.02, s, 1.35);
  if (k > .6) {
    fx.flame(x - .17 * k, y - .1 * k, z + .1 * k, k * .66, s + .37, 1.2);
    fx.flame(x + .18 * k, y - .1 * k, z + .04 * k, k * .58, s + .71, 1.3);
  }
  const double n = 7 * dt * (.6 + k * .7);
  for (int i = 0; i < 13 && (i < n || R() < n - i); i++) {
    const double u = (R() - .5) * .45 * k, v = (R() - .5) * .45 * k;
    fx.emit(Fx3::Glow, x + u, y, z + v, {.18 * k, 1.5 * std::sqrt(k), .42 * k, .06, .55, R() < .4 ? 0xffb93eu : 0xf07a14u, .12, 0, .8});
  }
  if (R() < dt * 2.4 * k) fx.emit(Fx3::Glow, x, y + .3, z, {.5, 1.8, .035, .02, 2, 0xffb060, 1, 0, .5});
}
/** a breath of smoke: at the top of its pipe where it has one, else `up` metres over the fire */
void View::reek(const Struct& s, double up, uint32_t c, double a) {
  const Flue f = flueOf(*g.st, roofing(), s);
  if (f.kind && vl < 9 && f.roof > -1e8) return; // the roof is lifted off: what lies above it is not shown
  const double w = f.kind == Flue::Stone ? .25 : .15;
  if (f.kind) fx.emit(Fx3::Soft, f.x, f.y1 + (f.kind == Flue::Stone ? .45 : .25), f.z, {w, 1.1, w * 1.5, 1.7, 3.6, c, a, 0, .5});
  else fx.emit(Fx3::Soft, s.x, s.y + up, s.z, {.15, 1.1, .3, 1.7, 3.4, c, a, 0, .5});
}
void View::fires(double dt) {
  g.st->structsNear(g.x, g.z, 44, [&](Struct& s) {
    homely(s, dt);
    const BuildDef& d = *s.d;
    if (s.l > vl) return;
    const double sn = std::sin(s.r), cs = std::cos(s.r);
    if (d.hasFire || s.t == "varde") {
      if (d.seat.sauna && !d.seat.low) { // smoke from its pipe, or out of the hole under the eaves
        if (!s.lit) return;
        const auto& q = d.steam.at;
        const bool vent = s.t == "smokesauna";
        const double u = vent ? -.8 : q[0], f = vent ? d.box[1] + .1 : q[2] - (s.t == "saunahut" ? .15 : .1);
        if (R() < dt * (vent ? 7 : 4))
          fx.emit(Fx3::Soft, s.x + u * cs + f * sn,
                  s.y + (vent                   ? 1.55
                         : s.t == "tentsauna"   ? 2.35
                         : s.t == "barrelsauna" ? 2.55
                                                : 2.9),
                  s.z - u * sn + f * cs, {.15, 1.0, .22, 1.5, 3.2, vent ? 0x6a6460u : 0x9aa4b2u, .3, 0, .5});
        s.fuel = std::max(1., s.fuel - dt * d.fire.burn * g.speed);
        lamps.push_back({s.x + sn * (d.box[1] + .55), s.y + .9, s.z + cs * (d.box[1] + .55), 0xffb060, 4, 4.5, .06});
        return;
      }
      if (!s.lit) return;
      const bool hearth = s.d->as == "hearth",
                 stove = s.d->as == "stove" || s.d->as == "campstove" || s.d->as == "kakkel" || s.d->as == "saunastove",
                 varde = s.t == "varde";
      const double sg = surges_.count(s.id) ? surges_[s.id] : 0;
      const double f = s.ever ? 1 : clamp(.45 + s.fuel / 200, .4, 1) * lrp(1, s.hot, .55) * (1 + .45 * sg), ox = hearth ? .06 : 0,
                   y = s.y + (d.flame[0] ? d.flame[0]
                                         : pickN(s.t,
                                                 {{"campfire", .22},
                                                  {"hearth", .42},
                                                  {"stove", .5},
                                                  {"torchpost", 1.68},
                                                  {"campstove", .3},
                                                  {"varde", 1.5},
                                                  {"brazier", .72},
                                                  {"longfire", .2},
                                                  {"bronzebrazier", .72}},
                                                 .3));
      if (s.t == "longfire")
        for (int k : {-1, 1}) flame(s.x + std::cos(s.r) * .75 * k, y, s.z - std::sin(s.r) * .75 * k, .85 * f, dt);
      const double dim = this->hearth.id == s.id ? lrp(1, .16, this->hearth.in) : 1;
      if (stove) lamps.push_back({s.x + sn * .7, s.y + .8, s.z + cs * .7, 0xffa040, 8 * f * lrp(1, dim, .6), 12, .12});
      else {
        if (!hearth && sparks.size() < 6) sparks.push_back(V4(s.x, y + .25, s.z, varde ? 3 : 1));
        flame(s.x + sn * ox, y, s.z + cs * ox,
              (d.flame[1] ? d.flame[1]
                          : pickN(s.t,
                                  {{"campfire", 1},
                                   {"hearth", .85},
                                   {"torchpost", .42},
                                   {"varde", 3.2},
                                   {"brazier", .8},
                                   {"bronzebrazier", .9},
                                   {"longfire", 1.15}},
                                  .6)) *
                  f,
              dt);
        lamps.push_back({s.x + (hearth ? sn * .7 : 0), y + (varde ? 3 : .75), s.z + (hearth ? cs * .7 : 0), 0xffa23e,
                         (d.flame[1] ? 5 + 9 * d.flame[1]
                                     : pickN(s.t,
                                             {{"campfire", 11},
                                              {"hearth", 11},
                                              {"torchpost", 6},
                                              {"varde", 60},
                                              {"brazier", 10},
                                              {"bronzebrazier", 11},
                                              {"longfire", 16}},
                                             8)) *
                             f * dim,
                         varde            ? 34.
                         : d.flame[1] > 2 ? 30.
                                          : 17.,
                         .2});
      }
      if (R() < dt * (s.d->as == "torchpost" ? 1 : 4)) reek(s, varde ? 4 : 1.2, varde ? 0x5a5560u : 0x9aa4b2u, .26);
      if (!s.ever && !varde) s.fuel = std::max(1., s.fuel - dt * d.fire.burn * upMul(s, &Upg::burn) * g.speed);
    } else if (s.t == "flarefire") {
      const bool fl = s.n == 1;
      if (fl) {
        lamps.push_back({s.x, s.y + 2.2, s.z, 0xff5a48, 44, 38, .3});
        if (R() < dt * 40) fx.emit(Fx3::Glow, s.x, s.y + .2, s.z, {1.2, 3.2, .1, .02, .8, 0xff8070, 1, 3, .4});
        if (R() < dt * 9) fx.emit(Fx3::Soft, s.x, s.y + .4, s.z, {.2, 1.4, .3, 1.6, 2.6, 0xc06a60, .3, 0, .5});
      } else {
        for (int i = 0; i < 5; i++)
          flame(s.x + std::sin(i * 2.4 + s.id) * .55 * std::sqrt(i), s.y + .16, s.z + std::cos(i * 2.4 + s.id) * .55 * std::sqrt(i),
                .55 + .1 * (i % 3), dt);
        lamps.push_back({s.x, s.y + 1, s.z, 0xffa23e, 15, 15, .3});
      }
    } else if (d.light) {
      const bool wall = d.kind == Kind::Wall;
      lamps.push_back(
          {s.x + (wall ? sn * .4 : 0),
           s.y + pickN(s.t, {{"candle", .5},      {"lantern", .5},     {"lanternpost", 1.6},  {"snowlantern", .6}, {"yuletree", 1.7},
                             {"starlamp", 1.7},   {"forge", 1.2},      {"candelabra", 1.45},  {"oillamp", .35},    {"chandelier", 1.85},
                             {"sconce", 1.75},    {"nightstand", .85}, {"silvercandle", 1.5}, {"soaplamp", .3},    {"claylamp", .3},
                             {"suncatcher", 1.6}, {"sunchariot", 1.3}, {"smeltpit", .9},      {"pitkiln", .7},     {"icelantern", .4},
                             {"garland", 1.95},   {"camplamp", 1.5},   {"fallenstar", .7}},
                       1),
           s.z + (wall ? cs * .4 : 0),
           s.t == "forge" || s.t == "smeltpit" || s.t == "pitkiln" ? 0xff6a2au
           : s.t == "suncatcher"                                   ? 0xd8e8ffu
           : s.t == "sunchariot"                                   ? 0xffd070u
           : s.t == "fallenstar"                                   ? 0x9ad8ffu
                                                                   : 0xffc47au,
           d.light * 6, 10, .06});
    }
  });
  const Poi& sp = g.world->poi("spring");
  if (dist(sp.x, sp.z, g.x, g.z) < 40) {
    if (R() < dt * 14) {
      const double u = (R() - .5) * 4, v = (R() - .5) * 4;
      fx.emit(Fx3::Soft, sp.x + u, sp.y + .2, sp.z + v, {.1, .7, .6, 2.4, 3, 0xeef4fa, .2, 0, .5});
    }
    lamps.push_back({sp.x, sp.y + 1.2, sp.z, 0x7fd8ff, 5, 10, .02});
  }
}
