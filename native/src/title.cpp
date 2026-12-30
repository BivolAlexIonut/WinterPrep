/** Before the snow: the title, the shelf of winters, who goes, and what kind of winter it is. */
#include "app.h"
#include <ctime>
using namespace pal;
static Str S(int n) { return std::to_string(n); }
static const char* const DIFF[3] = {"cosy", "normal", "fimbul"};
static const char* const DNAME[3] = {"Koselig", "Nordic", "Fimbul"};
static const char* const DTEXT[3] = {"Gentle cold, softer wolves. For building and wandering.",
                                     "The winter as intended. Death costs you your pack.", "Colder, hungrier, and you only get one life."};
static const int SPANS[3] = {960, 1440, 2160};
static const char* const LNAME[3] = {"Brisk", "Natural", "Long"};
static const char* const LTEXT[3] = {"A day takes 16 minutes.", "A day takes 24 minutes, one second for every minute.",
                                     "A day takes 36 minutes. Time for far expeditions."};
static int diffAt(const Str& d) {
  for (int i = 0; i < 3; i++)
    if (d == DIFF[i]) return i;
  return 1;
}

// ---------------------------------------------------------------- the shelf
Winter* App::slotOf(const Str& id) {
  for (Winter& s : slots)
    if (s.id == id) return &s;
  return nullptr;
}
void App::loadSlots() {
  slots.clear();
  const J l = store.read("worlds.json");
  for (const J& q : l.items()) {
    Winter s;
    s.id = q["id"].str();
    s.name = q["name"].str();
    s.diff = q["diff"].str();
    s.hero = q["hero"].str();
    s.seed = q["seed"].i();
    s.day = q["day"].num(1440);
    s.t = q["t"].num();
    s.played = q["played"].num();
    s.at = q["at"].num();
    s.lessons = q["lessons"].isNull() || (bool)q["lessons"];
    for (const J& a : q["autos"].items()) s.autos.push_back({a.at(0).i(), a.at(1).num(), a.at(2).num(), a.at(3).str()});
    if (!s.id.empty()) slots.push_back(s);
  }
  if (const J old = store.read("save.json");
      old.isObj() && !store.yes("moved", false)) { // the one winter of version 2.0 gets a place on the shelf; its file stays where it was
    Winter s;
    s.id = "first";
    s.seed = old["seed"].i(1);
    s.name = valleyName(s.seed);
    s.diff = old["diff"].str();
    s.t = old["t"].num();
    s.day = DAY;
    s.at = (double)std::time(nullptr);
    s.lessons = false;
    for (const J& p : old["players"].items())
      if (p["id"].str() == store.str("uid", "")) s.hero = p["ch"].str();
    if (store.write("w-first.json", old)) {
      store.write("w-first.map.json", store.read("valley-" + S(s.seed) + ".json"));
      slots.push_back(s);
      keepSlots();
      store.set("moved", true);
    }
  }
  std::stable_sort(slots.begin(), slots.end(), [](const Winter& a, const Winter& b) { return a.at > b.at; });
}
void App::keepSlots() {
  J l = J::arr();
  for (const Winter& s : slots) {
    J a = J::arr();
    for (const auto& q : s.autos) a.push(J::arr({q.n, q.t, q.at, q.why}));
    l.push(J::obj({{"autos", a},
                   {"id", s.id},
                   {"name", s.name},
                   {"diff", s.diff},
                   {"hero", s.hero},
                   {"seed", s.seed},
                   {"day", s.day},
                   {"t", s.t},
                   {"played", s.played},
                   {"at", s.at},
                   {"lessons", s.lessons}}));
  }
  store.write("worlds.json", l);
}
Str App::freshId() const {
  for (int i = 1;; i++) {
    bool used = false;
    for (const Winter& s : slots) used |= s.id == S(i);
    if (!used && !store.read("w-" + S(i) + ".json").isObj()) return S(i);
  }
}
void App::dropSlot(const Str& id) {
  for (const char* e : {".json", ".map.json", ".a0.json", ".a1.json", ".a2.json", ".a3.json", ".a4.json", ".a5.json"})
    store.remove("w-" + id + e);
  SDL_RemovePath((store.dir + "w-" + id + ".bmp").c_str());
  slots.erase(std::remove_if(slots.begin(), slots.end(), [&](const Winter& s) { return s.id == id; }), slots.end());
  keepSlots();
  shelfOld = true;
  titleH = 0;
}
void App::copySlot(const Str& id) {
  const Winter* o = slotOf(id);
  if (!o || slots.size() >= 24) return;
  Winter s = *o;
  s.id = freshId();
  s.autos.clear();
  s.name = s.name.substr(0, 20) + " (copy)";
  s.at = (double)std::time(nullptr);
  if (!store.write("w-" + s.id + ".json", store.read("w-" + id + ".json"))) return;
  store.write("w-" + s.id + ".map.json", store.read("w-" + id + ".map.json"));
  SDL_CopyFile((store.dir + "w-" + id + ".bmp").c_str(), (store.dir + "w-" + s.id + ".bmp").c_str());
  slots.insert(slots.begin(), s);
  keepSlots();
  shelfOld = true;
  titleH = 0;
}
/** a small picture of where you stopped */
void App::photograph() {
  if (!view || demo || slotId.empty() || W < 64 || H < 64) return;
  view->render();
  std::vector<uint8_t> px((size_t)W * H * 3), o(320 * 180 * 3);
  gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
  gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
  gl.ReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, px.data());
  const double k = std::min(W / 320., H / 180.), ox = (W - 320 * k) / 2, oy = (H - 180 * k) / 2;
  for (int j = 0; j < 180; j++)
    for (int i = 0; i < 320; i++) {
      int s[3] = {}, n = 0;
      for (int v = 0; v < 3; v++)
        for (int u = 0; u < 3; u++) {
          const int a = std::min(W - 1, (int)(ox + (i + (u + .5) / 3) * k)), b = std::min(H - 1, (int)(oy + (j + (v + .5) / 3) * k));
          const uint8_t* q = &px[((size_t)(H - 1 - b) * W + a) * 3];
          for (int c = 0; c < 3; c++) s[c] += q[c];
          n++;
        }
      for (int c = 0; c < 3; c++) o[(j * 320 + i) * 3 + c] = (uint8_t)(s[c] / n);
    }
  if (SDL_Surface* s = SDL_CreateSurfaceFrom(320, 180, SDL_PIXELFORMAT_RGB24, o.data(), 320 * 3)) {
    SDL_SaveBMP(s, (store.dir + "w-" + slotId + ".bmp").c_str());
    SDL_DestroySurface(s);
  }
  shelfOld = true;
}
/** all pictures of the shelf in one texture, one below the other */
void App::hangPictures() {
  shelfOld = false;
  const int n = std::max(1, (int)slots.size());
  std::vector<uint8_t> px((size_t)320 * 180 * 3 * n, 24);
  for (size_t i = 0; i < slots.size(); i++) {
    slots[i].pic = false;
    SDL_Surface* s = SDL_LoadBMP((store.dir + "w-" + slots[i].id + ".bmp").c_str());
    if (!s) continue;
    SDL_Surface* q = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGB24);
    SDL_DestroySurface(s);
    if (!q) continue;
    if (q->w == 320 && q->h == 180) {
      for (int y = 0; y < 180; y++) memcpy(&px[(i * 180 + y) * 320 * 3], (const uint8_t*)q->pixels + y * q->pitch, 320 * 3);
      slots[i].pic = true;
    }
    SDL_DestroySurface(q);
  }
  if (shelfTex) {
    canvas.unhang(shelfTex);
    gl.DeleteTextures(1, &shelfTex);
  }
  gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
  shelfTex = texture(320, 180 * n, GL_RGBA8, GL_RGB, GL_UNSIGNED_BYTE, px.data());
}
static Str ago(double at) {
  const double d = (double)std::time(nullptr) - at;
  if (d < 3600) return "just now";
  if (d < 86400) return S((int)(d / 3600)) + " h ago";
  const int n = (int)(d / 86400);
  return n == 1 ? "yesterday" : S(n) + " days ago";
}
static Str spell(double sec) {
  const int m = (int)(sec / 60);
  return m < 60 ? S(m) + " min" : S(m / 60) + " h " + S(m % 60) + " min";
}

