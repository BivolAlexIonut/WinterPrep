/** All game content. The tables themselves live in data/game.json, exported from the TypeScript version. */
#pragma once
#include "json.h"
#include "util.h"
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <unordered_map>
using Str = std::string;
using Cost = std::vector<std::pair<Str, int>>;
struct Drop {
  Str i;
  int lo = 0, hi = 0;
  double ch = 1;
};

/** name -> entry, remembering the order things were listed in */
template <class T> struct Table {
  std::vector<std::pair<Str, T>> list;
  std::unordered_map<Str, int> idx;
  const T* get(const Str& k) const {
    auto i = idx.find(k);
    return i == idx.end() ? nullptr : &list[i->second].second;
  }
  const T& operator[](const Str& k) const {
    static const T none{};
    const T* t = get(k);
    return t ? *t : none;
  }
  bool has(const Str& k) const { return idx.count(k) > 0; }
  int index(const Str& k) const {
    auto i = idx.find(k);
    return i == idx.end() ? -1 : i->second;
  }
  T& add(const Str& k) {
    idx[k] = (int)list.size();
    list.emplace_back(k, T{});
    return list.back().second;
  }
  size_t size() const { return list.size(); }
};
enum Slot { HEAD, BODY, HANDS, FEET, OFF, NECK, LEGS, UNDER, CLOAK, FACE, SLOTS };
extern const char* const EQUIP[SLOTS];
int slotOf(const Str& s);
struct ItemDef {
  Str name, icon, desc, tool, wearName, look;
  double kg = 0;
  int stack = 1;
  int wear = -1;
  double power = 0, dmg = 0, dur = 0, warm = 0, food = 0, water = 0, heat = 0, rest = 0, hp = 0, cozy = 0, risk = 0, fuel = 0, balm = 0;
  int sock = 1;
  bool hidden = false;
  Str glow, rune;
  double crit = 0, chill = 0, sear = 0, bleed = 0;
  double spd = 0, reach = 0, sweep = 0, troll = 0, sea = 0, knock = 0, draw = 0, mul = 0, burn = 0, guard = 0, armor = 0, dry = 0,
         sneak = 0, luck = 0, might = 0, swim = 0, grease = 0, wind = 0,
         quick = 0; /** a cup makes hot drinks last, a bowl makes a meal count for more, a flask holds so many sips */
  double cup = 0, bowl = 0;
  int sips = 0;
  bool pure = false;
  std::vector<Str> ammo; /** thrown, it flies so far and comes back; what leaps on from where it lands; what a smith treats it as */
  double home = 0, storm = 0;
  Str cls;
  /** on skis: speed, uphill, turning, the length of a jump, the poles, what they frighten, what they float on */
  double glide = 0, climb = 0, carve = 0, hop = 0, push = 0, scare = 0, buoy = 0, haste = 0;
  std::vector<std::pair<int, double>> fx; /** what wearing it does to a person */
};
struct Recipe {
  Str id, out, at, cat, needTool, up;
  int n = 1;
  Cost in;
  double t = 1;        /** by hand over a fire: spit, pan, pot or oven; what it looks like there; what it becomes when done perfectly */
  Str how, look, best; /** how people used to do it; and a thing that must be at hand but is not used up */
  Str way, keep;
};
enum class Kind : unsigned char { Cell, Edge, Free, Wall, Entity, Stair };
/** something that makes something by itself: what goes in, what comes out, how long it takes and what it waits for */
struct WorkDef {
  Cost in;
  std::vector<Str> any;
  int count = 1;
  Str out, need;
  int n = 1, most = 1, batch = 0;
  double days = 0;
};
/** animals in a shed */ struct HerdDef {
  Str beast, out, also;
  int most = 0;
  std::vector<Str> feed;
  double days = 1;
};
struct Crop {
  Str id, name, seed, out;
  double lo = 1, hi = 1, days = 1;
};
struct FireDef {
  double max = 0, heat = 0, r = 0, burn = 0;
};
struct SeatDef {
  double h = 0;
  std::vector<Vec2d> at;
  bool lean = false, bath = false, rock = false, sauna = false, low = false;
};
/** stones and steam: how fast it heats, how far it can take you, how long the stones stay hot */ struct SteamDef {
  double quick = 0, most = 3, hold = 1; /** where the stones lie: right, up, front */
  double at[3] = {0, .9, 0};
};
struct BuildDef {
  Str name, cat, desc, station, use, icon, trim, acceptName, acceptKind; /** the fire it behaves like, itself unless told otherwise */
  Str as;                                                                /** how high its flame stands, and how big */
  double flame[2] = {0, 0};                                              /** where things cook on it: right, up, front */
  std::map<Str, std::vector<std::array<double, 3>>> dish;
  SteamDef steam;
  /** where its smoke goes up: 0 nowhere, else see Flue::Kind; right, front, height, width */
  struct {
    int kind = 0;
    double u = 0, f = 0, y = 0, r = .09;
  } flue;
  bool oven = false;
  Kind kind = Kind::Free;
  Cost cost;
  double hp = 100, kos = 0, light = 0, lie = 0;
  bool hasBox = false, hasFire = false, hasSeat = false;
  double box[2] = {.4, .8};
  FireDef fire;
  SeatDef seat;
  int inv = 0, rack = 0;
  WorkDef work;
  HerdDef herd; /** beds of earth, how fast they grow, whether they need a warm room */
  int beds_ = 0;
  double rate = 1;
  bool indoor = false;
  std::vector<std::array<double, 3>> beds;
  std::vector<Str> accept;
  bool ice = false, hidden = false, noburn = false, paint = false, onice = false, window = false, high = false, ceiling = false,
       snowy = false; /** a roof of cloth: how far in from the middle it shelters, how far out its wall stands, how well it keeps heat */
  double tent = 0, shell = 0, ins = 0;
};
struct NodeDef {
  Str name, tool, skill;
  double hp = 1, r = 0, respawn = 1;
  int logs = 0;
  bool tree = false, block = false;
  std::vector<Drop> drops;
  std::vector<Str> models;
};
struct MobDef {
  Str name, mood, brain, rig, tint;
  double size = 1;
  bool legend = false;
  double hp = 1, r = .3, walk = 0, trot = 0, run = 0, dmg = 0, reach = 0, sight = 0, nose = 0, wind = 0, cd = 0, xp = 0;
  bool herd = false, raid = false, sea = false, /** at home in open water, and never out of it */ swims = false, water = false;
  std::vector<Drop> drops;
  int feet() const { return sea ? 1 : water ? 3 : swims ? 2 : 0; }
};
struct Upg {
  Str name, desc, slot, need, model, kind;
  std::vector<Str> fits;
  Cost cost;
  double ins = 0, kos = 0, inv = 0, hp = 1, burn = 1, heat = 1, r = 1, max = 1, speed = 1, calm = 1, glide = 0;
  bool hasHeat = false;
};
struct Mod {
  Str name, desc, slot, at, up, need, glow, rune;
  int sock = 0;
  double crit = 0, leech = 0, chill = 0, sear = 0, loot = 0, mend = 0, haste = 0, learn = 0, regen = 0, dawn = 0, want = 0;
  std::vector<Str> on;
  Cost cost;
  double dmg = 0, power = 0, dur = 0, stam = 0, spd = 0, troll = 0, draw = 0, reach = 0, bleed = 0, guard = 0, warm = 0, dry = 0, carry = 0,
         armor = 0, sneak = 0, knock = 0, wind = 0, glide = 0, climb = 0, carve = 0, hop = 0, push = 0, scare = 0, buoy = 0;
};
/** one thing a great beast can do. What the numbers mean depends on `k`, see boss.cpp */
struct BossMove {
  Str k, i, an, zone;
  double w = 1, dmg = 0, t = .6, r = 2, v = 8, len = 10, near = 0, far = 99, cd = 0, spread = 0, arc = 1, d = 0, gap = .3, turn = 0,
         life = 1.7;
  int n = 1, m = 1, p = 0, cap = 9;
  bool lunge = false, lead = false, away = false, hunt = false, wave = false, rear = false;
};
struct BossDef {
  Str id, title, when, place, where, lore, prep, rune;
  double from = 0;
  bool side = false, wreck = false, storm = false;
  Cost offer;
  std::vector<Str> how, gives;
  std::vector<double> phases;
  std::vector<BossMove> moves;
  Str npc, hold, body, glow;
  double scale = 1;
  struct Trim {
    Str model, node;
    double x, y, z, rx, ry, rz, s;
  };
  std::vector<Trim> trim;
};
/** a page of the field book, written by whoever brought the animal down */ struct Beast {
  Str k, grp, la, life, food, signs, you, fact;
};
struct Trade {
  Str give, get;
  int ng = 1, nt = 1;
};
struct RuneDef {
  Str id, glyph, name, fx;
};
struct Page {
  Str title, text;
};
struct Goal {
  Str id, title, hint;
};
struct Habitat {
  Str k;
  int count, n;
  double r;
  Str where;
  double from;
  Str hours;
};
struct Named {
  Str name, hex;
};
/** one step in the making of a better rucksack */ struct PackDef {
  Str name, desc, model;
  Cost cost;
  int slots = 0;
  double kg = 0;
};
struct CrewDef {
  Str id, name, job, look, at, lost, work;
  Cost need;
  std::vector<Str> lines;
  std::vector<Drop> make;
};
struct ErrandDef {
  Str kind, i, say;
  int n = 1;
  double xp = 0;
  Cost give;
};

