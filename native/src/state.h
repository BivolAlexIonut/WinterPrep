/** Mutable world state, mirrored on host and players: nodes, structures, things on the ground.
 *  Owns collision, rooms and the rules for placing pieces, so prediction and authority always match. */
#pragma once
#include "snow.h"
constexpr double CELL = 2, FLOOR_TOP = .15, STOREY = 2.45, STEP = .65; constexpr int STOREYS = 3;
struct Hang { Str i; double t = 0; };
struct Struct {
  int id = 0; Str t; const BuildDef* d = nullptr; double x = 0, z = 0, y = 0, r = 0, hp = 0; int l = 0;
  /** improvements, paint for body and trim, what was saved on its price */
  std::vector<Str> up; int c = 0, c2 = 0; double cb = 0; bool hasInv = false; Inv inv;
  bool lit = false, ever = false, open = false, full = false; double fuel = 0, emb = 0, res = 0, ket = -1, at = 0, die = 0, wood = 0, resin = 0; int n = 0; std::vector<Hang> h; Str rune, text, name;
  bool has(const char* u) const { for (const auto& q : up) if (q == u) return true; return false; }
  bool empty() const { for (const auto& q : inv) if (q) return false; return true; }
  J json() const; static Struct from(const J& j);
};
struct Ground { int id = 0; Str i; int n = 0; double d = -1; std::vector<Str> u; Dye c; bool high = false; double y = 0, x = 0, z = 0; Str by; double at = 0; J json() const; static Ground from(const J& j); Stack stack() const { Stack s; s.i = i; s.n = n; s.d = d; s.u = u; s.c = c; return s; } };
/** a node that differs from pristine: hp left, or gone until a time */
struct NodeState { double hp = -1, gone = -1, lt = 0; Str last; J json() const; static NodeState from(const J& j); };
struct Room { int id = 0; std::vector<int> cells; bool closed = true, openDoor = false; double kos = 0, x = 0, z = 0, ins = 0; std::vector<Struct*> fires, doors; bool warm() const { for (auto* f : fires) if (f->lit) return true; return false; } };
struct Placed { double x = 0, z = 0, y = 0, r = 0; int l = 0; bool ok = false; Str why; std::vector<int> rm; };
constexpr int LV = 1 << 20;
inline int ck(int cx, int cz, int l = 0) { return l * LV + (cx + 512) * 1024 + (cz + 512); }
struct Cell { int x, z, l; }; inline Cell unck(int k) { return {k % LV / 1024 - 512, k % 1024 - 512, k / LV}; }
inline int cellOf(double v) { return ifloor(v / CELL); }
inline bool isWall(const Str& t) { return t == "wall" || t == "wall_door" || t == "wall_window" || t == "wall_stone" || t == "wall_glass"; }
inline bool holds(const Str& t) { return isWall(t) || t == "wall_arch"; }
inline bool isDoor(const Str& t) { return t == "wall_door" || t == "gate"; }
double upSum(const Struct& s, double Upg::*k); double upMul(const Struct& s, double Upg::*k);
inline double maxHp(const Struct& s) { return s.d->hp * upMul(s, &Upg::hp); }
bool fits(const Str& t, const Str& i);
inline double yawOf(const Struct& s) { return s.d->kind == Kind::Edge || s.d->kind == Kind::Stair ? s.r * PI / 2 : s.r; }
struct Pos { double x, z, y; };

