/** Turns models, people, ground, fire and weather into pictures. Knows nothing about the rules of the game. */
#pragma once
#include "assets.h"
#include "state.h"
struct Quality { const char* id; double px; int shadow; bool bloom; double range; int flakes, lights, msaa; bool rich, ao; double clutter; int shadowEvery; };
const Quality& qualityOf(const Str& id);
constexpr int LAMPS = 6;
/** what every shader knows; the same layout as the Frame block */
struct FrameData { M4 vp, shadow; V4 eye, fwd, focus, sunDir, sunLight, sky, gnd, fog, wind, misc, right, up, lampAt[LAMPS], lampCol[LAMPS], paint[24]; };
struct Ray { V3 o, d; };

/** Many copies of still models. Handles are stable; removal swaps the last copy in. */
struct Look3 { double snow = 1, sway = 0; bool fade = false; double rx = 0, rz = 0, sy = 1; int p1 = 0, p2 = 0, lod = 0; };
class Pools {
public:
  ~Pools(); int add(const Str& model, double x, double y, double z, double r = 0, double s = 1, const Look3& o = {}); void put(int id, double x, double y, double z, double r = 0, double s = 1, const Look3& o = {}); void matrix(int id, const M4& m, V4 a); void flash(int id, double v); void del(int id);
  /** distance along a ray to the box around one drawn model, or -1 */
  double hit(int id, const Ray& ray, double grow = .06) const;
  /** one copy for this frame only: things in hands and in the air */
  void once(int model, const M4& m, double flash = 0) { loose.push_back({model, inst(m, {0, 0, flash, 0})}); } void clearOnce() { loose.clear(); }
  enum Pass { Solid, Leaves, Shadow, LeafShadow }; void draw(Pass p); int copies() const { int n = 0; for (const auto& q : pools) n += (int)q->v.size(); return n; }
private:
  struct Inst { float m[12], a[4]; uint8_t p[4]; }; struct Pool { int model; bool dim; GLuint vao = 0, vbo = 0; std::vector<Inst> v; std::vector<int> ids; bool dirty = true; size_t cap = 0; }; struct Ref { int pool = -1, at = 0; }; struct Handle { Ref a, b; };
  static Inst inst(const M4& m, V4 a); static void instAttribs(size_t off); int poolFor(int model, bool dim); void drop(Ref r); void place(Ref& r, int pool, int tag); Inst* get(Ref r) { return r.pool < 0 ? nullptr : &pools[r.pool]->v[r.at]; }
  std::vector<std::unique_ptr<Pool>> pools; std::unordered_map<int, int> where; std::vector<Handle> hs{1}; std::vector<int> freeIds; std::vector<std::pair<int, Inst>> loose; GLuint lvao = 0, lvbo = 0;
};

/** One moving body: a skeleton, its clips, its clothes and what it holds. */
struct Wear { bool on = false, furry = false; V3 tint{1}; V4 d1{1, 1, 1, 0}, d2{1, 1, 1, 0}; int pat = 0; };
struct Outfit { Str ch; Str eq[SLOTS]; Dye dy[WORN]; int color = 0, hair = 0; bool operator==(const Outfit& o) const { if (ch != o.ch || color != o.color || hair != o.hair) return false; for (int i = 0; i < SLOTS; i++) if (eq[i] != o.eq[i]) return false; for (int i = 0; i < WORN; i++) if (!(dy[i] == o.dy[i])) return false; return true; } };
class Actor {
public:
  Rig& rig; Str kind, cur, held; V3 pos; double yaw = 0, pitch = 0, scale = 1; bool visible = true, seen = false; double flash = 0, tall = 1, wide = 1;
  explicit Actor(const Str& kind, const Str& npc = "");
  /** Cross-fade to a clip. Gaits hand over their phase, so changing pace never restarts a step. */
  void play(const Str& n, double fade = .16, double speed = 1, bool restart = false); double dur(const Str& n) const { const int c = rig.clip(n); return c < 0 ? 1 : rig.clips[c].dur; }
  /** put on what they wear, in their colours; empty places show the survivor's own clothes */
  void dress(const Outfit& o, int logs, bool skis, int bare = 0); void hold(Str id); void grip(double k) { gripK = k; } V3 tip(double y = .62) const; void update(double dt); double pace(double moved, double dt);
  /** fewer fur layers when the camera is far */
  void lod(double zoom) { layers = zoom < 11 ? 9 : zoom < 19 ? 7 : 5; } M4 world() const; void submit(Pools& p) const; std::vector<Wear> parts; std::vector<M4> bones; int layers = 9;
private:
  struct Act { int clip; double t = 0, speed = 1, w = 0; bool once = false; }; std::vector<Act> live; double rate = 6, sp = 0, gripK = 0; Outfit worn; int wl = -1, wb = -1; bool ws = false; Str shield; std::vector<M4> node; int headNode = -1, handL = -1, handR = -1, foreL = -1; V3 headScale{1}; void weigh(double dt); M4 grab() const; Act* act(int clip) { for (auto& a : live) if (a.clip == clip) return &a; return nullptr; }
};

