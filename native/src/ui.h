/** Everything flat on the screen while you play: gauges, bags, windows, map, compass. */
#pragma once
#include "game.h"
#include "kit.h"
#include "view.h"
#include "guide.h"
Str qty(int n, const Str& i);
Str pictureOf(const Str& mod);
bool within(const Str& q, const Str& t);
Str listed(const Cost& c);
Str joined(const std::vector<Str>& l, size_t most);
const std::unordered_map<Str, Str>& benches();
Str plainText(const Str& s);
struct Pin {
  double x, z;
  int k;
};
struct Ui {
  Kit& k;
  Canvas& c;
  Game& g;
  View* view = nullptr;
  Guide guide{*this};
  std::function<void()> onMenu;
  std::function<void(const Str&)> onPage, onSign;
  std::function<void()> onKeep; /** the hammer comes down */
  std::function<void()> onBlow; /** the forge or the offering stone being used */
  void hush() { intro.on = false; }
  int forgeId = 0, riteId = 0, fireId = 0; /** what the hands do over a fire: fuel, put, turn, stir, take, light */
  std::function<void(const char*)> onTend;
  void tend(int i, bool take); /** the sauna one sits in, and what the hands do there: whisk, ladle, fuel */
  int saunaId = 0;
  std::function<void(const char*, double)> onBath;
  void swat();
  void ladle();
  bool bathing() const;
  void nextShot(int dir);
  Str wakeAt = "night";
  void enterBath(int id) {
    saunaId = id;
    whiskT0 = k.now + .8;
    whiskWait = k.now + .5;
    whiskGap = 1.6;
    whiskRun = 0;
    whiskSay.clear();
    for (bool& b : bathPop) b = false;
    g.bath = {};
    show("sauna");
  } /** the cross that closes round the cursor: 0 wide open, 1 shut */
  struct Cross {
    bool on = false, lock = false, hint = false;
    double k = 0, x = 0, y = 0, gone = 9, was = 0, spin = 0, lk = 0;
  } cross;
  double bossY = 0;
  Str nextBoss() const;
  /** which window is open, and whose box it shows */ Str open, cont, contName, building;
  bool modify = false, typing = false;
  int rot8 = 0;
  double rot = 0;
  int storey = 0, paint = 0, trim = 0;
  std::vector<Pin> pins;
  std::vector<uint8_t> seen;
  Str placeWhy, placeNote;
  int imId = 0; /** what one has set out to make, r:recipe or b:building, kept in sight */
  Str want;     /** a click or the Escape key that only puts a note away */
  bool putAway() {
    if (!popPin) return false;
    pop.clear();
    popPin = false;
    return true;
  } /** when the last autosave was written */
  double saved = -99;
  Ui(Kit& k, Game& g);
  ~Ui() {
    if (mapTex) {
      c.unhang(mapTex);
      gl.DeleteTextures(1, &mapTex);
    }
  }
  void hear(const J& m);
  /** a thing hangs from the mouse */
  bool dragging() const { return hand.held && hand.on; }
  void frame(double dt, const Aim& t, const Struct* hov, int fps);
  void toast(const Str& x, const char* kind = "");
  void toggle(const Str& o) {
    if (open == o) close();
    else {
      cont.clear();
      show(o);
    }
  }
  void show(const Str& o);
  void close();
  void setModify(bool on);
  void stopBuild() {
    building.clear();
    storey = 0;
  }
  void nextPaint(int d);
  bool afford(const Str& b);
  bool affords(const Cost& c) { return can(cut(c, std::min(.6, g.fx(Fx::cost)))); }
  /** the house one is about to make larger: what is chosen, and what it would come to where the mouse is */
  GrowSpec gspec;
  Growth gnow;
  bool gfar = false;
  void growHouse() {
    gnow = {};
    show("grow");
  }
  void improve(int id) {
    imId = id;
    show("im");
  }
  void chat() {
    typing = true;
    k.focus = "chat";
  }
  bool wide() const; /** N: the book, at the page of whatever lies under the mouse */
  void read();
  void read(const Str& page);
  void fishBar(const Str& state, double at, double zone, double width, double progress);
  void nextTab(int d);

