/** Teaches while you play: the first steps one at a time, then a card the first time something new turns up.
 *  Every lesson asks for something and sees when it is done. */
#pragma once
#include "game.h"
#include "kit.h"
#include "view.h"
struct Ui;
struct Guide {
  Ui& u;
  Game& g;
  Kit& k;
  Canvas& c;
  bool on = true;
  std::set<Str> seen;
  int step = 0;
  explicit Guide(Ui& u);
  void frame(double dt); /** the lesson in progress instead of the task; returns its height, 0 when there is none */
  double lesson(double y);
  void hear(const J& m);
  void did(const char* what) { deeds.insert(what); }
  J json() const;
  void load(const J& j);
  bool teaching() const { return on && step < steps(); }

  private:
  struct Card {
    Str id, icon, title, text;
    std::vector<std::pair<Str, Str>> keys;
    std::function<bool()> done;
    double t = 0, life = 13, ok = -1;
  };
  std::vector<Card> cards;
  std::set<Str> deeds, had;
  std::map<Str, int> last;
  double tick = 0, walked = 0, px = 0, pz = 0, yaw0 = 0, zoom0 = 0, okT = 0, calm = 0;
  bool first = true;
  static int steps();
  void offer(Card q, bool now = false);
  void things();
  void moments();
  void item(const Str& i);
  void point(double x, double y, double z);
  int slotOf(const Str& i) const;
};