// ---------------------------------------------------------------- survivors and skills
#define FXS(X)                                                                                                                           \
  X(hp)                                                                                                                                  \
  X(stam)                                                                                                                                \
  X(speed)                                                                                                                               \
  X(carry)                                                                                                                               \
  X(chop)                                                                                                                                \
  X(mine)                                                                                                                                \
  X(melee)                                                                                                                               \
  X(bow)                                                                                                                                 \
  X(log) X(ore) X(wear) X(fuel) X(hunger) X(tired) X(cold) X(food) X(extra) X(portion) X(fish) X(craft) X(bhp) X(cost) X(upg) X(refund)  \
      X(room) X(scent) X(sneak) X(loot) X(keep) X(trap) X(guard) X(heal) X(trade) X(kos) X(heavy) X(learn) X(deep) X(camp) X(far) X(ski) \
          X(load) X(dodge) X(rough) X(swim)
enum class Fx {
#define X(n) n,
  FXS(X)
#undef X
      COUNT
};
#define FLAGS(X) X(notinder) X(fell) X(alpha) X(stomach) X(feast) X(mend) X(wind) X(kin) X(sight) X(star)
enum class Flag {
#define X(n) n,
  FLAGS(X)
#undef X
      COUNT
};
struct Powers {
  double fx[(int)Fx::COUNT] = {};
  bool flag[(int)Flag::COUNT] = {};
  double operator[](Fx k) const { return fx[(int)k]; }
  bool operator[](Flag k) const { return flag[(int)k]; }
};
struct Look {
  Str face, hair, tail, hat, coat, beard, mitt, boot;
  bool scarf = true;
};
struct Hero {
  Str id, name, title, story, hc;
  std::vector<Str> good, bad;
  Powers p;
  std::vector<std::pair<Str, int>> kit;
  double w = 1, h = 1, head = 1;
  Look look;
};
struct Perk {
  Str b, name, text, i;
  int max = 1, cost = 1;
  double x = 0, y = 0;
  std::vector<Str> to;
  Powers p;
};
struct Branch {
  Str name, about;
};
using Perks = std::map<Str, int>;
/** main colour, trim colour, pattern */
struct Dye {
  int main = 0, trim = 0, pat = 0;
  bool any() const { return main || trim || pat; }
  bool operator==(const Dye& o) const { return main == o.main && trim == o.trim && pat == o.pat; }
  J json() const { return any() ? J::arr({main, trim, pat}) : J(0); }
};
enum Worn { W_HEAD, W_BODY, W_HANDS, W_FEET, W_SCARF, W_PACK, W_LEGS, W_CLOAK, W_FACE, WORN };
/** which slot a colour belongs to, or -1 for what everybody owns anyway */
constexpr int WEARS[WORN] = {HEAD, BODY, HANDS, FEET, -1, -1, LEGS, CLOAK, FACE};
extern const char* const WARDROBE[WORN];

