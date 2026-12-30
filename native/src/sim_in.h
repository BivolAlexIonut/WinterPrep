/** What the parts of sim share among themselves. */
#pragma once
#include "sim.h"
#include <chrono>
int stow(Inv& v, const Stack& s);
inline bool one(const Str& s, std::initializer_list<const char*> l) {
  for (const char* q : l)
    if (s == q) return true;
  return false;
}
inline bool anyIn(const Inv& v) {
  for (const Stack& s : v)
    if (s) return true;
  return false;
}
inline Stack* slotAt(Inv& v, const J& k) {
  const int i = k.i();
  return i >= 0 && i < (int)v.size() && v[i] ? &v[i] : nullptr;
}
inline Stack* pick(Player& p, const J& c) {
  if (c["e"]) {
    const int e = slotOf(c["e"].str());
    return e >= 0 && p.eq[e] ? &p.eq[e] : nullptr;
  }
  return slotAt(p.inv, c["i"]);
}