struct Spark { double v = .5, vy = 1, s = .1, s1 = -1, life = 1; uint32_t c = 0xffffff; double a = 1, g = 0, d = 1, dx = 0, dz = 0; };
/** particles, falling snow and flames */
class Fx3 {
public:
  enum Layer { Soft, Chip, Glow }; explicit Fx3(int flakes); void emit(Layer l, double x, double y, double z, const Spark& o); void burst(Layer l, int n, double x, double y, double z, const Spark& o); void flame(double x, double y, double z, double k, double seed, double tall = 1.45) { if (fl.size() < 288) for (float f : {(float)x, (float)y, (float)z, (float)k, (float)seed, (float)tall}) fl.push_back(f); }
  void begin() { fl.clear(); } void update(double dt, V3 focus, double wx, double wz, double amt, V3 tint, double inside); void draw(); double rnd() { return R(); }
private:
  struct P { V3 p, v; float s, s1, l, L, a, g, d; V3 c; }; std::vector<P> p[3]; std::vector<float> out[3], fl; GLuint vao[3] = {}, vbo[3] = {}, svao = 0, svbo = 0, fvao = 0, fvbo = 0; int flakes; Program dot, snow, flameP; V3 off, focus, tint; double amt = 0, inside = 0; Rng R{77};
};
/** loose triangles for ropes, lines, cracks and marks on the ground */
struct Flat { struct V { float p[3]; float c[4]; }; std::vector<V> v; void tri(V3 a, V3 b, V3 c, V3 col, double al); void line(V3 a, V3 b, double w, V3 col, double al, V3 eye); void quad(V3 a, V3 b, V3 c, V3 d, V3 col, double al) { tri(a, b, c, col, al); tri(a, c, d, col, al); } };

/** footprints: 1024 dots over 64 m, wrapped around the player */
class Tracks { public: Tracks(); ~Tracks() { gl.DeleteTextures(1, &tex); } void center(double x, double z); void stamp(double x, double z, double rx, double rz, double a, double v = 255); void tread(double x, double z, int n = 26); double packed(double x, double z) const; void update(double dt, double snow); GLuint tex = 0; double cxw = 0, czw = 0; private: uint8_t fill(int px, int pz) const; std::vector<uint8_t> data, pack; int cx = 1000000000, cz = 1000000000; bool dirty = true; double acc = 0, up = 0; Rng R{5}; };
class Terrain { public: Terrain(const World& w, const WorldState& st, bool fine); ~Terrain(); void update(double x, double z, bool all = false); void touch(double x, double z); void draw(const Program& p) const; GLuint ice = 0, cover = 0; private: struct Chunk { GLuint vao = 0, vbo = 0; }; Chunk build(int k); static void drop(Chunk& c); const World& w; const WorldState& st; double res; int n; GLuint ibo = 0; int count = 0; std::map<int, Chunk> chunks; };

/** a preview of what would be built */
struct Ghost { bool on = false, ok = false; std::vector<std::pair<int, M4>> parts; };
struct Post { double expose = 1.3, grey = 0, vig = 0, red = 0, bloom = .2; V3 tint{1}; };
class Renderer {
public:
  FrameData f; Post post; Quality q; Ghost ghost; Flat flat, under; bool ready = false; int calls = 0;
  bool init(const Quality& q, Str& why); void resize(int w, int h, double scale); ~Renderer();
  /** draws the whole picture into the window; `out` is a framebuffer of the window's size */
  void draw(Pools& pools, const std::vector<Actor*>& actors, Fx3& fx, const Terrain& ground, const Tracks& tracks, bool shadows, int winW, int winH, GLuint out = 0); int width() const { return hdr.w; } int height() const { return hdr.h; } double nearZ = .5, farZ = 260, tanX = 1, tanY = 1;
private:
  void people(const Program& p, const std::vector<Actor*>& a, bool fur, bool shadow); void full() { gl.DrawArrays(GL_TRIANGLES, 0, 3); } void flush(Flat& f);
  Program still, leaf, skin, fur, depth, depthLeaf, depthSkin, land, water, flatP, ghostP, ghostLeaf, aoP, aoBlur, bright, blur, final; Target sm, ms, hdr, aoA, aoB, bl[5], bt[5]; GLuint ubo = 0, empty = 0, fvao = 0, fvbo = 0, wvao = 0, wvbo = 0, gvao = 0, gvbo = 0;
};