// ---------------------------------------------------------------- screens
/** the dark side of the title picture, with something written on it. Centres what fits, scrolls what does not */
void App::sheet(double w, double solid, const std::function<double(double)>& body) {
  Canvas& c = canvas;
  c.box({0, 0, w * solid, c.H}, Col(0x0b1526, .96));
  c.box({w * solid, 0, w * (1 - solid) + 50, c.H}, Col(0x0b1526, .96), Col(0x0b1526, 0), 0, {}, 0, true);
  kit.solid({0, 0, w, c.H});
  const Screen at = titleAt;
  if (titleH == 0) {
    c.dry = true;
    titleH = body(0);
    c.dry = false;
  }
  const double room = c.H - 28;
  if (titleH > room) titleY = clamp(titleY - (kit.over({0, 0, w, c.H}) ? kit.in.wheel * 60 : 0), 0, titleH - room);
  else titleY = 0;
  const double h = body(titleH > room ? 14 - titleY : (c.H - titleH) / 2);
  if (demo && titleAt == at) titleH = h;
}
void App::turnTo(Screen p) {
  titleAt = p;
  choosing = p == Who || p == Make;
  titleH = titleY = 0;
  sure.clear();
  kit.focus.clear();
  if (p == Shelf) shelfOld = true;
}
void App::drawFront() {
  Canvas& c = canvas;
  Kit& k = kit;
  sheet(430, .62, [&](double y) {
    const double x = 34, bw = 308, y0 = y;
    auto big = [&](const Str& id, const Str& l, bool hot) {
      const bool b = k.button(id, {x, y, bw, 50}, l, {hot, false, 19});
      y += 58;
      return b;
    };
    c.knit(x, y, bw);
    y += 27;
    const double ts = clamp(c.W * .046, 38, 58);
    c.text("Mørketid", x, y, ts, Col(snow), TITLE, ts * 1.1);
    y += ts * 1.1 + 13;
    y +=
        c.para(
            "The last steamer is locked in the ice and the sun is leaving. Fell timber, raise a cabin, keep the fire alive, and be there when the light comes back.",
            x, y, 300, 18.5, Col(0xcfdcec), PLAIN, 25) +
        16;
    if (!slots.empty()) {
      const Winter s = slots[0];
      if (big("cont", "Continue " + c.fit(s.name, 200, 19, BOLD), true)) return play(s.id), y - y0;
      c.text(c.fit("Day " + S(ifloor(s.t) + 1) + (s.hero.empty() ? "" : ", " + heroOf(s.hero).name) + ", " + ago(s.at), bw, 14.5), x, y - 4,
             14.5, Col(mute), PLAIN, 19);
      y += 24;
      if (big("shelf", slots.size() > 1 ? "All winters (" + S((int)slots.size()) + ")" : Str("Your winters"), false)) turnTo(Shelf);
    }
    if (big("new", "Start a new winter", slots.empty())) {
      chooseWhat = 0;
      seedF = S(newSeed());
      worldF.clear();
      turnTo(Who);
      chosen();
    }
    y += 5;
    c.text("Join a friend's camp", x, y, 14.5, Col(mute), BOLD, 20);
    y += 24;
    if (k.field("addr", {x, y, bw - 92, 38}, addrF, 60, "Friend's address")) k.focus.clear();
    if (k.button("join", {x + bw - 85, y, 85, 38}, "Join") && !addrF.empty()) {
      store.set("address", addrF);
      joinAt = addrF;
      chooseWhat = 1;
      turnTo(Who);
      chosen();
    }
    y += 45;
    if (scout)
      for (const Camp& q : scout->camps) {
        if (k.button("camp" + q.address, {x, y, bw, 38}, q.name + "'s camp, day " + S(q.day) + ", " + S(q.there) + " there")) {
          joinAt = q.address;
          chooseWhat = 1;
          turnTo(Who);
          chosen();
          break;
        }
        y += 44;
      }
    y += 8;
    if (k.button("set", {x, y, 150.5, 36}, "Settings")) settings();
    if (k.button("how", {x + 157.5, y, 150.5, 36}, "How to play")) how();
    y += 43;
    if (k.button("full", {x, y, 150.5, 36}, "Full screen")) fullScreen(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
    if (k.button("quit", {x + 157.5, y, 150.5, 36}, "Quit")) quit = true;
    y += 36;
    return y - y0;
  });
}
void App::drawShelf() {
  Canvas& c = canvas;
  Kit& k = kit;
  if (shelfOld) hangPictures();
  const double w = std::min(720., c.W - 20);
  sheet(w, .86, [&](double y) {
    const double x = 34, bw = w - 100, y0 = y;
    c.knit(x, y, bw);
    y += 25;
    c.text("Your winters", x, y, 29, Col(snow), TITLE, 34);
    if (k.button("back", {x + bw - 98, y, 98, 36}, "Back")) turnTo(Front);
    y += 48;
    if (slots.empty()) y += c.para("Nothing here yet.", x, y, bw, 16, Col(soft));
    if (now - sureT > 5) sure.clear();
    for (size_t i = 0; i < slots.size(); i++) {
      Winter& s = slots[i];
      const Str id = s.id;
      const double h = 122;
      const Rect r{x, y, bw, h};
      c.box(r, Col(0x22395c, .8), Col(0x101d33, .92), 5, Col(k.over(r) ? gold : line), 1);
      const Rect pc{x + 8, y + 8, 188, 106};
      if (s.pic) c.picture(pc, shelfTex, {0, i / (double)slots.size(), 1, (i + 1) / (double)slots.size()});
      else {
        c.box(pc, Col(0x0d1a2e), 3);
        c.sign("hills", pc.x + 62, pc.y + 20, 64, Col(line));
      }
      if (k.click("pic" + id, pc)) return play(id), y - y0;
      const double tx = x + 208, tw = bw - 216;
      if (renaming == id) {
        if (k.field("rename", {tx, y + 7, tw - 4, 32}, renameF, 24, "Name of this winter") || k.focus != "rename") {
          if (!renameF.empty()) s.name = renameF;
          renaming.clear();
          k.focus.clear();
          keepSlots();
        }
      } else c.text(c.fit(s.name, tw - 8, 20, TITLE), tx, y + 8, 20, Col(snow), TITLE, 28);
      const double hh = std::fmod(s.t, 1) * 24;
      if (D.heroes.has(s.hero)) c.icon("h_" + s.hero, x + 160, y + 78, 38);
      c.text(c.fit(fmt("Day %d, %02d:%02d. ", ifloor(s.t) + 1, (int)hh, (int)(hh * 60) % 60) +
                       (s.hero.empty() ? Str() : heroOf(s.hero).name + ". ") + DNAME[diffAt(s.diff)],
                   tw, 15),
             tx, y + 37, 15, Col(gold), BOLD, 20);
      c.text(c.fit("Valley " + S(s.seed) + ", played " + spell(s.played) + ", " + ago(s.at), tw, 14), tx, y + 57, 14, Col(mute), PLAIN, 19);
      double bx = tx;
      auto bt = [&](const char* n, const Str& l, bool hot) {
        const double q = c.width(l, 15, BOLD) + 22;
        const Rect b{bx, y + 82, q, 32};
        bx += q + 6;
        return k.button(n + id, b, l, {hot, false, 15});
      };
      if (bt("play", "Play", true)) return play(id), y - y0;
      if (!s.autos.empty() && tw > 420 && bt("old", "Earlier", false)) earlier(id);
      if (bt("ren", "Rename", false)) {
        renaming = id;
        renameF = s.name;
        k.focus = "rename";
      }
      if (bt("dup", "Copy", false)) {
        copySlot(id);
        return y - y0;
      }
      const bool ask = sure == "del" + id;
      if (bt("del", ask ? "Delete for good?" : "Delete", ask)) {
        if (ask) {
          dropSlot(id);
          sure.clear();
          return y - y0;
        }
        sure = "del" + id;
        sureT = now;
      }
      y += h + 9;
    }
    if (k.button("new2", {x, y + 4, 240, 44}, "Start a new winter", {slots.empty(), false, 17})) {
      chooseWhat = 0;
      seedF = S(newSeed());
      worldF.clear();
      turnTo(Who);
      chosen();
    }
    return y + 48 - y0;
  });
  if (k.in.esc && renaming.empty() && titleAt == Shelf) turnTo(Front);
}
void App::drawWho() {
  Canvas& c = canvas;
  Kit& k = kit;
  const Hero& h = D.heroes[heroId];
  bool go = false, back = false;
  sheet(520, .78, [&](double y) {
    const double x = 34, bw = 440, y0 = y;
    c.knit(x, y, bw);
    y += 25;
    c.text("Who braves the winter?", x, y, 29, Col(snow), TITLE, 34);
    y += 45;
    int i = 0;
    for (const auto& [id, q] : D.heroes.list) {
      const Rect r{x + i % 5 * 89., y + i / 5 * 103., 82, 96};
      i++;
      const bool on = id == heroId;
      c.box(r, on ? Col(0x7a2c2c, .8) : Col(0x22395c, .8), on ? Col(0x31161c, .9) : Col(0x101d33, .9), 5,
            Col(on || k.over(r) ? gold : line), on ? 2 : 1);
      c.icon("h_" + id, r.x + 7, r.y + 5, 68);
      c.box({r.x + 1, r.y + 73, 80, 22}, Col(0x0b1526, .8));
      Str n = q.name;
      if (starts(n, "Old ")) n = n.substr(4);
      c.center(n, r.x + 41, r.y + 73, 14, Col(on ? snow : mute), BOLD, 22);
      if (k.click("h" + id, r)) {
        heroId = id;
        store.set("hero", heroId);
        audio.play("ui");
        chosen();
      }
    }
    y += 103 * ((i + 4) / 5) + 6;
    double q = y;
    c.text(h.name, x, q, 23, Col(snow), TITLE, 28);
    c.text(h.title, x + c.width(h.name, 23, TITLE) + 9, q + 2, 15.5, Col(gold), BOLD, 28);
    q += 30;
    q += c.para(h.story, x, q, bw, 16, Col(0xcfdcec), PLAIN, 21) + 6;
    for (const Str& t : h.good) {
      c.text("+", x + 3, q, 16, Col(pal::ok), BOLD, 21);
      q += c.para(t, x + 22, q, bw - 22, 15.5, Col(snow), BOLD, 21) + 1;
    }
    for (const Str& t : h.bad) {
      c.text("−", x + 3, q, 16, Col(0xff8a7a), BOLD, 21);
      q += c.para(t, x + 22, q, bw - 22, 15.5, Col(0xe9b9b0), BOLD, 21) + 1;
    }
    q += 7;
    double kx = x + c.text("Carries", x, q, 14.5, Col(mute), PLAIN, 28) + 10;
    for (const auto& [it, n] : h.kit) {
      const Str t = n > 1 ? qty(n, it) : lower(ITEM(it).name);
      const double tw = c.width(t, 14.5) + 30;
      if (kx + tw > x + bw) {
        kx = x;
        q += 28;
      }
      c.icon(ITEM(it).icon, kx, q + 1, 26);
      c.text(t, kx + 29, q, 14.5, Col(snow), PLAIN, 28);
      kx += tw + 11;
    }
    q += 28;
    y = std::max(y + 206, q) + 12;
    c.text("Your name", x, y, 14.5, Col(mute), BOLD, 38);
    if (k.field("name", {x + 96, y, 212, 38}, nameF, 16, h.name)) k.focus.clear();
    y += 50;
    if (nameF != store.str("name", "") && k.focus != "name") store.set("name", nameF);
    if (chooseWhat)
      y += c.para("If you have been in this camp before, you carry on as who you were.", x, y, 330, 14.5, Col(mute), PLAIN, 19) + 11;
    back = k.button("back", {x, y, 98, 42}, "Back");
    go = k.button("go", {x + 105, y, 203, 42}, chooseWhat ? "Join the camp" : "Next", {true});
    y += 42;
    return y - y0;
  });
  if (back || (k.in.esc && k.focus.empty())) {
    game->inv.clear();
    turnTo(Front);
  } else if (go) {
    store.set("name", nameF);
    store.set("hero", heroId);
    store.set("hair", 0);
    if (chooseWhat) join(joinAt);
    else turnTo(Make);
  }
}
void App::drawMake() {
  Canvas& c = canvas;
  Kit& k = kit;
  bool go = false, back = false;
  const int seed = std::max(1, atoi(seedF.c_str()));
  const Str dn = valleyName(seed);
  sheet(520, .78, [&](double y) {
    const double x = 34, bw = 400, y0 = y;
    auto lab = [&](const Str& l) {
      c.text(l, x, y, 14.5, Col(mute), BOLD, 20);
      y += 24;
    };
    c.knit(x, y, bw);
    y += 25;
    c.text("What kind of winter?", x, y, 29, Col(snow), TITLE, 34);
    y += 47;
    lab("Name");
    if (k.field("world", {x, y, bw, 38}, worldF, 24, dn)) k.focus.clear();
    y += 50;
    lab("Valley");
    if (k.field("seed", {x, y, 150, 38}, seedF, 9, "", true)) k.focus.clear();
    if (k.button("roll", {x + 158, y, 171, 38}, "Another valley")) seedF = S(newSeed());
    y += 43;
    y += c.para(dn + ". The same number always gives the same valley.", x, y, bw, 14.5, Col(mute), PLAIN, 19) + 13;
    lab("Difficulty");
    const int d = diffAt(store.str("diff", "normal"));
    int p = k.segments("df", {x, y, bw, 38}, {DNAME[0], DNAME[1], DNAME[2]}, d);
    if (p >= 0) store.set("diff", DIFF[p]);
    y += 43;
    y += c.para(DTEXT[d], x, y, bw, 14.5, Col(mute), PLAIN, 19) + 13;
    lab("Length of a day");
    const int l = (int)clamp(store.num("long", 1), 0, 2);
    p = k.segments("ln", {x, y, bw, 38}, {LNAME[0], LNAME[1], LNAME[2]}, l);
    if (p >= 0) store.set("long", p);
    y += 43;
    y += c.para(LTEXT[l], x, y, bw, 14.5, Col(mute), PLAIN, 19) + 13;
    bool t = store.yes("lessons", true);
    if (k.check("les", x, y, bw, "Teach me as I go: first steps, and what new things are for", t)) store.set("lessons", t);
    y += 40;
    back = k.button("back", {x, y, 98, 44}, "Back");
    go = k.button("go", {x + 105, y, 240, 44}, "Begin the winter", {true, false, 17});
    y += 44;
    return y - y0;
  });
  if (back || (k.in.esc && k.focus.empty())) turnTo(Who);
  else if (go) {
    Winter s;
    s.id = freshId();
    s.name = worldF.empty() ? dn : worldF;
    s.seed = seed;
    s.diff = store.str("diff", "normal");
    s.hero = heroId;
    s.day = SPANS[(int)clamp(store.num("long", 1), 0, 2)];
    s.lessons = store.yes("lessons", true);
    s.at = (double)std::time(nullptr);
    slots.insert(slots.begin(), s);
    slotId = s.id;
    solo(J(), seed);
  }
}
/** open a winter from the shelf */
void App::play(const Str& id) {
  const J sv = store.read("w-" + id + ".json");
  if (!sv.isObj()) {
    message("This winter could not be read. Its file may be damaged.");
    return;
  }
  slotId = id;
  solo(sv, 0);
}
/** show the survivor being considered, in their own clothes, with the tool they bring */
void App::chosen() {
  titleH = 0;
  if (!game || !demo) return;
  PView& p = game->players["x"];
  const Hero& h = D.heroes[heroId];
  p.ch = heroId;
  for (Str& e : p.eq) e.clear();
  game->inv.assign(1, Stack{});
  for (const auto& [i, n] : h.kit)
    if (!ITEM(i).tool.empty()) {
      game->inv[0].i = i;
      game->inv[0].n = 1;
      break;
    }
  game->h = 0;
}
void App::drawTitle() {
  switch (titleAt) {
    case Front: drawFront(); break;
    case Shelf: drawShelf(); break;
    case Who: drawWho(); break;
    case Make: drawMake(); break;
  }
}
