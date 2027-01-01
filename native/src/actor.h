/** One moving body: a skeleton, its clips in layers, its clothes and what it holds.
 *  Legs follow the speed over ground, arms carry and strike on top of that, feet are set down on the real ground,
 *  and hair, scarves, capes and tails trail behind by themselves. */
#pragma once
#include "render.h"
class Actor {
  public:
  Rig& rig;
  Str kind, cur, held;
  Stack gearS;
  V3 pos;
  double yaw = 0, pitch = 0, scale = 1; /** leaning into a turn on the wing, and whether the wings are held still */
  double roll = 0;
  bool glide = false; /** feet drawn up under the tail */
  double tuck = 0;
  bool visible = true, seen = false;
  double flash = 0, tall = 1, wide = 1;
  V3 tint{1};       /** seen better than the night would allow */
  double lift = 1;  /** how much snow lies on hat and shoulders */
  double snowy = 0; /** so large that it must not hide the player */
  bool see = false;
  explicit Actor(const Str& kind, const Str& npc = "");
  /** metres gone on skis, for the swing of the poles */ double slide = 0;
  /** bent under too much: slower, longer steps */ double burden = 0; /** which foot is down, counted up through the stride */
  int footfall() const { return (int)(phase * 2 + .15) % 2; }
  bool stepping() const { return legsW > .4; }
  /** whole-body clip. "walk", "trot", "run", "wade" and "sneak" are one thing: gaits, mixed by speed and always in step */
  void play(const Str& n, double fade = .16, double speed = 1, bool restart = false);
  double dur(const Str& n) const {
    const int c = rig.clip(n);
    return c < 0 ? 1 : rig.clips[c].dur;
  }
  /** how things are carried: arms only. Empty lets the arms swing */
  void carry(const Str& n,
             bool shield = false); /** one blow or throw, stretched to last `secs`; the legs join in when they have nothing else to do */
  void strike(const Str& n, double secs); /** a drawn bow, 0..1; below zero lets go */
  void drawTo(double k);                  /** breaks off the blow */
  void halt() { sk.on = false; }
  bool striking() const { return sk.on; } /** sits: a blow is for the arms alone */
  bool seated = false;
  /** what happened to the body since the last frame */
  void moved(double vx, double vz, double dt);
  void lookAt(double yaw, double pitch) {
    lkY = yaw;
    lkP = pitch;
  }
  void jolt(double x, double z) {
    fvx += x;
    fvz += z;
  }
  /** height of whatever one stands on; without it feet stay on a flat floor */
  std::function<double(double, double)> ground;
  void dress(const Outfit& o, int logs, bool skis, int bare = 0);
  void hold(Str id);
  V3 tip(double y = .62) const;
  V3 at(const char* node) const;
  M4 grab() const; /** a joint as the skin sees it: moves things modelled on the resting body */
  M4 skin(const char* node) const;
  void update(double dt);
  double pace(double moved, double dt);
  /** fewer fur layers when the camera is far */
  void lod(double zoom) { layers = zoom < 11 ? 9 : zoom < 19 ? 7 : 5; }
  M4 world() const;
  void submit(Pools& p) const;
  std::vector<Wear> parts;
  std::vector<M4> bones;
  int layers = 9;
  double speed = 0;
  /** a body that has gone limp: its joints are placed by the physics, in the world */
  bool limp = false;
  double sink = 0;
  bool guarded() const { return !shield.empty(); }
  std::vector<M4> node;
  void rag(const std::vector<std::pair<int, M4>>& at);
  const std::vector<Qt>& turns() const { return Q; }

  private:
  struct Act {
    int clip;
    double t = 0, speed = 1, w = 0, to = 0;
    bool once = false, gait = false;
  };
  struct Pose {
    std::vector<V3> t;
    std::vector<Qt> q;
  };
  struct Soft {
    int n;
    V3 dir;
    double len, stiff, damp, sag;
    V3 p, v;
    bool set = false;
  };
  struct Leg {
    int a, b, c;
    double off = 0, la, lb;
  };
  std::vector<Act> live, arms;
  double rate = 6, sp = 0, phase = 0, back = 0, twist = 0, bankV = 0, leanV = 0, vx = 0, vz = 0, lkY = 0, lkP = 0, hy = 0, hp = 0, fx = 0,
         fz = 0, fvx = 0, fvz = 0, drop = 0, shieldW = 0, drawK = -1, legsW = 0;
  bool armed = false, shieldOn = false;
  struct {
    bool on = false;
    int clip = -1;
    double t = 0, d = 1, w = 0;
  } sk;
  Outfit worn;
  int wl = -1, wb = -1;
  bool ws = false;
  Str shield;
  V3 headScale{1};
  int nRoot = -1, nHips = -1, nSpine = -1, nChest = -1, nHead = -1, nHandL = -1, nHandR = -1, nForeL = -1, cDraw = -1, cShield = -1;
  std::vector<float> upper, left, right;
  std::vector<Soft> soft;
  std::vector<Leg> legs;
  Pose P, X;
  std::vector<V3> T;
  std::vector<Qt> Q;
  double gaitV[5];
  int gaitC[5];
  void sample(int clip, double t, double w, Pose& o) const;
  void put(Pose& base, const Pose& o, double w, const std::vector<float>* mask, double lower) const;
  void globals();
  void feet(double dt);
  void trail(double dt);
  Act* act(int clip) {
    for (Act& a : live)
      if (a.clip == clip) return &a;
    return nullptr;
  }
  void turnNode(int n, Qt g);
};
