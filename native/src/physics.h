/** Things that fall, roll, tumble and go limp, worked out by Jolt Physics around the player.
 *  The rules never wait for it: it moves what is seen, and tells the host where loose things came to rest. */
#pragma once
#include "actor.h"
#include "state.h"
#include <memory>
struct Thing {
  M4 at;
  bool moving = false;
};
class Physics {
  public:
  Physics();
  ~Physics();                                       /** the valley everything stands in; call again for another */
  void enter(const World* w, const WorldState* st); /** lay out ground, trees and walls near a point, then move on by dt in even steps */
  void step(double dt, V3 focus);
  /** people and beasts push things about */ void walker(int key, V3 feet, double r, double h, double dt);
  void walkersDone();
  /** a loose copy of a model; long round things roll. Returns a handle, 0 when there is no room */
  int drop(int model, V3 p, Qt q, double s, V3 v, V3 spin, double kg, bool asleep = false, bool debris = false);
  void shift(int id, V3 p);
  /** how high the land is for loose things: a net of points, straight between them */ double land(double x, double z) const;
  void remove(int id);
  bool get(int id, Thing& t) const;
  bool resting(int id) const;
  void push(V3 at, double r, V3 v);
  /** a tree coming down away from its stump */ int fell(int model, V3 base, double yaw, double s, double dir);
  /** a body gone limp: joints and all. `v` is how it moved, `blow` what felled it */ int limp(const Actor& a, V3 v, V3 blow);
  void pose(int id, Actor& a) const;
  V3 middle(int id) const;
  int count() const;
  bool on() const;

  private:
  struct Impl;
  std::unique_ptr<Impl> I;
};