/** clothes that belong together: wear enough of them and they do something more */
struct Attire {
  Str id, name, icon, text;
  std::vector<Str> of;
  int need = 3;
  Powers p;
};
struct Stack;
struct Data {
  std::vector<Attire> kits;
  Table<ItemDef> items;
  std::vector<Recipe> recipes;
  Table<BuildDef> build;
  std::vector<Str> cats;
  Table<NodeDef> nodes;
  Table<MobDef> mobs;
  double trollRage = 9;
  std::unordered_map<Str, std::vector<Drop>> loot;
  std::vector<Trade> trades, wares;
  std::vector<PackDef> packs;
  std::vector<Crop> crops;
  std::vector<CrewDef> crew;
  std::vector<ErrandDef> errands;
  std::vector<RuneDef> runes;
  std::vector<Page> pages;
  std::vector<Goal> goals;
  std::vector<Str> colors;
  Table<BossDef> bosses; /** how each rune is drawn: strokes of x, y pairs in a box one high */
  std::unordered_map<Str, std::vector<std::vector<float>>> strokes;
  Table<Upg> upg;
  Table<Mod> mods;
  std::vector<Named> paints;
  std::vector<Beast> beasts;
  const Beast* beast(const Str& k) const {
    for (const Beast& b : beasts)
      if (b.k == k) return &b;
    return nullptr;
  }
  std::vector<Habitat> habitats;
  Table<Hero> heroes;
  Hero plain;
  Table<Branch> branches;
  Table<Perk> perks;
  std::vector<Named> dyes, hairs;
  std::vector<Str> patterns;
  const Recipe* recipe(const Str& id) const {
    for (const auto& r : recipes)
      if (r.id == id) return &r;
    return nullptr;
  }
};
extern Data D;
void loadData(std::string_view json);
inline const ItemDef& ITEM(const Str& i) { return D.items[i]; }
inline const BuildDef& BUILD(const Str& t) { return D.build[t]; }
inline const MobDef& MOB(const Str& k) { return D.mobs[k]; }

