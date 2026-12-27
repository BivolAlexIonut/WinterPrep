/** All sound is made here as it plays: wind, fire, steps, tools, animals and a slow score that never repeats. */
#pragma once
#include "json.h"
#include "util.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <array>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
/** where a sound comes from; without a place it is simply heard */
struct At { bool on = false; double x = 0, z = 0; };
class Audio {
public:
  double master = .8, music = .55, effects = .9; struct { double night = 0, danger = 0, cosy = 0, storm = 0; /** what is round about: woods, water that laps, thick ice, a pan or a pot at work, and how bad one feels */ double wood = 0, shore = 0, ice = 0, fry = 0, boil = 0, hurt = 0, puff = 0; double fx = 0, fz = 0; } mood; /** a fight: 0 none, 1 beasts, 2 to 4 something great and how angry it is; and which one, for the key it is in */ int war = 0; uint32_t warKey = 0; /** what the player holds, and whose voice they have */ std::string armed, throat = "man"; double pitch = 1;
  /** a creature opens its mouth: attack, pain, roar, death, growl */ void cry(const std::string& who, const char* what, double x, double z, double g, double r = 60, double delay = 0); /** a heavy or a light foot */ void tread(const std::string& kind, double x, double z, bool run); ~Audio(); bool start(); void listener(double x, double z, double yaw) { lx = x; lz = z; ly = yaw; } void ambience(double dt, double wind, double fire, double inside, double time); void step(const std::string& s, double x, double z, bool run); void play(const std::string& k); void play(const std::string& k, double x, double z, const J& m = J());
  /** fills `n` stereo frames; public so tests can listen */ void render(float* out, int n);
private:
  enum Wave : uint8_t { Sine, Tri, Saw, Square, Noise, Tape }; enum Pass : uint8_t { None, Low, Band, High }; 
  struct Voice { Wave w; Pass pass; bool tune; double t0, dur, f0, f1, g, att, q, wet, pl, pr, ph, end; float z1 = 0, z2 = 0; uint32_t seed; const std::vector<int16_t>* pcm = nullptr; }; struct Loop { Pass pass; double f, ft, q, g, gt; float z1 = 0, z2 = 0; uint32_t seed; };
  bool place(const At& a, double r, double g, double& pl, double& pr) const; void add(Voice v); void n(double dur, Pass p, double f, double g, double q = 1, At a = {}, double f2 = 0, double r = 34, double delay = 0); void o(Wave w, double f, double f2, double dur, double g, At a = {}, double r = 34, double delay = 0, double att = .005, double wet = 0); void note(int midi, double when, double g, double dur, Wave w, double att, double wet); void score(); void battle(); void life(double dt, double wind, double inside); void clip(const std::string& name, double g, At a = {}, double r = 34, double pitch = 1, double delay = 0, double wet = .12, bool music = false, double dull = 1); void cry(const std::string& who, const char* what, At a, double g, double r, double delay = 0); std::unordered_map<std::string, std::array<std::unique_ptr<std::vector<int16_t>>, 2>> bank; std::mutex shelf; std::thread maker; std::atomic<bool> stop{false}; std::unordered_map<std::string, double> last; double beatT = -1, warG = 0, birdT = 6, heartT = 0, puffT = 0, fryT = 0, surfT = 0; int beatN = 0, warWas = 0; void fiddle(At a); void sound(const std::string& k, At a, const J& m);
  static void SDLCALL pull(void* me, SDL_AudioStream* s, int need, int total); SDL_AudioStream* stream = nullptr; std::mutex lock; std::vector<Voice> voices, fresh; Loop loops[3]; double lx = 0, lz = 0, ly = 0, clock = 0, next = 2, crackT = 0; Rng R{(uint32_t)SDL_GetTicks() + 17}; std::vector<float> comb[2][6], all[2][2]; int ci[2][6] = {}, ai[2][2] = {}; float damp[2][6] = {}; double vm = 0, ve = 0, vs = 0, squash = 1;
};
