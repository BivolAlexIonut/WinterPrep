/** Shows the game: decides what stands where, how people move, what burns, and where the camera is. */
#pragma once
#include "game.h"
#include "grow.h"
#include "roof.h"
#include "physics.h"
struct View {
  /** a camera on rails, for filming: angle, tilt, distance and an offset from the player */ struct Take {
    bool on = false;
    double yaw = 0, pitch = .6, zoom = 20, dx = 0, up = 1, dz = 0;
  } take;
  Game& g;
  Quality q;
  Renderer& r;
  Pools pools;
  Physics phys;
  Fx3 fx;
  Tracks tracks;
  Drifts drifts;
  std::unique_ptr<Terrain> terrain;
  std::map<Str, std::unique_ptr<Actor>> actors;
  std::map<int, std::unique_ptr<Actor>> mobs;
  /** how much of the picture belongs to a fight with something great: the camera steps back and leans toward it */ double duel = 0,
                                                                                                                           duelZ = 19;
  V3 lean{0};
  double yaw = .72, yawT = .72, zoom = 23, zoomT = 23, shake = 0, night = 0, inside = 0, time = 0, scale = 1;
  bool adaptive = true;
  V3 focus; /** the wardrobe and the choice of survivor look someone in the face */
  bool close = false;
  double nearK = 0;
  int side = 1;
  std::function<void(const char*, double, double, bool)> onStep;
  std::function<void(const char*, double, double)> onWork; /** a beast puts a foot down, and a beast goes for somebody */
  std::function<void(const Str&, double, double, bool)> onTread;
  std::function<void(const MView&, const Str&)> onBeast;
  std::map<int, Str> wasDoing; /** something is about to happen on the ground */
  bool danger() const {
    return !teles.empty();
  } /** the smith's close look: what lies on the anvil, what is being tried on it, how hot it is */
  struct Bench {
    bool on = false;
    int id = 0;
    Stack s;
    Str look;
    double k = 0, heat = 0, blow = 0, spin = 0, in = 0;
    V3 at;
    double yaw = 0;
  } bench; /** the cook's close look, and what the mouse is on */
  struct Hearth {
    bool on = false;
    int id = 0, hov = -1;
    double in = 0;
    V3 at;
  } hearth;
  std::map<int, double> fronts;
  double frontOf(const Struct& s) const;
  V3 dish(const Struct& s, int i) const; /** the box whose lid is up */
  int openBox = 0;                       /** where a shot would go: a dotted arc from the hand */
  struct Arc {
    bool on = false;
    V3 to;
    double v = 30, k = 0;
  } arc; /** numbers that jump off what was hit */
  struct Number {
    double x, y, z, t;
    int n;
    bool big;
  };
  std::vector<Number> numbers;
  double slowT = 0, critT = -9; /** how far the bow is drawn, below zero when it is not; and which way you look */
  double drawK = -1, lookA = 0;
  bool looks = false;
  bool aimOn = false;
  double aimA = 0, aimLen = 9;
  /** how far to the side the title screen looks, below zero in play */ double beside = -1;
  View(Game& g, Renderer& r);
  void init();
  void resize(int w, int h, double density);
  void update(double dt, double rdt);
  void render(GLuint out = 0);
  void adapt(double raw, double limit);
  void setGhost(const Str& t, const Placed& p);
  void setPlan(const Growth& g);
  void noGhost() { r.ghost.on = false; }
  Ray ray(double px, double py) const;
  Vec2d pick(double px, double py, double plane, bool flat = false) const;
  Vec2d pickAt(double px, double py, double y) const;
  /** the built thing at a point of the screen, and how far away it is */ Struct* over(double px, double py, double* far = nullptr);
  double hid = 0, hidTo = 0;
  int hidIn = 0;
  void mark(int id);
  struct Dot {
    double x, y;
    bool ok;
  };
  Dot project(double x, double y, double z) const;
  /** whose prints are under your feet, and a trail just come upon */ Str freshTrack, newTrack;

