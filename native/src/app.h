/** The program around the game: title, sessions, hands and eyes, dialogs. */
#pragma once
#include "pointer.h"
#include "audio.h"
#include "net.h"
#include "store.h"
#include "ui.h"
/** one winter on the shelf */
struct Winter {
  Str id, name, diff, hero;
  int seed = 1;
  double day = 1440, t = 0, played = 0, at = 0;
  bool lessons = true, pic = false; /** moments kept on the way, newest first */
  struct Auto {
    int n = 0;
    double t = 0, at = 0;
    Str why;
  };
  std::vector<Auto> autos;
};
struct Script;
struct App {
  friend struct Script;
  enum Screen { Front, Shelf, Who, Make };
  Screen titleAt = Front;
  std::vector<Winter> slots;
  Str slotId, worldF, renaming, renameF;
  bool shelfOld = true;
  GLuint shelfTex = 0;
  Winter* slotOf(const Str& id);
  void loadSlots();
  void keepSlots();
  Str freshId() const;
  void dropSlot(const Str& id);
  void copySlot(const Str& id);
  void photograph();
  void hangPictures();
  void sheet(double w, double solid, const std::function<double(double)>& body);
  void turnTo(Screen p);
  void drawFront();
  void drawShelf();
  void drawWho();
  void drawMake();
  void play(const Str& id);
  Str mapFile() const;
  SDL_Window* win = nullptr;
  Store store; /** steps heard so far, for the scripts */
  int footsteps = 0;
  Str lastStep;
  Audio audio;
  Renderer pictures;
  Canvas canvas;
  Kit kit{canvas};
  double now = 0;
  int W = 1280, H = 720;
  bool quit = false;
  // sessions: destroyed in the reverse order they are listed
  std::shared_ptr<World> valley;
  std::unique_ptr<Game> game;
  std::unique_ptr<Host> host;
  std::unique_ptr<Alone> alone;
  std::unique_ptr<Door> door;
  std::unique_ptr<Away> away;
  std::unique_ptr<View> view;
  std::unique_ptr<Ui> ui;
  std::unique_ptr<Scout> scout;
  bool demo = true, choosing = false;
  bool start(SDL_Window* w, const Str& dir, Str& why);
  void event(const SDL_Event& e);
  void frame(double raw);
  void leave();
  double frameLimit() const; /** match the screen's own rhythm */
  void pace();
  void fullScreen(bool on);
  void splash(const Str& what, double k);
  // for tests: what a person could do, and a way to look
  /** filming: every picture lasts exactly this long, without the interface, and goes into a pipe */ struct Film {
    double step = 0;
    bool bare = false;
    std::FILE* out = nullptr;
  } film;
  void key(SDL_Scancode k, bool down, bool shift = false);
  void mouseTo(double x, double y);
  void mouse(int button, bool down);
  bool keyDown(SDL_Scancode k) const { return keys.count(k) > 0; } /** the preset and the switches as they are set now */
  Quality wanted() const;
  double slumpT = -9, tugT = -9;
  Str quality() const { return pictures.q.id; }
  void home(const Str& why = "");
  void solo(const J& save, int seed);
  bool join(const Str& address);
  void openCamp();
  bool hasModal() const { return (bool)modal; }

  private:
  struct Modal {
    double w = 520;
    bool sticky = false;
    std::function<double(double, double, double)> body;
    std::function<void()> ok;
  };
  std::unique_ptr<Modal> modal;
  bool modalNew = false;
  double brokeT = -99;
  double modalScroll = 0, modalH = 0;
  std::set<SDL_Scancode> keys;
  struct {
    double x = 0, y = 0;
    bool l = false, r = false, seen = false;
  } ms;
  Vec2d cur;
  Aim tgt;
  struct Act {
    bool on = false;
    Str a;
    double t = 0, d = 1;
    bool hit = false;
    std::function<void()> fn;
  } act;
  double loadT = 0, lastBlow = -9; /** the slot being loaded */
  int loadH = -1;
  int combo = 0;
  double draw = -1, aim = 0, musicT = 0, shotT = 0, trail = 0, hovT = 0, spin = 0, hostAcc = 0, saveT = 0, fps = 60;
  bool deep = true, focused = true;
  int hovN = 0, hovId = 0, shown = 0;
  struct {
    double t = 0, v = .5, z = .5, vz = 0, p = .35;
  } fish;
  Rng R{(uint32_t)SDL_GetTicks() + 5};
  Vec2d seat;
  Str nameF, addrF, seedF, sure, heroId, problem;
  double sureT = 0, titleY = 0, titleH = 0, rate = 0;
  int chooseWhat = 0;
  Str joinAt;
  bool paused() const { return !demo && host && !door && (bool)modal; }
  J hello() const;
  Str uid();
  int newSeed() { return 1 + ifloor(R() * 999999); }
  void show(double w, bool sticky, std::function<double(double, double, double)> body, std::function<void()> ok = nullptr);
  void shut() { modal.reset(); }
  void ok();
  void drawModal();
  void clearSession();
  void enter();
  void save();
  void keepMap();
  void wire();
  void heard(const J& m);
  void showDemo();
  void chosen();
  void drawTitle();
  void drawKeys(double x, double& y, double w);
  double stats(const J& s, double x, double y, double w);
  void intro();
  void how();
  void settings();
  void credits();
  void repaint();
  void menu();
  void dead(const J& m);
  void won(const J& m);
  void page(int n);
  void sign(int id);
  void message(const Str& s);
  void play(double dt);
  void drums(double dt);
  double spent = 0, satT = 0;
  double hunted = 0, sceneT = 0, benchA = 0, yawWas = 0;
  void once(const char* a, double d, std::function<void()> fn = nullptr);
  void interact(bool alt, bool many);
  void sitDown(const Struct& s);
  void standUp();
  Struct* pointed(double r = 1.5);
  void improve();
  /** what the house would become under the mouse, worked out again only when something changed */ void planning();
  Str growKey;
  double growT = 0;
  void skis();
  void dodge();
  void demolish();
  void press();
  void release();
  J shot(double pow) const;
  void tending(const char* what);
  int mark = 0, markWas = 0, boxWas = 0;
  bool noCursor = false;
  Pointer pointer;
  /** the right mouse pointer for what lies under it */ void point(double scale);
  double bareT = -99; /** autosaves */
  double autoT = 0, autoTry = 0;
  int autoDay = -1;
  std::pair<Str, int> back{"", 0};
  void autosave(const Str& why);
  void autosaves(double dt);
  void rewind(const Str& id, int i);
  void earlier(const Str& id);
  Str moment(const Winter::Auto& a) const;
  void fire();
  void swing();
  double drawT() const;
  int storey() const;
  void place();
  void hook();
  void stopFish();
  void fishing(double dt);
  void send(const J& j) {
    if (game) game->send(j);
  }
  static bool tame(const Str& k) {
    return k == "sled" || k == "dogsled" || k == "cat" || k == "elkhound" || k == "forestcat" || k == "sami" || k == "nisse" || k == "dog";
  }
};
