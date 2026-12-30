/** The great beasts: rituals that call them, how each one fights, and what they leave.
 *  Every blow is announced on the ground before it lands; content is in data/game.json under "bosses". */
#pragma once
#include "state.h"
struct Sim;
struct Player;
struct Mob;
struct World;
/** empty when this beast would answer here and now, otherwise what is wrong. The same for host and guest */
Str riteWhy(const BossDef& b, const World& w, const WorldState& st, double t, double x, double z);
struct Court {
  struct Blow {
    double at = 0, x = 0, z = 0, r = 1, dmg = 0;
    Str kind, zone;
    int by = 0;
  };
  struct Bolt {
    int id = 0;
    double x = 0, z = 0, vx = 0, vz = 0, life = 0, dmg = 0;
    Str i, zone;
    int by = 0;
  };
  struct Zone {
    int id = 0;
    double x = 0, z = 0, r = 1, until = 0, dmg = 0;
    Str k;
    int by = 0;
  };
  struct Wave {
    double x = 0, z = 0, r = 0, v = 8, end = 10, dmg = 0;
    int by = 0;
    std::set<Str> hit;
  };
  struct Fight {
    int mob = 0;
    const BossDef* d = nullptr;
    double hx = 0, hz = 0;
    int phase = 0;
    Str st = "come";
    double t = 0, rest = 0, gone = 0, poise = 0, a = 0, tx = 0, tz = 0, far = 0, tick = 0, spin = 0;
    int mv = -1, last = -1, n = 0, shots = 0, air = 0, hits = 0;
    bool bit = false, high = false, woke = false;
    std::map<int, double> cd;
    std::vector<Vec2d> trail;
    std::vector<int> crew;
    double hp = 0;
  };
  struct Rite {
    const BossDef* d = nullptr;
    double x = 0, z = 0, at = 0;
    Str by;
    int sid = 0;
  };
  Sim& s;
  std::vector<std::unique_ptr<Fight>> fights;
  Rite rite;
  double nextSide = 1.9;
  Str wish;
  explicit Court(Sim& s) : s(s) {}
  void step(double dt);
  void second(const std::vector<Player*>& on); /** one thought for a boss or one of its helpers */
  void mind(Mob& m, double dt);                /** what a hit is really worth, and what it does to its balance */
  double soften(Mob& m, double n, double knock);
  void killed(Mob& m, Player* p);
  void call(Player& p, const J& c);
  void tell(const Str& to = "");
  J json() const;
  void load(const J& j);
  bool busy() const; /** how far a point is from any part of a body, and where that part is */
  double gap(const Mob& m, double x, double z, double& hx, double& hz) const;
  bool hidden(const Mob& m) const;
  Mob* summon(const Str& boss, double x, double z);
  int kills(const Str& k) const;

  private:
  std::vector<Blow> blows;
  std::vector<Bolt> bolts;
  std::vector<Zone> zones;
  std::vector<Wave> waves;
  int nid = 1;
  bool forced = false;
  double told = 0;
  Fight* of(int mob) const;
  Player* prey(Fight& f, Mob& m);
  int pick(Fight& f, Mob& m, double l);
  void begin(Fight& f, Mob& m, int mv, Player& p);
  void act(Fight& f, Mob& m, Player* p, double dt);
  void rest(Fight& f, Mob& m, double k = 1);
  void calm(Fight& f, Mob& m);
  void end(Fight& f, bool won);
  void pose(Mob& m, const Str& an, double t);
  void sign(const char* shape, double x, double z, double a, double r, double len, double t, const Str& kind);
  void blow(double wait, double x, double z, double r, double dmg, int by, const Str& kind, const Str& zone = "");
  void bolt(double x, double z, double a, const BossMove& v, int by);
  void zone(double x, double z, double r, const Str& k, double dmg, int by);
  void strike(Mob& m, double x, double z, double r, double dmg, const Str& kind);
  void shove(Player& p, double x, double z, double v);
  void wreck(Mob& m, double x, double z, double r, double n);
  bool barge(Fight& f, Mob& m, double a, double l);
  void minion(Mob& m, double dt);
  void arm(Mob& m, double dt);
  void shade(Mob& m, double dt);
  Mob* helper(Fight& f, const Str& k, double x, double z);
  bool clear(double x, double z, double r) const;
  int alive(const Fight& f) const;
};
