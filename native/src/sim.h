/** The authoritative game: no drawing, no windows. Runs inside the solo game, a hosted camp, or on its own in tests. */
#pragma once
#include "calendar.h"
#include "boss.h"
#include "camp.h"
#include "state.h"
constexpr int INV = 24, HOT = 8;
enum { F_RUN = 1, F_SKI = 2, F_DODGE = 4, F_AIM = 8, F_SNEAK = 16 };
struct Job { Str r; double t = 0; int n = 0; double sp = 1, fine = 1; };
struct Fishing { int id = 0; double at = 0, t = 0, x = 0, z = 0; };
struct Bed { double x = 0, z = 0, y = 0; };
struct Player {
  Str id, name; int color = 0, hair = 0; double x = 0, z = 0, y = 0, vx = 0, vz = 0, seen = -9, balm = 0, r = 0; Str a = "idle"; int h = 0, f = 0; bool on = true;
  double hp = 100, warm = 88, food = 78, water = 72, rest = 96, stam = 100, wet = 0, kos = 0, heat = 0; Inv inv; Stack eq[SLOTS]; Str ch; double xp = 0; Perks perks; Dye own[WORN]; double foe = 0; int windDay = -1; double drop = 0; bool hasBed = false; Bed bed; int sleep = 0, lie = 0; double down = 0; bool dead = false;
  /** seconds spent in open water, and whether one floats in it now */ double dip = 0, grease = 0, plunge = 0; bool swim = false; double show = -5; double felt = 0, air = 0, shel = 0, crack = 0; Vec2d safe; double cd = 0; bool hasJob = false; Job job; bool fishing = false; Fishing fish; double hurt = 0, slept = 0; std::map<Str, double> warned, stats;
  bool sitting() const { return starts(a, "sit"); } J json() const; static Player from(const J& j);
};
struct Mob {
  int id = 0; Str k; const MobDef* d = nullptr; double x = 0, z = 0, r = 0, hp = 1; Str st = "idle"; double tm = 0, tx = 0, tz = 0; Str tgt; double cd = 0; Str an = "idle"; int pack = 0; double hx = 0, hz = 0; bool keep = false, hasInv = false; Inv inv; Str own; double n = 0; bool hit = false;
  /** steering: speed, turning speed, feeler timer, preferred side, bend, time spent stuck */
  double v = 0, w = 0, probe = 0, side = 0, bend = 0, stuck = 0, hits = 0; bool move = false, rest = false, slotted = false; double slot = 0, nt = 0;
  /** last change of clip, alertness, what it eats, how full it is, home range, height in the air, seconds of bleeding */
  double since = 0, aw = 0; int food = 0; double full = 0; int range = 0; double alt = 0, bleed = 0, bleedD = 2.2, sear = 0, searD = 0, chill = 0; bool bit = false;
  bool is(std::initializer_list<const char*> l) const { for (const char* q : l) if (st == q) return true; return false; } J json() const; static Mob from(const J& j);
};
struct Diff { const char* id; double cold, dmg, drain; bool perma; double wild, wolfFrom, wolfKeen; }; const Diff& diffOf(const Str& id);
struct Sim; using Players = std::vector<Player*>;

/** Everything that breathes out there: where animals live, what they smell, and how they move. */
struct Saga; struct Court;
struct Range { int id = 0; Str k; double x = 0, z = 0, r = 0; int n = 0, max = 0; double from = 0; Str hours; std::vector<int> live; double wait = 0; };
struct Pack { int id = 0; Str k, st = "harass"; double t = 0, nerve = .75; Str tgt; double tx = 0, tz = 0, crumb = 0, lost = 0, atk = 0; int food = 0, ate = 0, n0 = 1; double hx = 0, hz = 0; bool told = false; int range = 0; };
struct Wild {
  Sim& s; std::vector<Range> ranges; std::map<int, Pack> packs; explicit Wild(Sim& s) : s(s) {}
  void settle(); void second(const Players& on); void newDay(); void died(Mob& m); void lost(Mob& m); void shaken(Mob& m, double k); double scent(const Player& p); double smells(const Mob& m, double x, double z, double k) const; bool feared(double x, double z) const;
  void drive(Mob& m, double tx, double tz, double sp, double dt, bool arrive = true); void step(Mob& m, double dt); void tick(double dt); Pack& pack(int id, const Str& k);
private:
  struct Crumb { double x, z, t; }; struct Food { double x, z; int id; }; std::map<Str, std::vector<Crumb>> trails; double quiet = 0, lull = 0, foodT = 0; std::vector<Food> foods;
  bool about(const Range& r) const; bool wake(Range& r, const Players& on, const Player* past = nullptr); void hunt(Player& p, const Players& on); void trail(); void larder(); const Food* sniffFood(const Mob& m) const; bool bite(int id); double notice(Mob& m, const Player& p, double dt); bool free(double x, double z, double r, int feet = 0) const;
  friend struct Saga; friend struct Court; void clip(Mob& m, const char* an); void gait(Mob& m); void hold(Mob& m, double dt, const char* an = "idle"); void hold(Mob& m, double dt, const char* an, double fx, double fz); void settleDown(Mob& m, double dt, const char* an, bool face, double fx, double fz); void away(Mob& m, double x, double z, double sp, double dt); void wander(Mob& m, double dt, double r); static bool calm(const Mob& m) { return m.is({"idle", "eat", "walk", "roam", "alert", "raid", "gorge"}); }
  void flush(Mob& m, const Player& p); void prey(Mob& m, double dt, Player& p); bool raid(Mob& m, double dt); void guard(Mob& m, double dt, Player& near); bool strike(Mob& m, double dt, Player* p); std::vector<Mob*> crew(int id) const; void quit(Pack& p, bool run = false); void think(Pack& p, double dt); void member(Mob& m, double dt); void troll(Mob& m, double dt); void dog(Mob& m, double dt);
};

