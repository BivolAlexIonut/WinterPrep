/** How deep the snow lies, everywhere and at any moment.
 *  One number says how much there is in the valley, a pattern made from the land says where it gathers, and small
 *  dents remember where somebody walked, dug or kept a fire. New snow fills the dents again by itself.
 *  Host and players keep the same field, so a step predicted is a step taken. */
#pragma once
#include "world.h"
#include <unordered_map>
struct WorldState;
struct SnowField {
  static constexpr int N = 1536; /** half a metre a cell */
  struct Dent {
    float left, at;
  };
  /** metres on open level ground; all that ever fell; how hard the last storm drove it, 0..1 */
  double deep = .1, fallen = 0, gale = 0;
  std::unordered_map<int, Dent> dents;
  std::unordered_map<int, char> changed;
  int version = 0;
  static int key(double x, double z) {
    const int i = ifloor((x + HALF) * 2), j = ifloor((z + HALF) * 2);
    return i < 0 || j < 0 || i >= N || j >= N ? -1 : j * N + i;
  }
  static double cx(int k) { return (k % N + .5) / 2 - HALF; }
  static double cz(int k) { return (k / N + .5) / 2 - HALF; }
  /** what gathers here compared with open level ground, by the shape of the land alone */
  double lie(const World& w, double x, double z) const;
  /** untouched depth here: the land, the lee of walls, roofs and snow fences */
  double fresh(const WorldState& st, double x, double z) const;
  /** depth in one cell, and smoothly between cells */
  double cell(const WorldState& st, int k) const;
  double at(const WorldState& st, double x, double z) const;
  /** bring one cell down to `left` metres; never up */
  void press(const WorldState& st, int k, double left);
  /** take `amount` off within `r`, more in the middle; returns metres moved, summed over cells */
  double dig(const WorldState& st, double x, double z, double r, double amount, double floor = 0);
  /** feet: what is left after somebody of this width went over it, `k` how thoroughly */
  void tread(const WorldState& st, double x, double z, double r, double k, double floor = .1);
  /** weather for `days` of the game: `fall` 0..1 is how thickly it snows */
  void step(double days, double fall, double wind, bool storm,
            double thaw = 0); /** lit homes: feet and warm walls keep the yard low, however much falls outside it */
  std::vector<std::pair<int, Vec2d>> yards;
  /** forget dents that have filled */
  void prune(const WorldState& st);
  J json(const WorldState& st, size_t most) const;
  void load(const J& j);

  private:
  mutable std::vector<uint8_t> pat;
};
