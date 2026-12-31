/** Dialogs: settings, help, credits, death and victory. */
#include "app_in.h"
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
        lab("Mouse pointer");
        p = k.segments("pointer", {x, y, w, 34}, {"The system’s", "Small", "Normal", "Large"}, (int)store.num("pointer", 2));
        if (p >= 0) store.set("pointer", p);
        y += 43;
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
