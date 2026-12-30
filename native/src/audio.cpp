#include "audio.h"
#include <cmath>
#include <cstring>
#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb/stb_vorbis.c"
extern "C" {
extern const uint8_t sounds_bin[], sounds_bin_end[];
}
constexpr double SR = 48000;
// ---------------------------------------------------------------- the bank
/** "MKSN", the length of the table, the table, then the takes as Ogg Vorbis, one after the other */
void Audio::load() {
  SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
  const uint8_t* b = sounds_bin;
  const size_t all = (size_t)(sounds_bin_end - sounds_bin);
  if (all < 8 || std::memcmp(b, "MKSN", 4)) {
    done = true;
    return;
  }
  uint32_t jl;
  std::memcpy(&jl, b + 4, 4);
  const uint8_t* base = b + 8 + jl;
  // short sounds are opened at once and wait in memory; what is long is read as it plays
  for (const auto& [name, c] : doc["clips"].fields()) {
    if (stop) return;
    if (c["s"].num()) continue;
    std::vector<Take> l;
    for (const J& t : c["t"].items()) {
      short* pcm = nullptr;
      int ch = 0, sr = 0;
      const int n = stb_vorbis_decode_memory(base + (size_t)t.at(0).num(), (int)t.at(1).num(), &ch, &sr, &pcm);
      if (n <= 0 || !pcm) continue;
      Take q;
      q.ch = ch;
      q.n = n;
      q.pcm.assign(pcm, pcm + (size_t)n * ch);
      q.pcm.insert(q.pcm.end(), (size_t)ch * 4, 0);
      free(pcm);
      l.push_back(std::move(q));
    }
    std::lock_guard<std::mutex> g(shelf);
    Clip& k = bank[name];
    k.t = std::move(l);
    k.g = c["g"].num(1);
  }
  done = true;
}
Audio::~Audio() {
  stop = true;
  if (maker.joinable()) maker.join();
  if (out_) SDL_DestroyAudioStream(out_);
  for (auto& [n, s] : streams)
    if (s.v) stb_vorbis_close(s.v);
}
bool Audio::start(bool device) {
  if (on) return true;
  const uint8_t* b = sounds_bin;
  uint32_t jl = 0;
  std::memcpy(&jl, b + 4, 4);
  doc = J::parse(std::string((const char*)b + 8, jl));
  const uint8_t* base = b + 8 + jl;
  for (const auto& [name, c] : doc["clips"].fields())
    if (c["s"].num()) {
      Stream s;
      s.d = base + (size_t)c["t"].at(0).at(0).num();
      s.len = (int)c["t"].at(0).at(1).num();
      s.g = c["g"].num(1);
      s.bus = c["m"].num() ? Music : Nature;
      streams[name] = s;
    }
  for (const auto& [name, c] : doc["cues"].fields()) {
    Cue q;
    const J& l = c.isArr() ? c : c["l"];
    if (!c.isArr()) {
      q.cool = c["cool"].num();
      q.duck = c["duck"].num();
      q.most = (int)c["most"].num(6);
    }
    for (const J& y : l.items()) {
      Layer a;
      a.c = y["c"].str();
      a.g = y["g"].num(1);
      a.p0 = a.p1 = y["p"].num(1);
      const double s = y["v"].num(.05);
      a.p0 *= 1 - s;
      a.p1 *= 1 + s;
      a.d = y["d"].num();
      a.d1 = y["dv"].num();
      a.r = y["r"].num(36);
      a.w = y["w"].num(.18);
      a.lp = y["lp"].num(1);
      a.prob = y["q"].num(1);
      a.e = y["e"].num();
      const std::string& bus = y["b"].str();
      a.bus = bus == "nature" ? Nature : bus == "music" ? Music : bus == "own" ? Own : Fx;
      q.l.push_back(a);
    }
    cues[name] = std::move(q);
  }
  static const int LEN[8] = {1433, 1601, 1867, 2053, 2251, 2399, 2687, 2903};
  for (int i = 0; i < 8; i++) line[i].assign(LEN[i], 0);
  tap.assign(8192 * 2, 0);
  vale.assign(96000 * 2, 0);
  ahead.assign(256 * 2, 0);
  if (device) {
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, (int)SR};
    out_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, this);
    if (!out_) return false;
  }
  on = true;
  maker = std::thread([this] { load(); });
  if (out_) SDL_ResumeAudioStreamDevice(out_);
  return true;
}
std::vector<std::string> Audio::names() const {
  std::vector<std::string> l;
  for (const auto& [n, c] : cues) l.push_back(n);
  return l;
}
void SDLCALL Audio::feed(void* me, SDL_AudioStream* s, int need, int) {
  float b[1024];
  while (need > 0) {
    const int f = std::min(512, (need + 7) / 8);
    ((Audio*)me)->render(b, f);
    SDL_PutAudioStreamData(s, b, f * 8);
    need -= f * 8;
  }
}
// ---------------------------------------------------------------- space
void Audio::listener(double x, double z, double yaw) {
  std::lock_guard<std::mutex> g(lock);
  lx = x;
  lz = z;
  ly = yaw;
}
/** how loud at the left and at the right ear, and how far */
double Audio::here(const At& a, double r, double& l, double& rr, double& far) const {
  if (!a.on) {
    l = rr = 1;
    far = 0;
    return 1;
  }
  const double dx = a.x - lx, dz = a.z - lz, d = std::hypot(dx, dz);
  far = d;
  const double q = clamp(1 - d / r), k = q * q * (.55 + .45 / (1 + d * d * .02));
  const double side = dx * std::cos(ly) - dz * std::sin(ly), p = clamp(side / (3 + d * .85), -.88, .88), x = (p + 1) / 4 * PI;
  l = std::cos(x) * 1.414;
  rr = std::sin(x) * 1.414;
  return k;
}
void Audio::cue(const std::string& name, At a, double g, double pt, double delay) {
  if (!on) return;
  const auto i = cues.find(name);
  if (i == cues.end()) {
    missing[name]++;
    return;
  }
  Cue& c = i->second;
  std::lock_guard<std::mutex> lk(lock);
  if (c.cool > 0 && clock + delay - c.at < c.cool && c.at > -5) return;
  c.at = clock + delay;
  const uint32_t id = (uint32_t)std::hash<std::string>{}(name);
  int same = 0;
  for (const Voice& v : voices) same += v.cue == id;
  if (same >= c.most * (int)c.l.size()) return;
  const double w = a.on && wall ? clamp(wall(a.x, a.z)) : 0;
  for (const Layer& y : c.l) {
    if (y.prob < 1 && R() > y.prob) continue;
    double l, r, far;
    const double k = here(a, y.r, l, r, far);
    if (k * y.g * g < .0015) continue;
    std::lock_guard<std::mutex> s(shelf);
    const auto b = bank.find(y.c);
    if (b == bank.end()) {
      if (done && !streams.count(y.c)) missing["clip " + y.c]++;
      continue;
    }
    Clip& q = b->second;
    if (q.t.empty()) continue;
    int t = ifloor(R() * q.t.size());
    if (t == q.last && q.t.size() > 1) t = (t + 1) % (int)q.t.size();
    q.last = t;
    Voice v{};
    v.t = &q.t[t];
    v.pos = 0;
    v.rate = clamp(pt * (y.p0 + (y.p1 - y.p0) * R()), .2, 4);
    v.t0 = clock + delay + y.d + y.d1 * R() + (a.on ? far / 340 * .6 : 0);
    v.a = a;
    v.r = y.r;
    v.g = q.g * y.g * g * (1 - .55 * w) * (y.bus == Own ? 1 : .94 + .12 * R());
    v.lp = (float)clamp(y.lp * std::exp(-far / 60) * (1 - .82 * w), .03, 1);
    v.wet = (float)(y.w * (1 + far / 30));
    v.echo = (float)y.e;
    v.bus = y.bus;
    v.cue = id;
    if (fresh.size() < 160) fresh.push_back(v);
  }
  if (c.duck > 0) {
    double l, r, far;
    duckFx = std::max(duckFx, c.duck * here(a, 90, l, r, far));
  }
}
// ---------------------------------------------------------------- what comes out
bool Audio::pull(Stream& s, float* out, int n) {
  for (int i = 0; i < n;) {
    const size_t have = s.fifo.size() / 2;
    if (s.at + 2 >= have) {
      const size_t keep = have > s.at ? have - s.at : 0;
      if (keep) std::memmove(s.fifo.data(), s.fifo.data() + s.at * 2, keep * 8);
      s.fifo.resize((keep + 2048) * 2);
      s.at = 0;
      size_t got = 0;
      int dry = 0;
      while (got < 2048) {
        const int k = stb_vorbis_get_samples_float_interleaved(s.v, 2, s.fifo.data() + (keep + got) * 2, (int)(2048 - got) * 2);
        if (k <= 0) {
          if (!s.loop || ++dry > 2) break;
          stb_vorbis_seek_start(s.v);
          continue;
        }
        dry = 0;
        got += k;
      }
      s.fifo.resize((keep + got) * 2);
      if (s.fifo.size() / 2 <= 2) {
        std::memset(out + i * 2, 0, (size_t)(n - i) * 8);
        s.ended = true;
        return false;
      }
    }
    const size_t end = s.fifo.size() / 2;
    for (; i < n && s.at + 1 < end; i++) {
      const float u = (float)s.frac;
      const float* f = &s.fifo[s.at * 2];
      out[i * 2] = f[0] + (f[2] - f[0]) * u;
      out[i * 2 + 1] = f[1] + (f[3] - f[1]) * u;
      s.frac += s.rate;
      const int a = (int)s.frac;
      s.frac -= a;
      s.at += a;
    }
  }
  return true;
}
void Audio::render(float* out, int n) {
  static thread_local std::vector<float> fx, na, mu, ow, wet, ech, tmp;
  for (auto* v : {&fx, &na, &mu, &ow, &wet, &ech, &tmp}) v->assign((size_t)n * 2, 0);
  double yaw, hx, hz;
  {
    std::lock_guard<std::mutex> g(lock);
    for (Voice& v : fresh) {
      if (voices.size() >= 96) {
        size_t w = 0;
        float lo = 1e9;
        for (size_t i = 0; i < voices.size(); i++) {
          const float q = voices[i].l + voices[i].rr;
          if (!voices[i].fresh && q < lo) {
            lo = q;
            w = i;
          }
        }
        voices[w] = v;
      } else voices.push_back(v);
    }
    fresh.clear();
    yaw = ly;
    hx = lx;
    hz = lz;
    (void)yaw;
    (void)hx;
    (void)hz;
    for (auto& [name, s] : streams) {
      if (s.want < 1e-4 && s.now < 1e-4) {
        if (s.v && !s.on) {
          stb_vorbis_close(s.v);
          s.v = nullptr;
          s.fifo.clear();
          s.at = 0;
        }
        continue;
      }
      if (!s.v) {
        int e = 0;
        s.v = stb_vorbis_open_memory(s.d, s.len, &e, nullptr);
        if (!s.v) {
          s.want = s.now = 0;
          continue;
        }
        s.ended = false;
        s.fifo.clear();
        s.at = 0;
        s.frac = 0;
        if (s.bus == Nature) stb_vorbis_seek(s.v, (unsigned)(R() * std::max(1u, stb_vorbis_stream_length_in_samples(s.v) - 9600)));
      }
      if (s.ended) {
        s.now = 0;
        s.want = 0;
        s.on = false;
        continue;
      }
      pull(s, tmp.data(), n);
      double l, r, far;
      const float k = (float)(here(s.a, s.r, l, r, far) * s.g);
      auto& bus = s.bus == Music ? mu : s.bus == Fx ? fx : na;
      const bool dull = s.lpw < .985 || s.lp < .985;
      for (int i = 0; i < n; i++) {
        s.now += (s.want - s.now) * s.slew;
        s.lp += (s.lpw - s.lp) * .0002f;
        const float q = s.now * k;
        float a = tmp[i * 2], b = tmp[i * 2 + 1];
        if (dull) {
          s.z[0] += (a - s.z[0]) * s.lp;
          s.z[1] += (s.z[0] - s.z[1]) * s.lp;
          s.z[2] += (b - s.z[2]) * s.lp;
          s.z[3] += (s.z[2] - s.z[3]) * s.lp;
          a = (float)s.z[1];
          b = (float)s.z[3];
        }
        if (s.a.on) {
          const float m = (a + b) * .5f;
          a = m * .7f + a * .3f;
          b = m * .7f + b * .3f;
        }
        bus[i * 2] += a * q * (float)l;
        bus[i * 2 + 1] += b * q * (float)r;
      }
    }
    for (size_t j = 0; j < voices.size();) {
      Voice& v = voices[j];
      const double t1 = clock + n / SR;
      if (v.t0 >= t1) {
        j++;
        continue;
      }
      const int s0 = v.fresh ? std::max(0, (int)((v.t0 - clock) * SR)) : 0;
      double l, r, far;
      const double k = here(v.a, v.r, l, r, far) * v.g;
      const float L = (float)(l * k), Rr = (float)(r * k);
      if (v.fresh) {
        v.l = L;
        v.rr = Rr;
        v.fresh = false;
      }
      const float dl = (L - v.l) / n, dr = (Rr - v.rr) / n;
      auto& bus = v.bus == Music ? mu : v.bus == Nature ? na : v.bus == Own ? ow : fx;
      const Take& t = *v.t;
      const int16_t* p = t.pcm.data();
      const bool st = t.ch == 2;
      // the far ear hears it a little later and a little duller
      const double side = clamp((r - l) / 1.4, -1, 1), late = std::fabs(side) * 26 * v.rate;
      const bool leftFar = side > 0;
      const float sh = (float)(1 - .45 * std::fabs(side)), lp = v.lp;
      bool over = false;
      auto read = [&](double at, int c) {
        if (at < 0) return 0.f;
        const int i = (int)at;
        if (i >= t.n) return 0.f;
        const float u = (float)(at - i);
        auto g = [&](int q) { return q < 0 ? 0.f : (float)p[(size_t)q * t.ch + c]; };
        const float a = g(i - 1), b = g(i), c1 = g(i + 1), d = g(i + 2);
        return (b + .5f * u * (c1 - a + u * (2 * a - 5 * b + 4 * c1 - d + u * (3 * (b - c1) + d - a)))) / 32768.f;
      };
      for (int i = s0; i < n; i++) {
        if (v.pos - late >= t.n) {
          over = true;
          break;
        }
        float a, b;
        if (st) {
          a = read(v.pos, 0);
          b = read(v.pos, 1);
        } else {
          const float near = read(v.pos, 0), farE = late > .5 ? read(v.pos - late, 0) : near;
          a = leftFar ? farE : near;
          b = leftFar ? near : farE;
        }
        v.pos += v.rate;
        if (lp < .985f || sh < .985f) {
          const float la = leftFar ? lp * sh : lp, lb = leftFar ? lp : lp * sh;
          v.z1 += (a - v.z1) * la;
          v.z2 += (v.z1 - v.z2) * la;
          v.z3 += (b - v.z3) * lb;
          v.z4 += (v.z3 - v.z4) * lb;
          a = v.z2;
          b = v.z4;
        }
        v.l += dl;
        v.rr += dr;
        a *= v.l;
        b *= v.rr;
        bus[i * 2] += a;
        bus[i * 2 + 1] += b;
        wet[i * 2] += a * v.wet;
        wet[i * 2 + 1] += b * v.wet;
        ech[i * 2] += a * v.echo;
        ech[i * 2 + 1] += b * v.echo;
      }
      if (over || v.pos >= t.n + 64) {
        voices[j] = voices.back();
        voices.pop_back();
      } else j++;
    }
    clock += n / SR;
  }
  auto slide = [&](double& a, double b) { a += (b - a) * std::min(1., n / SR * 2.2); };
  slide(roomNow.t60, room.t60);
  slide(roomNow.level, room.level);
  slide(roomNow.damp, room.damp);
  slide(roomNow.early, room.early);
  float fb[8];
  for (int i = 0; i < 8; i++) fb[i] = (float)std::pow(10, -3. * line[i].size() / (roomNow.t60 * SR));
  const float damp = (float)(1 - roomNow.damp), lev = (float)roomNow.level, ear = (float)roomNow.early;
  static const int TL[5] = {331, 617, 941, 1409, 2011}, TR[5] = {389, 701, 1031, 1303, 2153};
  static const float TG[5] = {.5f, -.42f, .36f, -.27f, .2f};
  const double dk = duckFx;
  duckFx *= std::exp(-n / SR / .35);
  for (int i = 0; i < n; i++) {
    vm += (master - vm) * .0005;
    ve += (effects - ve) * .0005;
    vs += (music - vs) * .0005;
    vn += (nature - vn) * .0005;
    const float inL = wet[i * 2], inR = wet[i * 2 + 1];
    tap[ti * 2] = inL;
    tap[ti * 2 + 1] = inR;
    float eL = 0, eR = 0;
    for (int q = 0; q < 5; q++) {
      eL += tap[((ti - TL[q]) & 8191) * 2] * TG[q];
      eR += tap[((ti - TR[q]) & 8191) * 2 + 1] * TG[q];
    }
    ti = (ti + 1) & 8191;
    float x[8], sum = 0;
    for (int q = 0; q < 8; q++) {
      const float d = line[q][li[q]];
      ld[q] += (d - ld[q]) * damp;
      x[q] = ld[q] * fb[q];
      sum += x[q];
    }
    sum *= .25f;
    for (int q = 0; q < 8; q++) {
      line[q][li[q]] = x[q] - sum + (q & 1 ? inR : inL) * .35f;
      if (++li[q] >= (int)line[q].size()) li[q] = 0;
    }
    const float tL = x[0] - x[2] + x[4] - x[6], tR = x[1] - x[3] + x[5] - x[7];
    // over the valley and back: late, dull, from the other side
    float vL = 0, vR = 0;
    {
      const int m = 96000;
      vale[vi * 2] = ech[i * 2];
      vale[vi * 2 + 1] = ech[i * 2 + 1];
      auto at = [&](int d, int c) { return vale[(size_t)((vi - d + m) % m) * 2 + c]; };
      const float a = at(23300, 1) * .5f + at(41700, 0) * .3f + at(67200, 1) * .18f,
                  b = at(27100, 0) * .5f + at(46900, 1) * .28f + at(71800, 0) * .16f;
      vd[0] += (a - vd[0]) * .09;
      vd[1] += (b - vd[1]) * .09;
      vL = (float)vd[0];
      vR = (float)vd[1];
      if (++vi >= m) vi = 0;
    }
    float o[2];
    const float fL = fx[i * 2] + eL * ear + tL * lev + vL, fR = fx[i * 2 + 1] + eR * ear + tR * lev + vR;
    duck += ((1 / (1 + dk)) - duck) * (dk > .05 ? .002 : .00006);
    const float dn = (float)duck;
    o[0] = (float)((fL * ve + ow[i * 2] * ve + na[i * 2] * vn * dn + mu[i * 2] * vs * (.35f + .65f * dn)) * vm);
    o[1] = (float)((fR * ve + ow[i * 2 + 1] * ve + na[i * 2 + 1] * vn * dn + mu[i * 2 + 1] * vs * (.35f + .65f * dn)) * vm);
    // the master looks five milliseconds ahead and leans back before a peak arrives
    const float pk = std::max(std::fabs(o[0]), std::fabs(o[1]));
    peak = std::max(pk, peak * .9994f);
    const double want = peak > .86f ? .86 / peak : 1;
    press += (want - press) * (want < press ? .02 : .00012);
    float* a = &ahead[(size_t)hi * 2];
    const float y0 = a[0], y1 = a[1];
    a[0] = o[0];
    a[1] = o[1];
    hi = (hi + 1) & 255;
    auto soft = [](float q) {
      const float m = std::fabs(q);
      return m < .8f ? q : std::copysign(.8f + .18f * std::tanh((m - .8f) / .18f), q);
    };
    out[i * 2] = soft(y0 * (float)press);
    out[i * 2 + 1] = soft(y1 * (float)press);
  }
}
// ---------------------------------------------------------------- the place: beds that swell and sink
void Audio::bed(const char* n, double g, double lp, const At& a, double r, double slew) {
  const auto i = streams.find(n);
  if (i == streams.end()) {
    if (g > 0) missing[std::string("bed ") + n]++;
    return;
  }
  Stream& s = i->second;
  s.want = (float)(g < .004 ? 0 : g);
  s.lpw = (float)clamp(lp, .02, 1);
  s.a = a;
  s.r = r;
  s.slew = (float)(1 / (slew * SR));
  s.loop = true;
  s.on = s.want > 0;
}
void Audio::ambience(double dt, double wind, double fire, double inside, double time) {
  if (!on) return;
  if ((quiet -= dt) < 0) {
    quiet = 1.5 + R() * 4;
    gustT = R();
  }
  gust += (gustT - gust) * std::min(1., dt * .5);
  const double in = clamp(inside), out = 1 - in, w = clamp(wind * (.72 + .5 * gust)), wood = clamp(mood.wood), st = clamp(mood.storm);
  {
    std::lock_guard<std::mutex> g(lock);
    const double shut = lrp(1, .16, in), leak = lrp(1, .5, in); // walls take the top off the weather, and most of its weight
    bed("bed_wind_open", (.34 + .66 * w) * (1 - .55 * wood) * (1 - .6 * st) * leak, shut);
    bed("bed_wind_trees", (.30 + 1.0 * w) * wood * (1 - .45 * st) * leak, shut);
    bed("bed_gale", st * (.85 + .6 * gust) * leak, shut * 1.1);
    bed("bed_wind_house", in * clamp(w * 1.3 - .12) * .55 + in * st * .35);
    bed("bed_night", mood.night * .16 * (1 - w) * out);
    bed("bed_shore", mood.shore * (.30 + .5 * w) * out + mood.shore * .06 * in, shut);
    bed("bed_river", mood.rush * .55 * lrp(1, .3, in), shut);
    bed("bed_room", in * .22 * (1 - .5 * st));
    bed("bed_cave", mood.cave * .4);
    bed("bed_snowfall", clamp(mood.snowing) * out * (1 - w) * .2);
    const At h{mood.blaze > 0, mood.hx, mood.hz};
    bed("bed_fire", mood.stove ? 0 : clamp(mood.blaze) * .62, 1, h, 15, .6);
    bed("bed_fire_big", mood.stove ? 0 : clamp(mood.blaze - 1) * .75, 1, h, 26, .8);
    bed("bed_stove", mood.stove ? clamp(mood.blaze) * .55 : 0, 1, h, 11, .6);
    (void)fire;
    const At c{mood.fry + mood.boil > 0, mood.fx, mood.fz};
    bed("bed_fry", mood.fry * .4, 1, c, 11, .3);
    bed("bed_boil", mood.boil * .4, 1, c, 10, .3);
    bed("bed_steam", mood.sauna * .5, 1, {}, 40, .5);
    // the room answers as the place does: dead in open snow, soft among trees, close under a roof, long in stone
    if (mood.cave > .5) room = {2.6, .30, .35, .5};
    else if (mood.sauna > .01) room = {.32, .16, .5, .6};
    else if (in > .5) room = {.55, .17, .45, .55};
    else room = {.5 + .7 * wood, .05 + .09 * wood, .62, .06 + .14 * wood};
  }
  life(dt, wind, inside);
  director(dt);
  (void)time;
}
/** what one hears when nothing happens: a tit in the birches, an owl, the lake singing under its lid, a beam that settles. And one's own heart */
void Audio::life(double dt, double wind, double inside) {
  auto round = [&](double lo, double hi) {
    const double a = R() * 6.283, d = lo + R() * (hi - lo);
    return At{true, lx + std::sin(a) * d, lz + std::cos(a) * d};
  };
  const double out = 1 - inside * .8;
  if (mood.title) return;
  if ((birdT -= dt) < 0) {
    birdT = 7 + R() * 16;
    const double q = R();
    if (war) birdT = 12;
    else if (mood.night > .55) {
      if (mood.ice > .3 && q < .5) cue("life.icesong", round(18, 44), out * mood.ice);
      else if (mood.wood > .25 && wind < .5) cue("life.owl", round(18, 40), out);
    } else if (wind < .5) {
      if (mood.wood > .2 && q < .55) cue("life.tit", round(6, 22), out);
      else if (mood.wood > .3 && q < .68) cue("life.woodpecker", round(20, 40), out);
      else if (q > .82) cue("life.raven", round(20, 48), out);
    }
    if (mood.wood > .3 && R() < (wind > .55 ? .6 : .12)) cue(R() < .5 ? "life.branch" : "life.snowdrop", round(7, 24), out);
  }
  if ((creakT -= dt) < 0) {
    creakT = 9 + R() * 22 / (.4 + wind);
    if (inside > .5) cue("life.beam", round(2, 5), .4 + wind * .6);
    else if (mood.ice > .5 && R() < .5) cue("life.icecreak", round(8, 26), mood.ice);
  }
  if (mood.hurt > 0 && (heartT -= dt) < 0) {
    heartT = 1.08 - .42 * mood.hurt;
    cue("life.heart", {}, .35 + .65 * mood.hurt);
  }
  if (mood.puff > 0 && (puffT -= dt) < 0) {
    puffT = 1.7;
    cue(throat == "man" ? "breath.man" : "breath.woman", {}, .4 + .6 * mood.puff, pitch);
  }
}
// ---------------------------------------------------------------- the score
void Audio::tune(const std::string& n, bool loop, double g) {
  const auto i = streams.find(n);
  if (i == streams.end()) {
    missing["music " + n]++;
    return;
  }
  Stream& s = i->second;
  if (s.v) {
    stb_vorbis_close(s.v);
    s.v = nullptr;
  }
  s.loop = loop;
  s.want = (float)g;
  s.now = loop ? 0 : (float)g;
  s.slew = 1.f / (float)(1.6 * SR);
  s.ended = false;
  s.on = true;
}
void Audio::hush(double secs) {
  if (piece.empty()) return;
  Stream& s = streams[piece];
  s.want = 0;
  s.slew = (float)(1 / (secs * SR * .3));
  s.on = false;
  piece.clear();
}
/** one piece, then quiet. Danger and battle come in layers that all run together, and only their loudness moves */
void Audio::director(double dt) {
  std::lock_guard<std::mutex> g(lock);
  static const char* const BEAST[4] = {"w_beast1", "w_beast2", "w_beast3", "w_beast4"};
  static const char* const GIANT[4] = {"w_giant1", "w_giant2", "w_giant3", "w_giant4"};
  static const char* const FEAR[2] = {"w_fear1", "w_fear2"};
  auto sync = [&](const char* const* l, int n, double rate) {
    for (int i = 0; i < n; i++) {
      const auto s = streams.find(l[i]);
      if (s == streams.end()) continue;
      Stream& q = s->second;
      if (q.v) {
        stb_vorbis_close(q.v);
        q.v = nullptr;
      }
      q.loop = true;
      q.on = true;
      q.now = 0;
      q.rate = rate;
      q.ended = false;
    }
  };
  auto level = [&](const char* const* l, int n, const double* w, double secs) {
    for (int i = 0; i < n; i++) {
      const auto s = streams.find(l[i]);
      if (s == streams.end()) continue;
      s->second.want = std::max(w[i] > 0 ? (float)w[i] : 0.f, w[i] < 0 ? 0.f : .0002f);
      s->second.slew = (float)(1 / (secs * SR * .35));
      if (w[i] < 0) s->second.on = false;
    }
  };
  if (war) {
    static const double KEY[5] = {1, .944, .891, 1.059, .971};
    if (!warWas || giantWas != giant) {
      hush(1.2);
      const double none[4] = {-1, -1, -1, -1};
      level(giant ? BEAST : GIANT, 4, none, 1.5);
      level(FEAR, 2, none, 1.5);
      fearG = 0;
      sync(giant ? GIANT : BEAST, 4, KEY[warKey % 5]);
      giantWas = giant;
    }
    const int n = giant ? war : war == 1 ? 2 : 3;
    double w[4];
    for (int i = 0; i < 4; i++) w[i] = i < n ? 1 : 0;
    level(giant ? GIANT : BEAST, 4, w, 1.4);
    warWas = war;
    rest = 14;
    return;
  }
  if (warWas) {
    const double none[4] = {-1, -1, -1, -1};
    level(BEAST, 4, none, 3);
    level(GIANT, 4, none, 3);
    warWas = 0;
  }
  const double fear = mood.title ? 0 : clamp((mood.danger - .45) * 2.2);
  if (fear > .05 && fearG <= 0) {
    hush(2);
    sync(FEAR, 2, 1);
  }
  if (fear > .05 || fearG > 0) {
    fearG = fear > .05 ? 1 : 0;
    const double w[2] = {fear > .05 ? .85 * fear : -1, fear > .75 ? .8 : fear > .05 ? 0 : -1};
    level(FEAR, 2, w, fear > .05 ? 2.5 : 4);
    if (fear > .05) {
      rest = std::max(rest, 12.);
      return;
    }
  }
  if (mood.title != wasTitle) {
    wasTitle = mood.title;
    hush(2);
    rest = mood.title ? 1 : 9;
  }
  if (!piece.empty()) {
    Stream& s = streams[piece];
    if (s.ended || !s.on) {
      piece.clear();
      rest = mood.title ? 5 : 45 + R() * 75;
    } else if (mood.storm > .6 && piece != "m_storm" && piece != "m_cosy1" && piece != "m_cosy2") hush(4), rest = 3;
    return;
  }
  if ((rest -= dt) > 0) return;
  std::vector<const char*> l;
  if (mood.title) l = {"m_title"};
  else if (mood.storm > .55 && !mood.cosy) l = {"m_storm"};
  else if (mood.asleep) l = {"m_cosy2"};
  else if (mood.cosy > .5) l = {"m_cosy1", "m_cosy2", "m_cosy1"};
  else if (mood.night > .55) l = {"m_night1", "m_night2"};
  else l = {"m_day1", "m_day2"};
  std::string n = l[(size_t)ifloor(R() * l.size()) % l.size()];
  if (n == lastPiece && l.size() > 1 && !mood.title)
    for (const char* q : l)
      if (n != q) {
        n = q;
        break;
      }
  lastPiece = piece = n;
  tune(n, false, 1);
  if (!streams.count(n)) {
    piece.clear();
    rest = 60;
  }
}
// ---------------------------------------------------------------- throats, feet, and the rest
Throat throatOf(const std::string& c) {
  static const std::unordered_map<std::string, Throat> T{{"wolf", {"wolf", 1}},
                                                         {"ghostwolf", {"wolf", .82}},
                                                         {"ulvunge", {"wolf", 1.12}},
                                                         {"grabein", {"wolf", .74}},
                                                         {"fenrir", {"wolf", .46}},
                                                         {"dog", {"dog", 1}},
                                                         {"fox", {"fox", 1}},
                                                         {"arcticfox", {"fox", 1.12}},
                                                         {"bear", {"bear", 1}},
                                                         {"slagbjorn", {"bear", .9}},
                                                         {"polarbear", {"bear", .86}},
                                                         {"iceking", {"bear", .74}},
                                                         {"brakar", {"bear", .64}},
                                                         {"moose", {"bull", 1}},
                                                         {"kingmoose", {"bull", .8}},
                                                         {"muskox", {"bull", .82}},
                                                         {"marebukk", {"bull", .62}},
                                                         {"eldgrim", {"fire", 1}},
                                                         {"reindeer", {"deer", .9}},
                                                         {"reddeer", {"deer", .84}},
                                                         {"roedeer", {"deer", 1.2}},
                                                         {"fjordhorse", {"horse", 1}},
                                                         {"goat", {"goat", 1}},
                                                         {"sheep", {"sheep", 1}},
                                                         {"boar", {"boar", 1}},
                                                         {"storgalten", {"boar", .62}},
                                                         {"badger", {"boar", 1.6}},
                                                         {"lynx", {"cat", 1}},
                                                         {"solvgaupa", {"cat", .8}},
                                                         {"wolverine", {"cat", .78}},
                                                         {"jervmor", {"cat", .6}},
                                                         {"marten", {"small", .9}},
                                                         {"stoat", {"small", 1.1}},
                                                         {"otter", {"small", .8}},
                                                         {"beaver", {"small", .7}},
                                                         {"squirrel", {"small", 1.3}},
                                                         {"lemming", {"small", 1.5}},
                                                         {"hare", {"small", 1.2}},
                                                         {"seal", {"seal", 1.15}},
                                                         {"walrus", {"walrus", 1}},
                                                         {"gammeltann", {"walrus", .66}},
                                                         {"troll", {"troll", 1}},
                                                         {"dovregubben", {"troll", .74}},
                                                         {"steintuss", {"troll", 1.1}},
                                                         {"tusse", {"troll", 1.5}},
                                                         {"hrimgrim", {"giant", 1.15}},
                                                         {"jutul", {"giant", .8}},
                                                         {"draugen", {"ghost", .8}},
                                                         {"drowned", {"ghost", 1}},
                                                         {"myrdraug", {"ghost", .7}},
                                                         {"haugbui", {"ghost", .9}},
                                                         {"haugling", {"ghost", 1.1}},
                                                         {"gjenganger", {"ghost", 1.3}},
                                                         {"vinterkongen", {"ghost", .72}},
                                                         {"huldra", {"witch", .7}},
                                                         {"huldraskygge", {"witch", 1}},
                                                         {"skadi", {"woman", .92}},
                                                         {"ulvhedin", {"man", .8}},
                                                         {"fossegrim", {"wyrm", 1.3}},
                                                         {"lindorm", {"wyrm", 1}},
                                                         {"nidhogg", {"wyrm", .8}},
                                                         {"midgardsorm", {"wyrm", .55}},
                                                         {"garm", {"wolf", .56}},
                                                         {"warg", {"wolf", .7}},
                                                         {"elkhound", {"dog", .92}},
                                                         {"ratatosk", {"small", .7}},
                                                         {"helhest", {"horse", .58}},
                                                         {"wisent", {"bull", .74}},
                                                         {"cat", {"cat", 1.7}},
                                                         {"forestcat", {"cat", 1.8}},
                                                         {"puffin", {"bird", 1.5}},
                                                         {"crane", {"bird", .75}},
                                                         {"hen", {"bird", 1.7}},
                                                         {"kid", {"goat", 1.4}},
                                                         {"kraken", {"deep", 1}},
                                                         {"krakenarm", {"deep", 1.5}},
                                                         {"nattravn", {"bird", .55}},
                                                         {"hraesvelg", {"bird", .42}},
                                                         {"eagle", {"bird", 1.3}},
                                                         {"snowyowl", {"bird", 1}},
                                                         {"swan", {"bird", .6}},
                                                         {"edderdronning", {"bug", .7}},
                                                         {"frostspider", {"bug", 1.2}},
                                                         {"kongekrabbe", {"bug", .5}},
                                                         {"krabbunge", {"bug", 1}}};
  const auto i = T.find(c);
  return i == T.end() ? Throat{"", 1} : i->second;
}
const char* hideOf(const std::string& c) {
  for (const char* q : {"troll", "dovregubben", "steintuss", "tusse", "jutul"})
    if (c == q) return "stonehit";
  for (const char* q : {"draugen", "drowned", "haugbui", "haugling", "gjenganger", "myrdraug", "vinterkongen"})
    if (c == q) return "bonehit";
  for (const char* q : {"kongekrabbe", "krabbunge", "edderdronning", "frostspider", "lindorm"})
    if (c == q) return "shellhit";
  for (const char* q : {"hrimgrim", "iceking"})
    if (c == q) return "icehit";
  return "flesh";
}

