/** What the parts of view share among themselves. */
#pragma once
#include "view.h"
inline bool in(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
/** see viewroof.cpp: the shapes of one roof around the point it gives back */
V3 roofShape(const RoofForm& f, const WorldState& st, double deep, const std::vector<V4>& warm, std::vector<Wrought>& out);
/** how a thing lies on the ground when nothing has touched it */
inline void lying(const Ground& i, Str& m, Qt& q, double& s, double& up) {
  const ItemDef& d = ITEM(i.i);
  const bool log = i.i == "log";
  double rx = 0;
  if (!d.tool.empty()) rx = 1.45;
  else if (d.mul) rx = 2.4;
  else if (d.guard) rx = -1.4;
  m = log ? Str("log") : d.icon;
  q = yxz(rx, i.id * 1.7, 0);
  s = log ? 1 : !d.tool.empty() ? .9 : .8;
  up = d.mul && i.i != "snowball" ? .3 : 0;
}
