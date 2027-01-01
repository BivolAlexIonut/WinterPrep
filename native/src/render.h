/** Turns models, people, ground, fire and weather into pictures. Knows nothing about the rules of the game. */
#pragma once
#include "assets.h"
#include "state.h"
/** a preset, and the ten things that can be switched one by one on top of it */
struct Quality {
  const char* id;
  double px;
  int shadow;
  bool bloom;
  double range;
  int flakes, lights, msaa;
  bool rich, ao;
  double clutter;
  int shadowEvery;
  bool hipoly, pbr, ibl, soft, mirror, rough, fog, gpu, aces;
  bool same(const Quality& o) const {
    return Str(id) == o.id && bloom == o.bloom && ao == o.ao && hipoly == o.hipoly && pbr == o.pbr && ibl == o.ibl && soft == o.soft &&
           mirror == o.mirror && rough == o.rough && fog == o.fog && gpu == o.gpu && aces == o.aces;
  }
};
struct Switch {
  const char *key, *name, *tip;
  bool Quality::* on;
};
extern const std::vector<Switch> SWITCHES;
const Quality& qualityOf(const Str& id);
constexpr int LAMPS = 6;
/** what every shader knows; the same layout as the Frame block */
struct FrameData {
  M4 vp, shadow;
  V4 eye, fwd, focus, sunDir, sunLight, sky, gnd, fog, wind, misc, right, up, lampAt[LAMPS], lampCol[LAMPS], paint[24], more, mist,
      lampBox[LAMPS];
};
struct Ray {
  V3 o, d;
};

/** Many copies of still models. Handles are stable; removal swaps the last copy in. */
struct Look3 {
  double snow = 1, sway = 0;
  bool fade = false, tight = false, veil = false; /** drawn half through, always: it hangs between the eye and what matters */
  double rx = 0, rz = 0, sy = 1;
  int p1 = 0, p2 = 0, lod = 0; /** lies on the snow, however deep it gets */
  bool floats = false;
};
class Pools {
  public:
  ~Pools();
  int add(const Str& model, double x, double y, double z, double r = 0, double s = 1, const Look3& o = {});
  void put(int id, double x, double y, double z, double r = 0, double s = 1, const Look3& o = {});
  void matrix(int id, const M4& m, V4 a);
  void flash(int id, double v);
  void del(int id);
  /** distance along a ray to the box around one drawn model, or -1 */
  double hit(int id, const Ray& ray, double grow = .06) const;
  /** one copy for this frame only: things in hands and in the air */
  void once(int model, const M4& m, double flash = 0) {
    loose.push_back({model, inst(m, {0, 0, flash, 0})});
  } /** the same with snow, sway, flash and see-through; below zero they mean temper, edge and heat, see the shader */
  void once(int model, const M4& m, V4 a) {
    if (model >= 0) loose.push_back({model, inst(m, a)});
  }
  void clearOnce() { loose.clear(); }
  /** who is looking: only what lies in this view is drawn, the nearest first. `metre` is how many dots a metre fills at a metre's
   *  distance; where rounding an edge would move it less than half a dot, the plain model does. 0: the plain model everywhere */
  struct Eye {
    M4 vp;
    V3 at;
    double metre = 0;
    bool all = false; /** no questions asked: a picture of one thing on its own */
  } eye;
  enum Pass { Solid, Leaves, Shadow, LeafShadow };
  void draw(Pass p);
  /** what one picture took: triangles and calls by pass (solid, leaves, their shadows), for whoever wants to know */
  double tris[4] = {};
  int calls[4] = {};
  /** where a copy stands, without the lift the snow gives it */ V3 stands(int id);
  int copies() const {
    int n = 0;
    for (const auto& q : pools) n += (int)q->v.size();
    return n;
  }

  private:
  struct Inst {
    float m[12], a[4];
    uint8_t p[4];
  };
  struct Pool {
    int model;
    bool dim;
    std::vector<Inst> v;
    std::vector<V4> ball; /** a sphere round each copy */
    std::vector<int> ids;
  };
  struct Ref {
    int pool = -1, at = 0;
  };
  struct Handle {
    Ref a, b;
  };
  static Inst inst(const M4& m, V4 a);
  static void instAttribs(size_t off);
  int poolFor(int model, bool dim);
  void drop(Ref r);
  void place(Ref& r, int pool, int tag);
  Inst* get(Ref r) { return r.pool < 0 ? nullptr : &pools[r.pool]->v[r.at]; }
  std::vector<std::unique_ptr<Pool>> pools;
  std::unordered_map<int, int> where;
  std::vector<Handle> hs{1};
  std::vector<int> freeIds;
  std::vector<std::pair<int, Inst>> loose;
  GLuint vao = 0, vbo = 0;
  struct Batch {
    int model, first, n;
    bool plain;
    float d;
  };
  std::vector<Inst> stream; /** everything one pass shows, copy after copy */
  std::vector<Batch> batches;
  std::vector<std::pair<float, int>> order;
  static V4 ballOf(int model, const Inst& i);
};

