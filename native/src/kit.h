/** The parts windows are made of: buttons, fields, sliders, scrolling, cards. Drawn and answered in the same call. */
#pragma once
#include "draw2d.h"
struct Input { double mx = 0, my = 0, wheel = 0; bool down[3] = {}, hit[3] = {}, up[3] = {}; Str typed; bool back = false, del = false, left = false, right = false, home = false, end = false, enter = false, esc = false, shift = false, paste = false; void next() { wheel = 0; typed.clear(); for (int i = 0; i < 3; i++) hit[i] = up[i] = false; back = del = left = right = home = end = enter = esc = paste = false; } };
struct Span { Str t; Col c; };
struct Kit {
  Canvas& c; Input in; double now = 0, dt = 0; std::function<void(const char*)> sound = [](const char*) {}; Str focus; bool ringing = false; std::function<Str()> clipboard = [] { return Str(); };
  explicit Kit(Canvas& c) : c(c) {}
  /** where each button was drawn last, for scripts */ std::map<Str, Rect> labels;
  /** windows below the top one do not answer */
  int layer = 0, top = 0; void start(double now, double dt); void finish(); void solid(Rect r) { if (!c.dry) solids.push_back(r); } bool overUi() const { for (const Rect& r : solidsWas) if (r.has(in.mx, in.my)) return true; return !active.empty() && active != "world"; }
  bool live() const { return !c.dry && layer == top; } bool over(Rect r) const { return live() && r.has(in.mx, in.my) && c.clipped().has(in.mx, in.my); } bool click(const Str& id, Rect r, int button = 0); bool pressed(const Str& id) const { return active == id; }
  struct Look { bool hot = false, off = false; double size = 16; Font f = BOLD; bool left = false; }; bool button(const Str& id, Rect r, const Str& label, Look l); bool button(const Str& id, Rect r, const Str& label) { return button(id, r, label, Look{}); } bool tab(const Str& id, double& x, double y, const Str& label, bool on, double size = 16, double pad = 13); bool field(const Str& id, Rect r, Str& v, int most, const Str& hint, bool digits = false); bool slider(const Str& id, Rect r, double& v); bool check(const Str& id, double x, double y, double w, const Str& label, bool& v); int segments(const Str& id, Rect r, const std::vector<Str>& l, int on); double key(const Str& k, double x, double y, double h = 19);
  double keyW(const Str& k) { return std::max(21., c.width(k, 13, HEAVY) + 10); }
  /** runs of coloured words that wrap; returns the height */
  double flow(const std::vector<Span>& l, double x, double y, double w, double size, double gap = 7, Font f = BOLD);
  /** a card with a picture, a name, a line of explanation and a price */
  struct Card { Str id, icon, title, desc; std::vector<Span> price; bool dim = false, done = false, off = false; Str tip; }; double cardH(const Card& k, double w, double pic); int card(const Card& k, Rect r, double pic); /** a grid of cards; returns its height, and which one was used (button+1 in `how`) */ double cards(const std::vector<Card>& l, double x, double y, double w, double least, double pic, int& used, int& how);
  void meter(Rect r, double v, Col a, Col b, Col back = Col(0x0a1322)); void tip(const Str& text) { hint = text; }
  enum Place { Middle, Bottom, LeftSide }; /** returns true when its close button is pressed. `head` draws in the title row, `body` returns the height it used */
  bool window(const Str& id, double w, double most, Place where, const Str& title, const std::function<void(double x, double y, double w)>& head, const std::function<double(double x, double y, double w)>& body, double least = 0); void forget(const Str& id) { heights.erase(id); scrolls.erase(id); }
  /** a part that scrolls on its own */
  void scroll(const Str& id, Rect r, const std::function<double(double x, double y, double w)>& body); double& offset(const Str& id) { return scrolls[id]; }
private: Str active, hint, hintWas; double hintT = 0; int activeButton = 0, caret = 0; std::vector<Rect> solids, solidsWas; std::unordered_map<Str, double> heights, scrolls; std::pair<Str, double> grab; void bar(const Str& id, Rect r, double content); struct Wheel { Str id; int depth; }; Str wheelFor, wheelNext; friend struct Ui;
};
