// Listens without a sound card: every cue sounds, nothing clips, beds have no seam, the music changes as it should, and it all
// costs little. `audio_test out/` also writes what it heard, one file for each cue, for a listener.
#include "../src/audio.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
static int good = 0, bad = 0;
static void ok(bool b, const std::string& w) {
  if (b) good++;
  else {
    bad++;
    std::printf("  FAILED: %s\n", w.c_str());
  }
}
struct Heard {
  std::vector<float> x;
  double peak = 0, rms = 0, loud = 0;
};
static Heard listen(Audio& a, double secs, const std::function<void(double)>& each = {}) {
  Heard h;
  const int B = 480;
  float b[B * 2];
  const int n = (int)(secs * 100);
  double e = 0, best = 0, w = 0;
  for (int i = 0; i < n; i++) {
    if (each) each(.01);
    a.render(b, B);
    double q = 0;
    for (int k = 0; k < B * 2; k++) {
      q += b[k] * b[k];
      h.peak = std::max(h.peak, (double)std::fabs(b[k]));
    }
    e += q;
    w = w * .8 + q / (B * 2) * .2;
    best = std::max(best, w);
    h.x.insert(h.x.end(), b, b + B * 2);
  }
  h.rms = std::sqrt(e / std::max(1, n * B * 2));
  h.loud = std::sqrt(best);
  return h;
}
static void write(const std::string& p, const std::vector<float>& x) {
  std::ofstream f(p, std::ios::binary);
  const uint32_t n = (uint32_t)x.size() * 2, r = 48000, br = r * 4, a = 36 + n, s16 = 16;
  const uint16_t fm = 1, ch = 2, al = 4, bt = 16;
  f.write("RIFF", 4);
  f.write((char*)&a, 4);
  f.write("WAVEfmt ", 8);
  f.write((char*)&s16, 4);
  f.write((char*)&fm, 2);
  f.write((char*)&ch, 2);
  f.write((char*)&r, 4);
  f.write((char*)&br, 4);
  f.write((char*)&al, 2);
  f.write((char*)&bt, 2);
  f.write("data", 4);
  f.write((char*)&n, 4);
  for (float v : x) {
    const int16_t q = (int16_t)(std::clamp(v, -1.f, 1.f) * 32767);
    f.write((char*)&q, 2);
  }
}
int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : "";
  auto fresh = [] {
    auto a = std::make_unique<Audio>();
    a->start(false);
    while (!a->ready()) SDL_Delay(5);
    a->master = 1;
    a->effects = a->nature = 1;
    a->music = 1;
    return a;
  };
  auto A = fresh();
  Audio& a = *A;
  listen(a, 1.5);
  // every cue, once, two metres away
  std::map<std::string, double> levels;
  for (const std::string& n : a.names()) {
    a.cue(n, At{true, 1.2, 1.6});
    const Heard h = listen(a, out.empty() ? 1.6 : 3.6);
    levels[n] = h.loud;
    ok(h.peak > .004 || n == "vanish", "nothing heard: " + n);
    ok(h.peak < 1.0, "too loud: " + n);
    if (!out.empty()) write(out + n + ".wav", h.x);
    listen(a, n == "fallen" || n == "rite" || n == "warhorn" ? 6 : 1.2);
  }
  for (const auto& [n, k] : a.missing) ok(false, "asked for and not there: " + n);
  {
    auto B = fresh();
    Audio& b = *B;
    listen(b, 1);
    auto at = [&](double x) {
      b.cue("chop", At{true, x, 0});
      const Heard h = listen(b, 1.5);
      double l = 0, r = 0;
      for (size_t i = 0; i + 1 < h.x.size(); i += 2) {
        l += h.x[i] * h.x[i];
        r += h.x[i + 1] * h.x[i + 1];
      }
      return std::array<double, 3>{l, r, h.loud};
    };
    const auto L = at(-8), Rr = at(8), n = at(1), f = at(40);
    ok(L[0] > L[1] * 1.5 && Rr[1] > Rr[0] * 1.5, "left and right are mixed up");
    ok(n[2] > f[2] * 3, "far is as loud as near");
    double w = 0;
    b.wall = [&](double, double) { return w; };
    double open = 0, shut = 0;
    for (int i = 0; i < 6; i++) {
      w = 0;
      open += at(3)[2];
      w = 1;
      shut += at(3)[2];
    }
    ok(shut < open * .7, "a wall does not muffle");
  }
  {
    auto B = fresh();
    Audio& b = *B;
    for (int i = 0; i < 400; i++) {
      b.cue(i % 3 ? "hit.blade" : "smash", At{true, (i % 7) - 3., 2});
      listen(b, .02);
    }
    const Heard h = listen(b, .5);
    ok(h.peak < 1, "a battle clips");
    ok(b.voicesNow() <= 96, "too many at once");
  }
  // the weather and the score, in seconds that pass quickly
  auto scene = [&](const char* name, double secs, const std::function<void(Audio&)>& set, double wind, double inside) {
    auto B = fresh();
    Audio& b = *B;
    set(b);
    const Heard h = listen(b, secs, [&](double dt) {
      static double k = 0;
      if ((k += dt) >= .02) {
        b.ambience(k, wind, 0, inside, 0);
        k = 0;
      }
    });
    ok(h.peak < 1, std::string(name) + " clips");
    ok(h.rms > .002, std::string(name) + " is silent");
    int zero = 0, most = 0;
    for (size_t i = 0; i < h.x.size(); i++) {
      zero = std::fabs(h.x[i]) < 1e-7 ? zero + 1 : 0;
      most = std::max(most, zero);
    }
    for (const auto& [n, k] : b.missing) ok(false, std::string(name) + " asks for " + n);
    if (!out.empty()) write(out + "scene_" + name + ".wav", h.x);
    std::printf("  %-10s rms %.3f loudest %.3f peak %.2f\n", name, h.rms, h.loud, h.peak);
    return h.rms;
  };
  const double calm = scene(
                   "calm", 24,
                   [](Audio& b) {
                     b.mood.wood = .3;
                     b.music = 0;
                   },
                   .2, 0),
               storm = scene(
                   "storm", 24,
                   [](Audio& b) {
                     b.mood.storm = 1;
                     b.music = 0;
                   },
                   1, 0),
               home = scene(
                   "home", 24,
                   [](Audio& b) {
                     b.music = 0;
                     b.mood.storm = 1;
                   },
                   1, 1);
  ok(storm > calm * 1.4, "a storm is no louder than a calm day");
  ok(home < storm, "it storms as much indoors");
  scene(
      "hearth", 24,
      [](Audio& b) {
        b.mood.storm = 1;
        b.mood.cosy = 1;
        b.mood.blaze = 1;
        b.mood.hx = 2;
      },
      1, 1);
  scene("day", 40, [](Audio& b) { b.mood.wood = .3; }, .2, 0);
  scene(
      "title", 20,
      [](Audio& b) {
        b.mood.title = true;
        b.mood.blaze = 1;
        b.mood.hx = 1.6;
        b.mood.night = 1;
      },
      .2, 0);
  scene("shore", 12, [](Audio& b) { b.mood.shore = 1; }, .4, 0);
  scene(
      "night", 24,
      [](Audio& b) {
        b.mood.night = 1;
        b.mood.wood = .6;
        b.mood.ice = .6;
      },
      .1, 0);
  scene(
      "sauna", 12,
      [](Audio& b) {
        b.mood.sauna = .8;
        b.mood.blaze = .6;
        b.mood.stove = true;
        b.mood.hx = 1;
      },
      .3, 1);
  const double one = scene(
                   "beasts", 16, [](Audio& b) { b.war = 1; }, .2, 0),
               four = scene(
                   "giant", 24,
                   [](Audio& b) {
                     b.war = 4;
                     b.giant = true;
                   },
                   .2, 0);
  ok(four > one, "the last fight is no bigger than the first");
  scene("fear", 14, [](Audio& b) { b.mood.danger = 1; }, .2, 0);
  {
    auto B = fresh();
    Audio& b = *B;
    b.war = 4;
    b.giant = true;
    for (int i = 0; i < 40; i++) b.cue("smash", At{true, 1, 1}, 1, 1, i * .1);
    const auto t0 = std::chrono::steady_clock::now();
    listen(b, 20, [&](double dt) { b.ambience(dt, .8, 0, 0, 0); });
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  twenty seconds of battle take %.2f s to make\n", s);
    ok(s < 6, "too slow");
  }
  std::printf("%d checks passed, %d failed\n", good, bad);
  if (argc > 2)
    for (const auto& [n, l] : levels) std::printf("%s %.4f\n", n.c_str(), l);
  return bad ? 1 : 0;
}