/** what one garment looks like on one body */
struct Wear {
  bool on = false, furry = false;
  V3 tint{1};
  V4 d1{1, 1, 1, 0}, d2{1, 1, 1, 0};
  int pat = 0;
};
struct Outfit {
  Str ch;
  Str eq[SLOTS];
  Dye dy[WORN];
  int color = 0, hair = 0, pack = 0;
  Str skis; /** what is on the feet, and all that has been done to it */
  bool operator==(const Outfit& o) const {
    if (ch != o.ch || color != o.color || hair != o.hair || pack != o.pack || skis != o.skis) return false;
    for (int i = 0; i < SLOTS; i++)
      if (eq[i] != o.eq[i]) return false;
    for (int i = 0; i < WORN; i++)
      if (!(dy[i] == o.dy[i])) return false;
    return true;
  }
};
class Actor;
/** an item with everything that has been done to it: wraps, rivets, runes. `heat` 0..1 is red-hot; `look` is the part to make pulse, `k` how much */
bool etched(const Str& u); /** the lines an improvement leaves on a weapon, as a model of its own */
int etching(int base, const Str& item, const Str& u);
void showGear(Pools& p, const Stack& s, const M4& at, double flash = 0, double heat = 0, const Str& look = "", double k = 0,
              bool held = false);

struct Spark {
  double v = .5, vy = 1, s = .1, s1 = -1, life = 1;
  uint32_t c = 0xffffff;
  double a = 1, g = 0, d = 1, dx = 0, dz = 0;
};
/** particles, falling snow and flames */
class Fx3 {
  public:
  enum Layer { Soft, Chip, Glow };
  explicit Fx3(int flakes, bool gpu = false);
  ~Fx3(); /** fires near enough to throw sparks */
  std::vector<V4> embers;
  double gale = 0;
  void emit(Layer l, double x, double y, double z, const Spark& o);
  void burst(Layer l, int n, double x, double y, double z, const Spark& o);
  void flame(double x, double y, double z, double k, double seed, double tall = 1.45) {
    if (fl.size() < 288)
      for (float f : {(float)x, (float)y, (float)z, (float)k, (float)seed, (float)tall}) fl.push_back(f);
  }
  void begin() { fl.clear(); }
  void update(double dt, V3 focus, double wx, double wz, double amt, V3 tint, double inside);
  void draw();
  double rnd() { return R(); }

  private:
  struct P {
    V3 p, v;
    float s, s1, l, L, a, g, d;
    V3 c;
  };
  std::vector<P> p[3];
  std::vector<float> out[3], fl;
  GLuint vao[3] = {}, vbo[3] = {}, svao = 0, svbo = 0, fvao = 0, fvbo = 0;
  int flakes;
  Program dot, snow, flameP;
  V3 off, focus, tint;
  double amt = 0, inside = 0, wx = 0, wz = 0, dt = 0;
  Rng R{77};
  bool gpu;
  Program stormP, stormDraw;
  GLuint tb[2] = {}, ta[2] = {}, td[2] = {};
  int cur = 0;
};
/** loose triangles for ropes, lines, cracks and marks on the ground */
struct Flat {
  struct V {
    float p[3];
    float c[4];
  };
  std::vector<V> v;
  void tri(V3 a, V3 b, V3 c, V3 col, double al);
  void line(V3 a, V3 b, double w, V3 col, double al, V3 eye);
  void quad(V3 a, V3 b, V3 c, V3 d, V3 col, double al) {
    tri(a, b, c, col, al);
    tri(a, c, d, col, al);
  }
};

/** footprints: 1024 dots over 64 m, wrapped around the player */
class Tracks {
  public:
  Tracks();
  ~Tracks() { gl.DeleteTextures(1, &tex); }
  void center(double x, double z);
  void stamp(double x, double z, double rx, double rz, double a, double v = 255); /** a drop of blood in the snow */
  void bleed(double x, double z, double r, double v);
  void tread(double x, double z, int n = 26);
  double packed(double x, double z) const;
  void update(double dt, double snow);
  GLuint tex = 0;
  double cxw = 0, czw = 0;

