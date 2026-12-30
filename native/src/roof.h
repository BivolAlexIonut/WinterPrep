/** The shape of a roof. Any plan of roofed tiles is covered by ridged roofs that run through each other, the way a carpenter would lay
 *  them, so wings, towers and porches always meet in a valley and never in a gap. Rules only: the picture is made in viewroof.cpp. */
#pragma once
#include "state.h"
/** one ridged roof over a rectangle of tiles */
struct RoofSpan {
  int x0, x1, z0, z1;
  bool ax;       /** the ridge runs along x */
  double a0, a1; /** where it begins and ends along the ridge, metres; it may end inside a larger roof */
  bool cut0, cut1;
};
struct RoofForm {
  struct Tile {
    int x, z, id, c, c2;
    std::vector<int> in; /** the spans that lie over it */
  };
  int key = 0, room = 0, l = 0;
  double y = 0;
  std::vector<RoofSpan> spans;
  std::vector<Tile> tiles;
  std::map<int, int> at; /** tile by ck(x, z) */
  const Tile* tile(int x, int z) const {
    const auto i = at.find(ck(x, z));
    return i == at.end() ? nullptr : &tiles[(size_t)i->second];
  }
  /** height of the boards above `y`, for one tile and a point on it or just beyond its edge */
  double h(const Tile& t, double x, double z) const;
  /** the same anywhere; below -1 where this roof does not reach */
  double over(double x, double z) const;
};
constexpr double PITCH = .55, ROOF_THICK = .235;
std::vector<RoofForm> roofForms(WorldState& st);
/** the highest roof over a point, in the world's metres, or `none` */
double roofTop(const std::vector<RoofForm>& all, double x, double z, double none);
/** where the smoke of a fire goes: a pipe, a chimney of stone, or a hood over an open fire. Nothing for a fire under the open sky,
 *  unless it is a stove that brings its own */
struct Flue {
  enum Kind { None, Pipe, Stone, Hood } kind = None;
  double x = 0, z = 0, y0 = 0, y1 = 0; /** from the top of the fireplace to the smoke */
  double roof = -1;                    /** where it goes through the topmost roof */
  double r = 0;                        /** how wide */
};
Flue flueOf(const WorldState& st, const std::vector<RoofForm>& all, const Struct& s);
