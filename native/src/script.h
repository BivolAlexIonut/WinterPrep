/** Plays from a list of instructions, one a line, so the finished program can be tried without hands:
 *  wait 1.5 | key TAB | down W | up W | click 100 200 [right] | move x y | text Ann | shot file.bmp | tp farm | time 7.9 | give log 20 | cmd {"c":"craft",...} | new 7 | join host | camp | want pack | sky snow | quit */
#pragma once
#include "app.h"
#include <fstream>
#include <sstream>
#ifdef _WIN32
#define popen(c, m) _popen(c, "wb")
#define pclose _pclose
#endif
struct Script {
  std::vector<Str> l;
  size_t at = 0;
  double until = 0, until2 = 0, aimX = 0, aimY = 0, aimZ = 0;
  int failed = 0;
  bool on() const { return at < l.size(); }
  bool load(const Str& f) {
    std::ifstream i(f);
    Str s;
    while (std::getline(i, s)) {
      while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back();
      if (!s.empty() && s[0] != '#') l.push_back(s);
    }
    return !l.empty();
  }
  static void shot(const Str& f, int W, int H) {
    std::vector<uint8_t> px((size_t)W * H * 3);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl.ReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    for (int y = 0; y < H / 2; y++)
      std::swap_ranges(px.begin() + (size_t)y * W * 3, px.begin() + (size_t)(y + 1) * W * 3, px.begin() + (size_t)(H - 1 - y) * W * 3);
    if (SDL_Surface* s = SDL_CreateSurfaceFrom(W, H, SDL_PIXELFORMAT_RGB24, px.data(), W * 3)) {
      SDL_SaveBMP(s, f.c_str());
      SDL_DestroySurface(s);
    }
  }
  /** a furnished two-storey house on the nearest level ground, with the player inside */
  /** a house of any plan: rows of X and . with commas between them, one letter a tile */
  static void layout(Sim& s, const Player& me, const Str& plan, double y) {
    std::vector<Str> rows{""};
    for (char c : plan)
      if (c == ',') rows.push_back("");
      else rows.back() += c;
    const int cx = cellOf(me.x) - (int)rows[0].size() / 2, cz = cellOf(me.z) - (int)rows.size() / 2;
    auto on = [&](int x, int z) {
      return z >= 0 && z < (int)rows.size() && x >= 0 && x < (int)rows[(size_t)z].size() && rows[(size_t)z][(size_t)x] == 'X';
    };
    const Bed at{0, 0, y}, top{0, 0, y + STOREY};
    for (int z = 0; z <= (int)rows.size(); z++)
      for (int x = 0; x <= 24; x++) {
        const double X = (cx + x) * 2, Z = (cz + z) * 2;
        if (on(x, z)) {
          s.addStruct("floor", X + 1, Z + 1, 0, {}, false, &at, 0);
          s.addStruct("roof", X + 1, Z + 1, 0, {}, false, &top, 0);
        }
        if (on(x, z) != on(x, z - 1)) s.addStruct(x % 2 ? "wall_window" : "wall", X + 1, Z, 0, {}, false, &at, 0);
        if (on(x, z) != on(x - 1, z)) s.addStruct(z % 2 ? "wall_window" : "wall", X, Z + 1, 1, {}, false, &at, 0);
      }
  }
  static void house(Sim& s, Player& me, Game& g, int high = 2) {
    int cx = 0, cz = 0;
    bool ok = false;
    for (int r = 0; r < 60 && !ok; r++)
      for (int i = -r; i <= r && !ok; i++)
        for (int j = -r; j <= r && !ok; j++) {
          if (std::max(std::abs(i), std::abs(j)) != r) continue;
          cx = cellOf(me.x) + i;
          cz = cellOf(me.z) + j;
          ok = true;
          for (int a = 0; a < 4 && ok; a++)
            for (int b = 0; b < 3 && ok; b++) ok = s.st.place("floor", (cx + a) * 2 + 1, (cz + b) * 2 + 1, 0).ok;
        }
    if (!ok) return;
    auto put = [&](const char* t, double x, double z, double r = 0, int l = 0, int c = 0, const char* up = nullptr) -> Struct* {
      const Placed p = s.st.place(t, cx * 2 + x, cz * 2 + z, r, l);
      if (!p.ok) {
        std::printf("house: %s %s\n", t, p.why.c_str());
        return nullptr;
      }
      Struct q;
      q.c = c;
      if (up) q.up = {up};
      if (BUILD(t).inv) {
        q.hasInv = true;
        q.inv.resize(BUILD(t).inv);
      }
      const Bed at{0, 0, p.y};
      for (int id : p.rm) s.st.remove(id);
      return s.addStruct(t, p.x, p.z, p.r, q, false, &at, p.l);
    };
    for (int a = 0; a < 4; a++)
      for (int b = 0; b < 3; b++) put("floor", a * 2 + 1, b * 2 + 1);
    for (int l = 0; l < high; l++) {
      for (int a = 0; a < 4; a++) {
        put(!l && a == 1 ? "wall_door" : a % 2 ? "wall" : "wall_window", a * 2 + 1, .05, 0, l, 0, a % 2 ? nullptr : "panel");
        put(a == 2 ? "wall_window" : "wall", a * 2 + 1, 5.95, 0, l);
      }
      for (int b = 0; b < 3; b++) {
        put("wall", .05, b * 2 + 1, 0, l);
        put(b == 1 ? "wall_window" : "wall", 7.95, b * 2 + 1, 0, l);
      }
      if (!l && high > 1) {
        for (int a = 0; a < 4; a++)
          for (int b = 0; b < 3; b++) put("loft", a * 2 + 1, b * 2 + 1);
        put("stairs", 7, 3, 0);
      }
    }
    for (int a = 0; a < 4; a++)
      for (int b = 0; b < 3; b++) put("roof", a * 2 + 1, b * 2 + 1, 0, high - 1, 3);
    if (Struct* h = put("hearth", 1, 5.2, 4)) {
      h->lit = true;
      h->fuel = 400;
      s.upd(*h);
    }
    put("bed", 6.9, 1.2, 2);
    put("workbench", 4.6, 5.1, 4);
    if (Struct* q = put("chest", 5, .9, 0)) {
      addItem(q->inv, "plank", 30);
      addItem(q->inv, "fish", 6);
      s.upd(*q);
    }
    put("armchair", 2.6, 3.6, 4);
    put("rug", 3, 3);
    put("table", .9, 2.6, 2);
    me.x = cx * 2 + 3;
    me.z = cz * 2 + 2.6;
    me.y = s.st.stand(me.x, me.z, 99 * 0 + s.st.ground(me.x, me.z));
    g.x = me.x;
    g.z = me.z;
    g.y = g.fy = me.y;
  }
  /** the camera glides from one place to another; pictures go to ffmpeg as they are made */
  struct Rail {
    double t0 = 0, T = 0;
    View::Take a, b;
  } rail;
  int rolled = 0;
  void roll(App& a) {
    if (!a.film.out) return;
    static std::vector<uint8_t> px;
    px.resize((size_t)a.W * a.H * 3);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl.ReadPixels(0, 0, a.W, a.H, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    std::fwrite(px.data(), 1, px.size(), a.film.out);
    rolled++;
  }
  static bool take(const Str& s, View::Take& t, double* secs = nullptr) {
    double v[7] = {t.yaw, t.pitch, t.zoom, t.dx, t.up, t.dz, 0};
    const int n = sscanf(s.c_str(), "%lf %lf %lf %lf %lf %lf %lf", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6);
    t = {true, v[0], v[1], v[2], v[3], v[4], v[5]};
    if (secs) *secs = v[6];
    return n >= 3;
  }
  /** how the others in the camp are seen to move: `watch <seconds>` */
  struct {
    double until = 0, last = 0;
    std::map<Str, V3> at;
    std::vector<double> v, up;
  } eyes;
  size_t told = 0;
  int chase = 0;
  std::set<Str> named;
  void watch(App& a) {
    if (!eyes.until || !a.game || !a.view) return;
    const double dt = a.now - eyes.last;
    if (dt < .008) return;
    eyes.last = a.now;
    for (const auto& [id, q] : a.game->players) {
      if (id == a.game->me || !q.on || !a.view->actors.count(id)) continue;
      const V3 p = a.view->actors[id]->pos;
      if (eyes.at.count(id) && dt < .3) {
        const double d = std::hypot(p.x - eyes.at[id].x, p.z - eyes.at[id].z) / dt, g = a.game->st->ground(p.x, p.z);
        if (d > .5 && d < 60 && g > .3) {
          eyes.v.push_back(d);
          eyes.up.push_back(p.y - g - a.game->st->drift(p.x, p.z));
        }
      }
      eyes.at[id] = p;
    }
    if (a.now < eyes.until) return;
    eyes.until = 0;
    double m = 0, s = 0, lo = 9, hi = -9;
    for (double q : eyes.v) m += q / eyes.v.size();
    for (double q : eyes.v) s += (q - m) * (q - m) / eyes.v.size();
    for (double q : eyes.up) lo = std::min(lo, q), hi = std::max(hi, q);
    std::printf("watched %d pictures: %.1f m/s, uneven by %.0f%%, between %.2f below and %.2f above the snow\n", (int)eyes.v.size(), m,
                m > 0 ? std::sqrt(s) / m * 100 : 0, -lo, hi);
    std::fflush(stdout);
    eyes.v.clear();
    eyes.up.clear();
  }
  void step(App& a) {
    watch(a);
    if (chase && a.view && a.game) // the camera stays with the nearest bird
      if (auto q = a.game->mobs.find(chase); q != a.game->mobs.end()) {
        a.view->take.on = true;
        a.view->take.dx = q->second.x - a.game->x;
        a.view->take.dz = q->second.z - a.game->z;
        a.view->take.up = a.game->st->ground(q->second.x, q->second.z) + q->second.alt + .3 - a.game->y;
      }
    if (told < a.canvas.lost.size()) { // a picture nobody drew
      told = a.canvas.lost.size();
      for (const Str& n : a.canvas.lost)
        if (named.insert(n).second) {
          std::printf("FAIL no picture %s\n", n.c_str());
          failed++;
        }
    }
    if (a.view && rail.T > 0) {
      const double k = clamp((a.now - rail.t0) / rail.T), e = k * k * (3 - 2 * k);
      View::Take& c = a.view->take;
      c = {true,
           lrp(rail.a.yaw, rail.b.yaw, e),
           lrp(rail.a.pitch, rail.b.pitch, e),
           lrp(rail.a.zoom, rail.b.zoom, e),
           lrp(rail.a.dx, rail.b.dx, e),
           lrp(rail.a.up, rail.b.up, e),
           lrp(rail.a.dz, rail.b.dz, e)};
      if (k >= 1) rail.T = 0;
    }
    for (int guard = 0; guard < 50 && on() && a.now >= until && a.spent >= until2; guard++) {
      const Str s = l[at++];
      const size_t sp = s.find(' ');
      const Str c = s.substr(0, sp), r = sp == Str::npos ? "" : s.substr(sp + 1);
      const double k = a.canvas.scale;
      Sim* sim = a.host ? a.host->sim.get() : nullptr;
      Player* me = sim && a.game ? sim->player(a.game->me) : nullptr;
      auto note = [&](const Str& t) {
        std::printf("%s\n", t.c_str());
        std::fflush(stdout);
      };
      if (c == "wait") until = a.now + atof(r.c_str());
      else if (c == "run") until2 = a.spent + atof(r.c_str());
      else if (c == "key") {
        const SDL_Scancode q = SDL_GetScancodeFromName(r.c_str());
        if (!a.kit.focus.empty() && (r == "Return" || r == "Escape")) (r == "Return" ? a.kit.in.enter : a.kit.in.esc) = true;
        else {
          a.key(q, true);
          a.key(q, false);
        }
        return;
      } else if (c == "down") a.key(SDL_GetScancodeFromName(r.c_str()), true, r == "Left Shift");
      else if (c == "up") a.key(SDL_GetScancodeFromName(r.c_str()), false);
      else if (c == "move" || c == "click" || c == "press" || c == "release") {
        double x = 0, y = 0;
        char b[16] = "";
        if (sscanf(r.c_str(), "%lf %lf %15s", &x, &y, b) >= 2) a.mouseTo(x * k, y * k);
        const int q = b[0] == 'r' ? 2 : b[0] == 'm' ? 1 : 0;
        if (c == "click") {
          l.insert(l.begin() + at, {"press " + r, "wait 0.02", "release " + r});
          return;
        }
        if (c == "press") {
          a.mouse(q, true);
          return;
        }
        if (c == "release") {
          a.mouse(q, false);
          return;
        }
      } else if (c == "clicktext") {
        if (!a.kit.labels.count(r)) {
          note("FAIL no button: " + r);
          failed++;
          continue;
        }
        const Rect b = a.kit.labels[r];
        const Str p = fmt("%g %g", b.x + b.w / 2, b.y + b.h / 2);
        l.insert(l.begin() + at, {"click " + p});
        return;
      } else if (c == "field") {
        if (r == "-") a.kit.focus.clear();
        else a.kit.focus = r;
      } else if (c == "sources") {
        int n = 0, bare = 0;
        for (const auto& [i, d] : D.items.list) {
          if (d.hidden) continue;
          n++;
          const auto l = a.ui->sources(i);
          if (l[0].second.rfind("Nobody has", 0) == 0) {
            bare++;
            note("  no source: " + i);
          }
          if (r == i)
            for (const auto& q : l) note("  " + i + ": " + q.first + " | " + q.second);
          for (const auto& q : l)
            if (!A.iconAt.count(q.first)) {
              note("FAIL no picture " + q.first);
              failed++;
            }
        }
        note(fmt("%d things, %d without a source", n, bare));
        if (bare > 0) {
          note("FAIL sources");
          failed++;
        }
      } else if (c == "put" && me) {
        char t[40];
        double x = 0, z = 0, q = 0;
        if (sscanf(r.c_str(), "%39s %lf %lf %lf", t, &x, &z, &q) >= 3) {
          const BuildDef* d = D.build.get(t);
          if (!d) {
            note(Str("FAIL no such thing ") + t);
            failed++;
            continue;
          }
          Struct e;
          if (d->inv) {
            e.hasInv = true;
            e.inv.resize(d->inv);
          }
          const double u = me->x + x, v = me->z + z;
          const Bed at{0, 0, sim->st.stand(u, v, sim->st.ground(u, v) + .5)};
          sim->upd(*sim->addStruct(t, u, v, q, e, true, &at));
        }
      } else if (c == "stock" && me) {
        int k = 0;
        for (const auto& [id, q] : sim->st.structs) {
          Struct& s = *q;
          if (s.ever) continue;
          if (s.d->beds_) {
            const Crop& c = D.crops[k++ % D.crops.size()];
            s.text = c.id;
            s.res = k % 3 == 2 ? .7 : 1;
            s.resin = .5;
            s.n = 1;
          } else if (s.d->herd.most) {
            s.wood = s.d->herd.most;
            s.resin = 2;
            s.n = 2;
          } else if (s.d->work.days > 0) {
            s.n = s.d->work.n;
            s.wood = s.d->work.batch;
          } else if (s.t == "feeder") addItem(s.inv, "log", 9);
          else if (s.d->hasFire) {
            s.lit = true;
            s.fuel = s.d->fire.max * .8;
          } else continue;
          sim->upd(s);
        }
      } else if (c == "rider" && me) {
        const double y = me->r;
        for (int i = 0; i < std::max(1, atoi(r.c_str())); i++) {
          Mob& q = sim->spawn("dog", me->x + std::sin(y) * 3, me->z + std::cos(y) * 3 + i);
          q.own = me->id;
          q.n = hashId(me->id);
          q.st = "follow";
          q.keep = true;
          q.fed = sim->t;
        }
        Mob& q = sim->spawn("dogsled", me->x + 1, me->z);
        q.hasInv = true;
        q.inv.resize(40);
        addItem(q.inv, "log", 20);
        q.keep = true;
        sim->mount(*me, q);
        if (q.own.empty()) {
          note("FAIL nobody rides");
          failed++;
        }
      } else if (c == "bag" && me) {
        me->pack = atoi(r.c_str());
        me->inv.resize(packSlots(me->pack));
        sim->changed(*me);
      } else if (c == "worn" && me) {
        for (Stack& q : me->inv)
          if (wears(q)) q.d = gear(q).dur * atof(r.c_str());
        sim->changed(*me);
      } else if (c == "origin") {
        a.ui->tellOf(r, true);
      } else if (c == "text") {
        a.kit.in.typed += r;
        return;
      } else if (c == "shot") {
        a.frame(1 / 60.);
        shot(r, a.W, a.H);
      } else if (c == "new") {
        Winter q;
        q.id = a.freshId();
        q.seed = atoi(r.c_str());
        q.name = "Test " + r;
        q.diff = a.store.str("diff", "normal");
        q.lessons = a.store.yes("lessons", true);
        a.slots.insert(a.slots.begin(), q);
        a.slotId = q.id;
        a.solo(J(), q.seed);
        return;
      } else if (c == "join") {
        if (!a.join(r)) {
          note("FAIL join " + r);
          failed++;
        }
        return;
      } else if (c == "camp") a.openCamp();
      else if (c == "quit") a.quit = true;
      else if (c == "tp" && me) {
        double x = 0, z = 0;
        if (sscanf(r.c_str(), "%lf %lf", &x, &z) != 2) {
          const Poi& p = sim->world->poi(r.c_str());
          x = p.x + 5;
          z = p.z + 5;
        }
        me->sunk = me->climb = me->crack = 0;
        a.game->sunk.on = false;
        me->x = x;
        me->z = z;
        me->y = sim->st.stand(x, z, 99);
        a.game->x = x;
        a.game->z = z;
        a.game->y = a.game->fy = me->y;
      } else if (c == "place" && me) {
        char t[40];
        double x = 0, z = 0, q = 0;
        if (sscanf(r.c_str(), "%39s %lf %lf %lf", t, &x, &z, &q) >= 3) {
          const Placed p = sim->st.place(t, me->x + x, me->z + z, q);
          if (!p.ok) {
            note(Str("FAIL place ") + t + ": " + p.why);
            failed++;
          } else a.game->send(J::obj({{"c", "build"}, {"b", t}, {"x", me->x + x}, {"z", me->z + z}, {"r", q}}));
        }
      } else if (c == "walkto" && me) {
        double x = 0, z = 0, up = 99; // the third number: no higher than this above where one stands, to stay on a storey
        sscanf(r.c_str(), "%lf %lf %lf", &x, &z, &up);
        me->x += x;
        me->z += z;
        me->y = sim->st.stand(me->x, me->z, up == 99 ? 99 : me->y + up);
        a.game->x = me->x;
        a.game->z = me->z;
        a.game->y = a.game->fy = me->y;
      } else if (c == "usenear" && me) {
        int id = 0;
        double b = 6;
        for (const auto& [i, q] : sim->st.structs)
          if (q->t == r) {
            const double d = dist(q->x, q->z, me->x, me->z);
            if (d < b) {
              b = d;
              id = i;
            }
          }
        if (!id) {
          note("FAIL nothing to use: " + r);
          failed++;
        } else a.game->send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", id}}));
      } else if (c == "usenear2" && me) {
        if (r == "pedlar") {
          for (const auto& [i, m] : sim->mobs)
            if (m->k == r) a.game->send(J::obj({{"c", "use"}, {"k", "mob"}, {"id", i}}));
        } else l.insert(l.begin() + at, "usenear " + Str(r == "drift" ? "lifeboat" : "whale"));
      } else if (c == "dress" && me) { // what is worn, from top to toe, nothing else
        for (Stack& e : me->eq) e.clear();
        std::stringstream q(r);
        for (Str i; q >> i;) {
          Stack e = untag(i);
          if (D.items.has(e.i) && ITEM(e.i).wear >= 0) me->eq[ITEM(e.i).wear] = e;
        }
        sim->refit(*me);
        sim->changed(*me);
      } else if (c == "made" && me) { // a thing with everything already done to it: skis:tarred,poles
        const Stack e = untag(r);
        for (Stack& q : me->inv)
          if (!q) {
            q = e;
            break;
          }
        sim->refit(*me);
        sim->changed(*me);
      } else if (c == "fit" && me) { // improvements for everything of a kind near by: fit chest shelves dividers
        std::stringstream q(r);
        Str kind;
        q >> kind;
        for (Str u; q >> u;) {
          for (auto& [i, m] : sim->mobs)
            if (m->k == kind && dist(m->x, m->z, me->x, me->z) < 12) {
              m->up.push_back(u);
              if (D.upg[u].inv) m->inv.resize(m->inv.size() + (int)D.upg[u].inv);
            }
          for (auto& [i, e] : sim->st.structs)
            if (e->t == kind && dist(e->x, e->z, me->x, me->z) < 14) {
              e->up.push_back(u);
              if (D.upg[u].inv && e->hasInv) e->inv.resize(e->inv.size() + (int)D.upg[u].inv);
              sim->upd(*e);
            }
        }
      } else if (c == "grow" && me) { // grow <dx> <dz> {"plan":"room","w":3,"d":2}: paid for by nobody
        double x = 0, z = 0;
        sscanf(r.c_str(), "%lf %lf", &x, &z);
        const J j = J::parse(r.substr(std::min(r.find('{'), r.size())));
        const Growth w = grow(sim->st, GrowSpec::from(j), me->x + x, me->z + z, me->y);
        const Inv was = me->inv;
        me->inv.clear();
        for (const auto& [i, n] : w.cost)
          for (int k = n; k > 0; k -= ITEM(i).stack) {
            Stack q;
            q.i = i;
            q.n = std::min(k, ITEM(i).stack);
            me->inv.push_back(q);
          }
        if (w.ok) sim->cmd(me->id, J::obj({{"c", "grow"}, {"x", me->x + x}, {"z", me->z + z}, {"s", j}}));
        else note("grow: " + w.why);
        me->inv = was;
        sim->changed(*me);
      } else if (c == "wear" && me) {
        for (int i = 0; i < (int)me->inv.size(); i++)
          if (me->inv[i] && me->inv[i].i == r) a.game->send(J::obj({{"c", "item"}, {"i", i}}));
      } else if (c == "sim" && a.host) {
        for (int i = 0; i < atof(r.c_str()) * 10; i++) a.host->tick(.1);
      } else if (c == "aimat" && a.view) {
        for (const auto& [i, m] : a.game->mobs)
          if (m.k == r || r == "any") {
            const View::Dot p = a.view->project(m.x, a.game->st->ground(m.x, m.z) + .7 + m.alt, m.z);
            a.mouseTo(p.x, p.y);
          }
      } else if (c == "hurtme" && me) sim->hurt(*me, atof(r.c_str()), "a test");
      else if (c == "usechair" && a.game) {
        for (const auto& [i, q] : a.game->st->structs)
          if (q->t == "armchair" && dist(q->x, q->z, a.game->x, a.game->z) < 4) a.sitDown(*q);
      } else if (c == "talkto" && me) {
        for (const auto& [i, m] : sim->mobs)
          if (m->k == r) {
            me->x = a.game->x = m->x + 1;
            me->z = a.game->z = m->z;
            a.game->send(J::obj({{"c", "use"}, {"k", "mob"}, {"id", i}}));
            break;
          }
      } else if (c == "mobs" && a.game && a.view) {
        for (const auto& [i, m] : sim->mobs)
          if (me && dist(m->x, m->z, me->x, me->z) < 40)
            note(fmt("rules %s %d at %.1f %.1f %s, me %.1f %.1f", m->k.c_str(), i, m->x, m->z, m->st.c_str(), me->x, me->z));
        for (const auto& [i, m] : a.game->mobs) {
          const auto q = a.view->mobs.find(i);
          const double y = q == a.view->mobs.end() ? 0 : q->second->pos.y - a.game->st->ground(m.x, m.z);
          const auto h = sim->mobs.find(i);
          note(fmt("seen %s %d at %.1f %.1f actor %d, %s, told %.1f up, drawn %.2f above the ground, really %.2f %s", m.k.c_str(), i, m.x,
                   m.z, q != a.view->mobs.end(), m.a.c_str(), m.alt, y, h == sim->mobs.end() ? -9 : h->second->alt,
                   h == sim->mobs.end() ? "gone" : h->second->st.c_str()));
        }
      } else if (c == "boss" && me) {
        char k2[24];
        double dx = 6, dz = 0;
        sscanf(r.c_str(), "%23s %lf %lf", k2, &dx, &dz);
        if (!sim->court.summon(k2, me->x + dx, me->z + dz)) {
          note("FAIL no boss " + r);
          failed++;
        }
      } else if (c == "bosshp" && me) {
        for (auto& f : sim->court.fights)
          if (Mob* m = sim->mob(f->mob)) m->hp = m->d->hp * atof(r.c_str());
      } else if (c == "bossmove" && me) {
        for (auto& f : sim->court.fights)
          if (Mob* m = sim->mob(f->mob)) {
            f->phase = 2;
            for (size_t i = 0; i < f->d->moves.size(); i++) f->cd[(int)i] = f->d->moves[i].k == r ? 0 : 1e9;
            f->st = "hunt";
            f->mv = -1;
            f->rest = 0;
            (void)m;
          }
      } else if (c == "beaten" && sim) {
        sim->flags["bk_" + r] = 1;
        sim->flags["bs_" + r] = 1;
        sim->court.tell();
      } else if (c == "mods" && me) {
        Stack& q = me->inv[me->h];
        q.u.clear();
        size_t b = 0;
        while (b < r.size()) {
          size_t e = r.find(',', b);
          if (e == Str::npos) e = r.size();
          q.u.push_back(r.substr(b, e - b));
          b = e + 1;
        }
        sim->refresh(*me);
      } else if (c == "siton" && a.game) {
        bool ok = false;
        for (const auto& [i, q] : a.game->st->structs)
          if (!ok && q->t == r && dist(q->x, q->z, a.game->x, a.game->z) < 6) {
            ok = true;
            a.sitDown(*q);
          }
        if (!ok) {
          note("FAIL no seat: " + r);
          failed++;
        }
      } else if (c == "bath" && a.game) {
        const auto& b = a.game->bath;
        note(fmt("sauna %d: %.0f degrees, stones %.2f, steam %.2f, glow %.2f, open %s, bliss %.0f", b.id, saunaHeat(b.stones, b.steam),
                 b.stones, b.steam, b.glow, a.ui->open.c_str(), a.game->vit(V_BLISS, 0)));
      } else if (c == "quiet" && sim) sim->flags["visit"] = 99;
      else if (c == "empty" && me) {
        for (Stack& q : me->inv) q.clear();
        sim->refresh(*me);
      } else if (c == "safe" && me) me->hp = 1e5;
      else if (c == "xp" && me) {
        me->xp = atof(r.c_str());
        sim->xp(*me, 1);
      } else if (c == "crew" && me) {
        Saga& S = sim->camp;
        const size_t k = atoi(r.c_str());
        S.mates[k].state = 1;
        S.mates[k].lead = me->id;
        S.mates[k].wait = 0;
        if (Mob* m = sim->mob(S.mates[k].mob)) {
          m->x = me->x + .5 * (double)k;
          m->z = me->z + .4;
        }
      } else if (c == "seed") a.seedF = r;
      else if (c == "foe" && a.view && a.game) {
        for (const auto& [id, f] : a.game->foes)
          if (auto q = a.game->mobs.find(id); q != a.game->mobs.end()) {
            const View::Dot d = a.view->project(q->second.x, a.game->st->ground(q->second.x, q->second.z) + .4, q->second.z);
            a.mouseTo(d.x, d.y);
            a.mouse(0, r != "off");
            note(fmt("%s at %.1f m, life %.3f", f.k.c_str(), dist(q->second.x, q->second.z, a.game->x, a.game->z), f.hp));
          }
      } else if ((c == "soil" || c == "pond") && me) {
        const World& w = *sim->world;
        double bx = 0, bz = 0, bd = 1e9;
        if (c == "pond") {
          const size_t n = (size_t)atoi(r.c_str());
          if (n < w.lay.ponds.size()) {
            const Round& q = w.lay.ponds[n];
            const double cx = q.x * w.lay.flip;
            for (int i = 0; i < 48; i++)
              for (double d = 0; d < q.r + 14; d += .5) {
                const double a = i * PI / 24, x = cx + std::sin(a) * d, z = q.z + std::cos(a) * d;
                if (d > 8 && !w.isWater(x, z) && w.height(x, z) < 1.2) {
                  if (d < bd) {
                    bd = d;
                    bx = x;
                    bz = z;
                  }
                  break;
                }
              }
          }
        } else
          for (double x = -340; x < 340; x += 6)
            for (double z = -340; z < 340; z += 6) {
              const Soil q = w.soil(x, z);
              const double v = r == "bog"      ? q.bog
                               : r == "meadow" ? q.meadow
                               : r == "gravel" ? q.gravel
                               : r == "slab"   ? q.slab
                               : r == "burn"   ? q.burn
                               : r == "leaf"   ? q.leaf
                               : r == "lichen" ? q.lichen
                                               : q.warm;
              const double d = dist(x, z, me->x, me->z);
              if (v > .92 && d < bd && w.slope(x, z) < .5) {
                bd = d;
                bx = x;
                bz = z;
              }
            }
        if (bd > 1e8) note("FAIL no " + s);
        else {
          me->x = bx;
          me->z = bz;
          me->y = sim->st.stand(bx, bz, 99);
          a.game->x = bx;
          a.game->z = bz;
          a.game->y = a.game->fy = me->y;
          note(fmt("%s at %.0f %.0f", s.c_str(), bx, bz));
        }
      } else if (c == "swim" && me) {
        const World& w = *sim->world;
        double bd = 1e9;
        Round b;
        for (const Round& q : w.lay.ponds)
          if (const double d = dist(q.x * w.lay.flip, q.z, me->x, me->z); d < bd) {
            bd = d;
            b = q;
            b.x *= w.lay.flip;
          }
        const double a0 = std::atan2(me->x - b.x, me->z - b.z), x = b.x + std::sin(a0) * b.r * .6, z = b.z + std::cos(a0) * b.r * .6;
        me->x = x;
        me->z = z;
        a.game->x = x;
        a.game->z = z;
        me->y = a.game->y = a.game->fy = 0;
        a.key(SDL_GetScancodeFromName("W"), true);
      } else if (c == "steps") {
        note(fmt("%d steps, %s", a.footsteps, a.lastStep.c_str()));
        a.footsteps = 0;
      } else if (c == "snow") {
        SnowField& f = sim->st.snow;
        const double v = atof(r.c_str());
        f.fallen += std::max(0., v - f.deep);
        f.deep = v;
        f.dents.clear();
        if (s.find("gale") != Str::npos) f.gale = 1;
        a.game->st->snow = f;
        if (a.view) a.view->drifts.hurry();
      } else if (c == "plunge" && me) {
        const World& w = *sim->world;
        double bd = 1e9, bx = 0, bz = 0;
        for (double x = -340; x < 340; x += 2)
          for (double z = -340; z < 340; z += 2)
            if (const double d = dist(x, z, me->x, me->z); d < bd && w.isWater(x, z) && !w.open(x, z) && w.ice(x, z, sim->t) > .35) {
              bool shore = false;
              for (int i = 0; i < 8; i++)
                if (!w.isWater(x + std::sin(i * .785) * 7, z + std::cos(i * .785) * 7)) shore = true;
              if (shore) {
                bd = d;
                bx = x;
                bz = z;
              }
            }
        me->x = bx;
        me->z = bz;
        me->y = 0;
        a.game->x = bx;
        a.game->z = bz;
        a.game->y = a.game->fy = 0;
        if (r != "walk") me->crack = .999;
        me->firm = 0;
        note(fmt("on the ice at %.0f %.0f, thick %.2f", bx, bz, w.ice(bx, bz, sim->t)));
      } else if (c == "wound") {
        Mob* b = nullptr;
        for (auto& [id, m] : sim->mobs)
          if (Wild::flesh(*m) && (!b || dist(m->x, m->z, me->x, me->z) < dist(b->x, b->z, me->x, me->z))) b = m.get();
        if (b) {
          const double k = atof(r.c_str());
          sim->hurtMob(*b, b->hp * (1 - k), me, a.game->r);
          sim->wild.wound(*b, b->d->hp * .6);
        }
      } else if (c == "tend" && a.game && a.ui) {
        const Struct* best = nullptr;
        a.game->st->structsNear(a.game->x, a.game->z, 4, [&](const Struct& q) {
          if (q.d->station == "fire") best = &q;
        });
        if (!best) {
          note("FAIL no fire here");
          failed++;
        } else {
          a.ui->fireId = best->id;
          a.ui->show("fire");
        }
      } else if (c == "ck" && a.ui) {
        char k2[16];
        int i = 0;
        char r2_[32] = "";
        sscanf(r.c_str(), "%15s %d %31s", k2, &i, r2_);
        a.game->send(J::obj({{"c", "cook"}, {"id", a.ui->fireId}, {"do", k2}, {"i", i}, {"r", r2_}}));
        if (Str(k2) == "turn") a.tending("turn");
      } else if (c == "fires" && a.ui && sim) {
        if (Struct* q = sim->st.get(a.ui->fireId)) {
          Str o = fmt("fire %s lit %d fuel %.0f hot %.2f:", q->t.c_str(), q->lit, q->fuel, q->hot);
          for (const Spit& e : q->ck) o += e ? fmt(" %s %.2f/%.2f", e.r.c_str(), e.a, e.b) : Str(" -");
          note(o);
        }
      } else if (c == "burn" && a.ui) {
        a.game->send(J::obj({{"c", "use"}, {"k", "struct"}, {"id", a.ui->fireId}, {"item", r}, {"n", 1}}));
        a.tending("fuel");
      } else if (c == "browned" && sim && a.ui) {
        double x = 0, y = 0;
        int i = 0;
        sscanf(r.c_str(), "%d %lf %lf", &i, &x, &y);
        if (Struct* q = sim->st.get(a.ui->fireId))
          if (i < (int)q->ck.size()) {
            q->ck[i].a = x;
            q->ck[i].b = y;
          }
      } else if (c == "autosave") {
        a.autosave("a test");
        const Winter* w = a.slotOf(a.slotId);
        note(fmt("autosaves %d", w ? (int)w->autos.size() : -1));
      } else if (c == "rewind") {
        a.back = {a.slotId, atoi(r.c_str())};
        return;
      } else if (c == "who" && me) {
        Str o;
        for (auto& [id, m] : sim->mobs) o += fmt(" %s:%s %.0fm", m->k.c_str(), m->st.c_str(), dist(m->x, m->z, me->x, me->z));
        note(Str("who") + o);
      } else if (c == "call" && me) {
        sim->flags["visit"] = .01;
        sim->wild.callers(sim->online());
        int n = 0;
        Str k;
        for (auto& [id, m] : sim->mobs)
          if (m->st == "come") {
            n++;
            k = m->k;
          }
        note(fmt("%d came: %s", n, k.c_str()));
      } else if (c == "tug") a.key(SDL_SCANCODE_E, true);
      else if (c == "gfx") {
        bool sw = false;
        for (const Switch& q : SWITCHES)
          if (r == q.key) {
            a.store.set(("g_" + r).c_str(), !(a.wanted().*q.on));
            sw = true;
          }
        if (!sw) {
          a.store.set("quality", r);
          for (const Switch& q : SWITCHES) a.store.set((Str("g_") + q.key).c_str(), J());
        }
        a.repaint();
      } else if (c == "nointro" && a.ui) a.ui->hush();
      else if (c == "openui" && a.ui) a.ui->show(r);
      else if (c == "closeui" && a.ui) a.ui->close();
      else if (c == "board" && a.ui) a.ui->show("board");
      else if (c == "event" && sim) {
        sim->camp.nextEvent = 0;
        sim->camp.wish = r;
      } else if (c == "bedsfor" && me) {
        sim->st.structsNear(me->x, me->z, 9, [&](Struct& q) {
          if (q.t == "armchair" || q.t == "rug" || q.t == "table") {}
        });
        int n = atoi(r.c_str());
        for (int i = 0; i < 60 && n; i++) {
          const double u = me->x + sin(i * 2.4) * .35 * sqrt(i) * 2, v = me->z + cos(i * 2.4) * .35 * sqrt(i) * 2;
          const Placed p = sim->st.place("bedroll", u, v, 0);
          const Room* q = sim->st.roomAt(u, v, me->y);
          if (!p.ok || !q || !q->closed) continue;
          bool by = false;
          sim->st.structsNear(p.x, p.z, 1.1, [&](const Struct& w) {
            if (w.d->kind == Kind::Free) by = true;
          });
          if (by) continue;
          const Bed b{0, 0, p.y};
          sim->addStruct("bedroll", p.x, p.z, 0, {}, false, &b);
          n--;
        }
      } else if (c == "tpmark" && me && a.game) {
        char k2[24];
        double off = 1.4;
        sscanf(r.c_str(), "%23s %lf", k2, &off);
        bool f = false;
        for (const auto& q : a.game->marks)
          if (q.k == k2) {
            double x = q.x, z = q.z;
            for (const auto& e : sim->camp.events)
              if (e.k == k2) {
                x = e.x;
                z = e.z;
              }
            me->x = x;
            me->z = z + off;
            me->y = sim->st.stand(me->x, me->z, 99);
            a.game->x = me->x;
            a.game->z = me->z;
            a.game->y = a.game->fy = me->y;
            a.game->r = PI;
            f = true;
            break;
          }
        if (!f) {
          note(Str("FAIL no mark ") + k2);
          failed++;
        }
      } else if (c == "legend" && sim) {
        sim->camp.legends[atoi(r.c_str())].stage = 0;
      } else if (c == "kill" && me) {
        for (auto& [id, m] : sim->mobs)
          if (dist(m->x, m->z, me->x, me->z) < 9 && m->st != "dead") {
            sim->hurtMob(*m, 9999, me, std::atan2(m->x - me->x, m->z - me->z));
            break;
          }
      } else if (c == "time" && sim) {
        sim->t = atof(r.c_str());
      } else if (c == "sky" && sim) sim->force = skyFrom(r);
      else if (c == "give" && me) {
        char i[64];
        int n = 1;
        sscanf(r.c_str(), "%63s %d", i, &n);
        sim->give(*me, i, n, -1, true);
      } else if (c == "full" && me) {
        me->hp = 100;
        me->warm = me->food = me->water = me->rest = 95;
      } else if (c == "cmd" && a.game) a.game->send(J::parse(r));
      else if (c == "zoom" && a.view) a.view->zoomT = a.view->zoom = atof(r.c_str());
      else if (c == "drag") {
        double x, y, u, v;
        if (sscanf(r.c_str(), "%lf %lf %lf %lf", &x, &y, &u, &v) == 4)
          l.insert(l.begin() + at, {fmt("press %g %g", x, y), "wait 0.02", fmt("move %g %g", (x + u) / 2, (y + v) / 2), "wait 0.1",
                                    fmt("move %g %g", u, v), "wait 0.1", fmt("release %g %g", u, v)});
        return;
      } else if ((c == "node" || c == "near") && me && a.view) {
        double x = 0, z = 0, y = 0, bd = 1e9;
        if (c == "node") {
          for (const Node& n : sim->world->nodes)
            if (n.name() == r && !sim->st.gone(n.id) && sim->world->slope(n.x, n.z) < .3) {
              const double d = dist(n.x, n.z, me->x, me->z);
              if (d < bd) {
                bd = d;
                x = n.x;
                z = n.z;
                y = n.y + .8;
              }
            }
        } else
          for (const auto& [id, q] : sim->st.structs)
            if (q->t == r) {
              const double d = dist(q->x, q->z, me->x, me->z);
              if (d < bd) {
                bd = d;
                x = q->x;
                z = q->z;
                y = q->y + .5;
              }
            }
        if (bd > 1e8) {
          note("FAIL no " + r);
          failed++;
          continue;
        }
        Vec2d p{x, z};
        for (double w = 1; w < 2.2 && dist(p.x, p.z, x, z) < .5; w += .2)
          for (int i = 0; i < 12; i++) {
            const double u = x + std::sin(i * .52) * w, v = z + std::cos(i * .52) * w;
            const Vec2d q = sim->st.collide(u, v, .32, false, y);
            if (dist(q.x, q.z, u, v) < .02 && std::fabs(sim->st.stand(u, v, y) - y) < 1.2) {
              p = {u, v};
              break;
            }
          }
        me->x = p.x;
        me->z = p.z;
        me->y = sim->st.stand(p.x, p.z, y);
        a.game->x = p.x;
        a.game->z = p.z;
        a.game->y = a.game->fy = me->y;
        a.game->vx = a.game->vz = 0;
        aimX = x;
        aimY = y;
        aimZ = z;
        l.insert(l.begin() + at, {"wait 0.5", "look"});
      } else if (c == "look" && a.view) {
        const View::Dot p = a.view->project(aimX, aimY, aimZ);
        a.mouseTo(p.x, p.y);
      } else if (c == "beast" && me) {
        char n[32];
        double dx = 4, dz = 0;
        sscanf(r.c_str(), "%31s %lf %lf", n, &dx, &dz);
        Mob& m = sim->spawn(n, me->x + dx, me->z + dz);
        m.keep = true;
        m.r = 1;
      } else if (c == "heap" && a.view) {
        const int n = atoi(r.c_str()), m = A.model("log");
        std::vector<int> l;
        Physics& P = a.view->phys;
        const V3 o(a.game->x, a.game->y, a.game->z);
        for (int i = 0; i < n; i++)
          l.push_back(P.drop(m, o + V3(std::sin(i * 2.4) * 2.2, 1 + i * .12, std::cos(i * 2.4) * 2.2), axis({0, 1, 0}, i), 1, {}, {}, 5));
        double worst = 0, sum = 0;
        int k = 0;
        for (double q = 0; q < 6; q += 1 / 60.) {
          const double b = SDL_GetTicksNS() / 1e6;
          P.step(1 / 60., o);
          const double d = SDL_GetTicksNS() / 1e6 - b;
          worst = std::max(worst, d);
          sum += d;
          k++;
        }
        int rest = 0, low = 0;
        for (int i : l) {
          Thing q;
          if (P.get(i, q)) {
            rest += P.resting(i);
            if (q.at.m[13] < a.game->world->height(q.at.m[12], q.at.m[14]) - .4) low++;
          }
          P.remove(i);
        }
        note(fmt("%d logs: physics %.3f ms a frame, worst %.2f, %d at rest after 6 s, %d fell through", n, sum / k, worst, rest, low));
        if (low) failed++;
      } else if (c == "falltime" && a.view) {
        for (const char* q : {"spruce1", "pine1", "birch1"})
          for (double s0 : {.8, 1.2}) {
            Physics& P = a.view->phys;
            const V3 o(a.game->x + 1, a.game->st->ground(a.game->x + 1, a.game->z), a.game->z);
            const int id = P.fell(A.model(q), o, 0, s0, 1);
            double t = 0, hit = 0;
            for (; t < 5; t += 1 / 60.) {
              P.step(1 / 60., o);
              Thing w;
              if (P.get(id, w) && w.at.m[5] < .3 * s0 && !hit) hit = t;
            }
            P.remove(id);
            note(fmt("%s size %.1f lies after %.2f s", q, s0, hit));
          }
      } else if (c == "bench" && a.view && sim) {
        const auto t = [] { return SDL_GetTicksNS() / 1e6; };
        const int n = 300;
        double b = t();
        for (int i = 0; i < n; i++) sim->step(.1);
        const double rules = (t() - b) / n;
        sim->drain();
        b = t();
        for (int i = 0; i < n; i++) a.view->update(1 / 60., 1 / 60.);
        const double view = (t() - b) / n;
        b = t();
        const World w(sim->seed + 1);
        note(fmt("rules %.3f ms a tick, picture prepared in %.3f ms a frame, a new valley in %.0f ms", rules, view, t() - b));
        for (double& q : a.view->pools.tris) q = 0;
        for (int& q : a.view->pools.calls) q = 0;
        a.view->r.calls = 0;
        const int turns = 6;
        gl.Finish();
        b = t();
        double sub = 0;
        for (int i = 0; i < turns; i++) {
          a.view->update(1 / 60., 1 / 60.);
          const double c0 = t();
          a.view->render(0);
          sub += t() - c0;
        }
        gl.Finish();
        const double whole = (t() - b) / turns;
        a.view->r.timing = true;
        a.view->r.laps.clear();
        for (int i = 0; i < 4; i++) {
          a.view->update(1 / 60., 1 / 60.);
          a.view->render(0);
        }
        a.view->r.timing = false;
        Str parts = "parts, ms:";
        std::vector<std::pair<double, Str>> lp;
        for (const auto& [n, ms] : a.view->r.laps) lp.push_back({-ms / 4, n});
        std::sort(lp.begin(), lp.end());
        for (const auto& [ms, n] : lp) parts += fmt(" %s %.1f,", n.c_str(), -ms);
        note(parts);
        const Pools& P = a.view->pools;
        note(fmt(
            "a picture: solid %.0fk triangles in %d calls, leaves %.0fk in %d, shadows %.0fk + %.0fk in %d, %d copies, %d body parts; submitted in %.2f ms, done in %.1f ms",
            P.tris[0] / turns / 1e3, P.calls[0] / turns, P.tris[1] / turns / 1e3, P.calls[1] / turns, P.tris[2] / turns / 1e3,
            P.tris[3] / turns / 1e3, (P.calls[2] + P.calls[3]) / turns, P.copies(), a.view->r.calls, sub / turns, whole));
      } else if (c == "hitches" && a.view && me) { // every kind of creature walks into the picture, one after another: the longest wait
        double worst = 0, sum = 0;
        Str who;
        int n = 0;
        for (const auto& [k, d] : D.mobs.list) {
          if (d.mood == "boss" || d.rig == "human" || !A.hasRig(d.rig.empty() ? k : d.rig)) continue;
          const double t0 = SDL_GetTicksNS() / 1e6;
          A.rig(d.rig.empty() ? k : d.rig);
          const double ms = SDL_GetTicksNS() / 1e6 - t0;
          sum += ms;
          n++;
          if (ms > worst) worst = ms, who = k;
        }
        note(fmt("%d kinds of creature: %.1f ms in all, the longest wait %.1f ms (%s)", n, sum, worst, who.c_str()));
      } else if (c == "quarry" && me && a.view) { // hews the nearest thing of that name to pieces, as the player would
        int id = -1;
        double b = 6;
        for (const Node& n : sim->world->nodes)
          if (n.name() == r && !sim->st.gone(n.id))
            if (const double d = dist(n.x, n.z, me->x, me->z); d < b) {
              b = d;
              id = n.id;
            }
        int blows = 0;
        for (; id >= 0 && !sim->st.gone(id) && blows < 400; blows++) {
          const Node& n = sim->world->nodes[id];
          me->stam = 100;
          sim->cmd(me->id, J::obj({{"c", "swing"}, {"a", std::atan2(n.x - me->x, n.z - me->z)}, {"id", id}}));
          for (int i = 0; i < 4; i++) a.host->tick(.1);
        }
        note(fmt("%s gave way after %d blows", r.c_str(), blows));
        if (id < 0 || !sim->st.gone(id)) {
          note("FAIL quarry");
          failed++;
        }
      } else if (c == "fowling" && me &&
                 a.view) { // shoots at birds on the wing, with mouse and bow, until one falls or so many arrows are gone
        static int arrows = 0;
        int id = 0;
        double b = 24;
        for (const auto& [i, m] : a.game->mobs)
          if (m.d && m.d->brain == "bird" && m.a == "fly" && m.alt > 1)
            if (const double d = dist(m.x, m.z, a.game->x, a.game->z); d < b) {
              b = d;
              id = i;
            }
        for (const auto& [i, m] : sim->mobs)
          if (m->d->brain == "bird" && m->st == "dead") {
            note(fmt("%s shot down with %d arrows", m->k.c_str(), arrows));
            arrows = 0;
            return;
          }
        if (arrows > atoi(r.c_str())) {
          note("FAIL no bird hit");
          failed++;
          arrows = 0;
          return;
        }
        if (static int k = 0; id && k++ % 6 == 0)
          note(fmt("  %s %.1f m off and %.1f up, string %.2f of %.2f, mark %d of %d, %d arrows", a.game->mobs[id].k.c_str(), b,
                   a.game->mobs[id].alt, a.draw, a.drawT(), a.mark, id, arrows));
        auto hold = [&](const char* q) { l.insert(l.begin() + at, {"fowlat " + std::to_string(id), q, "wait .1", "fowling " + r}); };
        static int idle = 0;
        idle = id ? 0 : idle + 1;
        if (idle > 20) { // these have settled: the next ones, then
          idle = 0;
          l.insert(l.begin() + at, {"let", "flock 22", "fowling " + r});
        } else if (!id) l.insert(l.begin() + at, {"wait .1", "fowling " + r});
        else if (a.draw < 0) hold("hold");
        else if (a.draw < a.drawT() * .97) l.insert(l.begin() + at, {"fowlat " + std::to_string(id), "wait .05", "fowling " + r});
        else {
          arrows++;
          hold("let");
        }
        return;
      } else if (c == "fowlat" && a.view) {
        if (auto m = a.game->mobs.find(atoi(r.c_str())); m != a.game->mobs.end()) {
          const View::Dot p = a.view->project(m->second.x, a.game->st->ground(m->second.x, m->second.z) + .3 + m->second.alt, m->second.z);
          a.mouseTo(p.x, p.y);
        }
      } else if (c == "hold") a.mouse(0, true);
      else if (c == "let") a.mouse(0, false);
      else if (c == "chase" && a.view) { // chase <yaw> <pitch> <distance>: films the nearest bird
        double b = 1e9;
        for (const auto& [id, m] : a.game->mobs)
          if (m.d && m.d->brain == "bird")
            if (const double d = dist(m.x, m.z, a.game->x, a.game->z); d < b) {
              b = d;
              chase = id;
            }
        sscanf(r.c_str(), "%lf %lf %lf", &a.view->take.yaw, &a.view->take.pitch, &a.view->take.zoom);
      } else if (c == "flock" && me) { // waits until birds come flying
        double waited = 0;
        bool come = false;
        for (; waited < 400 && !come; waited += .1) {
          a.host->tick(.1);
          for (const auto& [id, m] : sim->mobs) come |= m->inbound == 1 && dist(m->x, m->z, me->x, me->z) < atof(r.c_str());
        }
        note(fmt("birds after %.0f s", waited));
        if (!come) {
          note("FAIL no birds");
          failed++;
        }
      } else if (c == "litter" && a.view) { // what lies about: where it is, where it is seen, and whether it can be taken
        const Game& g = *a.game;
        for (const auto& [id, q] : g.st->items)
          if (dist(q.x, q.z, g.x, g.z) < 9) {
            const auto l = a.view->items.find(id);
            V3 v;
            if (l != a.view->items.end()) v = a.view->pools.stands(l->second.h);
            const double gy = g.st->ground(q.x, q.z), sn = g.st->drift(q.x, q.z);
            note(fmt("  %s x%d: %.1f m off, drawn %.2f m from there and %.2f above the ground, snow %.2f%s", q.i.c_str(), q.n,
                     dist(q.x, q.z, g.x, g.z), dist(v.x, v.z, q.x, q.z), v.y - gy, sn, q.high ? ", high" : ""));
          }
      } else if (c == "takeall" && me) { // walks to each thing and presses E, like somebody with nothing better to do
        int took = 0, left = 0;
        std::vector<int> l;
        for (const auto& [id, q] : sim->st.items)
          if (dist(q.x, q.z, me->x, me->z) < 9) l.push_back(id);
        for (int id : l) {
          for (int i = 0; i < 90 && a.game->st->items.count(id); i++) {
            const Ground q = a.game->st->items[id];
            const double d = dist(q.x, q.z, a.game->x, a.game->z);
            a.game->move(1 / 30., d > .6 ? (q.x - a.game->x) / d : 0, d > .6 ? (q.z - a.game->z) / d : 0, false, 0, false);
            a.game->report(a.now += 1 / 30.);
            a.host->tick(1 / 30.);
            if (i % 6) continue;
            const Aim t = a.game->target(std::atan2(q.x - a.game->x, q.z - a.game->z), q.x, q.z);
            if (t.k == Aim::ItemT) a.game->send(J::obj({{"c", "use"}, {"k", "item"}, {"id", t.id}}));
          }
          if (sim->st.items.count(id)) {
            left++;
            const Ground q = sim->st.items[id];
            note(fmt("  cannot take %s at %.1f m: height %.2f against %.2f, snow %.2f, kg %.0f", q.i.c_str(),
                     dist(q.x, q.z, a.game->x, a.game->z), sim->st.ground(q.x, q.z), a.game->fy, sim->st.drift(q.x, q.z), a.game->kg));
          } else took++;
        }
        note(fmt("took %d, left %d", took, left));
        if (left) failed++;
      } else if (c == "leafthrough") {
        std::vector<Str> q;
        const int step = std::max(1, atoi(r.c_str()));
        int n = 0;
        for (const auto& [i, d] : D.items.list)
          if (!d.hidden && n++ % step == 0) q.push_back("read i:" + i);
        for (const auto& [i, d] : D.build.list)
          if (!d.hidden && n++ % step == 0) q.push_back("read b:" + i);
        for (const Beast& b : D.beasts)
          if (n++ % step == 0) q.push_back("read m:" + b.k);
        std::vector<Str> z;
        for (const Str& p : q) {
          z.push_back(p);
          z.push_back("run .02");
        }
        l.insert(l.begin() + at, z.begin(), z.end());
        note(fmt("  %d pages", (int)q.size()));
        return;
      } else if (c == "friend" && me) {
        char n[24], ch[24], an[24] = "idle";
        double x = 1, z = 0, q = 0;
        if (sscanf(r.c_str(), "%23s %23s %lf %lf %lf %23s", n, ch, &x, &z, &q, an) >= 4) {
          Player& f = sim->join(n, n, (int)hashId(n) % 8, 0, ch);
          f.x = me->x + x;
          f.z = me->z + z;
          f.y = sim->st.stand(f.x, f.z, 99);
          f.r = q;
          f.a = an;
          f.hp = 1e5;
          for (const auto& [w, i] :
               std::vector<std::pair<int, Str>>{{BODY, "polarcoat"}, {HEAD, "furhat"}, {HANDS, "furmitts"}, {FEET, "hideboots"}})
            if (f.eq[w].n == 0) {
              f.eq[w].i = i;
              f.eq[w].n = 1;
            }
          sim->changed(f);
        }
      } else if (c == "clock") a.film.step = atof(r.c_str()) > 0 ? 1 / atof(r.c_str()) : 0;
      else if (c == "bare") a.film.bare = r != "0";
      else if (c == "warp")
        SDL_WarpMouseInWindow(a.win, (float)a.kit.in.mx, (float)a.kit.in.my); // the real pointer to where the script says it is
      else if (c == "hang") { // a pause in which the window stays as it is, for a picture from outside
        a.frame(1 / 60.);
        SDL_GL_SwapWindow(a.win);
        SDL_PumpEvents();
        note("hang " + r);
        SDL_Delay((Uint32)(atof(r.c_str()) * 1000));
      } else if (c == "cut" && a.film.out) {
        pclose(a.film.out);
        a.film.out = nullptr;
        note(fmt("  %d pictures", rolled));
        rolled = 0;
      } else if (c == "action") {
        const Str q =
            fmt("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -r %g -i - -vf vflip -c:v libx264 -preset veryfast -crf 12 -pix_fmt yuv420p ",
                a.W, a.H, a.film.step > 0 ? 1 / a.film.step : 30.) +
            r;
        a.film.out = popen(q.c_str(), "w");
      } else if (c == "cam" && a.view) {
        rail.T = 0;
        take(r, a.view->take);
      } else if (c == "camto" && a.view) {
        rail.a = rail.b = a.view->take;
        double T = 1;
        take(r, rail.b, &T);
        rail.t0 = a.now;
        rail.T = std::max(.05, T);
      } else if (c == "camoff" && a.view) {
        a.view->take.on = false;
        rail.T = 0;
      } else if (c == "range") a.pictures.q.range = atof(r.c_str());
      else if (c == "face" && a.game) a.game->r = atof(r.c_str());
      else if (c == "stow") a.game->send(J::obj({{"c", "quick"}, {"a", "i"}, {"i", atoi(r.c_str())}, {"b", a.ui->cont}}));
      else if (c == "read") a.ui->read(r);
      else if (c == "known" && sim) {
        for (const Beast& b : D.beasts) sim->stats["fb_" + b.k] = atof(r.c_str());
        sim->pages("");
      } else if (c == "hillhouse" && me) { // a house where the ground falls away, seen from below its door
        WorldState& st = sim->st;
        const World& w = *sim->world;
        const double want = r.empty() ? .4 : atof(r.c_str());
        Vec2d b;
        double bs = 1e9;
        for (int i = -60; i < 60; i++)
          for (int j = -60; j < 60; j++) {
            const double x = me->x + i * 2, z = me->z + j * 2;
            if (w.height(x, z) < 2 || w.near_(x, z, 8) || st.floorAt(x, z)) continue;
            double q = std::fabs(w.slope(x, z) - want) + std::fabs(w.slope(x + 3, z + 3) - want) + std::hypot(i, j) * .004;
            if (q < bs) {
              bs = q;
              b = {x, z};
            }
          }
        const int cx = cellOf(b.x), cz = cellOf(b.z);
        std::vector<Struct*> f;
        auto lay = [&](const char* t, double x, double z) -> Struct* {
          const Placed p = st.place(t, x, z, 0, 0);
          if (!p.ok) return nullptr;
          const Bed at{p.x, p.z, p.y};
          Struct* q = sim->addStruct(t, p.x, p.z, p.r, {}, true, &at);
          sim->upd(*q);
          return q;
        };
        for (int i = 0; i < 3; i++)
          for (int j = 0; j < 2; j++)
            if (Struct* q = lay("floor", (cx + i) * 2 + 1, (cz + j) * 2 + 1)) f.push_back(q);
        if (f.size() < 4) {
          note("FAIL no hill to build on");
          failed++;
          continue;
        }
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        Struct* low = nullptr;
        int le = 0;
        double lh = -1e9;
        for (Struct* q : f)
          for (int e = 0; e < 4; e++)
            if (!st.floorAt(q->x + DX[e] * 2, q->z + DZ[e] * 2)) {
              const double h = q->y - w.height(q->x + DX[e] * 1.6, q->z + DZ[e] * 1.6);
              if (h > lh && h < 2.2) {
                lh = h;
                low = q;
                le = e;
              }
            }
        for (Struct* q : f)
          for (int e = 0; e < 4; e++)
            if (!st.floorAt(q->x + DX[e] * 2, q->z + DZ[e] * 2))
              lay(q == low && e == le        ? "wall_door"
                  : (int)(q->x + e) % 4 == 1 ? "wall_window"
                                             : "wall",
                  q->x + DX[e] * .95, q->z + DZ[e] * .95);
        for (Struct* q : f) lay("roof", q->x, q->z);
        me->x = low->x + DX[le] * 5;
        me->z = low->z + DZ[le] * 5;
        me->y = st.stand(me->x, me->z, 99);
        a.game->x = me->x;
        a.game->z = me->z;
        a.game->y = a.game->fy = me->y;
        a.game->r = std::atan2(-DX[le], -DZ[le]);
        note(fmt("  the door stands %.2f above the ground", lh));
      } else if (c == "layout" && me) layout(*sim, *me, r, me->y + .3);
      else if (c == "house" && me) house(*sim, *me, *a.game, r.empty() ? 2 : atoi(r.c_str()));
      else if (c == "watch") eyes.until = a.now + atof(r.c_str());
      else if (c == "handout" && sim) { // to everybody in the camp
        for (Player* q : sim->online()) {
          addItem(q->inv, r, 1);
          sim->changed(*q);
        }
      } else if (c == "yaw" && a.view) a.view->yawT = a.view->yaw = atof(r.c_str());
      else if (c == "say") note(r);
      else if (c == "state") {
        const Game* g = a.game.get();
        note(g ? fmt("t %.3f at %.1f %.1f hp %.0f warm %.0f a %s open '%s' pieces %d players %d mobs %d %s", g->t, g->x, g->z,
                     g->vit(V_HP, -1), g->vit(V_WARM, -1), g->a.c_str(), a.ui ? a.ui->open.c_str() : "", (int)g->st->structs.size(),
                     (int)g->players.size(), (int)g->mobs.size(), g->ice ? "ice" : "")
               : Str("no game"));
      } else if (c == "want") {
        const Str o = a.demo ? "title" : a.hasModal() ? "dialog" : a.ui ? a.ui->open.empty() ? Str("play") : a.ui->open : Str("none");
        if (o != r) {
          note("FAIL wanted " + r + ", have " + o);
          failed++;
        }
      } else if (c == "have" && a.game) {
        char i[64];
        int n = 1;
        sscanf(r.c_str(), "%63s %d", i, &n);
        if (a.game->count(i) < n) {
          note(fmt("FAIL wanted %d %s, have %d", n, i, a.game->count(i)));
          failed++;
        }
      } else note("unknown: " + s);
    }
  }
};
