#include "app.h"
#include <ctime>
using namespace pal;
static Str S(int n) { return std::to_string(n); }
const std::vector<Str>& heroIds() {
  static std::vector<Str> l;
  if (l.empty())
    for (const auto& [id, h] : D.heroes.list) l.push_back(id);
  return l;
}
/** first run: pick a preset from the graphics card's name */
static Str guess() {
  const char* p = (const char*)gl.GetString(GL_RENDERER);
  const Str n = p ? lower(p) : "";
  auto has = [&](const char* q) { return n.find(q) != Str::npos; };
  if (has("llvmpipe") || has("softpipe") || has("swiftshader") || has("basic render") || has("hd graphics 2") || has("hd graphics 3") ||
      has("hd graphics 4") || has("hd graphics 5"))
    return "low";
  if (has("rtx") || has("gtx 107") || has("gtx 108") || has("gtx 166") || has("arc") || has("radeon rx 5") || has("radeon rx 6") ||
      has("radeon rx 7") || has("radeon rx 9") || has("radeon pro"))
    return "high";
  return "medium";
}

/** the preset, with whatever was switched by hand on top */
Quality App::wanted() const {
  const Str q = store.str("quality", "");
  Quality z = qualityOf(q.empty() ? guess() : q);
  for (const Switch& s : SWITCHES) z.*s.on = store.yes((Str("g_") + s.key).c_str(), z.*s.on);
  return z;
}

// ---------------------------------------------------------------- beginning and end
bool App::start(SDL_Window* w, const Str& dir, Str& why) {
  win = w;
  store.open(dir);
  SDL_GetWindowSizeInPixels(win, &W, &H);
  if (!canvas.init(why)) return false;
  splash("Carving models", .1);
  if (!A.upload(why)) return false;
  splash("Mixing paint", .45);
  {
    const Quality z = wanted();
    A.detail(z.hipoly, z.pbr);
    if (!pictures.init(z, why)) return false;
  }
  audio.master = store.num("vol", .8);
  audio.music = store.num("volMusic", .55);
  audio.effects = store.num("volFx", .9);
  audio.nature = store.num("volNature", .8);
  kit.sound = [this](const char* k) { audio.play(k); };
  kit.clipboard = [] {
    char* t = SDL_GetClipboardText();
    const Str s = t ? t : "";
    SDL_free(t);
    return s;
  };
  nameF = store.str("name", "");
  addrF = store.str("address", "");
  heroId = store.str("hero", "");
  if (!D.heroes.has(heroId)) heroId = heroIds()[0];
  splash("Raising the mountains", .7);
  loadSlots();
  valley = std::make_shared<World>(slots.empty() ? newSeed() : std::max(1, slots[0].seed));
  splash("Lighting the lamps", .9);
  showDemo();
  return true;
}
void App::splash(const Str& what, double k) {
  SDL_GetWindowSizeInPixels(win, &W, &H);
  canvas.begin(W, H, std::max(1.f, SDL_GetWindowDisplayScale(win)));
  canvas.box({0, 0, canvas.W, canvas.H}, Col(night));
  const double y = canvas.H / 2 - 60;
  canvas.center("Mørketid", canvas.W / 2, y, 46, Col(snow), TITLE, 56);
  canvas.center(what, canvas.W / 2, y + 70, 16, Col(soft), PLAIN, 22);
  if (k > 0) kit.meter({canvas.W / 2 - 140, y + 106, 280, 6}, k, Col(ember), Col(gold), Col(0x1c2d49));
  canvas.flush(0, W, H);
  SDL_GL_SwapWindow(win);
}
Str App::uid() {
  Str u = store.str("uid", "");
  if (u.empty()) {
    static const char* const H = "0123456789abcdef";
    Rng q((uint32_t)SDL_GetPerformanceCounter() ^ (uint32_t)SDL_GetTicksNS());
    for (int i = 0; i < 24; i++) u += H[ifloor(q() * 16)];
    store.set("uid", u);
  }
  return u;
}
J App::hello() const {
  int c = 0;
  for (size_t i = 0; i < heroIds().size(); i++)
    if (heroIds()[i] == heroId) c = (int)i % 6;
  const Str n = nameF.empty() ? heroOf(heroId).name : nameF;
  return J::obj({{"uid", store.str("uid", "")}, {"name", n}, {"color", c}, {"hair", (int)store.num("hair", 0)}, {"ch", heroId}});
}
void App::clearSession() {
  kit.empty();
  ui.reset();
  view.reset();
  door.reset();
  away.reset();
  alone.reset();
  host.reset();
  game.reset();
  modal.reset();
  act = {};
  draw = -1;
  tgt = {};
  shown = hovId = 0;
  spin = 0;
  hostAcc = 0;
  ms.l = ms.r = false;
  kit.focus.clear();
}
void App::save() {
  if (!host || !alone || demo || slotId.empty()) return;
  if (host->sim->over) {
    dropSlot(slotId);
    slotId.clear();
    return;
  }
  if (!store.write("w-" + slotId + ".json", host->sim->save())) {
    if (ui) ui->toast("The game could not be saved. Is the disk full?", "warn");
    return;
  }
  if (Winter* s = slotOf(slotId)) {
    s->t = host->sim->t;
    s->at = (double)std::time(nullptr);
    if (const Player* p = host->sim->player(uid()); p && !p->ch.empty()) s->hero = p->ch;
    Winter q = *s;
    slots.erase(slots.begin() + (s - &slots[0]));
    slots.insert(slots.begin(), q);
    keepSlots();
  }
}
/** what you have charted, pinned and learned; a friend's valley is remembered by its number */
Str App::mapFile() const { return host && !slotId.empty() ? "w-" + slotId + ".map.json" : "valley-" + S(game ? game->seed : 0) + ".json"; }
void App::keepMap() {
  if (!ui || demo || !game || (host && slotId.empty())) return;
  Str bits;
  for (uint8_t b : ui->seen) bits += b ? '1' : '0';
  J p = J::arr();
  for (const Pin& q : ui->pins) p.push(J::arr({q.x, q.z, q.k}));
  store.write(mapFile(), J::obj({{"seen", bits}, {"pins", p}, {"want", ui->want}, {"guide", ui->guide.json()}}));
}
// ---------------------------------------------------------------- autosaves: a handful of moments to go back to
Str App::moment(const Winter::Auto& a) const {
  const double h = std::fmod(a.t, 1) * 24;
  const double s = std::max(0., (double)std::time(nullptr) - a.at);
  return fmt("Day %d, %02d:%02d", ifloor(a.t) + 1, (int)h, (int)(h * 60) % 60) + (a.why.empty() ? Str() : ", " + a.why) + "   (" +
         (s < 90       ? Str("a minute ago")
          : s < 5400   ? S((int)(s / 60)) + " minutes ago"
          : s < 129600 ? S((int)(s / 3600)) + " hours ago"
                       : S((int)(s / 86400)) + " days ago") +
         ")";
}
void App::autosave(const Str& why) {
  Winter* s = slotOf(slotId);
  if (!s || !host || demo || host->sim->D->perma || host->sim->over || !store.num("auto", 5)) return;
  Player* p = host->sim->player(uid());
  if (!p || p->dead || p->down > 0 || p->sunk > 0) return;
  int n = 0;
  std::set<int> used;
  for (const auto& a : s->autos) used.insert(a.n);
  if (s->autos.size() >= 6) {
    n = s->autos.back().n;
    s->autos.pop_back();
  } else
    while (used.count(n)) n++;
  if (!store.write("w-" + slotId + ".a" + S(n) + ".json", host->sim->save())) return;
  s->autos.insert(s->autos.begin(), {n, host->sim->t, (double)std::time(nullptr), why});
  keepSlots();
  autoT = 0;
  if (ui) ui->saved = now;
}
/** every few minutes of play, but never in the middle of a fight, in the water or half dead: nobody wants to wake up there */
void App::autosaves(double dt) {
  const double every = store.num("auto", 5) * 60;
  if (!every) return;
  const int today = ifloor(host->sim->t);
  if (autoDay < 0) autoDay = today;
  autoT += dt;
  const bool dawn = today != autoDay;
  if (autoT < every && !dawn) return;
  if ((autoTry -= dt) > 0) return;
  autoTry = 4;
  Player* p = host->sim->player(uid());
  if (!p || p->hp < host->sim->top(*p) * .35 || p->warm < 12 || p->swim || game->facing()) return;
  for (const auto& [id, m] : host->sim->mobs)
    if (m->tgt == p->id && m->d->dmg > 0 && !m->is({"dead", "idle", "eat", "walk", "leave", "sleep"}) && dist(m->x, m->z, p->x, p->z) < 20)
      return;
  autosave(dawn ? "a new day" : "");
  autoDay = today;
}
void App::rewind(const Str& id, int i) {
  Winter* s = slotOf(id);
  if (!s || i < 0 || i >= (int)s->autos.size()) return;
  const J sv = store.read("w-" + id + ".a" + S(s->autos[i].n) + ".json");
  if (!sv.isObj()) {
    message("That moment could not be read.");
    return;
  }
  if (!demo) {
    keepMap();
    clearSession();
  }
  slotId = id;
  autoT = 0;
  autoDay = -1;
  solo(sv, 0);
  if (ui) ui->toast("Back again. " + fmt("Day %d", ifloor(game->t) + 1), "good");
}
void App::earlier(const Str& id) {
  show(520, false, [this, id](double x, double y, double w) {
    const double y0 = y;
    canvas.text("Earlier moments", x, y, 27, Col(snow), TITLE, 32);
    y += 42;
    const Winter* s = slotOf(id);
    if (!s) return y - y0;
    y += canvas.para("Going back forgets everything that happened since.", x, y, w, 15.5, Col(0xd3deec), PLAIN, 21) + 12;
    for (size_t i = 0; i < s->autos.size(); i++) {
      if (kit.button("er" + S((int)i), {x, y, w, 40}, moment(s->autos[i]), {i == 0, false, 16})) {
        back = {id, (int)i};
        modal.reset();
        return 60.;
      }
      y += 46;
    }
    y += 8;
    if (kit.button("ok", {x, y, 98, 38}, "Cancel")) ok();
    return y + 38 - y0;
  });
}
void App::leave() {
  if (!demo) {
    save();
    keepMap();
    photograph();
  }
  clearSession();
  slotId.clear();
}
void App::home(const Str& why) {
  leave();
  showDemo();
  turnTo(Front);
  if (!why.empty()) message(why);
}
void App::enter() {
  demo = false;
  choosing = false;
  scout.reset();
  game->interp(now);
  valley = game->world;
  view = std::make_unique<View>(*game, pictures);
  view->init(); /* the sauna */
  audio.wall = [this](double x, double z) {
    if (!game || !game->st) return 0.;
    Game& g = *game;
    const Room *me = g.st->roomAt(g.x, g.z, g.fy), *it = g.st->roomAt(x, z, g.fy);
    if (me == it) return 0.;
    return me && it ? .9 : g.st->apart(g.x, g.z, g.fy, x, z, g.fy) ? .75 : .35;
  };
  view->onStep = [this](const char* s, double x, double z, bool r) {
    footsteps++;
    lastStep = s;
    audio.step(s, x, z, r);
  };
  view->onWork = [this](const char* s, double x, double z) { audio.play(s, x, z); };
  view->onTread = [this](const Str& k, double x, double z, bool r) { audio.tread(k, x, z, r); };
  view->onBeast = [this](const MView& m, const Str& was) {
    if (m.a == "attack") audio.play("lunge", m.x, m.z, J::obj({{"k2", m.k}, {"r", m.d->r}}));
    else if (m.a == "run" && was != "trot" && m.d->dmg > 8 && dist(m.x, m.z, game->x, game->z) < 26)
      audio.cry(m.k, "growl", m.x, m.z, .3, 34);
  };
  view->adaptive = store.yes("adapt", true);
  view->resize(W, H, SDL_GetWindowPixelDensity(win));
  ui = std::make_unique<Ui>(kit, *game);
  ui->view = view.get();
  ui->onBlow = [this] {
    audio.play("anvil");
    if (auto a = view->actors.find(game->me); a != view->actors.end()) a->second->strike("hammer", .42);
    view->shake = std::max(view->shake, .1);
  };
  ui->onMenu = [this] { menu(); };
  ui->onKeep = [this] { keepMap(); };
  ui->onTend = [this](const char* w) { tending(w); };
  ui->onBath = [this](const char* w, double q) {
    if (Str(w) == "fuel") {
      audio.play("woodin", game->x, game->z);
      return;
    }
    view->bathDo(w);
    if (Str(w) == "whisk") audio.play("whisk", game->x, game->z, J::obj({{"q", q}}));
  };
  autoT = 0;
  autoDay = -1;
  boxWas = 0;
  noCursor = false;
  SDL_ShowCursor();
  ui->onPage = [this](const Str& n) { page(atoi(n.c_str())); };
  const J m = store.read(mapFile());
  ui->guide.load(m["guide"]);
  ui->want = m["want"].str();
  {
    const Winter* sl = slotOf(slotId);
    ui->guide.on = store.yes("tips", true);
    if (sl && host && !sl->lessons) ui->guide.step = 99;
    if (!host) ui->guide.step = std::max(ui->guide.step, has(game->goals, "fire") ? 99 : 0);
  }
  const Str& b = m["seen"].str();
  for (size_t i = 0; i < ui->seen.size() && i < b.size(); i++) ui->seen[i] = b[i] == '1';
  for (const J& p : m["pins"].items())
    if (ui->pins.size() < 12) ui->pins.push_back({p.at(0).num(), p.at(1).num(), (int)clamp(p.at(2).i(), 0, 4)});
  wire();
  view->update(1e-4, 1e-4);
  saveT = 30;
  if (game->goals.empty() && game->t < 1) intro();
  if (game->dead) dead(J::obj({{"day", dayOf(game->t)}, {"why", "the winter"}}));
}
void App::solo(const J& sv, int seed) {
  splash("The first snow falls", 0);
  clearSession();
  uid();
  const Winter* sl = slotOf(slotId);
  std::unique_ptr<Sim> s =
      sv.isObj() ? std::make_unique<Sim>(sv, valley) : std::make_unique<Sim>(seed, sl ? sl->diff : store.str("diff", "normal"), valley);
  if (sl) s->day = sl->day;
  host = std::make_unique<Host>(std::move(s));
  game = std::make_unique<Game>();
  game->world = host->sim->world;
  alone = std::make_unique<Alone>(*host, *game, &now, uid());
  game->link = alone.get();
  const J h = hello();
  const Player* old = host->sim->player(uid());
  host->join(alone.get(), h["name"].str(), old ? old->color : h["color"].i(), h["hair"].i(), h["ch"].str());
  host->tick(0);
  enter();
  save();
}
bool App::join(const Str& a) {
  splash("Looking for the camp", 0);
  clearSession();
  uid();
  game = std::make_unique<Game>();
  game->world = valley;
  away = std::make_unique<Away>(*game, &now);
  Str why;
  if (!away->open(a, hello(), why)) {
    home(why);
    return false;
  }
  game->link = away.get();
  const Uint64 t0 = SDL_GetTicks();
  while (!away->lost && !(game->ready && game->my() && game->my()->known) && SDL_GetTicks() - t0 < 20000) {
    now = SDL_GetTicksNS() / 1e9;
    away->pump();
    SDL_PumpEvents();
    SDL_Delay(5);
  }
  if (!game->ready || away->lost) {
    why = away->why.empty() ? "The camp did not answer." : away->why;
    home(why);
    return false;
  }
  enter();
  return true;
}
void App::openCamp() {
  if (!host || door) return;
  Str why;
  auto d = std::make_unique<Door>(*host, hello()["name"].str());
  if (!d->open(why)) {
    ui->toast(why, "warn");
    return;
  }
  door = std::move(d);
  alone->role = Link::Hosting;
  const auto l = door->addresses();
  ui->toast(l.empty() ? "Your camp is open" : "Your camp is open at " + l[0], "good");
  menu();
}
void App::heard(const J& m) {
  const Str& k = m["m"].str();
  Game& g = *game;
  if (k == "fx") {
    const double x = m["x"].num(), z = m["z"].num();
    if (m["k"].str() == "rite") autosave("before the ritual");
    if (m["k"].str() == "hurt" && m["p"].str() == g.me && ui && ui->open == "fire") ui->close();
    if (dist(x, z, g.x, g.z) < 120) {
      const Str& q = m["k"].str();
      if (q == "phase" || q == "stagger" || q == "fallen") {
        Str w = m["b"].str();
        if (auto i = g.mobs.find(m["id"].i()); w.empty() && i != g.mobs.end()) w = i->second.k;
        audio.play(q, x, z, J::obj({{"k2", w}, {"n", m["n"].num()}}));
      } else audio.play(q, x, z, m);
    }
  } else if (k == "tele" || k == "wave") audio.play(k, m["x"].num(), m["z"].num(), m);
  else if (k == "breath") audio.play("breath", m["x"].num(), m["z"].num(), J::obj({{"i", m["k"].str()}}));
  else if (k == "pose") {
    if (auto i = g.mobs.find(m["id"].i()); i != g.mobs.end())
      audio.play("pose", i->second.x, i->second.z, J::obj({{"k2", i->second.k}, {"t", m["t"].num()}, {"r", i->second.d->r}}));
  } else if (k == "fall") {
    const Node& n = g.world->nodes[m["id"].i()];
    audio.play("fall", n.x, n.z);
  } else if (k == "dead") dead(m);
  else if (k == "win") won(m);
  else if (k == "fish") {
    if (m["st"].str() == "bite") {
      audio.play("bite");
      fish.t = 0;
    }
  } else if (k == "sleep") {
    if (m["on"]) {
      g.a = "sleep";
      if (ui) ui->close();
    } else g.a = "idle";
  } else if (k == "down") {
    if (ui) {
      ui->close();
      ui->toast("You are down. Call for help!", "warn");
    }
  } else if (k == "day") {
    if (ui) ui->toast("Day " + S(m["d"].i()), "info");
    save();
  }
}
void App::wire() {
  game->ears.push_back([this](const J& m) { heard(m); });
}

