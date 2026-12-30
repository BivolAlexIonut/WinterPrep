/** Keys, mouse and what the player's body does at once: strikes, shots, seats, rolling. */
#include "app_in.h"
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
  double md = 2.6;
  int mi = 0;
  for (const auto& [i, m] : g.mobs)
    if ((m.k == "sled" || m.k == "dogsled") && dist(m.x, m.z, g.x, g.z) < 5)
      if (const double e = tgt.k == Aim::MobT && tgt.id == i ? 0 : dist(m.x, m.z, cur.x, cur.z); e < (s ? 1. : md)) md = e, mi = i;
  if (mi) return ui->improve(-mi);
  if (!s) return ui->setModify(true);
  if (dist(s->x, s->z, g.x, g.z) > 8.5) return ui->toast("Too far away", "info");
  if (s->d->hidden || s->ever) return;
  if (g.st->apart(g.x, g.z, g.fy, *s)) return ui->toast("There is a wall between you and that", "info");
  ui->improve(s->id);
}
void App::skis() {
  Game& g = *game;
  if (g.sit || g.swimming()) return;
  if (!skisOf(g.inv, g.h)) return ui->toast("You have no skis. Craft them at a workbench, or trade with Áilu", "warn");
  if (!g.ski && g.st->decked(g.x, g.z, g.fy)) return ui->toast("Not indoors", "warn");
  g.ski = !g.ski;
  audio.play("cloth", g.x, g.z);
}
void App::dodge() {
  Game& g = *game;
  const double cost = g.ski ? hopCost(g.fx(Fx::dodge), g.sk.hop) : rollCost(g.fx(Fx::dodge));
  if (g.ride) return send(J::obj({{"c", "use"}, {"k", "mob"}, {"id", g.ride}}));
  if (g.busy() || g.dodge > 0 || g.puff > 0 || g.swimming()) return;
  if (g.ski && g.slick < .4) return;
  if (g.sit) return standUp();
  if (g.kg > g.cap || (!g.ski && g.snowHere > .85)) {
    if (now - slumpT < 1.1) return;
    slumpT = now;
    once("slump", .5);
    audio.play("cloth");
    ui->toast(g.kg > g.cap ? g.ski ? "Too much on your back to jump" : "Too much on your back to roll. Put something down"
                           : "Too deep to roll here",
              "warn");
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
  g.dodge = g.ski ? hopTime(g.sk.hop) : .42;
  g.puff = g.dodge + .18;
  g.dr = g.ski && std::hypot(g.wx, g.wz) > .1 ? std::atan2(g.wx, g.wz) : std::hypot(g.vx, g.vz) > .6 ? std::atan2(g.vx, g.vz) : g.r;
  act = {};
  draw = -1;
  audio.play(g.ski ? "skihop" : "dodge");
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
  if (ui->open == "grow") {
    ms.l = false;
    if (kit.overUi()) return;
    if (ui->gfar) return ui->toast("Too far away", "info");
    if (!ui->gnow.ok) return ui->toast(ui->gnow.why.empty() ? Str("Point at the house") : ui->gnow.why, "warn");
    if (!ui->affords(ui->gnow.cost)) return ui->toast("Missing materials", "warn");
    g.r = std::atan2(cur.x - g.x, cur.z - g.z);
    send(J::obj({{"c", "grow"}, {"x", cur.x}, {"z", cur.z}, {"s", ui->gspec.json()}}));
    growKey.clear();
    return once("hammer", .7);
  }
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
void App::planning() {
  Game& g = *game;
  Ui& u = *ui;
  if (kit.overUi()) return; // the ghost waits where it was while something is chosen
  const Str key =
      fmt("%d|%d|%d|%d|", (int)std::floor(cur.x * 2), (int)std::floor(cur.z * 2), g.st->version, g.st->level(cur.x, cur.z, g.fy)) +
      u.gspec.json().dump();
  u.gfar = dist(g.x, g.z, cur.x, cur.z) > 15;
  if (key != growKey) {
    growKey = key;
    u.gnow = grow(*g.st, u.gspec, cur.x, cur.z, g.fy);
    u.placeWhy = u.gnow.why;
  }
  view->setPlan(u.gnow);
}
