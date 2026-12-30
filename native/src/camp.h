/** What there is to do once the house stands: the lost crew of the Havørna, errands, things that happen out there, and three old beasts. */
#pragma once
#include "state.h"
struct Sim;
struct Player;
struct Mob;
struct Saga {
  struct Task {
    int id = 0, def = 0, have = 0;
    Str from;
    double until = 0;
  };
  struct Event {
    int id = 0;
    Str k;
    double x = 0, z = 0, mx = 0, mz = 0, until = 0;
    int sid = 0, mob = 0;
    bool seen = false;
  };
  struct Legend {
    int stage = 0;
    double x = 0, z = 0;
    int sid = 0, mob = 0;
  };
  /** 0 lost out there, 1 walking with someone, 2 at home */
  struct Mate {
    int state = 0, mob = 0;
    Str lead;
    double hx = 0, hz = 0;
    bool known = false, fed = false;
    int told = 0;
    struct Spot {
      double x = 0, z = 0, r = 0;
      Str an;
      int sid = 0;
    } spot;
    std::vector<Vec2d> path;
    double wait = 0, stuck = 0;
    int door = 0;
    double doorT = 0;
  };
  Sim& s;
  std::vector<Task> tasks;
  std::vector<Event> events;
  Legend legends[3];
  std::vector<Mate> mates;
  double nextEvent = 2.15;
  int nid = 1;
  bool boon[3] = {}, doctor = false, dirty = false; /** the next thing to happen, for tests */
  Str wish;
  explicit Saga(Sim& s) : s(s) {}
  void settle();
  void second(const std::vector<Player*>& on);
  void newDay();
  void step(double dt);
  void tell(const Str& to = "");
  void killed(Mob& m, Player* p);
  void made(const Str& i, int n);
  void traps();
  /** answers when someone uses one of these; false when it is not ours */
  bool use(Player& p, Struct& st);
  void talk(Player& p, Mob& m);
  void answer(Player& p, const J& c);
  void errand(Player& p, const J& c);
  J json() const;
  void load(const J& j);
  int homed() const;
  bool open() const;
  int beds(double x, double z) const; /** whoever of the crew lies in this bed gets up */
  void makeRoom(int bed);

  private:
  void post(bool quiet = false);
  void done(size_t i, Player& p);
  bool handy(const Player& p) const;
  void happen(const std::vector<Player*>& on);
  bool spotFor(const Str& k, const std::vector<Player*>& on, double& x, double& z);
  void end(size_t i);
  void trackAt(int k, double x, double z, double near0, double far0);
  void crew(int k, double dt);
  void move(Mate& a, Mob& m, double sp, double dt);
  bool walkTo(Mate& a, Mob& m, double x, double z);
  void plan(int k, Mate& a, Mob& m);
  bool settleIn(int k, Mate& a, Mob& m, Player& p);
  std::vector<Struct*> boxes(double x, double z) const;
  bool wedged(const Mob& m) const;
  void rise(Mate& a, Mob& m);
};