void Audio::cry(const std::string& who, const char* what, At a, double g, double r, double delay) {
  const bool me = who == "hero";
  const Throat t = me ? Throat{throat.c_str(), pitch} : throatOf(who);
  if (!*t.kind || !on) return;
  double now;
  {
    std::lock_guard<std::mutex> q(lock);
    now = clock;
  }
  double& w = last[who + what];
  if (now + delay - w < (what[0] == 'p' ? .32 : .5) && w > 0) return;
  w = now + delay;
  (void)r;
  cue(std::string("voice.") + t.kind + "." + what, a, g, t.pitch * (me ? 1 : .97 + .06 * R()), delay);
}
void Audio::cry(const std::string& who, const char* what, double x, double z, double g, double r, double delay) {
  cry(who, what, At{true, x, z}, g, r, delay);
}
void Audio::tread(const std::string& k, double x, double z, bool run) {
  const At a{true, x, z};
  static const std::unordered_map<std::string, double> HOOF{{"moose", .8},      {"reindeer", .5}, {"reddeer", .55}, {"roedeer", .34},
                                                            {"muskox", .85},    {"sheep", .26},   {"goat", .3},     {"boar", .4},
                                                            {"fjordhorse", .9}, {"nokk", 1},      {"eldokse", 1.1}, {"wisent", .9}},
      PAW{{"wolf", .4}, {"bear", .9},     {"polarbear", 1}, {"lynx", .24}, {"wolverine", .3},
          {"dog", .26}, {"elkhound", .3}, {"fox", .16},     {"walrus", 1}, {"seal", .45}};
  if (k == "troll") cue("tread.giant", a);
  else if (auto i = HOOF.find(k); i != HOOF.end()) cue("tread.hoof", a, i->second * (run ? 1.25 : .7), i->second > .7 ? .84 : 1.12);
  else if (auto p = PAW.find(k); p != PAW.end()) cue(p->second > .8 ? "tread.heavy" : "tread.paw", a, p->second * (run ? 1.3 : .7));
}
void Audio::step(const std::string& s, double x, double z, bool run) {
  cue("step." + s, At{true, x, z}, run ? 1.3 : .85, run ? 1.05 : .97);
}
void Audio::play(const std::string& k) { sound(k, {}, J()); }
void Audio::play(const std::string& k, double x, double z, const J& m) { sound(k, {true, x, z}, m); }
/** what happened, turned into the cue that tells it: what struck, what was struck, how hard, how big */
void Audio::sound(const std::string& k, At a, const J& m) {
  if (!on) return;
  const At me;
  const std::string& who = m["k2"].isStr() ? m["k2"].str() : m["who"].str();
  const bool big = (bool)m["big"], cryer = *throatOf(who).kind != 0;
  const std::string& i = m["i"].str();
  const double num = m["n"].num();
  auto arm = [&] {
    return armed == "sword" || armed == "knife" || armed == "axe"                                           ? "blade"
           : armed == "club" || armed == "maul" || armed == "hammer" || armed == "pan" || armed == "shovel" ? "blunt"
           : armed == "spear"                                                                               ? "pierce"
                                                                                                            : "fist";
  };
  if (k == "hit") {
    const char* h = hideOf(who);
    const double q = clamp(.5 + num * .008, .5, 1.1);
    if (std::strcmp(h, "flesh")) cue(std::string("hit.") + h, a, q);
    else cue(std::string("hit.") + arm(), a, q);
    if (armed == "pan") cue("hit.pan", a, q);
    if (m["b"].num()) cry(who, "pain", a, .5 + .3 * q, 60, .03);
    return;
  }
  if (k == "die") {
    cue("bodyfall", a, .8, 1, .35);
    return;
  }
  if (k == "growl" && cryer) return cry(who, "growl", a, .9, 50);
  if (k == "roar" && cryer) {
    cry(who, "roar", a, big ? 1.25 : .9, big ? 150 : 100);
    if (big) cue("roar.weight", a);
    return;
  }
  if (k == "hurt") {
    cue("hit.me", a);
    cry("hero", "pain", a, .8, 40, .04);
    return;
  }
  if (k == "land")
    return cue(i == "icicle" || i == "ice" || i == "frost" ? "land.ice"
               : i == "fire"                               ? "land.fire"
               : i == "wave" || i == "ink"                 ? "land.water"
               : i == "rock" || i == "bone"                ? "land.rock"
                                                           : "land.earth",
               a);
  if (k == "tele") {
    const double t = std::max(.25, m["t"].num());
    return cue("tele", a, 1, clamp(1.4 / t, .6, 2.2));
  }
  if (k == "pose") {
    const double t = m["t"].num(), rr = m["r"].num();
    if (R() < .8) cry(who, "attack", a, .8 + .15 * std::min(3., rr), 90, std::max(0., t * .35));
    return cue(rr > 1.2 ? "swing.giant" : rr > .6 ? "swing.heavy" : "swing.light", a, 1, 1, std::max(0., t * .75));
  }
  if (k == "lunge") {
    const double rr = m["r"].num();
    cry(who, "attack", a, .7 + .2 * std::min(1.5, rr), 60);
    return cue(rr > .7 ? "swing.heavy" : "swing.light", a, .7, 1, .12);
  }
  if (k == "breath") return cue(i == "fire" ? "breath.fire" : i == "frost" ? "breath.frost" : "breath.poison", a);
  if (k == "arrow") {
    const std::string& w = m["w"].str();
    return cue(w == "crossbow" || w == "handbow" || w == "arbalest" || w == "fossebow" || w == "repeater" ? "shot.crossbow"
               : w == "flaregun"                                                                          ? "shot.flare"
               : w == "sling"                                                                             ? "shot.sling"
               : w == "bow" || w == "longbow" || w == "huldrabow" || w == "moonbow" || m["v"].num() > 22  ? "shot.bow"
                                                                                                          : "shot.throw",
               a, 1, w == "longbow" ? .9 : 1);
  }
  if (k == "arrowend") return cue(m["f"].num() ? "arrow.flesh" : m["w"].num() ? "arrow.wood" : "arrow.snow", a);
  if (k == "steam") return cue("steam", a, clamp(m["n"].num(.3) * 2.6, .4, 1.1));
  if (k == "whisk") return cue("whisk", a, .7 + .4 * m["q"].num());
  if (k == "served") {
    cue("served", a);
    if (m["v"].num() > 1) cue("ding", me, .6);
    return;
  }
  if (k == "lid" || k == "lidshut") {
    const std::string& t = m["t"].str();
    const char* w = t == "basket" ? "basket" : t == "ironchest" || t == "bigcrate" ? "iron" : "wood";
    return cue(k + "." + w, a, 1, t == "nightstand" ? 1.15 : 1);
  }
  if (k == "swing")
    return cue(armed == "maul" || armed == "axe" || armed == "pick" || armed == "hammer" || armed == "club" ? "swing.heavy"
               : armed == "sword" || armed == "knife"                                                       ? "swing.blade"
                                                                                                            : "swing.light",
               me, .6, armed == "knife" ? 1.2 : 1);
  if (k == "gasp") return cue(throat == "man" ? "breath.man" : "breath.woman", me, 1, pitch);
  if (k == "leg" || k == "bigleg") return cue("leg", a, k == "leg" ? .5 : 1, k == "leg" ? 1.4 : .9);
  if (k == "stagger") {
    cue("stagger", a);
    return cry(who, "pain", a, 1.2, 90, .05);
  }
  if (k == "phase") {
    cry(who, "roar", a, 1.4, 150);
    return cue("phase", a);
  }
  if (k == "fallen") {
    cry(who, "death", a, 1.2, 160);
    return cue("fallen", a);
  }
  if (k == "loose")
    return cue(i == "note" ? "loose.note" : i == "fire" ? "loose.fire" : i == "ice" || i == "shaft" ? "loose.ice" : "loose.any", a);
  if (k == "crack") return cue("crack", a, .7 + num * .4);
  if (k == "howl") return cue(who == "fox" ? "howl.fox" : "howl", a, 1, who == "fenrir" ? .55 : who == "garm" ? .62 : 1);
  if (starts(k, "hold")) return cue("hold", me, .7 + .1 * (k.back() - '1'), std::pow(2, (k.back() - '1') * 2 / 12.));
  if (starts(k, "call")) return cue("call." + k.substr(4), a);
  if (k == "music") {
    const auto s = streams.find("m_fiddle");
    if (s != streams.end()) {
      std::lock_guard<std::mutex> g(lock);
      if (s->second.want < .01) {
        tune("m_fiddle", false, .8);
        s->second.a = a;
        s->second.r = 46;
        s->second.bus = Fx;
      }
    }
    return;
  }
  if (k == "homeward") return;
  if (k == "door" && m.has("n") && !num) return cue("doorshut", a);
  cue(k, a);
}