  public:
  /** a sauna seen from within: its front and roof are gone, the camera is close */ struct Bath {
    bool on = false;
    int id = 0;
    double in = 0, ladle = 0, whisk = 0;
    V3 at;
  } bath;
  void enterSauna(int id);
  void bathDo(const Str& what);
  V3 stones(const Struct& s) const;
  void vapour(const V3& p, double n, double spread);
  void saunas(double dt);
  /** thrown, spinning, and on its way back */ struct Flying {
    Str by, i;
    Stack s;
    double a = 0, D = 0, d = 0, h0 = 0, h1 = 0, t = 0, spin = 0, way = 0, hum = 0;
    bool home = false;
    V3 p;
    std::vector<V3> trail;
  };
  std::map<int, Flying> flying;
  struct Arc3 {
    V3 a, b;
    double t, T;
    int seed;
  };
  std::vector<Arc3> arcs;
  void hurled(const J& m);
  void flights(double dt);
  struct Toss {
    int model;
    V3 a, b;
    double t, T, spin;
    int id;
  };
  std::vector<Toss> tosses;
  std::map<int, double> flips, stirs, stirV, surges_;
  struct Lid {
    int h;
    double x, y, z, a, now, v;
    Look3 o;
  };
  std::map<int, Lid> lids;
  void cooking(double dt);
  void lidsMove(double dt);
  double builtT = -9;
  int builtN = 0;
  struct Lamp {
    double x, y, z;
    uint32_t c;
    double i, r, flick;
    bool loose = false; /** carried about: not held by the walls of a room */
  };
  struct Fall {
    int h;
    int node;
    double a, t;
    int body = 0;
    double hit = -1;
    bool a0 = false;
  };
  struct Lying {
    int h = 0, body = 0;
    double told = 0;
    bool still = true, stuck = false;
    double up = .1; /** how high its middle is when it lies flat */
  };
  struct Corpse {
    std::unique_ptr<Actor> a;
    int doll;
    double t;
    V3 at;
  };
  struct Chip {
    int body, model;
    double life;
  };
  struct Leaf {
    int h;
    double x, y, z, a;
    int id;
    Look3 o;
  };
  struct Quake {
    int node;
    double a, t, k;
  };
  struct Shot {
    int model;
    double k, x, z, a, v, l, y, vy;
    bool arrow;
  };
  struct Ping {
    double x, z, t;
  };
  struct Decal {
    std::vector<V3> v;
    double t;
  };
  struct Blink {
    int h;
    double t;
  };
  struct Reach {
    double n = 0, f = 0, w0 = 0, w1 = 0, sx = 0, cx = 1, lx = 0, lz = 0;
  };
  // the great beasts: warnings on the ground, things in the air, bodies made of pieces
  struct Tele {
    Str s, k;
    double x, z, a, r, l, t, T;
  };
  struct Dart {
    int model;
    Str i;
    double x, z, vx, vz, l, t;
  };
  struct Pool3 {
    Str k;
    double x, z, r, t, T;
  };
  struct Surge {
    double x, z, r, e, v;
  };
  struct Spike {
    int model;
    double x, z, t, s;
  };
  struct Chain {
    std::vector<V3> p;
    std::vector<double> bend, w;
    double k = 0, flash = 0, t = 0, r = 0, phase = 0;
    Str an;
    bool set = false, hands = false, fell = false;
    V3 hand[2];
  };
  struct Move {
    Str an;
    double t = 0, T = 1;
  };
  struct Rite3 {
    bool on = false;
    double x = 0, z = 0, t = 0, T = 6.5;
    Str b;
    int id = 0;
  } rite;
  struct Bloom {
    double x, y, z, t, T, r;
    uint32_t c;
  };
  std::vector<Tele> teles;
  std::map<int, Dart> darts;
  std::map<int, Pool3> spills;
  std::vector<Surge> surges;
  std::vector<Spike> spikes;
  std::map<int, Chain> chains;
  std::map<int, Move> moves;
  std::vector<Bloom> blooms;
  /** what an animal does with its time while nothing happens */ struct Idle {
    double t = 0;
    Str a;
  };
  std::map<int, Idle> idles;
  std::map<Str, double> hatSnow;
  int roofSnow = 0;
  std::vector<V4> sparks;
  void findWater();
  std::vector<char> wetMap;
  struct Ring {
    double x, z, t, s;
  };
  std::vector<Ring> rings;
  void ripple(double x, double z, double s) {
    if (rings.size() < 40) rings.push_back({x, z, 0, s});
  }
  struct Spoor {
    std::vector<Vec2d> p;
    Str k;
    int n;
    double t;
    std::vector<char> on;
    bool told = false;
  };
  double spoorT = 0;
  std::vector<Spoor> spoors;
  void nature(double dt);
  void bossHear(const J& m);
  void bossFx(const J& m);
  void bossTick(double dt);
  bool pieces(int id, const MView& m, double dt);
  bool legged(int id, const MView& m, double dt);
  void bossPose(Actor& a, int id, const MView& m, const BossDef* b, double dt);
  void rune(const Str& k, V3 at, double h, double turn, V3 col, double al, double w = .09);
  void patch(const Tele& t, double k, V3 col);
  void smith(double dt);
  int W = 1280, H = 720;
  double fov = 36 * PI / 180, pitch = .8, dens = 1;
  M4 vp, ivp;
  V3 eye, sunDir{0, 1, 0};
  std::unordered_map<int, int> nodes, bits, lods;
  std::unordered_map<int, Lying> items;
  std::vector<Corpse> corpses;
  std::map<int, double> gone;
  std::map<int, std::pair<double, double>> blows;
  std::vector<Chip> chips;
  std::map<int, Leaf> leaves;
  std::map<int, std::pair<double, double>> swingD;
  std::vector<Quake> quakes;
  struct Strike {
    Str a;
    double t = 0;
    int f = 0;
  };
  std::map<Str, Strike> strikes;
  std::map<Str, int> dolls;
  std::map<Str, double> rollT;
  struct {
    double x = 0, z = 0, a = 0, t = -9;
  } crash, stick;
  double scanT = 0;
  int inTent = 0;
  struct {
    double x = 0, y = 0, z = 0, t = 9;
  } streak;
  std::unordered_map<int, std::vector<int>> sv;
  std::vector<int> roofs;
  /** every roof of the valley as a shape, and the models made of it */
  std::vector<RoofForm> forms;
  int formV = -1, roofLaid = -1;
  struct RoofPart {
    Str name;
    V3 at;
    int c, c2;
  };
  std::vector<std::vector<RoofPart>> roofParts;
  std::vector<std::vector<V4>> eaves;
  std::vector<RoofPart> planParts;
  Str planRoof;
  const std::vector<RoofForm>& roofing();
  void layRoofs(int snow);
  void flue(const Struct& s, std::vector<int>& l, const Look3& base);
  void reek(const Struct& s, double up, uint32_t c, double a);
  int roofV = -1;
  Str roofRoom, cutKey = "-";
  std::set<int> cut;
  std::vector<Fall> falls;
  std::map<int, int> sled;
  std::map<int, double>
      spins; /** one item, building or animal by itself, turning, for a page of the book: "i:", "b:" or "m:" and its name. 0 when there is no such body */
  GLuint show(const Str& key, const Stack& gear, const Str& part, double dt, double turn, double tilt, const Str& act, int px);
  struct Stage {
    Str key;
    std::unique_ptr<Actor> a;
    std::unique_ptr<Pools> p;
    int id = 0;
    V3 mid;
    double rad = 1, t = 0;
  } stage;
  void under(double x, double z, double y, const std::function<void(const char*, double, double, double, double)>& put)
      const; /** what holds a house up, and the way to its door */
  void footing(const Struct& s, std::vector<int>& l, const Look3& base);
  void reface(double x, double z, int but);
  void stocked(const Struct& s, std::vector<int>& l, const Look3& base);
  void homely(const Struct& s, double dt);
  double afloatOn(int id, double x, double z, double r, double dt);
  void sledge(int id, const MView& m, double dt);
  /** what has been done to a sled, drawn where the sled is */ void sledParts(int id, const MView& m, double x, double y, double z,
                                                                              double r, const Look3& o, double dt);
  std::map<int, std::vector<std::pair<Str, int>>> sledUp;
  void r_line(V3 a, V3 b);
  std::map<Str, double> steps;
  std::vector<Shot> arrows;
  std::vector<Ping> pings;
  std::vector<Decal> decals;
  std::vector<Blink> blinks;
  std::vector<Lamp> lamps;
  Reach vr;
  double nx = 1e9, nz = 1e9, ry = 9, rz = 0;
  int vl = 9, lit = 0, tick = 0, cnt = 0, calm = 0;
  double acc = 0, snowK = .7;
  std::unordered_map<int, bool> roofed;
  std::map<Str, int> blankets;
  Rng R{99};
  void hear(const J& m);
  int far(const Node& n, int was) const;
  int lodOf(const Node& n);
  void node(int id);
  void litter();
  void reach();
  bool seen(double x, double z, double m) const;
  bool inReach(const Node& n) const;
  void refreshNodes();
  /** where the snow ends and the air begins: what walks, lies or is drawn on the land goes there */
  double top(double x, double z) const { return g.st->ground(x, z) + (g.st->onIce(x, z) ? 0 : g.st->drift(x, z)); }
  /** whether this player's computer says where a loose thing comes to rest: the nearest one does */ bool keeps(const Ground& i) const;
  void item(int id, bool fresh = false);
  void forget(int id);
  void tend(double dt);
  void rubble(double x, double y, double z, const Cost& c, double n, double force);
  void limbs(Actor& a, const Str& an, const Str& held, int f, double v, double vx, double vz, double dt, const Str& key, bool me,
             bool pulls);
  void unstruct(int id);
  void structure(const Struct& s);
  void cutaway();
  void effect(const J& m);
  void crack(double x, double z, double n);
  void foot(const Str& key, double x, double z, double r, double moved, const Str& kind, bool run, double y, const Actor* body = nullptr);
  Actor* who(PView& p, double dt, bool me);
  void sync(double dt);
  void flame(double x, double y, double z, double k, double dt);
  void fires(double dt);
  void light(double dt);
  void loose(double dt);
};
