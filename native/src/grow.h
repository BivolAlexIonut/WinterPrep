/** A house that grows: whole rooms, storeys, towers, verandas and balconies added at once to what already stands.
 *  A plan is laid out in a scratch copy of the ground, piece by piece and by the same rules as anything else that is built,
 *  so what the ghost shows is what goes up. */
#pragma once
#include "state.h"
struct GrowSpec {
  Str plan = "room";                              /** room, storey, tower, veranda, balcony, porch, sun, store, open */
  int w = 3, d = 2;                               /** tiles along the wall, and out from it */
  Str floor = "floor", wall = "wall", way = "wall_arch"; /** what lies underfoot, what the walls are, how one gets in: door, arch or nothing */
  int light = 1;                                  /** windows: none, a few, many, all glass */
  bool out = false;                               /** a door to the outside as well */
  bool whole = true;                              /** a storey over the whole house, or only over w by d tiles */
  int c = 0, c2 = 0, rc = 0;                      /** paint for walls, for trim, for the roof */
  J json() const;
  static GrowSpec from(const J& j);
};
struct GrowPlan {
  const char *id, *name, *icon, *desc;
  bool sized, deep, light, way, out, whole; /** which choices mean something here */
  int w, d;                                 /** a good size to begin with */
};
extern const std::vector<GrowPlan> GROWS;
struct GrowPiece {
  Str t;
  Placed p;
  int c = 0, c2 = 0;
};
struct Growth {
  bool ok = false;
  Str why;
  std::vector<GrowPiece> add;
  std::vector<RoofPiece> roof; /** the roof as it will lie, gables and all */
  std::vector<int> rm; /** what has to go: a wall that becomes a door, a roof that moves up */
  Cost cost;           /** before any discount; what is taken down comes back whole */
  double x = 0, z = 0, y = 0;
};
Growth grow(const WorldState& st, const GrowSpec& s, double x, double z, double y);
/** what a wall or a floor may be turned into where it stands */
std::vector<Str> recast(const Str& t);