// ---------------------------------------------------------------- the title: a lived-in camp, built from the game's own rules
void App::showDemo() {
  clearSession();
  demo = true;
  game = std::make_unique<Game>();
  Game& g = *game;
  g.world = valley;
  const World& w = *valley;
  auto who = [&](const char* id, int color, const Str& ch) {
    return J::obj({{"id", id}, {"name", ""}, {"color", color}, {"hair", 0}, {"ch", ch}, {"on", true}, {"eq", J::arr()}, {"dy", J::arr()}});
  };
  g.apply(J::obj({{"m", "init"},
                  {"you", "x"},
                  {"seed", valley->seed},
                  {"diff", "normal"},
                  {"t", 7.8},
                  {"force", "clear"},
                  {"nodes", J::arr()},
                  {"structs", J::arr()},
                  {"items", J::arr()},
                  {"players", J::arr({who("x", 0, heroId), who("y", 1, heroId == "halvard" ? "sigrid" : "halvard")})},
                  {"goals", J::arr()},
                  {"lore", J::arr()},
                  {"runes", J::arr()},
                  {"skills", J::obj({{"xp", 0}, {"perks", J::obj()}})},
                  {"at", J::arr({0, 0, 0})}}));
  WorldState& st = *g.st;
  const Poi& F = w.poi("farm");
  const double hx = (w.start.x + F.x) / 2, hz = (w.start.z + F.z) / 2;
  int id = 1;
  Vec2d o{std::floor(F.x / 2) * 2 + 21, std::floor(F.z / 2) * 2 + 1};
  bool found = false;
  auto open = [&](double x, double z) {
    for (double k = 8; k < 26; k += 2)
      if (w.height(x + 1 + .48 * k, z + 7 + .88 * k) > w.height(x, z) + .6 + k * .12) return false;
    return true;
  };
  for (int strict = 1; strict >= 0 && !found; strict--)
    for (double r = 0; r < 170 && !found; r += 4)
      for (double a = 0; a < 6.28 && !found; a += .4) {
        const double x = std::floor((hx + std::cos(a) * r) / 2) * 2 + 1, z = std::floor((hz + std::sin(a) * r) / 2) * 2 + 1;
        bool ok = w.forest(x, z) > .3 && (!strict || open(x, z));
        for (const Poi& q : w.pois)
          if (strict && dist(q.x, q.z, x + 10, z + 16) < 24 + q.flat) ok = false;
        for (int i = -1; i < 5 && ok; i++)
          for (int j = -1; j < 5 && ok; j++)
            ok = w.height(x + i * 2, z + j * 2) > 1 && std::fabs(w.height(x + i * 2, z + j * 2) - w.height(x, z)) < .5;
        if (ok) {
          o = {x, z};
          found = true;
        }
      }
  w.near(o.x + 4, o.z + 9, 21, [&](const Node& n) {
    if ((n.z > o.z + 5 && std::fabs(n.x - o.x - 5) < 15) || dist(n.x, n.z, o.x + 3, o.z + 3) < 8.5) st.nodes[n.id].gone = 99;
  });
  auto put = [&](const char* t, double x, double z, double r = 0, Struct s = {}) {
    const Placed p = st.place(t, x, z, r);
    s.id = id++;
    s.t = t;
    s.x = p.x;
    s.z = p.z;
    s.y = p.y;
    s.r = p.r;
    s.hp = 1;
    st.add(std::move(s));
  };
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 2; j++) put("floor", o.x + i * 2, o.z + j * 2);
  for (int i = 0; i < 3; i++) {
    put("wall", o.x + i * 2, o.z - .9);
    put(i == 1 ? "wall_door" : "wall_window", o.x + i * 2, o.z + 2.9);
  }
  for (int j = 0; j < 2; j++) {
    put("wall_window", o.x - .9, o.z + j * 2);
    put("wall", o.x + 4.9, o.z + j * 2);
  }
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 2; j++) put("roof", o.x + i * 2, o.z + j * 2);
  Struct fire;
  fire.lit = fire.ever = true;
  fire.fuel = 1e5;
  put("campfire", o.x + 2, o.z + 7.4, 0, fire);
  put("bench", o.x + 1.9, o.z + 9.5);
  put("snowlantern", o.x + .4, o.z + 4.4);
  put("snowlantern", o.x + 3.6, o.z + 4.4);
  put("yuletree", o.x + 6.6, o.z + 5.6);
  put("woodpile", o.x + 6.6, o.z + 1.4, 2);
  Struct rack;
  for (int i = 1; i <= 5; i++) rack.h.push_back({i % 2 ? "fish" : "meat", 0});
  put("dryingrack", o.x + 8, o.z + 9, 1, rack);
  put("snowman", o.x - 2.4, o.z + 4.6, 1);
  g.x = o.x + .3;
  g.z = o.z + 7.4;
  g.y = g.fy = st.ground(g.x, g.z);
  seat = {g.x, g.z};
  g.r = PI / 2;
  g.a = "sitlow";
  for (auto& [k, p] : g.players) {
    p.v[V_HP] = p.v[V_TOP] = 100;
    p.v[V_WARM] = 90;
  }
  PView& p = g.players["y"];
  p.path.b = {{now, o.x + 3.8, o.z + 7.2, -PI / 2}};
  p.a = "play";
  p.known = true;
  p.v[V_Y] = st.ground(o.x + 3.8, o.z + 7.2);
  view = std::make_unique<View>(g, pictures);
  view->init();
  view->zoom = view->zoomT = 22;
  view->yaw = view->yawT = .5;
  view->adaptive = store.yes("adapt", true);
  view->resize(W, H, SDL_GetWindowPixelDensity(win));
  scout = std::make_unique<Scout>();
  titleH = 0;
}