  private:
  void sauna();
  void sleeper();
  void shafts(double top);
  std::vector<Str> shotKinds() const;
  double whiskR() const;
  double whiskT0 = 0, whiskWait = 0, whiskGap = 1.5, whiskSayT = -9, whiskQ = 0, ladleT = 0, shotT = -9;
  int whiskRun = 0;
  Str whiskSay;
  bool bathPop[8] = {};
  struct Toast {
    Str x, kind;
    double t, life;
  };
  struct Got {
    Str i;
    int n;
    double t;
    int was = 0;
    double popT = -9;
  };
  struct Bubble {
    Str x;
    double t;
  };
  struct Hand {
    Str c;
    int i = -1, b = 0;
    double x = 0, y = 0;
    bool on = false, held = false;
  };
  std::vector<Toast> toasts;
  std::vector<Got> gots;
  std::map<Str, Bubble> bubbles;
  Hand hand, overSlot;
  std::pair<Str, int> sel{"", -1}, gsel{"", -1};
  Str cat = "House", jtab = "goals", ptab = "craft", craft = "All", tradeLine, said, sure, wslot = "body";
  bool imAll = true;
  double sureT = 0, expT = 0, low[5] = {};
  bool webHot = false;
  double vitPop[5] = {-9, -9, -9, -9, -9};
  double webX = 0, webY = 0, webZ = 1, webMX = 0, webMY = 0, webFar = 0;
  bool webDrag = false;
  Str webLast;
  std::map<Str, double> webGlow;
  J talking;
  Str tradeWho;
  int tradeSet = 0;
  int pinK = 0;
  GLuint mapTex = 0;
  std::vector<uint8_t> base;
  bool mapOld = true;
  Rng R{3};
  Str seek, seekB, ledg, pop, popWas;
  std::vector<Str> trail;
  struct Ask {
    Str id;
    double t = 0;
    bool shown = false;
  } ask;
  double rideT = 0, popT = 0, popX = 0, popY = 0;
  bool popPin = false;
  struct Intro {
    Str name, title, k, rune;
    double t = 0;
    bool won = false, on = false;
  } intro, next;
  int nextId = 0, faced = 0;
  Str sagaSel, sagaTab = "great", pickMod;
  int forgeBeat = 0;
  std::map<Str, double> flows;
  double vit[5] = {-1, -1, -1, -1, -1}, vitLag[5] = {}, hotX = -1;
  std::map<Str, int> countWas;
  std::map<Str, double> countT;
  void glyph(const Str& k, double x, double y, double h, Col c, double w, double part = 1);
  struct Fresh {
    Str k;
    double t = 0;
  };
  std::vector<Fresh> freshPages;
  Str bkTab = "beasts", bkPage = "i:stoneaxe", bkBeast, bkCat = "All", bkSeek, bkAct, bkPart;
  std::vector<Str> bkTrail;
  double bkTurn = .6, bkTilt = .22, bkV = 0;
  bool bkDrag = false;
  double bkMX = 0, bkMY = 0;
  std::vector<Str> bkList;
  Str bkListFor = "?";
  void book();
  void pageCard(double dt);
  void turnPage(const Str& page);
  void beastList(double x, double y, double w, double h);
  void beastPage(double x, double y, double w, double h);
  void thingList(double x, double y, double w, double h);
  void thingPage(double x, double y, double w, double h);
  void plate(const Str& key, const Str& icon, Rect r, double ink);
  bool ware(const Str& id, const Str& key, double x, double y, double s, int n, int have);
  void saga();
  void bossPage(const BossDef& b, const Struct* stone, double x, double y, double w, double h);
  void runePage(double x, double y, double w, double h);
  void forge();
  void fire();
  int placeFor(const Struct& s, const Recipe& r) const;
  std::map<size_t, int> fireWas;
  void crosshair(double dt);
  void heardBoss(const J& m);
  void bosses(double dt);
  double sz() const {
    return c.W < 1190 ? 44 : 54;
  } /** what was asked for while drawing goes out when the picture is done: alone, the answer comes at once and would change things under the brush */
  std::vector<J> asked;
  void send(const J& j) { asked.push_back(j); }
  const Inv& arr(const Str& c) const;
  Stack at(const Str& c, int i) const;
  void slot(const Stack& s, const Str& cn, int i, Rect r, int num = 0, bool on = false, const char* empty = nullptr);
  void slotUsed(const Str& cn, int i, int button);
  void drops();
  std::vector<Span> cost(const Cost& c);
  bool can(const Cost& c);
  Cost price(const Str& b) const;
  double info(double x, double y, double w);
  bool really(const Str& id, Rect r, const Str& label, const Str& again);
  void explore();
  GLuint mapPicture();
  Vec2d homeAt() const;
  void hud(double dt);
  void sky();
  void vitals();
  void water();
  void hotbar();
  void menu();
  void chips();
  void compass();
  void goal(double y);
  void tips(const Aim& t, const Struct* hov);
  void names(double dt);
  void toasting(double dt);
  void placeBar();
  void jobBar(double dt);
  void pack();
  friend struct Script;
  double recipes(double x, double y, double w);
  std::vector<std::pair<Str, Str>> sources(const Str& i) const;
  bool asks(const Str& id, bool over);
  void origin();
  void tellOf(const Str& i, bool pin);
  /** what a thing is used for */
  struct Use {
    Str icon, name;
    const Cost* price;
  };
  std::map<Str, std::vector<Use>> usedIn;
  const std::vector<Use>& usesOf(const Str& i);
  std::vector<Str> facts(const Stack& s) const;
  Str cardOf;
  Aim aimed;
  double cardT = 0;
  void slotCard();
  /** the box being given a name, and what has been written so far */
  int naming = 0;
  Str nameF;
  double ledger(const Str& key, double x, double y, double w);
  double wanted(double y);
  double findings(const Str& q, double x, double y, double w);
  bool seeker(const Str& id, Rect r, Str& v, const Str& hint);
  bool matches(const Recipe& r, const Str& q) const;
  bool matches(const BuildDef& d, const Str& q) const;
  double bagTab(double x, double y, double w);
  double gearTab(double x, double y, double w);
  void build();
  void growing();
  void change();
  double sledPage(const MView& m, double x, double y, double w);
  double attire(double x, double y, double w);
  void trade();
  void journal();
  void skills();
  void board();
  void talk();
  double errands(double x, double y, double w, bool act);
  Str errandText(const Game::TaskV& t);
  void wear();
  void map();
  double swatches(int part, int now, double x, double y, double w);
};