  private:
  uint8_t fill(int px, int pz) const;
  std::vector<uint8_t> data, pack;
  int cx = 1000000000, cz = 1000000000;
  bool dirty = true;
  double acc = 0, up = 0;
  Rng R{5};
};
class Terrain {
  public:
  Terrain(const World& w, const WorldState& st, double res);
  ~Terrain();
  void update(double x, double z, bool all = false);
  void touch(double x, double z);
  void draw(const Program& p, const M4& vp) const;
  GLuint ice = 0, cover = 0, cover2 = 0, cover3 = 0, high = 0;

  private:
  struct Chunk {
    GLuint vao = 0, vbo = 0;
    double lo = 0, hi = 0;
  };
  Chunk build(int k);
  static void drop(Chunk& c);
  const World& w;
  const WorldState& st;
  double res;
  int n;
  GLuint ibo = 0;
  int count = 0;
  std::map<int, Chunk> chunks;
};

/** the snow field as a picture: 128 m round the player, half a metre a dot, always a little behind the truth */
class Drifts {
  public:
  Drifts();
  ~Drifts() { gl.DeleteTextures(1, &tex); }
  void follow(WorldState& st, double x, double z, double dt); /** something was built or taken down */
  void hurry() { rush = 1.2; }
  GLuint tex = 0;

  private:
  uint16_t look(const WorldState& st, int i, int j) const;
  std::vector<uint16_t> data;
  int cx = 1000000000, cz = 1000000000, row = 0;
  bool dirty = true;
  double acc = 0, up = 0, rush = 0;
};

/** a preview of what would be built */
struct Ghost {
  bool on = false, ok = false;
  std::vector<std::pair<int, M4>> parts;
  std::vector<char> bad; /** which of them will not go */
};
struct Post {
  double expose = 1.3, grey = 0, vig = 0, red = 0, bloom = .2;
  V3 tint{1};
};
class Renderer {
  public:
  FrameData f;
  Post post;
  Quality q;
  Ghost ghost;
  Flat flat, under;
  bool ready = false;
  int calls = 0;
  bool init(const Quality& q, Str& why);
  void resize(int w, int h, double scale);
  ~Renderer();
  /** draws the whole picture into the window; `out` is a framebuffer of the window's size */
  void draw(Pools& pools, const std::vector<Actor*>& actors, Fx3& fx, const Terrain& ground, const Tracks& tracks, bool shadows, int winW,
            int winH, GLuint out = 0);
  int width() const { return hdr.w; }
  int height() const { return hdr.h; } /** one thing by itself, in the light of a studio, on nothing: for the pages of the books */
  GLuint stand(Pools& pools, const std::vector<Actor*>& a, FrameData d,
               int px); /** what the view decides for each picture: the snow map, and whether water is near enough to mirror */
  GLuint deepTex = 0;
  bool water_ = false;
  /** corners of the squares where water shows, three for a triangle; the picture asks nothing of water that is not there */
  std::vector<V3> wet;
  int wetV = 0;
  double snowy = 0;
  /** for the bench: how long each part of a picture takes, when every part is waited for */
  bool timing = false;
  std::map<Str, double> laps;
  double lapT = 0;
  void lap(const char* n);
  double nearZ = .5, farZ = 260, tanX = 1, tanY = 1;

  private:
  Target stMs, stHdr, stOut;
  Program standP;
  GLuint envS = 0;
  void cube(GLuint& t);
  void people(const Program& p, const std::vector<Actor*>& a, bool fur, bool shadow);
  void full() { gl.DrawArrays(GL_TRIANGLES, 0, 3); }
  void flush(Flat& f);
  Program still, leaf, skin, fur, depth, depthLeaf, depthSkin, land, water, flatP, ghostP, ghostLeaf, aoP, aoBlur, bright, blur, final;
  Program envP;
  Target mir;
  GLuint env = 0, envFbo = 0, rawShadow = 0;
  int envAt = 0;
  void surroundings(int steps);
  void scenery(Pools& pools, const std::vector<Actor*>& actors, const Terrain& ground, bool mirrored, const M4& view);
  Target sm, ms, hdr, aoA, aoB, bl[5], bt[5];
  GLuint ubo = 0, empty = 0, fvao = 0, fvbo = 0, wvao = 0, wvbo = 0, gvao = 0, gvbo = 0;
};