struct Sim {
  int seed; const Diff* D; std::shared_ptr<World> world; WorldState st; Rng R; double t = START_T; std::map<Str, std::unique_ptr<Player>> players; std::vector<Str> order; std::map<int, std::unique_ptr<Mob>> mobs; int next = 1; Sky force = Sky::None; Weather w;
  std::vector<Str> goals, runes; std::vector<int> lore; std::map<Str, double> stats, flags; bool won = false, over = false; Wild wild; Saga camp{*this}; Court court{*this}; /** seconds in a day, and how much slower needs and fires run in a longer one */ double day = DAY; double slowly() const { return std::pow(600 / day, .58); } int tick = 0; /** the day last begun */ int today = -1; double clock = 0; int speed = 1;
  Sim(int seed, const Str& diff, std::shared_ptr<World> world = nullptr); Sim(const J& save, std::shared_ptr<World> world = nullptr);
  int vardes() const; std::vector<J> drain(); void emit(J m) { out.push_back(std::move(m)); } void send(J m, const Str& to = ""); void toast(const Str& x, const Str& to = "", const char* k = ""); void fx(const char* k, double x, double z, J extra = {}); void upd(Struct& s);
  Mob& spawn(const Str& k, double x, double z); Struct* addStruct(const Str& t, double x, double z, double r, Struct s = {}, bool quiet = false, const Bed* at = nullptr, int l = 0); void dropItem(const Str& i, int n, double x, double z, double d = -1, const Str& by = "", const std::vector<Str>& u = {}, const double* y = nullptr, Dye c = {});
  Player& join(const Str& id, const Str& name, int color = 0, int hair = 0, const Str& ch = ""); void leave(const Str& id); Players online() const; Player* player(const Str& id) const { auto i = players.find(id); return i == players.end() ? nullptr : i->second.get(); } Mob* mob(int id) const { auto i = mobs.find(id); return i == mobs.end() ? nullptr : i->second.get(); }
  struct Report { double x, z, y, r; Str a; int h, f; }; void state(const Str& id, const Report& s); void cmd(const Str& id, const J& c); void step(double dt); J snapshot(); J save() const;
  const Powers& powers(const Player& p) const; double fxOf(const Player& p, Fx k) const { return powers(p)[k]; } bool can(const Player& p, Flag f) const { return powers(p)[f]; } double top(const Player& p) const { return 100 + fxOf(p, Fx::hp); } bool kin(const Player& p) const { return can(p, Flag::kin) && !(p.foe > clock); } void relearn(const Player& p) { pw.erase(p.id); }
  void xp(Player& p, double n); bool rune(const char* id) const; double cap(const Player& p) const; double worn(const Player& p, double Gear::*k) const; double maxStam(const Player& p) const; void give(Player& p, const Str& i, int n, double d = -1, bool force = false); void bump(const Str& k, double n = 1) { stats[k] += n; } double stat(const char* k) const { auto i = stats.find(k); return i == stats.end() ? 0 : i->second; }
  friend struct Saga; friend struct Court; /** bring a tree down */ void fell(int node, double a, const Str& by = ""); bool owns(const Player& p, const Cost& c) { return has(p, c); } void spend(Player& p, const Cost& c) { pay(p, c); } void takeAway(int id) { removeStruct(id); } void refresh(const Player& p) { dirty.insert(p.id); }
  void hurt(Player& p, double n, const Str& why, bool quiet = false, const Mob* m = nullptr); void hurtMob(Mob& m, double n, Player* p = nullptr, double a = 0, double knock = 0); bool batter(int sid, double n, Mob& m); void wake(Player& p); Player* target(const Mob& m, double r) const; double noise(const Player& p) const; void smash(Mob& m); double heatAt(double x, double z, double y); Struct* seatOf(const Player& p) const;
private:
  struct Falling { int id; double a, at, x, z; Str by; }; struct Arrow { double x, z, vx, vz, life, dmg, y; Str by, i; double burn, troll, bleed; Gear g; }; struct Store { Inv* inv; Struct* s; Mob* m; };
  std::vector<J> out; std::vector<Falling> falling; std::vector<Arrow> arrows; std::set<Str> dirty; double slow = 0, xpAcc = 0; int stormTold = -1; mutable std::map<Str, Powers> pw;
  J looks(const Player& p) const; void populate(); Inv loot(const Str& table, int slots); void removeStruct(int id); int more(const Player& p, Fx k) { return R() < fxOf(p, k) ? 1 : 0; } void tell(Player& p); double charm(const Player& p, double ItemDef::*k) const; void wear(Player& p, double n = 1); std::vector<Store> stores(const Player& p); bool has(const Player& p, const Cost& c); void pay(Player& p, const Cost& c); Struct* bench(const Player& p, const Str& at, const Str& up = "") const; bool station(const Player& p, const Str& at, const Str& up = "") const; static bool near(const Player& p, double x, double z, double r = 3.4) { return dist(p.x, p.z, x, z) <= r; } const ItemDef* held(const Player& p) const { const Stack& s = p.inv[p.h]; return s ? D_(s.i) : nullptr; } static const ItemDef* D_(const Str& i) { return ::D.items.get(i); }
  void swing(Player& p, const J& c); void breakNode(const Node& n, Player& p); void land(const Falling& f); void shoot(Player& p, const J& c); void use(Player& p, const J& c); Str ailu() const; void useFire(Player& p, Struct& s, const J& c); void useVarde(Player& p, Struct& s); void useRack(Player& p, Struct& s); void cutHole(Player& p, double x, double z); void startFish(Player& p, Struct& s); void fishCmd(Player& p, const J& c); void craft(Player& p, const J& c); bool canCraft(Player& p, const Recipe& r, bool tell = false); void finishCraft(Player& p); void build(Player& p, const J& c); void demolish(Player& p, const J& c); void refund(const Struct& s, double k, Player* p); void ruin(int id, double refund, Player* p = nullptr, bool swap = false); std::vector<int> alike(const Struct& s); Str improve(Player& p, Struct& s, const Str& u); void upgrade(Player& p, const J& c); double sturdy(const Player& p, const Struct& s) const { return maxHp(s) * (1 + fxOf(p, Fx::bhp)); } void paint(Player& p, const J& c); void mend(Player& p, const J& c); void mod(Player& p, const J& c); void unset(Player& p, const J& c); void sting(Player& p, Mob& m, double dm, const Gear& G); void whet(Player& p, const J& c);
  bool container(Player& p, const Str& id, Store& o); bool mayHold(Player& p, const Store& c, const Str& i); void touched(Player& p, const Store& c); void moveSlot(Player& p, const J& c); void quick(Player& p, const J& c); void stash(Player& p, const J& c); void lootAll(Player& p, const J& c); void dropCmd(Player& p, const J& c); void item(Player& p, const J& c); void trade(Player& p, const J& c); void sleepIn(Player& p, Struct& s); void sleepers(); void pickup(Player& p, int gid); void die(Player& p, const Str& why); void respawn(Player& p); void alarm(Mob& m);
  void stepArrows(double dt); void blaze(double x, double z, Player* by, bool flare); void stepFires(double g); double glow(const Struct& s, double half) const; void stepPlayer(Player& p, double dt, double g); void warn(Player& p); void stepWater(Player& p, double dt); void drink(Player& p, double x, double z); void cast(Player& p, double x, double z); void stepIce(Player& p, double dt, bool run); void stepMob(int id, double dt); void second(double t0); void newDay(); void nisse(int d); void checkGoals(const Players& on); double bedY(const Player& p) const; void load(const J& s);
};
/** salt for the dice; 0 means the clock. Tests set it to replay the same luck */
extern uint32_t simSalt;
/** how much of this fits; returns what is left over */
int addItem(Inv& v, const Str& i, int n, double d = -1, const std::vector<Str>& u = {}); int countItem(const Inv& v, const Str& i); double weight(const Inv& v);