struct WorldState {
  const World* world; std::map<int, NodeState> nodes; std::map<int, std::unique_ptr<Struct>> structs; std::map<int, Ground> items; std::map<int, Struct*> floors, roofs, edges, stairs; int version = 0; SnowField snow; /** snow fences and tents standing */ int shields = 0; /** metres of snow under someone's feet, none on floors and ice */ double drift(double x, double z) const { return snow.at(*this, x, z); } /** doors do not count while someone plans a way through them */ mutable bool ajar = false;
  explicit WorldState(const World* w) : world(w) {}
  bool gone(int id) const { auto i = nodes.find(id); return i != nodes.end() && i->second.gone >= 0; }
  Struct* get(int id) const { auto i = structs.find(id); return i == structs.end() ? nullptr : i->second.get(); }
  Struct* add(Struct s); bool remove(int id);
  Struct* side(int cx, int cz, int k, int l = 0) const;
  template <class F> void structsNear(double x, double z, double r, F fn) const {
    const int a = ifloor((x - r + HALF) / 4), b = ifloor((x + r + HALF) / 4), c = ifloor((z - r + HALF) / 4), d = ifloor((z + r + HALF) / 4);
    for (int i = a; i <= b; i++) for (int j = c; j <= d; j++) { auto l = sb.find((i << 9) | j); if (l != sb.end()) for (Struct* s : l->second) if (dist(s->x, s->z, x, z) <= r) fn(*s); }
  }
  Struct* floorAt(double x, double z, int l = 0) const { return at(floors, ck(cellOf(x), cellOf(z), l)); }
  bool open(int cx, int cz, int l) const { return l > 0 && stairs.count(ck(cx, cz, l - 1)); }
  double ramp(const Struct& s, double x, double z) const; int level(double x, double z, double y) const;
  Struct* roofAt(double x, double z) const { return roofFrom(x, z, 0); } Struct* roofAt(double x, double z, double y) const { return roofFrom(x, z, level(x, z, y)); }
  double stand(double x, double z, double y) const; bool decked(double x, double z, double y) const; bool climbing(double x, double z, double y) const;
  double ground(double x, double z) const; bool onIce(double x, double z) const { return world->isWater(x, z) && ground(x, z) < .05; }
  Vec2d collide(double x, double z, double r, bool mob, double y) const; Vec2d collide(double x, double z, double r) const { return collide(x, z, r, false, ground(x, z)); }
  Pos move(double x, double z, double dx, double dz, double r, bool mob, double y0) const; Pos moveMob(double x, double z, double dx, double dz, double r) const { return move(x, z, dx, dz, r, true, ground(x, z)); }
  bool sight(double ax, double az, double bx, double bz, double y) const; bool sight(double ax, double az, double bx, double bz) const { return sight(ax, az, bx, bz, ground(ax, az)); }
  Room* roomAt(double x, double z) { return room(x, z, 0); } Room* roomAt(double x, double z, double y) { return room(x, z, level(x, z, y)); } std::vector<std::unique_ptr<Room>>& allRooms() { if (roomV != version) buildRooms(); return roomList; }
  /** 0 open air .. 1 closed room */
  double shelter(double x, double z, double y); /** the tent whose cloth is over this place */ const Struct* tentAt(double x, double z) const; bool supported(int cx, int cz, int l) const; std::vector<int> orphans(const Struct& gone);
  Placed place(const Str& t, double x, double z, double rot, int l = 0) const;
private:
  static Struct* at(const std::map<int, Struct*>& m, int k) { auto i = m.find(k); return i == m.end() ? nullptr : i->second; }
  static int key(double x, double z) { return (ifloor((x + HALF) / 4) << 9) | ifloor((z + HALF) / 4); } static int edgeKey(const Struct& s);
  void link(Struct* s); void unlink(Struct* s); bool aloft(double x, double z, double y) const; bool barred(double x, double z, double y, bool up) const; bool stands(const Struct& s) const; void buildRooms(); Room* room(double x, double z, int l); Struct* roofFrom(double x, double z, int l0) const;
  std::unordered_map<int, std::vector<Struct*>> sb; int roomV = -1; std::unordered_map<int, Room*> rooms; std::vector<std::unique_ptr<Room>> roomList;
};
/** which roof piece a tile needs: a tent over each run of roof */
struct RoofPiece { const char* model; double x, y, z, r; };
struct RoofTile { std::vector<RoofPiece> pieces; int key = 0, room = 0; };
std::map<int, RoofTile> roofPieces(WorldState& st);
