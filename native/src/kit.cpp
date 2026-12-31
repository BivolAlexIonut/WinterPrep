#include "kit.h"
using namespace pal;
double Kit::ease(const Str& id, double to, double rate, double from) {
  auto i = follows.find(id);
  if (i == follows.end() || frameN - i->second.seen > 3) {
    follows[id] = {std::isnan(from) ? to : from, frameN};
    if (std::isnan(from)) return to;
    i = follows.find(id);
  }
  Follow& f = i->second;
  if (f.seen != frameN) {
    f.seen = frameN;
    f.v += (to - f.v) * (1 - std::exp(-dt * rate));
    if (std::fabs(to - f.v) < 1e-4) f.v = to;
  }
  return f.v;
}
double Kit::age(const Str& id) {
  auto i = births.find(id);
  if (i == births.end() || frameN - i->second.seen > 3) {
    births[id] = {now, frameN};
    return 0;
  }
  i->second.seen = frameN;
  return now - i->second.t;
}
void Kit::sparks(double x, double y, int n, Col c, double sp, double s, double life, double g) {
  if (still) n /= 4;
  for (int i = 0; i < n && motes.size() < 700; i++) {
    const double a = dice() * 6.283, v = sp * (.25 + dice() * .9);
    motes.push_back({x, y, std::cos(a) * v, std::sin(a) * v - sp * .25, 0, life * (.6 + dice() * .7), s * (.5 + dice() * .9), g, c});
  }
}
void Kit::wave(double x, double y, double r, Col c, double t, double w) {
  if (ripples.size() < 60) ripples.push_back({x, y, r, 0, t, w, c});
}
double Kit::hold(const Str& id, bool in0, double secs, bool& done) {
  done = false;
  if (c.dry) return 0;
  auto& [v, seen] = holds[id];
  if (frameN - seen > 3) v = 0;
  seen = frameN;
  if (in0 && live()) ptr = std::max(ptr, 1);
  if (in0 && live() && in.hit[0] && active.empty()) {
    active = id;
    activeButton = 0;
    holdId = id;
    holdStep = 0;
  }
  const bool on = active == id && in.down[0] && in0;
  if (on) {
    v = std::min(1., v + dt / secs);
    const int st = (int)(v * 8);
    if (st > holdStep) {
      holdStep = st;
      static const char* const S[9] = {"hold1", "hold1", "hold2", "hold3", "hold4", "hold5", "hold6", "hold7", "hold8"};
      sound(S[std::min(8, st)]);
    }
    if (v >= 1) {
      done = true;
      v = 0;
      active = "spent";
      holdId.clear();
    }
  } else {
    v = std::max(0., v - dt * 2.6);
    if (holdId == id) holdId.clear();
  }
  return v;
}
void Kit::start(double n, double d) {
  frameN++;
  if (frameN % 900 == 0) {
    for (auto i = follows.begin(); i != follows.end();) i = frameN - i->second.seen > 600 ? follows.erase(i) : std::next(i);
    for (auto i = births.begin(); i != births.end();) i = frameN - i->second.seen > 600 ? births.erase(i) : std::next(i);
  }
  now = n;
  dt = d;
  solids.clear();
  hint.clear();
  ptr = 0;
  layer = 0;
  wheelNext.clear();
}
void Kit::finish() {
  for (auto i = panes.begin(); i != panes.end();) {
    Pane& p = i->second;
    if (p.seen == frameN) {
      ++i;
      continue;
    }
    p.t += dt;
    const double k = p.t / .13;
    if (k >= 1 || !p.e || still) {
      i = panes.erase(i);
      continue;
    }
    c.replay(*p.e, p.cx, p.cy, 1 - .05 * k, (p.low ? 40 : 14) * k, 1 - k);
    ++i;
  } // a closed window sinks away
  for (size_t i = 0; i < ripples.size();) {
    Ripple& q = ripples[i];
    q.t += dt;
    if (q.t >= q.T) {
      ripples.erase(ripples.begin() + i);
      continue;
    }
    const double k = out(q.t / q.T);
    c.ring(q.x, q.y, std::max(1., q.r * k), std::max(.8, q.w * (1 - k) + .5), 1, q.c.fade(1 - q.t / q.T), Col(0, 0));
    i++;
  }
  for (size_t i = 0; i < motes.size();) {
    Mote& q = motes[i];
    q.t += dt;
    if (q.t >= q.T) {
      motes[i] = motes.back();
      motes.pop_back();
      continue;
    }
    q.vy += q.g * dt;
    q.vx *= 1 - 1.6 * dt;
    q.x += q.vx * dt;
    q.y += q.vy * dt;
    const double k = 1 - q.t / q.T, s = q.s * (.35 + .65 * k);
    c.shadow({q.x - s, q.y - s, 2 * s, 2 * s}, s, s * 2.2, q.c.fade(k * .45));
    c.disc(q.x, q.y, s, q.c.fade(std::min(1., k * 1.6)));
    i++;
  }
  if (!hint.empty() && !in.down[0]) {
    if (hint != hintWas) {
      hintWas = hint;
      hintT = 0;
    }
    hintT += dt;
    if (hintT > .45) {
      const auto l = c.wrap(hint, 280, 14.5);
      double w = 0;
      for (const Str& s : l) w = std::max(w, c.width(s, 14.5));
      const double h = l.size() * 19 + 10, x = std::min(in.mx + 14, c.W - w - 24), y = std::min(in.my + 18, c.H - h - 4);
      c.shadow({x, y, w + 18, h}, 4, 8, Col(0, .5));
      c.box({x, y, w + 18, h}, Col(0x0b1526, .97), 4, Col(line), 1);
      double ty = y + 5;
      for (const Str& s : l) {
        c.text(s, x + 9, ty, 14.5, Col(0xd3deec), PLAIN, 19);
        ty += 19;
      }
    }
  } else {
    hintWas.clear();
    hintT = 0;
  }
  if (in.hit[0] && active.empty()) {
    active = "world";
    if (!ringing) focus.clear();
  }
  ringing = false;
  for (int i = 0; i < 3; i++)
    if (in.up[i] && !active.empty() && (activeButton == i || active == "world")) active.clear();
  if (!in.down[0] && !in.down[1] && !in.down[2]) active.clear();
  solidsWas = solids;
  wheelFor = wheelNext;
  in.next();
}
bool Kit::click(const Str& id, Rect r, int b) {
  const bool o = over(r);
  if (o && !b && id != "shade") ptr = std::max(ptr, 1);
  if (o && in.hit[b] && active.empty()) {
    active = id;
    activeButton = b;
  }
  if (active == id && activeButton == b && in.up[b]) {
    active.clear();
    return o;
  }
  return false;
}
bool Kit::button(const Str& id, Rect r, const Str& label, Look l) {
  if (!c.dry) labels[label] = r;
  const bool o = !l.off && over(r), go = !l.off && click(id, r);
  const double a = l.off ? .45 : 1;
  const double hv = c.dry ? 0 : ease(id + "~h", o ? 1 : 0, 18), pr = c.dry ? 0 : ease(id + "~p", active == id && in.down[0] ? 1 : 0, 30);
  auto blend = [](uint32_t p, uint32_t q, double k) {
    uint32_t v = 0;
    for (int s : {16, 8, 0}) v |= (uint32_t)std::lround((p >> s & 255) + ((int)(q >> s & 255) - (int)(p >> s & 255)) * k) << s;
    return Col(v);
  };
  const Col f = l.hot ? blend(red, 0xdc5248, hv) : blend(blue, 0x3a5a8c, hv),
            e = l.hot ? blend(0xe0675c, 0xffa090, hv) : blend(0x42608f, gold, hv * .8);
  if (hv > .02) c.shadow(r, 4, 7, Col(l.hot ? 0xff6a50 : 0x6fa0e8, .28 * hv));
  c.push(r.x + r.w / 2, r.y + r.h / 2, 1 + .018 * hv - .045 * pr);
  c.box(r, f.fade(a), 4, e.fade(a), 1);
  if (hv > .02) c.box({r.x + 1, r.y + 1, r.w - 2, r.h * .45}, Col(0xffffff, .07 * hv), Col(0xffffff, 0), 3);
  if (l.left) c.text(label, r.x + 12, r.y, l.size, Col(snow, a), l.f, r.h);
  else c.center(c.fit(label, r.w - 8, l.size, l.f), r.x + r.w / 2, r.y, l.size, Col(snow, a), l.f, r.h);
  c.pop();
  if (go) {
    sound("ui");
    wave(in.mx, in.my, 34, Col(l.hot ? 0xffb0a0 : 0xbfd8ff, .7), .34, 2);
  }
  return go;
}
bool Kit::tab(const Str& id, double& x, double y, const Str& label, bool on, double size, double pad) {
  const double w = c.width(label, size, BOLD) + pad * 2, h = size * 1.35 + 11;
  const Rect r{x, y, w, h};
  if (!c.dry) labels[label] = r;
  x += w + 2;
  const double t = c.dry ? 0 : ease(id + "~t", on ? 1 : 0, 16), hv = c.dry ? 0 : ease(id + "~h", over(r) ? 1 : 0, 18);
  if (t > .01) {
    c.box(r, Col(blue, t), 4);
    c.box({r.x + r.w / 2 - r.w * .36 * t, r.y + r.h - 3, r.w * .72 * t, 2}, Col(gold, t), 1);
  } else if (hv > .01) c.box(r, Col(blue, .35 * hv), 4);
  c.text(label, r.x + pad, r.y - hv * (1 - t), size, Col(on || over(r) ? snow : mute), BOLD, h);
  return click(id, r);
}
double Kit::key(const Str& k, double x, double y, double h) {
  const double w = keyW(k);
  c.box({x, y, w, h}, Col(snow), 3);
  c.center(k, x + w / 2, y, 13, Col(0x14233b), HEAVY, h);
  return w;
}
void Kit::meter(Rect r, double v, Col a, Col b, Col back) {
  c.box(r, back, r.h / 2);
  if (v > .005) c.box({r.x, r.y, std::max(r.h * .6, r.w * clamp(v)), r.h}, a, b, r.h / 2, {}, 0, true);
}
static size_t before(const Str& s, size_t i) {
  while (i > 0 && ((uint8_t)s[--i] & 0xc0) == 0x80) {}
  return i;
}
static size_t after(const Str& s, size_t i) {
  if (i < s.size()) nextChar(s, i);
  return i;
}
static int letters(const Str& s) {
  int n = 0;
  for (size_t i = 0; i < s.size(); n++) nextChar(s, i);
  return n;
}
bool Kit::field(const Str& id, Rect r, Str& v, int most, const Str& hint_, bool digits) {
  if (over(r)) ptr = 3;
  if (over(r) && in.hit[0]) {
    focus = id;
    ringing = true;
    double x = r.x + 11;
    caret = 0;
    for (size_t i = 0; i < v.size();) {
      const size_t e = after(v, i);
      const double w = c.width(v.substr(i, e - i), 16);
      if (in.mx < x + w / 2) break;
      x += w;
      caret = (int)(i = e);
    }
  }
  const bool on = focus == id && live();
  bool done = false;
  if (on) {
    caret = std::min(caret, (int)v.size());
    Str add = in.typed;
    if (in.paste) add += clipboard();
    for (size_t i = 0; i < add.size();) {
      const size_t b = i;
      const uint32_t cp = nextChar(add, i);
      if (cp < 32 || letters(v) >= most || (digits && (cp < '0' || cp > '9'))) continue;
      const Str q = add.substr(b, i - b);
      v.insert(caret, q);
      caret += (int)q.size();
    }
    if (in.back && caret) {
      const size_t b = before(v, caret);
      v.erase(b, caret - b);
      caret = (int)b;
    }
    if (in.del) v.erase(caret, after(v, caret) - caret);
    if (in.left) caret = (int)before(v, caret);
    if (in.right) caret = (int)after(v, caret);
    if (in.home) caret = 0;
    if (in.end) caret = (int)v.size();
    done = in.enter;
  }
  c.box(r, Col(0x0d1a2e, .96), 4, Col(on ? gold : line), 1);
  c.clip(r.in(1));
  const double cw = c.width(v.substr(0, on ? caret : 0), 16), sh = std::max(0., cw - (r.w - 26));
  if (v.empty() && !on) c.text(hint_, r.x + 11, r.y, 16, Col(0x7d8ea8), PLAIN, r.h);
  else c.text(v, r.x + 11 - sh, r.y, 16, Col(snow), PLAIN, r.h);
  if (on && std::fmod(now, 1) < .55) c.box({r.x + 11 - sh + cw, r.y + r.h / 2 - 9, 1.5, 18}, Col(gold));
  c.unclip();
  return done;
}
bool Kit::slider(const Str& id, Rect r, double& v) {
  if (over(r) || active == id) ptr = active == id ? 2 : 1;
  if (over(r) && in.hit[0] && active.empty()) {
    active = id;
    activeButton = 0;
  }
  const double was = v;
  if (active == id) v = m::round(clamp((in.mx - r.x - 8) / (r.w - 16)) * 20) / 20;
  const double y = r.y + r.h / 2;
  meter({r.x, y - 3, r.w, 6}, (8 + (r.w - 16) * v) / r.w, Col(ember), Col(gold));
  c.disc(r.x + 8 + (r.w - 16) * v, y, 8, Col(snow), Col(0x14233b), 2);
  return v != was;
}
bool Kit::check(const Str& id, double x, double y, double w, const Str& label, bool& v) {
  const Rect r{x, y, w, 24};
  const bool go = click(id, r);
  if (go) {
    v = !v;
    sound("ui");
  }
  c.box({x, y + 3, 18, 18}, Col(v ? ember : 0x0d1a2e), 4, Col(over(r) ? gold : line), 1);
  if (v) c.sign("check", x + 2, y + 5, 14, Col(0x14233b));
  c.text(c.fit(label, w - 28, 15, PLAIN), x + 27, y, 15, Col(soft), PLAIN, 24);
  return go;
}
int Kit::segments(const Str& id, Rect r, const std::vector<Str>& l, int on) {
  int go = -1;
  c.box(r, Col(0x0d1a2e, .5), 4, Col(line), 1);
  const double w = r.w / l.size();
  for (int i = 0; i < (int)l.size(); i++) {
    const Rect q{r.x + i * w, r.y, w, r.h};
    if (i == on) c.box(q, Col(blue), 4, Col(line), 1);
    c.center(l[i], q.x + w / 2, q.y, 15.5, Col(i == on || over(q) ? snow : mute), BOLD, r.h);
    if (click(id + std::to_string(i), q)) {
      go = i;
      sound("ui");
    }
  }
  return go;
}
double Kit::flow(const std::vector<Span>& l, double x, double y, double w, double size, double gap, Font f) {
  const double lh = size * 1.32;
  double cx = 0, h = l.empty() ? 0 : lh;
  for (const Span& s : l) {
    const double sw = c.width(s.t, size, f);
    if (cx > 0 && cx + sw > w) {
      cx = 0;
      h += lh;
    }
    c.text(s.t, x + cx, y + h - lh, size, s.c, f, lh);
    cx += sw + gap;
  }
  return h;
}
double Kit::cardH(const Card& k, double w, double pic) {
  const bool was = c.dry;
  c.dry = true;
  const double iw = w - pic - 27;
  double h = c.paraH(k.title, iw, 16, BOLD, 18.5);
  if (!k.desc.empty()) h += 2 + c.paraH(k.desc, iw, 13.5, PLAIN, 17);
  if (!k.price.empty()) h += flow(k.price, 0, 0, iw, 13.5);
  c.dry = was;
  return std::max(pic, h) + 11;
}
int Kit::card(const Card& k, Rect r, double pic) {
  const double a = k.dim ? .5 : 1;
  const bool o = over(r) && !k.off;
  const double hv = ease(k.id + "~h", o ? 1 : 0, 18), pr = ease(k.id + "~p", active == k.id && in.down[0] ? 1 : 0, 30);
  if (hv > .02) c.shadow(r, 4, 8, Col(gold, .16 * hv));
  c.push(r.x + r.w / 2, r.y + r.h / 2, 1 + .016 * hv - .035 * pr);
  c.box(r, k.done ? Col(0x1c3324) : Col(dark, k.dim ? .7 : 1), 4, Col(o ? gold : k.done ? 0x3f6b4c : dark), 1);
  {
    const double pz = pic * (1 + .13 * hv);
    c.icon(k.icon, r.x + 8 - (pz - pic) / 2, r.y + (r.h - pz) / 2, pz, a);
  }
  const double x = r.x + pic + 17, iw = r.w - pic - 27;
  double h = c.paraH(k.title, iw, 16, BOLD, 18.5);
  const bool was = c.dry;
  c.dry = true;
  const double ph = k.price.empty() ? 0 : flow(k.price, 0, 0, iw, 13.5);
  c.dry = was;
  const double dh = k.desc.empty() ? 0 : 2 + c.paraH(k.desc, iw, 13.5, PLAIN, 17);
  double y = r.y + (r.h - h - dh - ph) / 2;
  const double al = c.alpha;
  c.alpha = al * a;
  c.para(k.title, x, y, iw, 16, Col(snow), BOLD, 18.5);
  if (k.done) c.sign("check", x + c.width(c.wrap(k.title, iw, 16, BOLD).back(), 16, BOLD) + 5, y + h - 17, 14, Col(ok));
  y += h;
  if (dh) {
    c.para(k.desc, x, y + 1, iw, 13.5, Col(mute), PLAIN, 17);
    y += dh;
  }
  if (ph) flow(k.price, x, y, iw, 13.5);
  c.alpha = al;
  c.pop();
  if (o && !k.tip.empty()) tip(k.tip);
  if (k.off) return 0;
  if (click(k.id, r)) {
    wave(in.mx, in.my, 40, Col(k.dim ? 0xff9d8e : gold, .7), .36, 2);
    return 1;
  }
  if (click(k.id, r, 2)) return 3;
  return 0;
}
double Kit::cards(const std::vector<Card>& l, double x, double y, double w, double least, double pic, int& used, int& how) {
  hotCard = -1;
  constexpr double G = 5;
  const int n = std::max(1, (int)((w + G) / (least + G)));
  const double cw = (w - G * (n - 1)) / n;
  double h = 0;
  const Rect k = c.clipped();
  const double born = c.dry || l.empty() ? 9 : age("cards" + l[0].id + std::to_string(l.size()));
  int shown = 0;
  for (size_t i = 0; i < l.size(); i += n) {
    double rh = 0;
    for (size_t j = i; j < std::min(l.size(), i + n); j++) rh = std::max(rh, cardH(l[j], cw, pic));
    if (!c.dry && y + h < k.y + k.h && y + h + rh > k.y)
      for (size_t j = i; j < std::min(l.size(), i + n); j++) {
        const double e = out((born - shown++ * .016) / .2), al = c.alpha;
        if (e < 1) {
          c.alpha = al * e;
          c.push(0, 0, 1, 0, (1 - e) * 14);
        }
        const Rect cr{x + (cw + G) * (j - i), y + h, cw, rh};
        if (over(cr)) hotCard = (int)j;
        const int b = card(l[j], cr, pic);
        if (e < 1) {
          c.pop();
          c.alpha = al;
        }
        if (b) {
          used = (int)j;
          how = b;
        }
      }
    h += rh + G;
  }
  return h - (l.empty() ? 0 : G);
}
void Kit::bar(const Str& id, Rect r, double content) {
  double& o = scrolls[id];
  const double mx = std::max(0., content - r.h);
  if (over(r)) wheelNext = id;
  if (wheelFor == id && in.wheel) o -= in.wheel * 60;
  if (mx <= 0) {
    o = 0;
    return;
  }
  const double bh = std::max(30., r.h * r.h / content), bx = r.x + r.w - 9;
  const Rect t{bx, r.y + (r.h - bh) * (o / mx), 7, bh};
  const Str gid = id + "#bar";
  if (over({bx - 4, r.y, 13, r.h}) && in.hit[0] && active.empty()) {
    active = gid;
    activeButton = 0;
    grab = {gid, t.has(in.mx, in.my) || (in.my >= t.y && in.my < t.y + bh) ? in.my - t.y : bh / 2};
  }
  if (active == gid) o = (in.my - grab.second - r.y) / (r.h - bh) * mx;
  o = clamp(o, 0, mx);
  c.box({bx, r.y + (r.h - bh) * (o / mx), 7, bh}, Col(active == gid || over(t) ? (barC == 0x33496b ? 0x5b7bab : 0x7a6440) : barC), 3.5);
}
void Kit::scroll(const Str& id, Rect r, const std::function<double(double, double, double)>& body) {
  const double k = heights.count(id) ? heights[id] : 0;
  bar(id, r, k);
  c.clip(r);
  const double h = body(r.x, r.y - scrolls[id], r.w - (k > r.h ? 13 : 0));
  c.unclip();
  if (!c.dry) heights[id] = h;
}
bool Kit::window(const Str& id, double w, double most, Place where, const Str& title,
                 const std::function<void(double, double, double)>& head, const std::function<double(double, double, double)>& body,
                 double least) {
  w = std::min(w, c.W - 24);
  const double HD = 14 + 46;
  if (!heights.count(id)) {
    c.dry = true;
    heights[id] = body(0, 0, w - 28);
    c.dry = false;
  }
  const double full = std::max(least, heights[id]) + HD + 14, h = std::min(full, most);
  Rect r{(c.W - w) / 2, 0, w, h};
  if (where == Middle) r.y = std::max(8., (c.H - h) / 2 - h * .02 - 6);
  else if (where == Bottom) r.y = c.H - 86 - h;
  else {
    r.x = 14;
    r.y = std::max(8., (c.H - h) / 2);
  }
  solid(r);
  const size_t from = c.mark();
  const double tt = still ? 9 : age("win" + id), e = back(tt / .24), al0 = c.alpha;
  const bool grows = tt < .3;
  if (grows) {
    c.alpha = al0 * std::min(1., tt / .1);
    c.push(r.x + r.w / 2, r.y + r.h / 2, where == LeftSide ? 1 : .93 + .07 * e, where == LeftSide ? -40 * (1 - e) : 0,
           where == Bottom   ? 60 * (1 - e)
           : where == Middle ? 16 * (1 - e)
                             : 0);
  }
  c.shadow(r, 5, 34, Col(0, .6));
  c.box(r, Col(panel), 5, Col(line), 1);
  c.knit(r.x, r.y, r.w);
  c.text(title, r.x + 14, r.y + 14, 21, Col(snow), TITLE, 46);
  const double tw = c.width(title, 21, TITLE);
  if (head) head(r.x + 14 + tw + 14, r.y + 14, r.w - tw - 28 - 48);
  const Rect x{r.x + r.w - 46, r.y + 19, 36, 36};
  c.sign("cross", x.x + 10, x.y + 10, 16, Col(over(x) ? snow : mute), ease(id + "#xr", over(x) ? PI / 2 : 0, 14));
  const bool close = click(id + "#x", x);
  const Rect b{r.x, r.y + HD, r.w, h - HD - 8};
  const bool long_ = full > most;
  if (long_) bar(id, {b.x, b.y, b.w - 3, b.h}, heights[id] + 6);
  else scrolls[id] = 0;
  c.clip(b);
  heights[id] = body(r.x + 14, b.y - scrolls[id], r.w - 28 - (long_ ? 6 : 0));
  c.unclip();
  if (grows) {
    c.pop();
    c.alpha = al0;
  }
  panes[id] = {c.keep(from), r.x + r.w / 2, r.y + r.h / 2, 0, frameN, where == Bottom};
  return close;
}