// ---------------------------------------------------------------- dialogs
void App::show(double w, bool sticky, std::function<double(double, double, double)> b, std::function<void()> ok) {
  modal = std::make_unique<Modal>();
  modal->w = w;
  modal->sticky = sticky;
  modal->body = std::move(b);
  modal->ok = std::move(ok);
  modalNew = true;
  modalScroll = 0;
  kit.focus.clear();
  keys.clear();
  ms.l = false;
}
void App::ok() {
  if (!modal) return;
  auto f = std::move(modal->ok);
  modal.reset();
  if (f) f();
}
void App::drawModal() {
  if (!modal) return;
  Canvas& c = canvas;
  Kit& k = kit;
  kit.layer = kit.top = 1;
  const std::shared_ptr<Modal> m(modal.get(), [](Modal*) {});
  auto body = modal->body;
  const bool sticky = modal->sticky;
  const double w = std::min(modal->w, c.W - 24);
  c.box({0, 0, c.W, c.H}, Col(0x060c18, .72));
  k.solid({0, 0, c.W, c.H});
  if (modalNew) {
    c.dry = true;
    modalH = body(0, 0, w - 48);
    c.dry = false;
    modalNew = false;
  }
  const double full = modalH + 14 + 40, h = std::min(full, c.H - 30);
  const Rect r{(c.W - w) / 2, (c.H - h) / 2, w, h};
  if (full > h) modalScroll = clamp(modalScroll - k.in.wheel * 60, 0, full - h);
  else modalScroll = 0;
  c.shadow(r, 5, 34, Col(0, .6));
  c.box(r, Col(panel), 5, Col(line), 1);
  c.knit(r.x, r.y, w);
  const Modal* same = modal.get();
  c.clip({r.x, r.y + 14, w, h - 15});
  const double got = body(r.x + 24, r.y + 32 - modalScroll, w - 48);
  c.unclip();
  if (modal.get() == same) modalH = got;
  if (!sticky && modal.get() == same && k.in.up[0] && !r.has(k.in.mx, k.in.my) && k.pressed("shade")) ok();
  if (!sticky && k.in.hit[0] && !r.has(k.in.mx, k.in.my)) k.click("shade", {0, 0, c.W, c.H});
}
void App::message(const Str& s) {
  show(520, false, [this, s](double x, double y, double w) {
    double h = canvas.para(s, x, y, w, 16.5, Col(0xd3deec), PLAIN, 23) + 14;
    if (kit.button("ok", {x, y + h, 90, 38}, "Back", {true})) ok();
    return h + 38;
  });
}
void App::drawKeys(double x, double& y, double w) {
  static const std::pair<const char*, const char*> K[] = {{"W A S D", "Move"},
                                                          {"Shift", "Run"},
                                                          {"Click", "Use what you hold"},
                                                          {"E", "Interact"},
                                                          {"F", "Second action"},
                                                          {"1 to 8", "Hotbar"},
                                                          {"Space", "Dodge"},
                                                          {"Tab", "Pack and craft"},
                                                          {"B", "Build"},
                                                          {"X", "Skis"},
                                                          {"Z", "Next kind of arrow"},
                                                          {"M", "Map"},
                                                          {"J", "Journal"},
                                                          {"L", "The saga book"},
                                                          {"Q", "Turn the view"},
                                                          {"Wheel", "Zoom"},
                                                          {"G", "Drop held item"},
                                                          {"C", "Walk softly"},
                                                          {"V", "Eat snow"},
                                                          {"Enter", "Chat"},
                                                          {"Middle click", "Ping a spot"},
                                                          {"H", "Wave"},
                                                          {"U", "Improve or paint"},
                                                          {"K", "Skills"},
                                                          {"O", "Dye clothes"},
                                                          {"Delete", "Dismantle"},
                                                          {"F11", "Full screen"}};
  const int n = (int)std::size(K), rows = (n + 1) / 2;
  for (int i = 0; i < n; i++) {
    const double kx = x + (i % 2 ? w / 2 : 0), ky = y + i / 2 * 25.;
    kit.key(K[i].first, kx, ky + 1);
    canvas.text(K[i].second, kx + 96, ky, 15, Col(snow), PLAIN, 21);
  }
  y += rows * 25.;
}
void App::how() {
  show(
      560, false,
      [this](double x, double y, double w) {
        const double y0 = y;
        canvas.text("How to play", x, y, 27, Col(snow), TITLE, 32);
        y += 44;
        y +=
            canvas.para(
                "Stay warm, fed, watered and rested. Everything starts with sticks, stones and birch bark on the snow. The task in the corner always shows a sensible next step.",
                x, y, w, 16, Col(0xd3deec), PLAIN, 23) +
            12;
        drawKeys(x, y, w);
        y += 12;
        if (kit.button("ok", {x, y, 90, 38}, "Got it", {true})) ok();
        return y + 38 - y0;
      },
      demo ? std::function<void()>() : std::function<void()>());
}
void App::intro() {
  const bool fim = game->diff == "fimbul";
  show(560, true, [this, fim](double x, double y, double w) {
    const double y0 = y;
    canvas.text(Str(fim ? "Fimbulwinter" : "Late October") + ", 69 degrees north", x, y, 27, Col(snow), TITLE, 32);
    y += 44;
    y +=
        canvas.para(
            "You rowed ashore the night the Havørna froze fast. The beach has driftwood, the forest has everything else, and each day the sun climbs a little less. On day six it will not climb at all.",
            x, y, w, 16, Col(0xd3deec), PLAIN, 23) +
        10;
    y += canvas.para(ui && ui->guide.teaching()
                         ? "It returns at noon on day fifteen. Be alive. The box on the left shows you how, one step at a time."
                         : "It returns at noon on day fifteen. Be alive.",
                     x, y, w, 16, Col(0xd3deec), PLAIN, 23) +
         12;
    if (!ui || !ui->guide.teaching()) drawKeys(x, y, w);
    y += 14;
    if (kit.button("ok", {x, y, w, 48}, "Step onto the snow", {true, false, 19})) ok();
    return y + 48 - y0;
  });
}
/** the picture is taken down and hung again with what was chosen */
void App::repaint() {
  const Quality z = wanted();
  if (!z.same(pictures.q)) {
    splash("Mixing paint", 0);
    if (ui) ui->view = nullptr;
    const double yw = view->yawT, zm = view->zoomT;
    view.reset();
    for (size_t i = 0; i < game->ears.size();) i++;
    game->ears.clear();
    pictures.~Renderer();
    new (&pictures) Renderer();
    Str why;
    A.detail(z.hipoly, z.pbr);
    if (!pictures.init(z, why)) {
      A.detail(false, false);
      pictures.init(qualityOf("low"), why);
    }
    if (demo) showDemo();
    else {
      view = std::make_unique<View>(*game, pictures);
      view->init();
      view->yaw = view->yawT = yw;
      view->zoom = view->zoomT = zm;
      view->adaptive = store.yes("adapt", true);
      view->onStep = [this](const char* s, double x, double z, bool r) {
        footsteps++;
        lastStep = s;
        audio.step(s, x, z, r);
      };
      view->onWork = [this](const char* s, double x, double z) { audio.play(s, x, z); };
      view->onTread = [this](const Str& k, double x, double z, bool r) { audio.tread(k, x, z, r); };
      view->onBeast = [this](const MView& m, const Str& was) {
        if (m.a == "attack") audio.play("lunge", m.x, m.z, J::obj({{"k2", m.k}, {"r", m.d->r}}));
        else if (m.a == "run" && was != "trot" && m.d->dmg > 8 && dist(m.x, m.z, game->x, game->z) < 26)
          audio.cry(m.k, "growl", m.x, m.z, .3, 34);
      };
      view->resize(W, H, SDL_GetWindowPixelDensity(win));
      ui->view = view.get();
      Ui* u = ui.get();
      game->ears.push_back([u](const J& m) { u->hear(m); });
      wire();
    }
  }
}
void App::settings() {
  show(
      520, false,
      [this](double x, double y, double w) {
        const double y0 = y;
        Canvas& c = canvas;
        Kit& k = kit;
        c.text("Settings", x, y, 27, Col(snow), TITLE, 32);
        y += 42;
        auto lab = [&](const char* l) {
          c.text(l, x, y, 14.5, Col(mute), BOLD, 20);
          y += 21;
        };
        auto vol = [&](const char* id, const char* l, double& v) {
          lab(l);
          if (k.slider(id, {x, y, w, 20}, v)) store.set(id, v);
          y += 27;
        };
        vol("vol", "Overall volume", audio.master);
        vol("volMusic", "Music", audio.music);
        vol("volFx", "Effects", audio.effects);
        vol("volNature", "Wind, fire and water", audio.nature);
        lab("Graphics");
        static const char* const Q[4] = {"low", "medium", "high", "ultra"};
        const Quality z0 = wanted();
        int on = 1;
        for (int i = 0; i < 4; i++)
          if (Str(z0.id) == Q[i]) on = i;
        int p = k.segments("gfx", {x, y, w, 34}, {"Low", "Medium", "High", "Ultra"}, on);
        if (p >= 0) {
          store.set("quality", Q[p]);
          for (const Switch& s : SWITCHES) store.set((Str("g_") + s.key).c_str(), J());
        }
        y += 42;
        {
          const double cw = (w - 16) / 2;
          for (size_t i = 0; i < SWITCHES.size(); i++) {
            const Switch& s = SWITCHES[i];
            bool v = z0.*s.on;
            const double sx = x + i % 2 * (cw + 16), sy = y + i / 2 * 26.;
            if (k.check(Str("g") + s.key, sx, sy, cw, s.name, v)) store.set((Str("g_") + s.key).c_str(), v);
            if (k.over({sx, sy, cw, 24})) k.tip(s.tip);
          }
          y += (SWITCHES.size() + 1) / 2 * 26. + 10;
        }
        lab("Frames per second, at most");
        static const int C[4] = {30, 60, 120, 0};
        const int cap = (int)store.num("cap", 60);
        on = 1;
        for (int i = 0; i < 4; i++)
          if (cap == C[i]) on = i;
        p = k.segments("cap", {x, y, w, 34}, {"30, cool and quiet", "60", "120", "No limit"}, on);
        if (p >= 0) {
          store.set("cap", C[p]);
          pace();
        }
        y += 43;
        lab("Autosave, besides the save that is always kept");
        {
          static const int M[4] = {0, 3, 5, 10};
          const int mm = (int)store.num("auto", 5);
          on = 2;
          for (int i = 0; i < 4; i++)
            if (mm == M[i]) on = i;
          p = k.segments("auto", {x, y, w, 34}, {"Off", "3 minutes", "5 minutes", "10 minutes"}, on);
          if (p >= 0) store.set("auto", M[p]);
          y += 43;
        }
        lab("Size of text and buttons");
        static const int Z[4] = {85, 100, 120, 140};
        const int z = (int)store.num("size", 100);
        on = 1;
        for (int i = 0; i < 4; i++)
          if (z == Z[i]) on = i;
        p = k.segments("size", {x, y, w, 34}, {"Small", "Normal", "Large", "Larger"}, on);
        if (p >= 0) {
          store.set("size", Z[p]);
          titleH = 0;
        }
        y += 45;
        bool ad = store.yes("adapt", true), sf = store.yes("fps", false);
        if (k.check("adapt", x, y, w, "Lower the resolution automatically to stay smooth", ad)) {
          store.set("adapt", ad);
          if (view) {
            view->adaptive = ad;
            if (!ad) {
              view->scale = 1;
              view->resize(W, H, SDL_GetWindowPixelDensity(win));
            }
          }
        }
        y += 30;
        if (k.check("fps", x, y, w, "Show frames per second", sf)) store.set("fps", sf);
        y += 30;
        bool cm = store.yes("calm", false);
        if (k.check("calm", x, y, w, "Calm picture: no shaking, fewer sparks", cm)) store.set("calm", cm);
        y += 30;
        bool as = store.yes("autoshot", false);
        if (k.check("autoshot", x, y, w, "Let the arrow go by itself when the cross has shut on prey", as)) store.set("autoshot", as);
        y += 30;
        bool tp = store.yes("tips", true);
        if (k.check("tips", x, y, w, "Lessons, and cards about new things", tp)) {
          store.set("tips", tp);
          if (ui) ui->guide.on = tp;
        }
        y += 38;
        if (k.button("ok", {x, y, 90, 38}, "Done", {true})) ok();
        if (k.button("thanks", {x + 100, y, 190, 38}, "Who recorded it all")) credits();
        return y + 38 - y0;
      },
      [this] { repaint(); });
}
/** the people whose recordings one hears. Attribution is all most of them ask for */
void App::credits() {
  show(
      640, false,
      [this](double x, double y, double w) {
        const double y0 = y;
        Canvas& c = canvas;
        const J& l = audio.table()["credits"];
        c.text("Who recorded it all", x, y, 27, Col(snow), TITLE, 32);
        y += 42;
        for (const J& p : l.items()) {
          if (p["h"].isStr()) {
            y += 8;
            c.text(p["h"].str(), x, y, 16, Col(gold), TITLE, 24);
            y += 28;
          }
          if (p["t"].isStr()) y += c.para(p["t"].str(), x, y, w, 14, Col(soft), PLAIN, 19) + 6;
        }
        y += 8;
        if (kit.button("ok", {x, y, 90, 38}, "Back", {true})) ok();
        return y + 38 - y0;
      },
      [this] { settings(); });
}
void App::menu() {
  if (ui) ui->close();
  show(520, false, [this](double x, double y, double w) {
    const double y0 = y;
    Canvas& c = canvas;
    Kit& k = kit;
    c.text(host && !door ? "Paused" : "Mørketid", x, y, 27, Col(snow), TITLE, 32);
    y += 44;
    if (door) {
      c.text("Your camp is open. Friends choose Join and type:", x, y, 16, Col(0xd3deec), PLAIN, 22);
      y += 25;
      for (const Str& a : door->addresses()) {
        c.text(a, x, y, 22, Col(gold), BOLD, 29);
        if (k.button("copy" + a, {x + w - 70, y, 70, 28}, "Copy", {false, false, 14})) SDL_SetClipboardText(a.c_str());
        y += 31;
      }
      y += 4;
      y +=
          c.para(
              "On the same home network friends see your camp in the list by themselves. Over the internet, use a shared VPN such as Tailscale or Radmin, or forward port " +
                  S(door->port) + ". If Windows asks, allow Mørketid through the firewall.",
              x, y, w, 14.5, Col(mute), PLAIN, 19) +
          12;
    }
    if (k.button("ok", {x, y, w, 48}, "Back to the valley", {true, false, 19})) {
      ok();
      return 60.;
    }
    y += 57;
    if (host && !door) {
      if (k.button("camp", {x, y, w, 44}, "Open the camp to friends", {false, false, 17})) {
        openCamp();
        return 60.;
      }
      y += 53;
    }
    const Str l = host ? "Save and leave" : "Leave camp";
    if (const Winter* sl = slotOf(slotId); sl && host && !door && !sl->autos.empty()) {
      if (k.button("earlier", {x, y, w, 40}, "Go back to an earlier moment", {false, false, 16})) {
        earlier(slotId);
        return 60.;
      }
      y += 49;
    }
    double bx = x;
    auto b = [&](const Str& id, const Str& t) {
      const double bw = c.width(t, 16, BOLD) + 28;
      const Rect r{bx, y, bw, 38};
      bx += bw + 7;
      return k.button(id, r, t);
    };
    if (b("set", "Settings")) settings();
    else if (b("how", "Controls")) how();
    else if (b("home", l)) {
      problem = "home";
    } else if (b("full", "Full screen")) fullScreen(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
    return y + 38 - y0;
  });
}
double App::stats(const J& s, double x, double y, double w) {
  static const std::pair<const char*, const char*> L[6] = {{"Trees felled", "trees"},   {"Animals and fish", "game"},
                                                           {"Trolls slain", "k_troll"}, {"Fires lit", "fires"},
                                                           {"Nights slept", "slept"},   {"Visits from the nisse", "nisse"}};
  const double cw = (w - 22) / 2;
  for (int i = 0; i < 6; i++) {
    const double sx = x + i % 2 * (cw + 22), sy = y + i / 2 * 29.;
    canvas.text(L[i].first, sx, sy, 16, Col(snow), PLAIN, 25);
    canvas.right(S((int)m::round(s[L[i].second].num())), sx + cw, sy, 16, Col(snow), BOLD, 25);
    canvas.box({sx, sy + 26, cw, 1}, Col(0x2a3d5c));
  }
  return 92;
}
void App::dead(const J& m) {
  if (ui) ui->close();
  audio.play("dead");
  const bool perma = (bool)m["perma"];
  const Str line = "Day " + S(m["day"].i()) + ". Taken by " + m["why"].str() + "." +
                   (perma ? " In a Fimbulwinter there is no second chance." : " Your pack lies where you fell, marked on the map.");
  const J st = m["stats"];
  show(
      520, true,
      [this, perma, line, st](double x, double y, double w) {
        const double y0 = y;
        canvas.text(perma ? "The winter keeps you" : "You fall in the snow", x, y, 27, Col(snow), TITLE, 32);
        y += 44;
        y += canvas.para(line, x, y, w, 16.5, Col(0xd3deec), PLAIN, 23) + 12;
        if (st.isObj()) y += stats(st, x, y, w) + 8;
        if (kit.button("ok", {x, y, w, 48}, perma ? "Return to the title" : "Wake by your last bed", {true, false, 19})) ok();
        y += 48;
        const Winter* sl = slotOf(slotId);
        if (!perma && host && !door && sl && !sl->autos.empty()) {
          y += 14;
          canvas.text("Or go back to before it happened", x, y, 14.5, Col(mute), BOLD, 20);
          y += 25;
          for (size_t i = 0; i < sl->autos.size() && i < 4; i++) {
            if (kit.button("au" + S((int)i), {x, y, w, 40}, moment(sl->autos[i]), {false, false, 16})) {
              back = {slotId, (int)i};
              return y + 40 - y0;
            }
            y += 46;
          }
          y -= 6;
        }
        return y - y0;
      },
      [this, perma] {
        if (perma) {
          problem = "home";
        } else send(J::obj({{"c", "respawn"}}));
      });
}
void App::won(const J& m) {
  audio.play("sunback");
  const int v = m["vardes"].i();
  const Str t =
      "At noon on the fifteenth day a line of gold runs along the southern ridge, touches the roof of your house, and stays for eleven minutes. " +
      (v >= 4 ? Str("Out on the fjord a horn answers the four burning varder. A ship. They saw you.")
       : v    ? S(v) + " of the four varder " + (v == 1 ? "burns" : "burn") + " on the heights. Light them all and the coast will know."
              : Str("The heights are dark. Four varder still wait to be lit."));
  const J st = m["stats"];
  show(520, true, [this, t, st](double x, double y, double w) {
    const double y0 = y;
    canvas.text("The sun is back", x, y, 27, Col(snow), TITLE, 32);
    y += 44;
    y += canvas.para(t, x, y, w, 16.5, Col(0xd3deec), PLAIN, 23) + 12;
    y += stats(st, x, y, w) + 8;
    if (kit.button("ok", {x, y, w, 48}, "Stand in the light a while", {true, false, 19})) ok();
    return y + 48 - y0;
  });
}
void App::page(int n) {
  if (n < 0 || n >= (int)D.pages.size()) return;
  show(520, false, [this, n](double x, double y, double w) {
    const double y0 = y;
    const Page& p = D.pages[n];
    y += canvas.para(p.title, x, y, w, 27, Col(snow), TITLE, 32) + 12;
    y += canvas.para(p.text, x, y, w, 18, Col(0xd3deec), PLAIN, 26) + 14;
    if (kit.button("ok", {x, y, 200, 38}, "Put it in the journal", {true})) ok();
    return y + 38 - y0;
  });
}
void App::sign(int id) {
  const Struct* s = game->st->get(id);
  if (!s) return;
  auto text = std::make_shared<Str>(s->text);
  auto done = [this, id, text] { send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", id}, {"x", *text}})); };
  show(520, false, [this, text, done](double x, double y, double w) {
    const double y0 = y;
    canvas.text("Signboard", x, y, 27, Col(snow), TITLE, 32);
    y += 44;
    const bool e = kit.field("sign", {x, y, w, 40}, *text, 40, "What should it say?");
    y += 52;
    if (kit.button("ok", {x, y, 100, 38}, "Paint it", {true}) || e) {
      kit.focus.clear();
      done();
      shut();
    }
    return y + 38 - y0;
  });
  kit.focus = "sign";
}

// ---------------------------------------------------------------- hands
void App::event(const SDL_Event& e) {
  const double dn = SDL_GetWindowPixelDensity(win);
  switch (e.type) {
    case SDL_EVENT_QUIT: quit = true; break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
      SDL_GetWindowSizeInPixels(win, &W, &H);
      if (view) view->resize(W, H, dn);
      titleH = 0;
      if (rate) pace();
      break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
      focused = false;
      keys.clear();
      ms.l = ms.r = false;
      break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED: focused = true; break;
    case SDL_EVENT_MOUSE_MOTION: mouseTo(e.motion.x * dn, e.motion.y * dn); break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
      mouseTo(e.button.x * dn, e.button.y * dn);
      mouse(e.button.button == SDL_BUTTON_LEFT     ? 0
            : e.button.button == SDL_BUTTON_MIDDLE ? 1
            : e.button.button == SDL_BUTTON_RIGHT  ? 2
                                                   : 9,
            e.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
      break;
    case SDL_EVENT_MOUSE_WHEEL:
      kit.in.wheel += e.wheel.y;
      if (!demo && view && !modal && !kit.overUi()) view->zoomT = clamp(view->zoomT * std::pow(1.1, -e.wheel.y), 7, 38);
      break;
    case SDL_EVENT_TEXT_INPUT: kit.in.typed += e.text.text; break;
    case SDL_EVENT_KEY_DOWN:
      if (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && (e.key.mod & SDL_KMOD_ALT))) {
        if (!e.key.repeat) fullScreen(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
        break;
      }
      if (!kit.focus.empty()) {
        Input& in = kit.in;
        switch (e.key.key) {
          case SDLK_BACKSPACE: in.back = true; break;
          case SDLK_DELETE: in.del = true; break;
          case SDLK_LEFT: in.left = true; break;
          case SDLK_RIGHT: in.right = true; break;
          case SDLK_HOME: in.home = true; break;
          case SDLK_END: in.end = true; break;
          case SDLK_RETURN:
          case SDLK_KP_ENTER: in.enter = true; break;
          case SDLK_ESCAPE:
            in.esc = true;
            if (!modal) kit.focus.clear();
            else ok();
            break;
          case SDLK_V:
            if (e.key.mod & SDL_KMOD_CTRL) in.paste = true;
            break;
          default: break;
        }
        break;
      }
      if (!e.key.repeat) key(e.key.scancode, true, e.key.mod & SDL_KMOD_SHIFT);
      break;
    case SDL_EVENT_KEY_UP: key(e.key.scancode, false); break;
    default: break;
  }
}
void App::mouseTo(double x, double y) {
  if (ms.r && ms.seen && view && !demo) view->yawT -= (x - ms.x) * .006;
  ms.x = x;
  ms.y = y;
  ms.seen = true;
  kit.in.mx = x / canvas.scale;
  kit.in.my = y / canvas.scale;
}
void App::mouse(int b, bool down) {
  if (b > 2) return;
  audio.start();
  kit.in.down[b] = down;
  (down ? kit.in.hit : kit.in.up)[b] = true;
  if (demo || !ui) return;
  if (!down) {
    if (b == 0) {
      ms.l = false;
      release();
    }
    if (b == 2) ms.r = false;
    return;
  }
  if (modal || kit.overUi()) return;
  if (b == 0) {
    if (ui->open == "pack" && !ui->cont.empty()) {
      ui->close();
      return;
    }
    ms.l = true;
    press();
  } else if (b == 2) {
    if (!ui->building.empty()) ui->stopBuild();
    else ms.r = true;
  } else send(J::obj({{"c", "ping"}, {"x", cur.x}, {"z", cur.z}}));
}
void App::key(SDL_Scancode k, bool down, bool shift) {
  if (!down) {
    keys.erase(k);
    return;
  }
  kit.in.shift = shift;
  if (k == SDL_SCANCODE_ESCAPE) kit.in.esc = true;
  if (modal) {
    if (!modalNew && (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER)) ok();
    return;
  }
  if (demo || !ui || !game) return;
  keys.insert(k);
  Game& g = *game;
  Ui& u = *ui;
  if (k == SDL_SCANCODE_ESCAPE) {
    if (u.putAway()) {
    } else if (!u.building.empty()) u.stopBuild();
    else if (u.modify && u.open.empty()) u.setModify(false);
    else if (!u.open.empty()) u.close();
    else if (g.fish.on) stopFish();
    else if (g.job.on) send(J::obj({{"c", "stop"}}));
    else menu();
    return;
  }
  if (g.dead) return;
  if (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER) {
    keys.clear();
    u.chat();
    return;
  }
  if (g.sunk.on) {
    if (k == SDL_SCANCODE_E || k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_W) {
      send(J::obj({{"c", "climb"}}));
      tugT = now;
    }
    return;
  }
  if (g.sleeping) {
    if (k == SDL_SCANCODE_E || k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_W) send(J::obj({{"c", "wake"}}));
    return;
  }
  if (u.open == "sauna") {
    if (k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_2) return u.swat();
    if (k == SDL_SCANCODE_F || k == SDL_SCANCODE_1) return u.ladle();
    if (k == SDL_SCANCODE_E || k == SDL_SCANCODE_W || k == SDL_SCANCODE_A || k == SDL_SCANCODE_S || k == SDL_SCANCODE_D ||
        k == SDL_SCANCODE_TAB)
      return standUp();
    return;
  }
  if (u.open == "fire") {
    if (k >= SDL_SCANCODE_1 && k <= SDL_SCANCODE_6) return u.tend(k - SDL_SCANCODE_1, shift);
    if (k == SDL_SCANCODE_W || k == SDL_SCANCODE_A || k == SDL_SCANCODE_S || k == SDL_SCANCODE_D || k == SDL_SCANCODE_SPACE) u.close();
  }
  if (k >= SDL_SCANCODE_1 && k <= SDL_SCANCODE_8) {
    g.h = k - SDL_SCANCODE_1;
    audio.play("ui");
  }
  switch (k) {
    case SDL_SCANCODE_TAB:
    case SDL_SCANCODE_I: u.toggle("pack"); break;
    case SDL_SCANCODE_B:
      if (!u.building.empty()) u.stopBuild();
      u.toggle("build");
      break;
    case SDL_SCANCODE_M: u.toggle("map"); break;
    case SDL_SCANCODE_N: u.read(); break;
    case SDL_SCANCODE_J: u.toggle("journal"); break;
    case SDL_SCANCODE_L: u.toggle("saga"); break;
    case SDL_SCANCODE_K: u.toggle("skills"); break;
    case SDL_SCANCODE_O: u.toggle("wear"); break;
    case SDL_SCANCODE_Q: view->yawT += (shift ? -1 : 1) * PI / 4; break;
    case SDL_SCANCODE_R:
      u.rot = u.building == "stairs" ? std::fmod(std::round(u.rot / 2) * 2 + 2, 8) : std::fmod(u.rot + (shift ? 1 / 3. : 1), 8);
      break;
    case SDL_SCANCODE_T:
      if (!u.building.empty()) u.storey = !u.storey;
      break;
    case SDL_SCANCODE_P:
      if (!u.building.empty()) u.nextPaint(shift ? -1 : 1);
      break;
    case SDL_SCANCODE_U:
      if (u.open == "im") u.close();
      else if (u.modify) u.setModify(false);
      else improve();
      break;
    case SDL_SCANCODE_E:
      if ((u.open == "pack" && !u.cont.empty()) || u.open == "forge" || u.open == "fire" || u.open == "saga") u.close();
      else interact(false, shift);
      break;
    case SDL_SCANCODE_F: interact(true, false); break;
    case SDL_SCANCODE_X: skis(); break;
    case SDL_SCANCODE_Z: u.nextShot(shift ? -1 : 1); break;
    case SDL_SCANCODE_SPACE: dodge(); break;
    case SDL_SCANCODE_G: send(J::obj({{"c", "drop"}, {"i", g.h}})); break;
    case SDL_SCANCODE_V:
      send(J::obj({{"c", "snow"}}));
      once("eat", .7);
      break;
    case SDL_SCANCODE_H: once("wave", 1.4); break;
    case SDL_SCANCODE_DELETE:
    case SDL_SCANCODE_BACKSPACE: demolish(); break;
    default: break;
  }
}
void App::once(const char* a, double d, std::function<void()> fn) {
  if (game->busy() || act.on) return;
  act = {true, a, 0, d, false, std::move(fn)};
  game->a = a;
}
void App::interact(bool alt, bool many) {
  Game& g = *game;
  if (g.busy()) return;
  if (g.fish.on) {
    if (g.fish.st == "bite") hook();
    else stopFish();
    return;
  }
  if (!tgt) return;
  const Aim t = tgt;
  const Struct* s = t.k == Aim::StructT ? g.st->get(t.id) : nullptr;
  if (t.k == Aim::StructT && !s) return;
  if (s && s->d->cat == "Camp" && !s->ever && (alt || t.text == "Pack up") && !(s->d->hasFire && s->lit)) {
    once("pick", .4);
    return send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", t.id}, {"alt", 1}}));
  }
  if (s && s->t == "wall_door") return send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", t.id}}));
  if (s && s->d->hasSeat && !(alt && s->d->seat.sauna)) return sitDown(*s);
  g.r = std::atan2(t.x - g.x, t.z - g.z);
  if (s && s->t == "sign") return sign(s->id);
  if (s && !alt && s->d->hasFire && s->d->station == "fire" && !s->ever) {
    g.vx = g.vz = 0;
    ui->fireId = s->id;
    ui->show("fire");
    return;
  }
  if (s && alt && s->d->hasFire && s->lit && s->has("kettle") && !many)
    return send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", s->id}, {"kettle", 1}}));
  if (s && s->t == "fiddle") {
    act = {};
    g.a = "play";
    musicT = 6.4;
  }
  static const char* const K[] = {"", "node", "struct", "item", "mob", "player", "ice"};
  const J id = t.k == Aim::PlayerT ? J(t.pid) : J(t.id);
  send(J::obj({{"c", "use"}, {"k", K[t.k]}, {"id", id}, {"x", t.x}, {"z", t.z}, {"alt", alt ? 1 : 0}, {"many", alt || many ? 1 : 0}}));
  if (t.k == Aim::NodeT || t.k == Aim::ItemT) once("pick", .34);
}
/** take the nearest free place on a seat, or stand up again */
void App::sitDown(const Struct& s) {
  Game& g = *game;
  if (g.sit) return standUp();
  const SeatDef& S0 = s.d->seat;
  const double c = std::cos(s.r), q = std::sin(s.r);
  bool ok = false;
  Vec2d b;
  double bd = 9;
  for (const Vec2d& p : S0.at) {
    const double x = s.x + p.x * c + p.z * q, z = s.z - p.x * q + p.z * c;
    bool used = false;
    for (const auto& [id, o] : g.players)
      if (id != g.me && o.on && starts(o.a, "sit") && dist(o.x, o.z, x, z) < .35) used = true;
    const double d = dist(x, z, g.x, g.z);
    if (!used && d < bd) {
      bd = d;
      b = {x, z};
      ok = true;
    }
  }
  if (!ok) return ui->toast("No room here", "info");
  g.sit = s.id;
  g.x = b.x;
  g.z = b.z;
  g.fy = s.y;
  g.r = s.r;
  g.a = S0.lean || S0.bath ? "sitback" : "sit";
  g.vx = g.vz = 0;
  act = {};
  audio.play("cloth", g.x, g.z);
  if (S0.sauna) {
    g.a = S0.low ? "sitlow" : "sit";
    satT = now;
    send(J::obj({{"c", "sauna"}, {"do", "in"}, {"id", s.id}}));
    ui->enterBath(s.id);
    audio.play("door", s.x, s.z);
  }
}
/** step off toward the front of the seat, or wherever there is room */
void App::standUp() {
  Game& g = *game;
  const Struct* s = g.st->get(g.sit);
  g.sit = 0;
  g.a = "idle";
  if (ui && ui->open == "sauna") ui->close();
  if (!s) return;
  if (s->d->seat.sauna) {
    send(J::obj({{"c", "sauna"}, {"do", "out"}}));
    audio.play("door", s->x, s->z);
  }
  const double w = std::max(s->d->box[0], s->d->box[1]) + .42;
  static const double O[6][2] = {{0, 1}, {.7, .7}, {-.7, .7}, {1, 0}, {-1, 0}, {0, -1}};
  for (const auto& o : O) {
    const double x = s->x + (o[0] * std::cos(s->r) + o[1] * std::sin(s->r)) * w,
                 z = s->z + (o[1] * std::cos(s->r) - o[0] * std::sin(s->r)) * w;
    const Vec2d v = g.st->collide(x, z, .3, false, s->y);
    if (dist(v.x, v.z, x, z) < .08 && std::fabs(g.st->stand(x, z, s->y) - s->y) < .5 && g.st->sight(s->x, s->z, x, z, s->y)) {
      g.x = x;
      g.z = z;
      break;
    }
  }
  g.fy = g.st->stand(g.x, g.z, s->y);
}
/** the built piece under the cursor, on the storey you stand on */
Struct* App::pointed(double r) {
  Game& g = *game;
  if (ms.seen)
    if (Struct* s = view->over(ms.x, ms.y)) return s;
  Struct* b = nullptr;
  g.st->structsNear(cur.x, cur.z, 2.6, [&](Struct& s) {
    const Kind k = s.d->kind;
    if (s.d->hidden || s.y > g.fy + 2.6 || s.y < g.fy - 1) return;
    double d;
    if (k == Kind::Edge) {
      const double u = s.r ? cur.z - s.z : cur.x - s.x, n = s.r ? cur.x - s.x : cur.z - s.z;
      d = std::hypot(std::max(0., std::fabs(u) - 1), n) + .06;
    } else d = dist(s.x, s.z, cur.x, cur.z) + (k == Kind::Cell ? s.t == "roof" ? 1.1 : .75 : k == Kind::Stair ? .35 : -.15);
    if (d < r) {
      r = d;
      b = &s;
    }
  });
  return b;
}
void App::improve() {
  Game& g = *game;
  const Struct* s = pointed();
  if (!s && tgt.k == Aim::StructT) s = g.st->get(tgt.id);
  if (!s) return ui->setModify(true);
  if (dist(s->x, s->z, g.x, g.z) > 8.5) return ui->toast("Too far away", "info");
  if (s->d->hidden || s->ever) return;
  if (g.st->apart(g.x, g.z, g.fy, *s)) return ui->toast("There is a wall between you and that", "info");
  ui->improve(s->id);
}
void App::skis() {
  Game& g = *game;
  if (g.sit || g.swimming()) return;
  if (!g.count("skis")) return ui->toast("You have no skis. Craft them at a workbench, or trade with Áilu", "warn");
  if (!g.ski && g.st->decked(g.x, g.z, g.fy)) return ui->toast("Not indoors", "warn");
  g.ski = !g.ski;
  audio.play("cloth", g.x, g.z);
}
void App::dodge() {
  Game& g = *game;
  const double cost = rollCost(g.fx(Fx::dodge));
  if (g.ride) return send(J::obj({{"c", "use"}, {"k", "mob"}, {"id", g.ride}}));
  if (g.busy() || g.dodge > 0 || g.puff > 0 || g.ski || g.swimming()) return;
  if (g.sit) return standUp();
  if (g.kg > g.cap || g.snowHere > .85) {
    if (now - slumpT < 1.1) return;
    slumpT = now;
    once("slump", .5);
    audio.play("cloth");
    ui->toast(g.kg > g.cap ? "Too much on your back to roll. Put something down" : "Too deep to roll here", "warn");
    return;
  }
  if (g.stam < cost) {
    if (now - slumpT < .9) return;
    slumpT = now;
    once("slump", .5);
    audio.play("gasp");
    ui->toast("Out of breath", "warn");
    return;
  }
  g.stam -= cost;
  g.dodge = .42;
  g.puff = .6;
  g.dr = std::hypot(g.vx, g.vz) > .6 ? std::atan2(g.vx, g.vz) : g.r;
  act = {};
  draw = -1;
  audio.play("dodge");
}
void App::demolish() {
  Game& g = *game;
  const Struct* s = pointed();
  int id = s ? s->id : 0;
  const char* k = "struct";
  for (const auto& [i, m] : g.mobs)
    if ((m.k == "sled" || m.k == "dogsled") && dist(m.x, m.z, cur.x, cur.z) < 1.2) {
      id = i;
      k = "mob";
    }
  if (id) send(J::obj({{"c", "demolish"}, {"id", id}, {"k", k}}));
}
double App::drawT() const {
  const Gear q = game->h < (int)game->inv.size() ? gear(game->inv[game->h]) : Gear{};
  double quick = 1;
  for (const Stack& e : game->eq)
    if (e) quick += ITEM(e.i).quick;
  return (q && q.draw ? q.draw : .8) / quick;
}
/** where the arrow is meant to go, for the rules */
J App::shot(double pow) const {
  J j = J::obj({{"c", "shoot"}, {"a", aim}, {"pow", pow}});
  if (mark) j.set("id", mark);
  else {
    j.set("x", cur.x);
    j.set("z", cur.z);
    j.set("y", game->st->ground(cur.x, cur.z) + .25);
  }
  return j;
}
/** hands over a fire */
void App::tending(const char* what) {
  const Str w = what;
  Game& g = *game;
  const Struct* F = g.st->get(ui->fireId);
  if (w == "put") audio.play("cloth");
  if (act.on) return;
  const bool low = F && (F->d->as == "campfire" || F->d->as == "campstove" || F->d->as == "hearth"), feed = w == "fuel" || w == "put";
  act = {true, !low ? "pick" : feed ? "feed" : "turnit", 0, feed ? .56 : .5, false, nullptr};
  g.a = act.a;
}
int App::storey() const { return std::min(STOREYS - 1, game->st->level(game->x, game->z, game->fy) + ui->storey); }
void App::press() {
  Game& g = *game;
  if (g.busy()) return;
  if (g.fish.on) {
    if (g.fish.st == "bite") hook();
    return;
  }
  if (g.swimming()) {
    ms.l = false;
    return;
  }
  if (!ui->building.empty()) return place();
  if (ui->modify) {
    ms.l = false;
    if (const Struct* s = view->over(ms.x, ms.y)) {
      if (dist(s->x, s->z, g.x, g.z) > 8.8) return ui->toast("Too far away", "info");
      if (g.st->apart(g.x, g.z, g.fy, *s)) return ui->toast("There is a wall between you and that", "info");
      ui->improve(s->id);
    }
    return;
  }
  if (ui->open == "build") ui->close();
  if (g.sit) return;
  const Str t = g.tool();
  if ((t == "crossbow" || t == "throw") && !act.on) return fire();
  if (t == "bow") {
    const bool any = !g.shaft().empty();
    if (!any) return ui->toast(g.heldItem() == "sling" ? "No stones" : "No arrows", "warn");
    draw = 0;
  }
}
/** crossbows and thrown things go off at a click */
void App::fire() {
  Game& g = *game;
  if (shotT > 0) return;
  if (const Str i = g.heldItem(); !i.empty() && ITEM(i).home && g.away()) return;
  const Gear q = gear(g.inv[g.h]);
  const bool bow = q.def->tool == "crossbow";
  if (bow) {
    const bool any = !g.shaft().empty();
    if (!any) {
      ms.l = false;
      return ui->toast(g.heldItem() == "flaregun" ? "No flares" : "No bolts", "warn");
    }
  }
  g.r = aim;
  shotT = bow ? q.spd * q.draw * (1 - std::min(.6, g.fx(Fx::load))) : .6;
  const J shot = this->shot(1);
  ui->cross.gone = 0;
  ui->cross.lock = mark;
  if (bow) {
    send(shot);
    view->shake = std::max(view->shake, .16);
    if (auto a = view->actors.find(g.me); a != view->actors.end()) a->second->strike("fire", .36);
    {
      Actor* me = nullptr;
      if (auto a = view->actors.find(g.me); a != view->actors.end()) me = a->second.get();
      act = {true, "fire", 0, .36, false, nullptr};
      g.a = "fire";
      loadH = g.h;
      loadT = shotT > .8 && me ? shotT - .4 : 0;
    }
  } else {
    const Str how = g.heldItem() == "javelin" ? "hurl" : "throw";
    act = {true, how, 0, .55, false, [this, shot] { send(shot); }};
    g.a = how;
    if (auto a = view->actors.find(g.me); a != view->actors.end()) a->second->strike(how, .55);
    audio.play("swing");
  }
}
void App::release() {
  if (draw > .12 && ui && game) {
    send(shot(clamp(draw / drawT())));
    ui->cross.gone = 0;
    view->shake = std::max(view->shake, .06);
  }
  draw = -1;
}
void App::place() {
  Game& g = *game;
  const Str b = ui->building;
  const int l = storey();
  const Placed p = g.st->place(b, cur.x, cur.z, ui->rot, l);
  if (!p.ok) {
    ui->placeWhy = p.why;
    audio.play("thud", g.x, g.z);
    return;
  }
  if (dist(g.x, g.z, p.x, p.z) > 8.8) return;
  if (!ui->afford(b)) return ui->toast("Missing materials", "warn");
  g.r = std::atan2(p.x - g.x, p.z - g.z);
  send(J::obj({{"c", "build"}, {"b", b}, {"x", cur.x}, {"z", cur.z}, {"r", ui->rot}, {"l", l}, {"p", ui->paint}, {"p2", ui->trim}}));
  once("hammer", .4);
}
void App::stopFish() {
  send(J::obj({{"c", "fish"}, {"st", "stop"}}));
  game->fish.on = false;
  game->a = "idle";
}
void App::hook() {
  game->fish.st = "reel";
  fish = {0, .4, .5, 0, .32};
  audio.play("swing");
}
void App::fishing(double dt) {
  Game& g = *game;
  if (!g.fish.on) return;
  auto end = [&](const char* st) {
    send(J::obj({{"c", "fish"}, {"st", st}}));
    g.fish.on = false;
  };
  g.fish.t += dt;
  if (g.fish.st == "bite" && g.fish.t > 1.5) return end("lost");
  if (g.fish.st != "reel") return;
  auto& f = fish;
  constexpr double Z = .3;
  f.vz = clamp(f.vz + (R() - .5) * dt * 9 - (f.z - .5) * dt * 1.4, -.75, .75);
  f.z = clamp(f.z + f.vz * dt, Z / 2, 1 - Z / 2);
  f.v = clamp(f.v + (ms.l || keyDown(SDL_SCANCODE_E) || keyDown(SDL_SCANCODE_SPACE) ? .78 : -.62) * dt);
  f.p = clamp(f.p + (std::fabs(f.v - f.z) < Z / 2 ? .3 : -.2) * dt);
  if (f.p >= 1) {
    end("land");
    audio.play("splash", g.x, g.z);
  } else if (f.p <= 0) end("lost");
}
void App::swing() {
  Game& g = *game;
  const Stack hs = g.h < (int)g.inv.size() ? g.inv[g.h] : Stack{};
  const ItemDef* d = hs ? &ITEM(hs.i) : nullptr;
  const Str t = d ? d->tool : "";
  auto useIt = [&](const char* a) {
    ms.l = false;
    const int h = g.h;
    once(a, .8, [this, h] { send(J::obj({{"c", "item"}, {"i", h}})); });
  };
  if (t == "horn") {
    ms.l = false;
    once("horn", 1.3, [this] { send(J::obj({{"c", "horn"}})); });
    return;
  }
  if (d && t.empty()) {
    if (d->heat || hs.i == "whetstone" || d->balm || d->food || d->water || d->hp || d->rest || d->wear >= 0)
      useIt(d->wear >= 0 ? "pick" : "eat");
    return;
  }
  if (broken(hs) && now - brokeT > 7) {
    brokeT = now;
    ui->toast(d->name + " is broken. A forge makes it new again", "warn");
  }
  if (t == "rod") {
    ms.l = false;
    return interact(false, false);
  }
  if (t == "crossbow" || t == "throw") return fire();
  if (d && d->mul) {
    ms.l = false;
    return;
  }
  const Gear G = gear(hs);
  const bool sinks = !g.st->decked(g.x, g.z, g.fy) && !g.ice;
  int node = -1;
  double bs = 9;
  if (g.fy < g.st->ground(g.x, g.z) + 1)
    g.world->near(g.x, g.z, 3.4, [&](const Node& n) {
      const NodeDef& q = *n.d;
      if (q.tool.empty() || g.st->gone(n.id)) return;
      const double e = dist(n.x, n.z, g.x, g.z) - q.r * n.s;
      if (e > 1.75) return;
      const double a = std::fabs(wrapPi(std::atan2(n.x - g.x, n.z - g.z) - aim));
      if (a > 1.35) return;
      const double s = e + a * 1.1 + (q.tool == t ? 0 : 1.5);
      if (s < bs) {
        bs = s;
        node = n.id;
      }
    });
  bool foe = false;
  for (const auto& [id, m] : g.mobs)
    if (!tame(m.k) && m.a != "die" && dist(m.x, m.z, g.x, g.z) < 3.6 && std::fabs(wrapPi(std::atan2(m.x - g.x, m.z - g.z) - aim)) < 1)
      foe = true;
  int sid = 0;
  if (t == "hammer")
    if (const Struct* s = pointed(1.6)) sid = s->id;
  const bool on = node >= 0 && !foe;
  g.r = on ? std::atan2(g.world->nodes[node].x - g.x, g.world->nodes[node].z - g.z) : aim;
  const bool wide = d && t == "axe" && d->sweep;
  const double dir0 = g.r;
  combo = now - lastBlow < 1.4 ? combo + 1 : 0;
  lastBlow = now;
  const bool odd = combo % 2;
  const Str a = t == "sword" || t == "club" ? (odd ? "slash2" : "slash")
                : t == "knife" && d->sweep  ? (odd ? "slash2" : "slash")
                : wide && node < 0          ? "sweep"
                : t == "maul"               ? "mine"
                : t == "spear"              ? (odd ? "thrust2" : "thrust")
                : foe && t != "axe"         ? "stab"
                : t == "axe"                ? "chop"
                : t == "pick"               ? "mine"
                : t == "hammer"             ? "hammer"
                : t == "shovel" && !foe     ? "dig"
                : !d && !foe && node < 0 && sinks && g.st->drift(g.x + std::sin(dir0) * .8, g.z + std::cos(dir0) * .8) > .09 ? "scoop"
                                                                                                                             : "stab";
  Actor* me = nullptr;
  if (auto i = view->actors.find(g.me); i != view->actors.end()) me = i->second.get();
  const double dur = std::max(.32, (G ? G.spd : .48) + (a == "chop" || a == "mine" ? .1
                                                        : a == "dig"               ? .16
                                                        : a == "scoop"             ? .12
                                                                                   : .03)),
               dir = g.r, st = G ? G.stam : 1;
  J c = J::obj({{"c", "swing"}, {"a", dir}});
  if (node >= 0) c.set("id", node);
  if (sid) c.set("sid", sid);
  act = {true, a, 0, dur, false, [this, c, st] {
           send(c);
           audio.play("swing");
           game->stam = std::max(0., game->stam - 4.5 * st);
         }};
  g.a = a;
  if (me) me->strike(a, dur);
}

// ---------------------------------------------------------------- one frame
void App::fullScreen(bool on) {
  SDL_SetWindowFullscreen(win, on);
  store.set("full", on);
}
/** draw on every n-th refresh of the screen: 60 on a 120 Hz screen, 72 on a 144 Hz one. Waiting for a clock instead would stutter against it */
void App::pace() {
  const double cap = store.num("cap", 60);
  rate = 0;
  if (!cap) {
    SDL_GL_SetSwapInterval(0);
    return;
  }
  const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
  const double hz = m && m->refresh_rate > 20 ? m->refresh_rate : 60;
  const int n = std::max(1, (int)std::floor(hz / cap + .25));
  if (SDL_GL_SetSwapInterval(n)) rate = hz / n;
  else if (SDL_GL_SetSwapInterval(1)) rate = n == 1 ? hz : 0;
}
/** how many frames a second are worth drawing: less behind a menu, much less when another window is in front */
double App::frameLimit() const {
  const double cap = store.num("cap", 60), p = paused() ? 20 : 0, a = !focused ? 15 : 0;
  double l = rate ? rate * 1.2 : cap;
  for (double v : {p, a})
    if (v && (!l || v < l)) l = v;
  return l;
}
/** a drum that starts when something great is awake, and does not let go */
void App::drums(double dt) {
  Game& g = *game;
  int ph = 0;
  bool on = false, small = true;
  uint32_t key = 0;
  for (const auto& [id, f] : g.foes) {
    if (!g.facing(id)) continue;
    on = true;
    ph = std::max(ph, f.phase);
    small &= f.side;
    key = (uint32_t)std::hash<Str>{}(f.k);
  }
  if (paused() || g.dead) on = false;
  int beasts = 0;
  for (const auto& [id, m] : g.mobs)
    if (m.d && m.d->dmg >= 9 && !tame(m.k) && (m.a == "attack" || m.a == "run" || m.a == "act") && dist(m.x, m.z, g.x, g.z) < 17) beasts++;
  if (beasts) hunted = std::min(7., hunted + dt * 3);
  else hunted = std::max(0., hunted - dt);
  audio.war = on ? small ? 2 : 2 + std::min(2, ph) : hunted > 2 && !paused() && !g.dead ? 1 : 0;
  audio.warKey = on ? key : 2;
  audio.giant = on && !small;
  audio.armed = g.heldItem() == "pan" || g.heldItem() == "copperpan" ? Str("pan") : g.tool();
  if (const PView* p = g.my()) {
    const Hero& h = heroOf(p->ch);
    audio.throat = h.look.beard.empty() ? p->ch == "bjorn" ? "man" : "woman" : "man";
    audio.pitch = clamp(1 / std::max(.6, h.h * std::sqrt(h.w)), .8, 1.35);
  }
  if ((sceneT -= dt) < 0) {
    sceneT = .5;
    auto& q = audio.mood;
    q.wood = g.world->forest(g.x, g.z);
    q.shore = q.ice = 0;
    q.rush = g.world->gen == 3 ? clamp(1 - g.world->riverDist(g.x, g.z) / 16) * (g.world->open(g.x, g.z) ? 1 : 0) : 0;
    for (int i = 0; i < 12 && g.world->gen == 3; i++) {
      const double d = 4 + i % 3 * 4, a = i * .524, x = g.x + std::sin(a) * d, z = g.z + std::cos(a) * d;
      if (g.world->riverDist(x, z) < 5 && g.world->open(x, z)) q.rush = std::max(q.rush, 1 - d / 16);
    }
    for (int i = 0; i < 16; i++) {
      const double d = i < 8 ? 5 : 11, a = i * .785, x = g.x + std::sin(a) * d, z = g.z + std::cos(a) * d;
      if (!g.world->isWater(x, z)) continue;
      if (g.world->open(x, z)) q.shore = std::max(q.shore, i < 8 ? 1. : .5);
      else q.ice = std::max(q.ice, i < 8 ? 1. : .6);
    }
    q.fry = q.boil = 0;
    g.st->structsNear(g.x, g.z, 8, [&](const Struct& s) {
      if (!s.lit) return;
      for (const Spit& k : s.ck)
        if (k) {
          const Recipe* r = D.recipe(k.r);
          if (!r) continue;
          q.fx = s.x;
          q.fz = s.z;
          if (r->how == "pot") q.boil = std::max(q.boil, clamp(k.a * 1.3));
          else if (r->how != "oven") q.fry = 1;
        }
    });
    const double top = g.vit(V_TOP, 100), hp = g.vit(V_HP, 100) / (top ? top : 100);
    q.hurt = g.dead ? 0 : clamp((.32 - hp) / .32);
    q.puff = !g.dead && !g.sleeping && g.stam < 16 ? 1 : 0;
  }
}
void App::play(double dt) {
  Game& g = *game;
  Ui& u = *ui;
  View& v = *view;
  const bool pz = paused();
  if (alone && !pz && v.slowT > 0) dt *= .32;
  const double d = pz ? 0 : dt;
  if (host && !pz) {
    hostAcc = std::min(.5, hostAcc + dt);
    while (hostAcc >= .1) {
      hostAcc -= .1;
      host->tick(.1);
    }
    if ((saveT -= dt) < 0) {
      saveT = 30;
      save();
    }
    autosaves(dt);
  }
  if (door) door->pump(now);
  if (away) {
    away->pump();
    if (away->lost) {
      problem = "!" + away->why;
      return;
    }
  }
  if (!pz) g.t += dt * g.speed / g.day;
  g.w = weatherAt(g.seed, g.t, g.force);
  g.interp(now);
  drums(dt);
  {
    const Struct* q = g.sit ? g.st->get(g.sit) : nullptr;
    const bool in = q && q->d->seat.sauna;
    if (in && (u.open != "sauna" || (now - satT > 1.6 && g.vit(V_BATH, 0) < 1))) standUp();
    const bool on = in && g.sit;
    if (on != v.bath.on) {
      v.enterSauna(on ? g.sit : 0);
      if (on) {
        yawWas = v.yawT;
        v.yawT = q->r + (q->d->seat.low ? .75 : q->d->steam.at[0] > .3 ? -.22 : .12);
      } else v.yawT = yawWas;
    }
    if (on) g.r = q->r + (q->d->seat.low ? PI : 0);
    if (g.gone > 0 && v.time - g.gone > 7) g.gone = 0;
  }
  const bool blocked = modal || u.typing || u.open == "sauna" || u.open == "map" || u.open == "journal" || u.open == "trade" ||
                       u.open == "skills" || u.open == "board" || u.open == "talk" || u.open == "saga" || u.open == "book" ||
                       u.open == "forge" || u.open == "fire";
  auto K = [&](SDL_Scancode k) { return keyDown(k); };
  const double sideK = K(SDL_SCANCODE_D) - K(SDL_SCANCODE_A);
  v.close = u.open == "wear";
  if ((u.open == "forge") != v.bench.on) {
    v.bench.on = !v.bench.on;
    if (v.bench.on) { // turn to where there is room for the anvil, and look on from the free side
      const Struct* F = g.st->get(u.forgeId);
      const double a0 = F ? std::atan2(F->x - g.x, F->z - g.z) : g.r;
      double best = -9, pick = a0;
      int sd = 1;
      for (int i = 0; i < 12; i++)
        for (int q : {1, -1}) {
          const double a = a0 + i * PI / 6, e = a + q * .95;
          auto open_ = [&](double an, double from, double to) {
            double n = 0;
            for (double d = from; d <= to; d += .35) {
              const double x = g.x + std::sin(an) * d, z = g.z + std::cos(an) * d;
              const Vec2d c = g.st->collide(x, z, .22, false, g.fy);
              if (dist(c.x, c.z, x, z) < .03) n++;
              else break;
            }
            return n;
          };
          const double k = open_(a, .5, 1.5) * 2 + open_(e, .6, 3.4) +
                           (std::fabs(wrapPi(a - a0)) > .8 && std::fabs(wrapPi(a - a0)) < 2.2 ? 1.2 : 0) -
                           (std::fabs(wrapPi(e - a0)) < .7 ? 2 : 0) + (q > 0 ? .1 : 0);
          if (k > best) {
            best = k;
            pick = a;
            sd = q;
          }
        }
      benchA = pick;
      yawWas = v.yawT;
      v.yawT = pick + sd * .95;
    } else v.yawT = yawWas;
  }
  if ((u.open == "fire") != v.hearth.on) {
    v.hearth.on = !v.hearth.on;
    if (v.hearth.on)
      if (const Struct* F = g.st->get(u.fireId)) {
        v.hearth.id = F->id;
        v.fronts[F->id] = std::atan2(g.x - F->x, g.z - F->z);
        const double b0 = v.frontOf(*F);
        const bool wall = F->d->as != "campfire" && F->d->as != "brazier" && F->d->as != "bronzebrazier";
        double best = -9, pick = b0;
        for (double off0 : {.75, -.75, 1.05, -1.05, .5, -.5}) {
          const double off = wall ? off0 : PI + off0;
          const double a = b0 + off;
          double n = 0;
          for (double q = .7; q < 3; q += .3) {
            const double x = F->x + std::sin(a) * q, z = F->z + std::cos(a) * q;
            const Vec2d c = g.st->collide(x, z, .15, false, g.fy);
            if (dist(c.x, c.z, x, z) < .03) n++;
            else break;
          }
          n += std::min(1., std::fabs(wrapPi(a - std::atan2(g.x - F->x, g.z - F->z))) * 1.3) * 2 - (wall ? std::fabs(off) : 0) -
               std::fabs(wrapPi(a - v.yaw)) * .3;
          if (n > best) {
            best = n;
            pick = a;
          }
        }
        yawWas = v.yawT;
        v.yawT = pick;
        if (!wall) v.fronts[F->id] = pick;
      } else v.hearth.on = false;
    else v.yawT = yawWas;
  }
  if (v.hearth.on && !g.busy()) {
    if (const Struct* F = g.st->get(u.fireId)) g.r += wrapPi(std::atan2(F->x - g.x, F->z - g.z) - g.r) * (1 - std::exp(-d * 10));
    g.vx = g.vz = 0;
  }
  v.openBox = u.open == "pack" && u.cont.size() > 1 && u.cont[0] == 's' ? atoi(u.cont.c_str() + 1) : 0;
  if (v.openBox != boxWas) {
    if (v.openBox)
      if (const Struct* q = g.st->get(v.openBox); q && !q->d->hidden) audio.play("lid", q->x, q->z, J::obj({{"t", q->t}}));
    boxWas = v.openBox;
  }
  g.simmer(d * g.speed);
  if (v.bench.on && !g.busy()) {
    g.r += wrapPi(benchA - g.r) * (1 - std::exp(-d * 12));
    g.vx = g.vz = 0;
    if (keyDown(SDL_SCANCODE_D) || keyDown(SDL_SCANCODE_A)) v.bench.spin += (keyDown(SDL_SCANCODE_D) - keyDown(SDL_SCANCODE_A)) * dt * 2;
    else v.bench.spin *= std::exp(-dt * 3);
  }
  if (v.close && !g.busy()) {
    g.r += wrapPi(v.yaw - .35 + spin - g.r) * (1 - std::exp(-d * 7));
    spin += sideK * dt * 2.6;
  } else spin = 0;
  g.shift = K(SDL_SCANCODE_LSHIFT) || K(SDL_SCANCODE_RSHIFT);
  kit.in.shift = g.shift;
  shotT = std::max(0., shotT - d);
  const bool above = !u.building.empty() && u.storey > 0;
  cur = v.pick(ms.x, ms.y, g.fy + (above ? STOREY : 0), above);
  mark = 0;
  {
    const Str t = g.tool();
    const bool far = draw >= 0 || t == "bow" || t == "crossbow" ||
                     t == "throw"; // on a slope the ground under the cursor tells the direction, on the level a plane at chest height does
    const Vec2d q = above || std::fabs(g.world->height(cur.x, cur.z) - g.fy) < .7 ? v.pickAt(ms.x, ms.y, g.y + .75) : cur;
    aim = std::atan2(q.x - g.x, q.z - g.z);
    if (far) { // prey under the cursor, by the size it has on the screen. What is already held in the cross is not lost easily
      double bs = 1e9;
      for (const auto& [id, m] : g.mobs) {
        if (tame(m.k) || m.a == "die" || !m.d || m.d->mood == "none" || dist(m.x, m.z, g.x, g.z) > 48) continue;
        const double y = g.st->ground(m.x, m.z) + m.alt + std::min(3.4, m.d->r * 1.15);
        const View::Dot s0 = v.project(m.x, y, m.z), s1 = v.project(m.x, y + std::max(.45, m.d->r * 1.5), m.z);
        if (!s0.ok) continue;
        const double rp = std::max(20. * canvas.scale, std::hypot(s1.x - s0.x, s1.y - s0.y)) + (id == markWas ? 26
                                                                                                : draw >= 0   ? 16
                                                                                                              : 8) *
                                                                                                   canvas.scale,
                     e = std::hypot(s0.x - ms.x, s0.y - ms.y) - rp;
        if (e < 0 && e < bs) {
          bs = e;
          mark = id;
        }
      }
      if (mark) {
        const MView& m = g.mobs[mark];
        aim = std::atan2(m.x - g.x, m.z - g.z);
      } else aim = std::atan2(cur.x - g.x, cur.z - g.z);
      if (mark != markWas) {
        if (mark) audio.play("onprey");
        markWas = mark;
      }
    } else {
      markWas = 0;
      double bp = 52 * canvas.scale; // a beast under the cursor is what you mean, whatever the hillside does to the angle
      for (const auto& [id, m] : g.mobs)
        if (!tame(m.k) && m.a != "die" && dist(m.x, m.z, g.x, g.z) < 34) {
          const View::Dot s = v.project(m.x, g.st->ground(m.x, m.z) + .7 + m.alt, m.z);
          const double e = std::hypot(s.x - ms.x, s.y - ms.y);
          if (s.ok && e < bp) {
            bp = e;
            aim = std::atan2(m.x - g.x, m.z - g.z);
          }
        }
      double bk = .3, mag_ = 0;
      bool has = false;
      for (const auto& [id, m] : g.mobs)
        if (!tame(m.k) && m.a != "die") {
          if (dist(m.x, m.z, g.x, g.z) > 3.8) continue;
          const double a = std::atan2(m.x - g.x, m.z - g.z), k = std::fabs(wrapPi(a - aim));
          if (k < bk) {
            bk = k;
            mag_ = a;
            has = true;
          }
        }
      if (has) aim += wrapPi(mag_ - aim) * .8;
    }
  }
  double mx = 0, my = 0;
  if (!blocked && !g.busy() && !pz && !v.close) {
    mx = (K(SDL_SCANCODE_D) || K(SDL_SCANCODE_RIGHT)) - (K(SDL_SCANCODE_A) || K(SDL_SCANCODE_LEFT));
    my = (K(SDL_SCANCODE_W) || K(SDL_SCANCODE_UP)) - (K(SDL_SCANCODE_S) || K(SDL_SCANCODE_DOWN));
  }
  const double l = std::hypot(mx, my), Y = v.yaw, wx = l ? (std::cos(Y) * mx - std::sin(Y) * my) / std::max(1., l) : 0,
               wz = l ? (-std::sin(Y) * mx - std::cos(Y) * my) / std::max(1., l) : 0;
  g.f = K(SDL_SCANCODE_C) ? F_SNEAK : 0;
  if (l > .2) {
    if (g.sit) standUp();
    musicT = 0;
    if (g.fish.on) stopFish();
    if (g.job.on) {
      g.job.on = false;
      send(J::obj({{"c", "stop"}}));
    }
  }
  { // snow underfoot, read a stride ahead and eased, so your own prints never flip the gait
    const double q = l > .1 ? .8 : 0;
    trail = lrp(trail, v.tracks.packed(g.x + wx * q, g.z + wz * q), 1 - std::exp(-d * 3));
    const bool firm = g.ice || g.st->decked(g.x, g.z, g.fy);
    if (firm || trail > .34) deep = false;
    else if (trail < .16) deep = true;
  }
  if (d && g.sunk.on) {
    act.on = false;
    draw = -1;
    g.move(d, 0, 0, false, 0, false);
  } else if (d && !g.busy() && !g.sit)
    g.move(d, wx, wz, g.shift, trail, (act.on && act.a != "wave" && act.a != "eat" && act.a != "load") || draw >= 0);
  else if (g.sit || (g.busy() && !g.sunk.on)) {
    g.vx = g.vz = 0;
    g.moving = 0;
    if (!g.sleeping) g.y = g.fy = g.st->stand(g.x, g.z, g.fy);
  }
  if (loadT > 0 && g.h != loadH) loadT = 0;
  if (act.on && act.a == "load" && (g.h != loadH || g.dodge > 0)) {
    act.on = false;
    if (auto a = view->actors.find(g.me); a != view->actors.end()) a->second->halt();
  }
  if (act.on) {
    act.t += d;
    if (!act.hit && act.t > act.d * .4) {
      act.hit = true;
      if (auto fn = act.fn) fn();
    }
    if (act.t >= act.d) {
      act.on = false;
      if (loadT > 0) {
        if (auto a = view->actors.find(g.me); a != view->actors.end()) a->second->strike("load", loadT);
        act = {true, "load", 0, loadT, true, nullptr};
        g.a = "load";
        loadT = 0;
      }
    }
  }
  if (g.swimming()) {
    act.on = false;
    draw = -1;
  }
  if (!act.on && ms.l && !g.ride && !g.swimming() && draw < 0 && !blocked && !g.busy() && !g.fish.on && u.building.empty() &&
      (u.open.empty() || u.open == "pack") && !g.ski && !g.sit && !u.modify && g.tool() != "bow")
    swing();
  if (draw >= 0) {
    const double was = draw;
    draw += d;
    g.r = aim;
    if (g.busy()) draw = -1;
    else {
      if (was < .05 && draw >= .05) audio.play("nock");
      if (mark && draw >= drawT() + .06 && store.yes("autoshot", false)) {
        ms.l = false;
        release();
      }
    }
  }
  musicT = std::max(0., musicT - d);
  if (!act.on && !g.busy() && !g.sit) {
    if (g.swimming()) g.a = l > .1 ? "swim" : "tread";
    else if (g.dodge > 0) g.a = "run";
    else if (g.fish.on) {
      g.a = g.fish.st == "reel" ? "reel" : "fish";
      g.r = std::atan2(g.fish.x - g.x, g.fish.z - g.z);
    } else if (draw >= 0) g.a = "bow";
    else if (musicT > 0) g.a = "play";
    else if (g.job.on) g.a = "kneel";
    else if (v.hearth.on) {
      const Struct* F = g.st->get(u.fireId);
      g.a = F && (F->d->as == "campfire" || F->d->as == "campstove" || F->d->as == "hearth") ? "kneel" : "idle";
    } else if (l > .1 && g.moving > .25)
      g.a = g.ride                     ? "idle"
            : g.ski                    ? g.slick > .4 ? "ski" : "walk"
            : g.running && g.deep < .3 ? "run"
            : deep || g.deep > .2      ? "wade"
                                       : "walk";
    else g.a = !g.ski && g.vit(V_WARM, 90) < 30 ? "cold" : "idle";
    if (l > .1 && draw < 0 && !g.fish.on && !g.ride) g.r += wrapPi(std::atan2(wx, wz) - g.r) * (1 - std::exp(-d * 13));
  }
  if (g.ski && g.slick < .25 && l > .1 && now - bareT > 30) {
    bareT = now;
    u.toast("No snow under your skis. Press X to take them off", "info");
  }
  if (Winter* sl = d && !slotId.empty() ? slotOf(slotId) : nullptr) sl->played += dt;
  if (d) g.report(now);
  const bool byStep = l > .1;
  tgt = blocked || g.sit ? Aim{} : g.target(byStep ? g.r : aim, byStep ? g.x : cur.x, byStep ? g.z : cur.z);
  if (g.sit) {
    if (const Struct* s = g.st->get(g.sit)) {
      tgt = {Aim::StructT, s->id, "", s->x, s->z, s->y + 1.6, "Stand up", "", s->d->name};
    } else g.sit = 0;
  }
  if (!u.building.empty()) {
    const Placed p = g.st->place(u.building, cur.x, cur.z, u.rot, storey());
    const bool far = dist(g.x, g.z, p.x, p.z) > 8.8;
    Placed q = p;
    q.ok = p.ok && !far && u.afford(u.building);
    v.setGhost(u.building, q);
    u.placeWhy = far ? "Too far away" : p.ok ? "" : p.why;
    u.placeNote.clear();
    if (p.ok && !p.l) {
      const Kind bk = BUILD(u.building).kind;
      const World& w = *g.world;
      if (bk == Kind::Cell && u.building != "roof") {
        double low = 1e9;
        for (int a : {-1, 1})
          for (int b : {-1, 1}) low = std::min(low, w.height(p.x + a, p.z + b));
        if (p.y - low > .4) u.placeNote = fmt("Stone walls go down %.1f m to the ground", p.y - low);
      } else if (u.building == "wall_door" || u.building == "steps") {
        const double nx = p.r ? 1 : 0, nz = p.r ? 0 : 1;
        const Struct *a = g.st->floorAt(p.x + nx * .5, p.z + nz * .5), *b = g.st->floorAt(p.x - nx * .5, p.z - nz * .5);
        if ((a != nullptr) != (b != nullptr)) {
          const double k = a ? -1 : 1, drop = (a ? a : b)->y + FLOOR_TOP - w.surface(p.x + nx * k * .6, p.z + nz * k * .6);
          if (drop > .24) u.placeNote = fmt("Steps will lead %.1f m down to the ground", drop);
        }
      }
    }
  } else v.noGhost();
  {
    const Str t = g.tool();
    const bool far = t == "bow" || t == "crossbow" || t == "throw";
    Ui::Cross& q = u.cross;
    q.on = draw >= 0;
    q.k = draw >= 0 ? clamp(draw / drawT()) : 0;
    q.lock = mark;
    q.x = kit.in.mx;
    q.y = kit.in.my;
    q.hint = far && mark && !blocked && !kit.overUi() && draw < 0;
    const bool hide = draw >= 0 || (q.hint && !modal);
    if (hide != noCursor) {
      noCursor = hide;
      if (hide) SDL_HideCursor();
      else SDL_ShowCursor();
    }
    v.arc.on = draw >= 0 && far;
    if (v.arc.on) {
      const Str i = g.heldItem();
      const double pw = q.k;
      v.arc.k = pw;
      v.arc.v = 14 + 18 * std::max(.25, pw) + (i == "longbow" ? 5 : 0);
      V3 to(cur.x, g.st->ground(cur.x, cur.z) + .25, cur.z);
      if (auto m = g.mobs.find(mark); m != g.mobs.end())
        to = {m->second.x, g.st->ground(m->second.x, m->second.z) + m->second.alt + std::min(3.4, m->second.d->r * 1.15) + .12,
              m->second.z};
      const double D_ = std::hypot(to.x - g.x, to.z - g.z), most = v.arc.v * (.4 + .7 * std::max(.25, pw));
      if (D_ > most) {
        const double e = most / D_;
        to = {lrp(g.x, to.x, e), 0, lrp(g.z, to.z, e)};
        to.y = g.st->ground(to.x, to.z) + .3;
      }
      v.arc.to = to;
    }
  }
  v.aimOn = draw >= 0;
  v.drawK = draw >= 0 ? clamp(draw / drawT()) : -1;
  v.lookA = aim;
  v.looks = !blocked && !v.close;
  v.aimA = aim;
  v.aimLen = 3 + 7 * clamp(draw / drawT());
  if (d) fishing(d);
  // the built piece you would change: lit up at once in modify mode or with a hammer in hand, after a pause otherwise
  const bool want = !blocked && !g.busy() && u.building.empty() && u.open.empty() && draw < 0 && !ms.l && !kit.overUi();
  hovN = (hovN + 1) % 3;
  if (!want) {
    hovT = 0;
    hovId = 0;
  } else if (!hovN) {
    const Struct* s = v.over(ms.x, ms.y);
    const int id = s && dist(s->x, s->z, g.x, g.z) < 8.8 ? s->id : 0;
    if (id != hovId) {
      hovId = id;
      hovT = 0;
    }
  }
  hovT += dt;
  const bool eager = u.modify || g.tool() == "hammer", on = hovId && g.st->get(hovId) && (eager || (hovT > .55 && g.moving < .3 && !tgt));
  shown = on ? hovId : 0;
  v.mark(on ? hovId : u.open == "im" ? u.imId : 0);
  v.update(d ? d : 1e-4, dt);
  audio.listener(g.x, g.z, v.yaw);
  double fr = 0;
  g.st->structsNear(g.x, g.z, 9, [&](const Struct& s) {
    if (s.lit && std::fabs(s.y - g.fy) < 2.6) fr = std::max(fr, 1 - dist(s.x, s.z, g.x, g.z) / 9);
  });
  double dg = 0;
  for (const auto& [id, m] : g.mobs) {
    const Str& k = m.k;
    const bool big = k == "wolf" || k == "troll" || k == "polarbear", angry = m.a == "run" || m.a == "attack";
    if ((big || (angry && (k == "bear" || k == "moose" || k == "muskox" || k == "walrus" || k == "lynx" || k == "wolverine"))) &&
        dist(m.x, m.z, g.x, g.z) < 32)
      dg = 1;
  }
  audio.mood.danger = lrp(audio.mood.danger, dg, 1 - std::exp(-dt * 1.2));
  audio.mood.cosy = v.inside > .5 && fr > 0;
  audio.mood.night = 1 - dayLight(g.t);
  audio.mood.storm = g.w.kind == Sky::Blizzard ? g.w.wind : 0;
  {
    auto& q = audio.mood;
    q.title = false;
    q.asleep = g.sleeping;
    q.snowing = g.w.snow;
    q.sauna = v.bath.on ? .25 + .75 * g.bath.steam : 0;
    q.blaze = 0;
    double bd = 1e9;
    g.st->structsNear(g.x, g.z, 24, [&](const Struct& s) {
      if (!s.lit || std::fabs(s.y - g.fy) > 2.6) return;
      const double d = dist(s.x, s.z, g.x, g.z);
      if (d >= bd) return;
      bd = d;
      q.hx = s.x;
      q.hz = s.z;
      const Str& as = s.d->as;
      const double size = s.d->flame[1]                                            ? s.d->flame[1]
                          : as == "varde"                                          ? 3
                          : as == "hearth" || as == "longfire" || as == "campfire" ? 1
                          : as == "torch" || as == "lamp" || as == "lantern"       ? .15
                                                                                   : .6;
      q.stove = as == "stove" || as == "kakkel" || as == "saunastove";
      q.blaze = clamp(size, .1, 2);
      if (!s.d->hasFire) q.blaze = 0;
    });
  }
  audio.ambience(dt, g.w.wind, fr, v.inside, now);
}
void App::frame(double raw) {
  const double dt = std::min(.1, raw);
  spent += dt;
  fps = lrp(fps, 1 / std::max(raw, .0005), .05);
  const double scale = std::max(1.f, SDL_GetWindowDisplayScale(win)) * store.num("size", 100) / 100;
  canvas.begin(W, H, scale);
  kit.still = store.yes("calm", false);
  if (view && kit.still) view->shake = 0;
  kit.in.mx = ms.x / scale;
  kit.in.my = ms.y / scale;
  kit.start(now, dt);
  kit.top = modal ? 1 : 0;
  const double lim = frameLimit();
  if (demo) {
    Game& g = *game;
    g.t += dt / DAY * .25;
    if (g.t > 8.12) g.t = 7.8;
    g.w = weatherAt(g.seed, g.t, Sky::Clear);
    g.w.aurora = .95;
    g.w.snow = .1;
    g.interp(now);
    View& v = *view;
    v.yawT = .5 + std::sin(now * .05) * .4;
    v.close = choosing;
    if (choosing) {
      g.a = "idle";
      g.x = seat.x - 2.6;
      g.z = seat.z - .4;
      g.r += wrapPi(v.yaw - .3 - g.r) * (1 - std::exp(-dt * 7));
    } else {
      g.a = "sitlow";
      g.x = seat.x;
      g.z = seat.z;
      g.r = PI / 2;
    }
    g.y = g.fy = g.st->ground(g.x, g.z);
    v.beside = choosing ? -1 : canvas.W > 820 ? 3.4 : 0;
    v.update(dt, dt);
    audio.listener(g.x, g.z, v.yaw);
    {
      auto& q = audio.mood;
      q.title = true;
      q.night = 1;
      q.blaze = 1;
      q.stove = false;
      q.hx = g.x + 1.6;
      q.hz = g.z;
      q.wood = .4;
      q.danger = q.storm = q.cosy = 0;
      audio.war = 0;
    }
    audio.ambience(dt, g.w.wind * .5, .6, 0, now);
    if (scout) scout->pump(now);
  } else play(dt);
  if (view) {
    view->adapt(raw, lim);
    view->render();
  }
  if (demo) drawTitle();
  else if (ui && problem.empty()) {
    Ui& u = *ui;
    const Struct* h = shown && game->st ? game->st->get(shown) : nullptr;
    if (!view->newTrack.empty()) {
      if (D.mobs.has(view->newTrack)) u.toast("Fresh tracks: " + lower(D.mobs[view->newTrack].name), "info");
      view->newTrack.clear();
    }
    u.frame(dt, tgt, h, store.yes("fps", false) ? (int)std::round(fps) : 0);
    if (game->fish.on) u.fishBar(game->fish.st, fish.v, fish.z, .3, fish.p);
  }
  drawModal();
  kit.finish();
  if (film.bare) canvas.begin(W, H, scale);
  canvas.flush(0, W, H);
  const bool want = !kit.focus.empty();
  if (want != SDL_TextInputActive(win)) {
    if (want) SDL_StartTextInput(win);
    else SDL_StopTextInput(win);
  }
  if (!back.first.empty()) {
    const auto q = std::exchange(back, {});
    rewind(q.first, q.second);
    return;
  }
  if (!problem.empty()) {
    const Str p = std::exchange(problem, {});
    home(p[0] == '!' ? p.substr(1) : "");
  }
}
