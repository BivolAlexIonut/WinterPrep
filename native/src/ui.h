/** Everything flat on the screen while you play: gauges, bags, windows, map, compass. */
#pragma once
#include "game.h"
#include "kit.h"
#include "view.h"
Str qty(int n, const Str& i);
struct Pin { double x, z; int k; };
struct Ui {
  Kit& k; Canvas& c; Game& g; View* view = nullptr; std::function<void()> onMenu; std::function<void(const Str&)> onPage, onSign; std::function<void()> onKeep;
  /** which window is open, and whose box it shows */ Str open, cont, contName, building; bool modify = false, typing = false; int rot8 = 0; double rot = 0; int storey = 0, paint = 0, trim = 0; std::vector<Pin> pins; std::vector<uint8_t> seen; Str placeWhy; int imId = 0;
  Ui(Kit& k, Game& g); ~Ui() { if (mapTex) gl.DeleteTextures(1, &mapTex); } void hear(const J& m); void frame(double dt, const Aim& t, const Struct* hov, int fps); void toast(const Str& x, const char* kind = ""); void toggle(const Str& o) { if (open == o) close(); else { cont.clear(); show(o); } } void show(const Str& o); void close(); void setModify(bool on); void stopBuild() { building.clear(); storey = 0; } void nextPaint(int d); bool afford(const Str& b); void improve(int id) { imId = id; show("im"); } void chat() { typing = true; k.focus = "chat"; } bool wide() const; void fishBar(const Str& state, double at, double zone, double width, double progress); void nextTab(int d);
private:
  struct Toast { Str x, kind; double t, life; }; struct Got { Str i; int n; double t; }; struct Bubble { Str x; double t; }; struct Hand { Str c; int i = -1, b = 0; double x = 0, y = 0; bool on = false, held = false; }; std::vector<Toast> toasts; std::vector<Got> gots; std::map<Str, Bubble> bubbles; Hand hand, overSlot; std::pair<Str, int> sel{"", -1}, gsel{"", -1}; Str cat = "House", jtab = "goals", ptab = "craft", craft = "All", tradeLine, said, sure, wslot = "body"; bool imAll = true; double sureT = 0, expT = 0, low[5] = {}; int pinK = 0; GLuint mapTex = 0; std::vector<uint8_t> base; bool mapOld = true; Rng R{3};
  double sz() const { return c.W < 1190 ? 44 : 54; } void send(const J& j) { g.send(j); } const Inv& arr(const Str& c) const; Stack at(const Str& c, int i) const; void slot(const Stack& s, const Str& cn, int i, Rect r, int num = 0, bool on = false, const char* empty = nullptr); void slotUsed(const Str& cn, int i, int button); void drops(); std::vector<Span> cost(const Cost& c); bool can(const Cost& c); Cost price(const Str& b) const; double info(double x, double y, double w); bool really(const Str& id, Rect r, const Str& label, const Str& again); void explore(); GLuint mapPicture(); Vec2d homeAt() const;
  void hud(double dt); void sky(); void vitals(); void hotbar(); void menu(); void chips(); void compass(); void goal(double y); void tips(const Aim& t, const Struct* hov); void names(double dt); void toasting(double dt); void placeBar(); void jobBar(double dt); void pack(); double recipes(double x, double y, double w); double gearTab(double x, double y, double w); void build(); void change(); void trade(); void journal(); void skills(); void wear(); void map(); double swatches(int part, int now, double x, double y, double w);
};