const Hero& heroOf(const Str& id);
int pointsAt(double xp);
inline double xpFor(int n) { return 70. * n + 9. * n * n; }
int spent(const Perks& k, const Str& branch = "");
/** empty when the skill can be learned, otherwise the reason it cannot */
Str canLearn(const Perks& k, double xp, const Str& id);
Powers powers(const Str& hero, const Perks& k);
/** how many pieces of a kit are worn */ int wornOf(const Attire& k, const Stack* eq);
/** what clothes and whole kits add to somebody */ void dressed(Powers& p, const Stack* eq);
/** the skis somebody would use: the ones in hand, or the best in the pack */ const Stack* skisOf(const std::vector<Stack>& v, int held);
/** a price after savings; nothing ever becomes free */
Cost cut(const Cost& c, double k);
Dye cleanDye(const J& v);

// ---------------------------------------------------------------- things carried
struct Stack {
  Str i;
  int n = 0;
  double d = -1;
  std::vector<Str> u;
  Dye c;
  explicit operator bool() const { return n > 0; }
  bool worn() const { return d >= 0; }
  void clear() { *this = Stack{}; }
  J json() const;
  static Stack from(const J& j);
};
using Inv = std::vector<Stack>;
J invJson(const Inv& v);
Inv invFrom(const J& j);
struct Gear {
  const ItemDef* def = nullptr;
  double dmg = 0, power = 0, dur = 0, reach = 0, stam = 1, spd = 0, bleed = 0, troll = 1, draw = .8, guard = 0, warm = 0, dry = 0,
         carry = 0, armor = 0, sneak = 0, knock = 0, crit = 0, leech = 0, chill = 0, sear = 0, loot = 0, mend = 0, haste = 0, learn = 0,
         regen = 0, dawn = 1, want = 0, swim = 0, wind = 0, glide = 0, climb = 0, carve = 0, hop = 0, push = 0, scare = 0, buoy = 0;
  explicit operator bool() const { return def; }
};
/** what an item is worth once its improvements are counted */
Gear gear(const Stack& s);
/** an arrow or a bolt, something a quiver holds */ bool missile(
    const Str& i); /** what goes on the string: the kind asked for, or the best there is */
Str loadWith(const ItemDef& d, const Str& want, const std::function<int(const Str&)>& have);
/** it wears out, and it has worn out: still there, and good for nothing until a forge sees to it */ bool wears(const Stack& s);
bool broken(
    const Stack&
        s); /** things worth keeping when they break: anything improved, anything made at a bench or a forge, anything no recipe gives back */
bool keeps(const Stack& s); /** what a forge asks to make it new again, by how worn it is */
Cost renewCost(const Stack& s);
/** how many runes fit, and how many are set */ int sockets(const Stack& s);
int runesIn(const Stack& s); /** an item with its improvements in one word, and back */
Str tag(const Stack& s);
Stack untag(const Str& t);
Str classOf(const Str& i);
std::vector<Str> modsFor(const Stack& s);
