/** Everything one hears. Recorded takes from the bank, chosen and shaped by a table of cues; beds that loop; music in
 *  layers; a room that answers, walls that muffle, and a master that never clips. */
#pragma once
#include "json.h"
#include "util.h"
#include <SDL3/SDL.h>
#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
/** where a sound comes from; without a place it is simply heard */
struct At {
  bool on = false;
  double x = 0, z = 0;
};
/** which throat a creature has, and how much higher or lower than usual it speaks */
struct Throat {
  const char* kind;
  double pitch;
};
Throat throatOf(const std::string& creature);
/** what a blow meets: flesh, stone, bone, shell, ice */ const char* hideOf(const std::string& creature);
struct stb_vorbis;
class Audio {
  public:
  double master = .8, music = .55, effects = .9, nature = .8;
  struct Mood {
    double
        night = 0,
        danger = 0, cosy = 0,
        storm =
            0; /** what is round about: woods, water that laps, water that runs, thick ice, a pan or a pot at work, and how bad one feels */
    double wood = 0, shore = 0, rush = 0, ice = 0, fry = 0, boil = 0, hurt = 0, puff = 0, sauna = 0, cave = 0, snowing = 0;
    double fx = 0, fz = 0; /** the nearest fire: where, how big */
    double hx = 0, hz = 0, blaze = 0;
    bool title = false, asleep = false, stove = false;
  } mood;
  /** a fight: 0 none, 1 beasts, 2 to 4 something great and how angry it is; and which one, for the key it is in */ int war = 0;
  bool giant = false;
  uint32_t warKey = 0;
  /** what the player holds, and whose voice they have */ std::string armed, throat = "man";
  double pitch = 1;
  /** how much of a wall stands between the listener and a place, 0 to 1 */ std::function<double(double, double)> wall;
  ~Audio(); /** opens the sound card; without one (`device` false) only render() makes it run */
  bool start(bool device = true);
  void listener(double x, double z, double yaw);
  void ambience(double dt, double wind, double fire, double inside, double time);
  /** a creature opens its mouth: attack, pain, roar, death, growl */ void cry(const std::string& who, const char* what, double x, double z,
                                                                               double g, double r = 60,
                                                                               double delay = 0); /** a heavy or a light foot */
  void tread(const std::string& kind, double x, double z, bool run);
  void step(const std::string& s, double x, double z, bool run);
  void play(const std::string& k);
  void play(const std::string& k, double x, double z, const J& m = J());
  /** fills `n` stereo frames; public so tests can listen */ void render(
      float* out, int n); /** for tests: everything is decoded; the names in the table; names asked for that it does not have */
  bool ready() const { return done; }
  std::vector<std::string> names() const;
  std::map<std::string, int> missing;
  const J& table() const { return doc; }
  size_t voicesNow() const { return voices.size(); }
  /** a cue from the table, at a place */ void cue(const std::string& name, At a = {}, double g = 1, double pitch = 1, double delay = 0);

  private:
  enum Bus : uint8_t { Fx, Nature, Music, Own };
  struct Take {
    std::vector<int16_t> pcm;
    int ch = 1;
    int n = 0;
  };
  struct Clip {
    std::vector<Take> t;
    double g = 1;
    int last = -1;
  };
  struct Layer {
    std::string c;
    double g = 1, p0 = 1, p1 = 1, d = 0, d1 = 0, r = 36, w = .15, lp = 1, prob = 1, e = 0;
    Bus bus = Fx;
  };
  struct Cue {
    std::vector<Layer> l;
    double cool = 0, duck = 0, at = -9;
    int most = 6;
  };
  struct Voice {
    const Take* t;
    double pos, rate, t0;
    At a;
    double r, g;
    float lp, wet, echo, l = 0, rr = 0, z1 = 0, z2 = 0, z3 = 0, z4 = 0;
    Bus bus;
    bool fresh = true;
    uint32_t cue;
  };
  struct Stream {
    const uint8_t* d = nullptr;
    int len = 0;
    stb_vorbis* v = nullptr;
    double g = 1;
    float now = 0, want = 0, slew = .00004f, lp = 1, lpw = 1, z[4] = {};
    At a;
    double r = 40;
    Bus bus = Nature;
    bool loop = true, on = false, ended = false;
    double rate = 1, frac = 0;
    std::vector<float> fifo;
    size_t at = 0;
  };
  void load();
  bool pull(Stream& s, float* out, int n);
  void bed(const char* n, double g, double lp = 1, const At& a = {}, double r = 40, double slew = 1.2);
  void tune(const std::string& n, bool loop, double g);
  void hush(double secs);
  void director(double dt);
  void life(double dt, double wind, double inside);
  void cry(const std::string& who, const char* what, At a, double g, double r, double delay = 0);
  void sound(const std::string& k, At a, const J& m);
  double here(const At& a, double r, double& l, double& rr, double& far) const;
  J doc;
  std::unordered_map<std::string, Clip> bank;
  std::unordered_map<std::string, Cue> cues;
  std::map<std::string, Stream> streams;
  std::atomic<bool> stop{false}, done{false};
  std::thread maker;
  std::mutex lock, shelf;
  SDL_AudioStream* out_ = nullptr;
  bool on = false;
  static void SDLCALL feed(void* me, SDL_AudioStream* s, int need, int total);
  std::vector<Voice> voices, fresh;
  double lx = 0, lz = 0, ly = 0, clock = 0;
  std::unordered_map<std::string, double> last;
  Rng R{(uint32_t)SDL_GetTicks() + 17};
  // the room: eight lines that feed each other, a few first echoes, and the far side of the valley
  struct Room {
    double t60 = .5, level = .1, damp = .4, early = .3;
  } room, roomNow;
  std::vector<float> line[8], tap, vale;
  int li[8] = {}, ti = 0, vi = 0;
  float ld[8] = {}, vd[2] = {};
  double gust = .5, gustT = .5, vm = 0, ve = 0, vs = 0, vn = 0, duck = 1, duckFx = 0, press = 1;
  std::vector<float> ahead;
  int hi = 0;
  float peak = 0;
  // who leads the music
  std::string piece, lastPiece;
  double rest = 6, pieceG = 0, birdT = 6, heartT = 0, puffT = 0, surfT = 0, creakT = 9, boilT = 0, quiet = 0, crackT = 1;
  int warWas = 0;
  bool giantWas = false;
  double warOut = 0, warHold = 0, fearG = 0;
  bool wasTitle = false;
};
