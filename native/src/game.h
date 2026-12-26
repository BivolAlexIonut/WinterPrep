/** The player's own copy of the world: applies what the host says, smooths others, predicts yourself. */
#pragma once
#include "sim.h"
/** positions of the numbers in a player's snapshot tail */
enum Vit { V_HP, V_WARM, V_FOOD, V_WATER, V_REST, V_STAM, V_WET, V_KOS, V_FELT, V_AIR, V_SHEL, V_DOWN, V_LOGS, V_HEAT, V_MAXSTAM, V_CRACK, V_Y, V_SCENT, V_BALM, V_TOP, VITS };
struct Trace { struct S { double t, x, z, r; }; std::vector<S> b; void push(double t, double x, double z, double r) { b.push_back({t, x, z, r}); if (b.size() > 8) b.erase(b.begin()); } void sample(double t, double& x, double& z, double& r); };
struct PView { Str id, name; int color = 0, hair = 0; bool on = true; Str ch; Str eq[SLOTS]; Dye dy[WORN]; Trace path; double x = 0, z = 0, r = 0; Str a = "idle", held; int f = 0; double v[VITS] = {}; bool known = false; double down() const { return v[V_DOWN]; } };
struct MView { int id = 0; Str k; const MobDef* d = nullptr; Trace path; double x = 0, z = 0, r = 0; Str a; double hp = 1, seen = 0, alt = 0, big = 1; Str own; };
struct Aim { enum K { None, NodeT, StructT, ItemT, MobT, PlayerT, IceT } k = None; int id = 0; Str pid; double x = 0, z = 0, y = 0; Str text, alt, name; explicit operator bool() const { return k != None; } };
struct Link { virtual ~Link() = default; virtual void send(const J& cmd) = 0; virtual void state(const Sim::Report& r) = 0; enum Role { Alone, Hosting, Joined } role = Alone; };
struct Game {
  std::shared_ptr<World> world; std::unique_ptr<WorldState> st; Str me; double t = 0; int speed = 1; Sky force = Sky::None; Weather w; int seed = 0; Str diff = "normal"; std::map<Str, PView> players; std::map<int, MView> mobs; Inv inv; Stack eq[SLOTS]; double kg = 0, cap = 60, xp = 0; Perks perks; Powers pw; int invN = 0;
  struct TaskV { int id = 0, def = 0, have = 0; Str from; double until = 0; }; struct Mark { Str k; double x = 0, z = 0, r = 0; Str name; }; struct MateV { int state = 0; bool fed = true, known = false; }; std::vector<TaskV> tasks; std::vector<Mark> marks; std::vector<MateV> mates; double day = DAY; bool handy() const;
  std::vector<Str> goals, runes; std::vector<int> lore; bool won = false, ready = false; Link* link = nullptr;
  double x = 0, z = 0, y = 0, fy = 0, bedY = 0, r = 0, vx = 0, vz = 0; Str a = "idle"; int h = 0, f = 0; bool ski = false; double stam = 100, dodge = 0; bool sleeping = false, dead = false; int sit = 0; struct Work { bool on = false; Str r; double d = 1; int n = 0; double t = 0; } job; struct Catch { bool on = false; Str st; double t = 0, x = 0, z = 0; } fish; bool ice = false, running = false, shift = false; double moving = 0, dr = 0; Str onlyOf; std::map<Str, Inv> conts;
  std::vector<std::function<void(const J&)>> ears; /** what was there before the message now being told */ std::unique_ptr<Struct> old; bool oldItem = false;
  void apply(const J& m); void snap(const J& s, double now); const PView* my() const { auto i = players.find(me); return i == players.end() ? nullptr : &i->second; } double vit(Vit k, double none) const { const PView* p = my(); return p && p->known ? p->v[k] : none; } bool down() const { const PView* p = my(); return p && p->down() > 0; } bool busy() const { return dead || down() || sleeping; }
  Str heldItem() const { return h < (int)inv.size() && inv[h] ? inv[h].i : ""; } Str tool() const { const Str i = heldItem(); return i.empty() ? "" : ITEM(i).tool; } int count(const Str& i) const { return countItem(inv, i); } double fx(Fx k) const { return pw[k]; }
  /** pack plus nearby storage, as the host counts it. Counted once and reused: menus ask hundreds of times */
  const std::unordered_map<Str, int>& stock(double now); int have(const Str& i, double now) { const auto& s = stock(now); auto k = s.find(i); return k == s.end() ? 0 : k->second; } bool station(const Str& at, const Str& up = "") const;
  void move(double dt, double mx, double mz, bool run, double trail, bool act); void report(double now); void interp(double now); Aim target(double aim, double cx, double cz) const; void send(const J& c) { if (link) link->send(c); }
private: void learn(); void player(const J& p); bool verb(const Struct& s, Str& a, Str& b) const; std::unordered_map<Str, int> stockV; double stockT = -1, lastSend = 0; void tell(const J& m) { for (size_t i = 0; i < ears.size(); i++) ears[i](m); }
};
