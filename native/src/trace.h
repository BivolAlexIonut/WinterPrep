/** Where others were, and when: messages arrive late and unevenly, people do not move that way. */
#pragma once
#include "util.h"
#include <vector>
/** someone else's clock, read against ours. Messages come late and in bunches; the least late of them tells how far apart the clocks are */
struct Clock {
  double off = 1e18;
  double here(double now, double theirs) {
    const double d = now - theirs;
    if (off > 1e17 || std::fabs(d - off) > 1.5) off = d;
    else off += (d - off) * (d < off ? .5 : .02);
    return theirs + off;
  }
};
struct Trace {
  struct S {
    double t, x, z, r;
  };
  std::vector<S> b;
  void push(double t, double x, double z, double r) {
    if (!b.empty() && t <= b.back().t + .001) {
      b.back() = {b.back().t, x, z, r};
      return;
    }
    b.push_back({t, x, z, r});
    if (b.size() > 14) b.erase(b.begin());
  }
  void sample(double t, double& x, double& z, double& r) {
    while (b.size() > 2 && b[1].t <= t) b.erase(b.begin());
    if (b.empty()) return;
    const S &a = b[0], &c = b.size() > 1 ? b[1] : a;
    // a message that is late: go on as before for a moment, then wait
    const double T = c.t - a.t, k = T < 1e-6 ? 1 : clamp((t - a.t) / T, 0, 1 + std::min(1.5, .12 / T));
    x = lrp(a.x, c.x, k);
    z = lrp(a.z, c.z, k);
    r = a.r + wrapPi(c.r - a.r) * std::min(1., k);
  }
};
