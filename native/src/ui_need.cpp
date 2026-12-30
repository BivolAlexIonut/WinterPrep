/** What something takes, how much of it is still missing, and where in the valley the rest comes from. Search, too. */
#include "ui.h"
using namespace pal;
static Str S(int n) { return std::to_string(n); }
/** small letters without their hats, so that "glogg" finds Gløgg */
Str plainText(const Str& s) {
  static const std::vector<std::pair<Str, Str>> F{{"ø", "o"}, {"Ø", "o"}, {"å", "a"}, {"Å", "a"}, {"æ", "ae"}, {"Æ", "ae"},
                                                  {"é", "e"}, {"ä", "a"}, {"ö", "o"}, {"Á", "a"}, {"á", "a"},  {"’", "'"},
                                                  {"ă", "a"}, {"â", "a"}, {"î", "i"}, {"ș", "s"}, {"ț", "t"}};
  Str o;
  for (size_t i = 0; i < s.size();) {
    bool hit = false;
    if ((unsigned char)s[i] >= 0x80)
      for (const auto& [a, b] : F)
        if (!s.compare(i, a.size(), a)) {
          o += b;
          i += a.size();
          hit = true;
          break;
        }
    if (!hit) o += (char)std::tolower((unsigned char)s[i++]);
  }
  return o;
}
/** what people type, in English and Romanian, and what the game calls it */
static const std::vector<std::pair<Str, Str>>& othernames() {
  static const std::vector<std::pair<Str, Str>> N{{"cupru", "copper"},
                                                  {"arama", "copper"},
                                                  {"cositor", "tin"},
                                                  {"staniu", "tin"},
                                                  {"bronz", "bronze"},
                                                  {"argint", "silver"},
                                                  {"aur", "gold"},
                                                  {"lut", "clay"},
                                                  {"argila", "clay"},
                                                  {"ceramica", "clay"},
                                                  {"cana", "cup"},
                                                  {"cani", "cup"},
                                                  {"pahar", "goblet"},
                                                  {"bol", "bowl"},
                                                  {"boluri", "bowl"},
                                                  {"castron", "bowl"},
                                                  {"ulcior", "jug"},
                                                  {"oala", "pot"},
                                                  {"tigaie", "pan"},
                                                  {"cazan", "cauldron"},
                                                  {"cremene", "flint"},
                                                  {"granat", "garnet"},
                                                  {"cristal", "crystal"},
                                                  {"cuart", "quartz"},
                                                  {"cuptor", "kiln"},
                                                  {"topitorie", "smelting"},
                                                  {"furnal", "smelting"},
                                                  {"roata olarului", "wheel"},
                                                  {"olar", "potter"},
                                                  {"minereu", "ore"},
                                                  {"minereuri", "ore"},
                                                  {"colier", "pendant"},
                                                  {"inel", "ring"},
                                                  {"brosa", "brooch"},
                                                  {"bijuterii", "charm"},
                                                  {"trepte", "steps"},
                                                  {"scara", "steps"},
                                                  {"oglinda", "mirror"},
                                                  {"lumanare", "candle"},
                                                  {"sfesnic", "candle"},
                                                  {"vaza", "vase"},
                                                  {"baie", "bath"},
                                                  {"coif", "helm"},
                                                  {"corn", "horn"},
                                                  {"bricheta", "striker"},
                                                  {"rucsac", "rucksack"},
                                                  {"gradina", "cold frame"},
                                                  {"garden", "cold frame"},
                                                  {"sera", "glasshouse"},
                                                  {"greenhouse", "glasshouse"},
                                                  {"gaina", "hen"},
                                                  {"gaini", "hen"},
                                                  {"chicken", "hen"},
                                                  {"cotet", "hen"},
                                                  {"capra", "goat"},
                                                  {"lapte", "milk"},
                                                  {"oua", "egg"},
                                                  {"ou", "egg"},
                                                  {"seminte", "seed"},
                                                  {"varza", "kale"},
                                                  {"cabbage", "kale"},
                                                  {"nap", "turnip"},
                                                  {"orz", "barley"},
                                                  {"wheat", "barley"},
                                                  {"fantana", "well"},
                                                  {"moara", "mill"},
                                                  {"gater", "saw"},
                                                  {"dus", "shower"},
                                                  {"chiuveta", "tap"},
                                                  {"robinet", "tap"},
                                                  {"apeduct", "tap"},
                                                  {"sanie", "sled"},
                                                  {"caine", "dog"},
                                                  {"caini", "dog"},
                                                  {"clopot", "bell"},
                                                  {"bere", "ale"},
                                                  {"beer", "ale"},
                                                  {"ciuperci", "mushroom"},
                                                  {"ierburi", "herb"},
                                                  {"boiler", "boiler"},
                                                  {"sauna", "sauna"},
                                                  {"drum", "path"},
                                                  {"pivnita", "cellar"},
                                                  {"sopron", "shed"},
                                                  {"fan", "hay"},
                                                  {"sperietoare", "scarecrow"},
                                                  {"teracota", "tiled"},
                                                  {"mangal", "charcoal"},
                                                  {"carbune de lemn", "charcoal"},
                                                  {"banca", "bench"},
                                                  {"acoperis", "roof"},
                                                  {"apa", "water"},
                                                  {"arbaleta", "crossbow"},
                                                  {"arc", "bow"},
                                                  {"arma", "weapons"},
                                                  {"atelier", "workbench"},
                                                  {"bandaj", "bandage"},
                                                  {"bat", "stick"},
                                                  {"bete", "stick"},
                                                  {"blana", "pelt"},
                                                  {"board", "plank"},
                                                  {"box", "chest"},
                                                  {"branch", "stick"},
                                                  {"bustean", "log"},
                                                  {"caciula", "hat"},
                                                  {"carbune", "coal"},
                                                  {"carne", "meat"},
                                                  {"ceai", "tea"},
                                                  {"ciocan", "hammer"},
                                                  {"cizme", "boot"},
                                                  {"cort", "tent"},
                                                  {"covor", "rug"},
                                                  {"cufar", "chest"},
                                                  {"cuie", "nail"},
                                                  {"cutit", "knife"},
                                                  {"eat", "food"},
                                                  {"fabric", "cloth"},
                                                  {"fat", "tallow"},
                                                  {"felinar", "lantern"},
                                                  {"fereastra", "window"},
                                                  {"fier", "iron"},
                                                  {"fireplace", "hearth"},
                                                  {"fishing", "rod"},
                                                  {"foc", "fire"},
                                                  {"forja", "forge"},
                                                  {"franghie", "rope"},
                                                  {"fur", "pelt"},
                                                  {"gard", "fence"},
                                                  {"geaca", "coat"},
                                                  {"geam", "window"},
                                                  {"ghete", "boot"},
                                                  {"gloves", "mitten"},
                                                  {"haina", "coat"},
                                                  {"haine", "coat"},
                                                  {"heal", "medicine"},
                                                  {"incaltaminte", "boot"},
                                                  {"jacket", "coat"},
                                                  {"lada", "crate"},
                                                  {"lampa", "lamp"},
                                                  {"lance", "spear"},
                                                  {"leatherwork", "leather"},
                                                  {"lemn", "log"},
                                                  {"lemne", "firewood"},
                                                  {"lopata", "shovel"},
                                                  {"lumina", "lamp"},
                                                  {"mancare", "food"},
                                                  {"manusi", "mitten"},
                                                  {"masa", "table"},
                                                  {"medicament", "medicine"},
                                                  {"oase", "bone"},
                                                  {"os", "bone"},
                                                  {"otel", "steel"},
                                                  {"paine", "bread"},
                                                  {"palarie", "hat"},
                                                  {"panza", "cloth"},
                                                  {"pat", "bed"},
                                                  {"pene", "feather"},
                                                  {"perete", "wall"},
                                                  {"peste", "fish"},
                                                  {"piatra", "stone"},
                                                  {"piele", "hide"},
                                                  {"podea", "floor"},
                                                  {"rasina", "resin"},
                                                  {"rock", "stone"},
                                                  {"sabie", "sword"},
                                                  {"sageata", "arrow"},
                                                  {"sageti", "arrow"},
                                                  {"scandura", "plank"},
                                                  {"scari", "stairs"},
                                                  {"scaun", "chair"},
                                                  {"schiuri", "ski"},
                                                  {"scut", "shield"},
                                                  {"semineu", "hearth"},
                                                  {"seu", "tallow"},
                                                  {"sfoara", "rope"},
                                                  {"shoes", "boot"},
                                                  {"soba", "stove"},
                                                  {"sticla", "glass"},
                                                  {"string", "rope"},
                                                  {"sulita", "spear"},
                                                  {"supa", "soup"},
                                                  {"tarnacop", "pick"},
                                                  {"topor", "axe"},
                                                  {"torta", "torch"},
                                                  {"undita", "rod"},
                                                  {"unealta", "tools"},
                                                  {"unelte", "tools"},
                                                  {"usa", "door"},
                                                  {"wood", "log"}};
  return N;
}
bool within(const Str& q, const Str& t) {
  const Str n = plainText(t);
  if (n.find(q) != Str::npos) return true;
  if (q.size() >= 3)
    for (const auto& [a, b] : othernames())
      if (a.rfind(q, 0) == 0 && n.find(b) != Str::npos) return true;
  return false;
}
const std::unordered_map<Str, Str>& benches() {
  static const std::unordered_map<Str, Str> N{{"", "by hand"},
                                              {"fire", "at a fire"},
                                              {"workbench", "at a workbench"},
                                              {"chop", "at a chopping block"},
                                              {"loom", "at a loom"},
                                              {"forge", "at a forge"},
                                              {"smelt", "at a smelting pit or a forge"},
                                              {"wheel", "at a potter’s wheel"},
                                              {"pitkiln", "in a pit kiln"}};
  return N;
}
Str joined(const std::vector<Str>& l, size_t most) {
  Str o;
  for (size_t i = 0; i < l.size() && i < most; i++)
    o += (i ? i + 1 == std::min(l.size(), most) && l.size() <= most ? " and " : ", " : "") + l[i];
  if (l.size() > most) o += " and others";
  return o;
}
Str listed(const Cost& c) {
  std::vector<Str> l;
  for (const auto& [i, n] : c) l.push_back(qty(n, i));
  return joined(l, 9);
}
/** every way to come by a thing, read from the same tables the rules use */
std::vector<std::pair<Str, Str>> Ui::sources(const Str& i) const {
  std::vector<std::pair<Str, Str>> o;
  const ItemDef& d = ITEM(i);
  static const std::unordered_map<Str, Str> HINT{
      {"ore", "Red bogs hide it, and bare rock has it more often than snow does. Swing a pick."},
      {"copperore", "Rock with green crusts, a dozen places in the valley. One lies within a short walk of the beach. Swing a pick."},
      {"tinore", "Pale grey rock with heavy black grains, more often on bare slopes than in the forest."},
      {"silverore", "Dark rock with white bands and grey cubes in it, up in the hills. The old mine had some."},
      {"soapstone", "Smooth green-grey rock, soft as candle. It comes off fast."},
      {"clay", "Brown banks near water, low down. Even a stone pick will do."},
      {"flint", "Black lumps in white chalk, low down and near water."},
      {"garnet", "Red eyes in dark slate, up in the hills. Now and then in tin rock."},
      {"crystal", "Clear spikes on white quartz, high up."},
      {"goldnugget", "A yellow gleam in quartz, and sometimes in a silver vein."},
      {"coal", "Black seams in the rock all over the valley, the old mine, and trees the forest fire left. Or burn your own."},
      {"fish", "A rod at a hole in the ice or on an open shore, or a fish trap that works while you sleep."},
      {"dmeat", "Hang raw meat on a drying rack and wait half a day."},
      {"dfish", "Hang raw fish on a drying rack and wait half a day."},
      {"water", "Any burning fire melts snow. Open lakes and the river can be drunk from as they are."},
      {"stariron", "On clear nights a star may fall. The map marks roughly where."},
      {"pearl", "Now and then in river mussels, in the shallows of open water."},
      {"amber", "Something golden on the beach, washed up between the stones."},
      {"peat", "Dark banks in the bog."},
      {"log", "Fell a tree. It is heavy: a sled carries far more than you do."},
      {"resin", "Spruce and pine drop it when they are felled, not every time."},
      {"blubber", "Seals and walruses on the ice, or the whale when one has stranded."},
      {"trollheart", "The troll walks on the nights of day 6, 9 and 12."},
      {"burnt", "Food forgotten over a fire turns into it."},
      {"dog",
       "Áilu gives a husky to whoever brings eight dried meats. A lost one roams the forest: hold food in your hand and let it come."}};
  if (auto h = HINT.find(i); h != HINT.end()) o.push_back({d.icon, h->second});
  std::map<Str, std::vector<Str>> by;
  for (const auto& [k, n] : D.nodes.list) {
    bool has_ = i == "log" && n.logs > 0;
    for (const Drop& q : n.drops)
      if (q.i == i) has_ = true;
    if (has_ && !has(by[n.tool], lower(n.name))) by[n.tool].push_back(lower(n.name));
  }
  if (!by[""].empty()) o.push_back({d.icon, "Pick it up: " + joined(by[""], 5) + "."});
  if (!by["axe"].empty()) o.push_back({"i_stoneaxe", "With an axe: " + joined(by["axe"], 5) + "."});
  if (!by["pick"].empty()) o.push_back({"i_pick", "With a pick: " + joined(by["pick"], 5) + "."});
  int made = 0;
  for (const Recipe& r : D.recipes)
    if (r.out == i && made++ < 2)
      o.push_back({r.at == "forge"       ? Str("forge")
                   : r.at == "workbench" ? Str("workbench")
                   : r.at == "fire"      ? Str("campfire")
                   : r.at == "loom"      ? Str("loom")
                   : r.at == "chop"      ? Str("choppingblock")
                   : r.at == "smelt"     ? Str("smeltpit")
                   : r.at == "wheel"     ? Str("potwheel")
                   : r.at == "pitkiln"   ? Str("pitkiln")
                                         : Str("i_hammer"),
                   "Make " + (r.n > 1 ? S(r.n) + " " : Str()) + benches().at(r.at) +
                       (r.up.empty() ? Str() : " with " + lower(D.upg[r.up].name)) +
                       (r.in.empty() ? Str(", from snow.") : ", from " + listed(r.in) + ".")});
  for (const Crop& c : D.crops) {
    if (c.out == i)
      o.push_back(
          {"coldframe", "Grow it from " + lower(ITEM(c.seed).name) + ": a cold frame or a glasshouse outdoors, a planter in a warm room."});
    if (c.seed == i) o.push_back({d.icon, "Every harvest gives a few back."});
  }
  for (const auto& [k, b] : D.build.list) {
    if (b.work.days > 0 && b.work.out == i) {
      Str from;
      if (!b.work.in.empty()) from = ", from " + listed(b.work.in);
      static const std::unordered_map<Str, Str> W{{"fire", " It needs a burning fire beside it."},
                                                  {"wind", " It needs wind."},
                                                  {"river", " It stands beside open water."},
                                                  {"warm", " It needs a warm room."}};
      auto w = W.find(b.work.need);
      o.push_back({b.icon.empty() ? k : b.icon, "Build a " + lower(b.name) + from + "." + (w == W.end() ? Str() : w->second)});
    }
    if (b.herd.most && b.herd.out == i)
      o.push_back({b.icon.empty() ? k : b.icon, "Keep a " + lower(ITEM(b.herd.beast).name) + " in a " + lower(b.name) + "."});
  }
  if (i == "coldwater") o.push_back({"well", "Fill bottles at a well, or at a kitchen tap: F."});
  for (const Recipe& r : D.recipes)
    if (r.best == i) o.push_back({"campfire", "Cook " + listed(r.in) + " over a fire yourself, golden on both sides."});
  std::vector<Str> game, great;
  bool secret = false;
  for (const auto& [k, m] : D.mobs.list)
    for (const Drop& q : m.drops)
      if (q.i == i) {
        if (m.mood == "boss" || D.bosses.has(k)) {
          if (g.met(k)) great.push_back(m.name.substr(0, m.name.find(',')));
          else secret = true;
        } else if (!m.legend) game.push_back(lower(m.name.substr(0, m.name.find(','))));
        else secret = true;
        break;
      }
  for (const auto& [k, b] : D.bosses.list) {
    bool g_ = "rune_" + b.rune == i;
    if (g_) {
      if (g.met(k)) great.push_back(MOB(k).name.substr(0, MOB(k).name.find(',')));
      else secret = true;
    }
  }
  if (!game.empty()) o.push_back({"i_hide", "Hunt: " + joined(game, 6) + "."});
  if (!great.empty()) o.push_back({"i_runesilver", joined(great, 4) + (great.size() > 1 ? " leave it behind." : " leaves it behind.")});
  static const std::pair<const char*, const char*> LOOT[] = {
      {"hut", "hunters’ huts"}, {"farm", "the abandoned farm"},           {"church", "the stave church"},  {"ship", "the ship in the ice"},
      {"mine", "the old mine"}, {"drift", "lifeboats that drift ashore"}, {"gift", "gifts from the nisse"}};
  std::vector<Str> at;
  for (const auto& [k, n] : LOOT)
    if (auto l = D.loot.find(k); l != D.loot.end())
      for (const Drop& q : l->second)
        if (q.i == i) {
          at.push_back(n);
          break;
        }
  if (!at.empty()) o.push_back({"chest", "Look in " + joined(at, 4) + "."});
  for (const Trade& t : D.trades)
    if (t.get == i) {
      o.push_back({"i_brunost", "Áilu at the lavvu trades " + qty(t.nt, i) + " for " + qty(t.ng, t.give) + "."});
      break;
    }
  for (const Trade& t : D.wares)
    if (t.get == i) {
      o.push_back({"i_thermos", "Jon the pedlar has it for " + qty(t.ng, t.give) + ", when he passes."});
      break;
    }
  for (const CrewDef& c : D.crew)
    for (const Drop& q : c.make)
      if (q.i == i) {
        o.push_back({"h_" + c.look, c.name + " brings some every morning, once they live with you."});
        goto done;
      }
done:
  if (o.empty() && secret) o.push_back({"i_runesilver", "One of the great beasts guards it. The saga book (L) knows more."});
  if (o.empty()) o.push_back({d.icon, "Nobody has said. Keep your eyes open."});
  return o;
}
/** true while the mouse has been held still on something long enough to mean a question */
bool Ui::asks(const Str& id, bool over) {
  if (over && k.in.hit[0]) ask = {id, k.now, false};
  if (ask.id != id || !k.in.down[0]) return false;
  if (over && k.now - ask.t > .3) ask.shown = true;
  return ask.shown;
}
void Ui::origin() {
  if (pop.empty()) {
    popT = 0;
    popWas.clear();
    return;
  }
  const Str i = pop;
  if (popWas != i) {
    popWas = i;
    popT = 0;
    k.sound("ui");
  }
  popT += k.dt;
  if (!D.items.has(i)) return;
  const ItemDef& d = ITEM(i);
  const auto l = sources(i);
  const double w = std::min(372., c.W - 20), iw = w - 58;
  double h = 52;
  std::vector<double> hs;
  for (const auto& q : l) {
    hs.push_back(std::max(28., c.paraH(q.second, iw, 14.5, PLAIN, 18.5)) + 8);
    h += hs.back();
  }
  h += 6;
  if (popPin) h += 20;
  const double e = Kit::back(popT / .16), x = clamp(popX + 18, 8, c.W - w - 8), y = clamp(popY - h * .35, 8, c.H - h - 8), al = c.alpha;
  const Rect r{x, y, w, h};
  k.solid(r);
  c.alpha = al * std::min(1., popT / .08);
  c.push(popX, popY, .92 + .08 * e);
  c.shadow(r, 6, 26, Col(0, .7));
  c.box(r, Col(0x1a2c49, .985), Col(0x0f1b30, .985), 6, Col(gold), 1.5);
  c.icon(d.icon, x + 10, y + 7, 38);
  c.text(c.fit(d.name, w - 150, 17.5, TITLE), x + 56, y + 6, 17.5, Col(snow), TITLE, 24);
  c.text("How to get it", x + 56, y + 28, 13, Col(gold), BOLD, 17);
  const int have = g.have(i, k.now);
  c.right(have ? "you have " + S(have) : Str("you have none"), x + w - 12, y + 8, 13.5, Col(have ? ok : mute), BOLD, 20);
  double yy = y + 52;
  for (size_t q = 0; q < l.size(); q++) {
    c.icon(l[q].first, x + 14, yy, 28);
    c.para(l[q].second, x + 50, yy + 3, iw, 14.5, Col(0xd3deec), PLAIN, 18.5);
    yy += hs[q];
  }
  if (popPin) c.text("Click anywhere to close", x + 50, yy, 12.5, Col(mute), PLAIN, 18);
  c.pop();
  c.alpha = al;
  if (!popPin) pop.clear();
}
void Ui::tellOf(const Str& i, bool pin) {
  pop = i;
  if (pin || popWas != i) {
    popX = k.in.mx;
    popY = k.in.my;
  }
  popPin = pin;
}
/** the ledger of one thing: every ingredient, what lies at hand, what is still to be found */
double Ui::ledger(const Str& key, double x, double y, double w) {
  const bool house = starts(key, "b:");
  const Str id = key.substr(2);
  const Recipe* R = house ? nullptr : D.recipe(id);
  if (!house && !R) return 0;
  const BuildDef* B = house ? &BUILD(id) : nullptr;
  const Cost in = house ? price(id) : R->in;
  const Str title = house ? B->name : ITEM(R->out).name + (R->n > 1 ? " ×" + S(R->n) : ""),
            icon = house ? B->icon.empty() ? id : B->icon : ITEM(R->out).icon, desc = house ? B->desc : ITEM(R->out).desc;
  const bool here = house || (g.station(R->at) && (R->up.empty() || g.station(R->at, R->up))), all = can(in);
  const double pad = 12, iw = w - 2 * pad, dh = desc.empty() ? 0 : c.paraH(desc, iw - 60, 14, PLAIN, 18);
  const double top = std::max(54., 30 + dh) + 8;
  double h = top;
  for (size_t q = 0; q < in.size(); q++) h += 36;
  if (!house) h += 30;
  if (!house && !R->keep.empty()) h += 30;
  h += 48;
  const Rect r{x, y, w, h};
  const double born = k.age("led" + key);
  c.shadow(r, 6, 16, Col(gold, .22 + .3 * clamp(1 - born * 2)));
  c.box(r, Col(0x1b2f4f), Col(0x111f37), 6, Col(gold, .75), 1.5);
  c.icon(icon, x + pad, y + 9, 46);
  c.text(c.fit(title, iw - 90, 18.5, TITLE), x + pad + 58, y + 7, 18.5, Col(snow), TITLE, 25);
  if (dh) c.para(desc, x + pad + 58, y + 32, iw - 60, 14, Col(soft), PLAIN, 18);
  const Rect xr{x + w - 32, y + 9, 22, 22};
  c.sign("cross", xr.x + 5, xr.y + 5, 12, Col(k.over(xr) ? snow : mute));
  if (k.click("ledx", xr)) {
    ledg.clear();
    trail.clear();
    k.sound("ui");
    return 0;
  }
  double yy = y + top;
  int missing = 0;
  for (const auto& [i, n] : in) {
    const int have = g.have(i, k.now), left = std::max(0, n - have);
    missing += left > 0;
    const ItemDef& d = ITEM(i);
    const Rect q{x + 6, yy, w - 12, 33};
    const bool ov = k.over(q);
    const double hv = k.ease("lr" + i, ov ? 1 : 0, 18);
    if (hv > .02) c.box(q, Col(0xffffff, .07 * hv), 4);
    c.icon(d.icon, q.x + 6, q.y + 2, 29);
    c.text(c.fit(d.name, w * .36, 15.5, BOLD), q.x + 42, q.y, 15.5, Col(snow), BOLD, 33);
    const double bx = q.x + 48 + w * .36, bw = w * .22, v = k.ease("lb" + key + i, clamp(have / (double)std::max(1, n)), 6);
    k.meter({bx, q.y + 13, bw, 7}, v, Col(left ? 0xd98a3a : 0x7fbf7a), Col(left ? 0xe8b04a : 0x9bd890), Col(0x0a1322));
    c.text(S(have) + " of " + S(n), bx + bw + 9, q.y, 14.5, Col(left ? soft : 0x9bd890), BOLD, 33);
    if (left) c.right(S(left) + " more", q.x + q.w - 10, q.y, 15, Col(bad), BOLD, 33);
    else c.sign("check", q.x + q.w - 26, q.y + 9, 15, Col(ok));
    if (asks("lr" + key + i, ov)) tellOf(i, false);
    else if (k.click("lr" + key + i, q) && !ask.shown) {
      const Recipe* sub = nullptr;
      for (const Recipe& z : D.recipes)
        if (z.out == i) {
          sub = &z;
          break;
        }
      if (sub) {
        trail.push_back(key);
        ledg = "r:" + sub->id;
        k.sound("page");
      } else tellOf(i, true);
    }
    if (ov && !k.in.down[0]) k.tip("Hold: where it comes from. Click: how it is made");
    yy += 36;
  }
  if (!house && !R->keep.empty()) {
    const bool ok_ = g.have(R->keep, k.now) > 0;
    c.icon(ITEM(R->keep).icon, x + 10, yy + 1, 26);
    c.text("With a " + lower(ITEM(R->keep).name) + (ok_ ? ". It is not used up" : " at hand. It is not used up"), x + 42, yy, 14.5,
           Col(ok_ ? soft : bad), BOLD, 28);
    if (k.click("ledkeep", {x + 6, yy, w - 12, 28})) {
      trail.push_back(key);
      ledg = "r:" + R->keep;
    }
    yy += 30;
  }
  if (!house) {
    Str t = benches().at(R->at);
    t[0] = (char)std::toupper(t[0]);
    if (!R->up.empty()) t += " with " + lower(D.upg[R->up].name);
    c.sign(here ? "check" : "cross", x + 14, yy + 7, 13, Col(here ? ok : bad));
    c.text(t + (here ? "" : ", not in reach"), x + 36, yy, 14.5, Col(here ? soft : bad), BOLD, 28);
    yy += 30;
  }
  double bx = x + pad;
  auto b = [&](const Str& i, const Str& l, bool hot) {
    const double bw = c.width(l, 15, BOLD) + 24;
    const Rect q{bx, yy + 5, bw, 33};
    bx += bw + 7;
    return k.button("led" + i, q, l, {hot, false, 15});
  };
  if (!trail.empty() && b("back", "Back", false)) {
    ledg = trail.back();
    trail.pop_back();
    k.sound("page");
    return h + 10;
  }
  if (house) {
    if (all && b("go", "Place it", true)) {
      const Str q = id;
      ledg.clear();
      trail.clear();
      close();
      building = q;
      k.sound("ui");
      return h + 10;
    } else if (!all && b("try", "See it in place", false)) {
      const Str q = id;
      ledg.clear();
      trail.clear();
      close();
      building = q;
      k.sound("ui");
      return h + 10;
    }
  } else if (all && here) {
    if (b("go", "Make it", true)) send(J::obj({{"c", "craft"}, {"r", id}, {"n", 1}}));
    if (b("go5", "Make five", false)) send(J::obj({{"c", "craft"}, {"r", id}, {"n", 5}}));
  }
  if (b("want", want == key ? "Forget it" : "Keep in sight", want == key)) {
    want = want == key ? Str() : key;
    k.sound("ui");
    if (onKeep) onKeep();
  }
  if (missing) c.right(missing == 1 ? Str("one thing short") : S(missing) + " things short", x + w - pad, yy + 5, 14, Col(bad), BOLD, 33);
  return h + 10;
}
/** the thing you decided to make, beside the task of the day */
double Ui::wanted(double y) {
  if (want.empty()) return 0;
  const bool house = starts(want, "b:");
  const Str id = want.substr(2);
  const Recipe* R = house ? nullptr : D.recipe(id);
  if ((!house && !R) || (house && !D.build.has(id))) {
    want.clear();
    return 0;
  }
  const Cost in = house ? price(id) : R->in;
  const bool all = can(in);
  const double h = 33 + (all ? 20 : 0) + in.size() * 20.;
  const Rect r{14, y, 252, h};
  k.solid(r);
  c.box(r, Col(0x182a45, .88), Col(0x101d33, .88), 4, Col(all ? 0x7fbf7a : k.over(r) ? gold : line), 1);
  c.icon(house ? BUILD(id).icon.empty() ? id : BUILD(id).icon : ITEM(R->out).icon, 20, y + 4, 24);
  c.text(c.fit(house ? BUILD(id).name : ITEM(R->out).name, 178, 15, BOLD), 50, y + 4, 15, Col(gold), BOLD, 24);
  const Rect x{r.x + r.w - 25, y + 6, 20, 20};
  c.sign("cross", x.x + 5, x.y + 5, 10, Col(k.over(x) ? snow : mute));
  if (k.click("wantx", x)) {
    want.clear();
    if (onKeep) onKeep();
    return 0;
  }
  double yy = y + 30;
  for (const auto& [i, n] : in) {
    const int have = g.have(i, k.now);
    c.text(c.fit(ITEM(i).name, 150, 14, PLAIN), 27, yy, 14, Col(have >= n ? 0x9bd890 : soft), PLAIN, 19);
    c.right(S(std::min(have, n)) + " / " + S(n), r.x + r.w - 12, yy, 14, Col(have >= n ? 0x9bd890 : snow), BOLD, 19);
    yy += 20;
  }
  if (all) c.text(house ? Str("Ready. Press B to place it") : "Ready, " + benches().at(R->at), 27, yy, 14, Col(ok), BOLD, 19);
  if (k.click("wanted", r)) {
    cont.clear();
    show(house ? "build" : "pack");
    ptab = "craft";
    ledg = want;
    trail.clear();
  }
  return h + 5;
}
/** things with this name that nobody makes: they can only be found */
double Ui::findings(const Str& q, double x, double y, double w) {
  std::vector<Kit::Card> cs;
  std::vector<Str> ids;
  for (const auto& [i, d] : D.items.list) {
    if (d.hidden || !within(q, d.name)) continue;
    bool made = false;
    for (const Recipe& r : D.recipes)
      if (r.out == i) made = true;
    if (made) continue;
    Kit::Card e;
    e.id = "fi" + i;
    e.icon = d.icon;
    e.title = d.name;
    const int n = g.have(i, k.now);
    e.price = {{n ? "you have " + S(n) : Str("where to find it"), Col(n ? ok : mute)}};
    e.tip = d.desc;
    cs.push_back(e);
    ids.push_back(i);
  }
  if (cs.empty()) return 0;
  c.text("Found, not made", x, y, 15.5, Col(gold), TITLE, 22);
  int u = -1, how = 0;
  const double h = 27 + k.cards(cs, x, y + 27, w, 205, 42, u, how) + 13;
  if (k.hotCard >= 0 && asks("fi" + ids[k.hotCard], true)) tellOf(ids[k.hotCard], false);
  else if (u >= 0 && !ask.shown) tellOf(ids[u], true);
  return h;
}
/** the line one types into, with a cross to empty it. True when the text changed */
bool Ui::seeker(const Str& id, Rect r, Str& v, const Str& hint) {
  const Str was = v;
  k.field(id, {r.x, r.y, r.w, r.h}, v, 24, hint);
  if (v.empty()) c.sign("search", r.x + r.w - 25, r.y + r.h / 2 - 7, 14, Col(0x7d8ea8));
  else {
    const Rect x{r.x + r.w - 29, r.y + 3, 26, r.h - 6};
    c.sign("cross", x.x + 8, r.y + r.h / 2 - 5, 10, Col(k.over(x) ? snow : mute));
    if (k.click(id + "x", x)) v.clear();
  }
  return v != was;
}
bool Ui::matches(const Recipe& r, const Str& q) const {
  if (within(q, ITEM(r.out).name) || within(q, r.cat)) return true;
  for (const auto& [i, n] : r.in)
    if (within(q, ITEM(i).name)) return true;
  return false;
}
bool Ui::matches(const BuildDef& d, const Str& q) const {
  if (within(q, d.name) || within(q, d.acceptName)) return true;
  for (const auto& [i, n] : d.cost)
    if (within(q, ITEM(i).name)) return true;
  return false;
}
/** a rucksack grows four times */
double Ui::bagTab(double x, double y, double w) {
  double h = 4 +
             c.para("Your rucksack holds " + S((int)g.inv.size()) + " things and you walk easily under " + S((int)g.cap) +
                        " kg. A workbench makes it bigger, one step after another. It keeps what you have done to it, even if you fall.",
                    x, y + 4, w, 15, Col(soft), PLAIN, 20) +
             12;
  const bool here = g.station("workbench");
  std::vector<Kit::Card> cs;
  for (int i = 0; i < (int)D.packs.size(); i++) {
    const PackDef& p = D.packs[i];
    Kit::Card q;
    q.id = "bag" + S(i);
    q.icon = p.model;
    q.title = p.name;
    q.desc = p.desc;
    if (i < g.pack) q.done = q.off = true;
    else {
      q.price = {{"+" + S(p.slots) + " places, +" + S((int)p.kg) + " kg", Col(gold)}};
      for (const Span& s : cost(p.cost)) q.price.push_back(s);
      if (i > g.pack) q.price.push_back({"after " + lower(D.packs[i - 1].name), Col(mute)});
      else if (!here) q.price.push_back({"by a workbench", Col(bad)});
    }
    q.dim = i > g.pack || (i == g.pack && (!here || !can(p.cost)));
    cs.push_back(q);
  }
  int u = -1, how = 0;
  h += k.cards(cs, x, y + h, w, 330, 58, u, how);
  if (u == g.pack) {
    if (here && can(D.packs[u].cost)) {
      send(J::obj({{"c", "bigger"}}));
      k.sound("goal");
    } else k.sound("thud");
  } else if (u >= 0) k.sound("thud");
  if (g.pack < (int)D.packs.size()) {
    h += 12;
    c.text("Still missing", x, y + h, 14.5, Col(mute), BOLD, 20);
    h += 24;
    for (const auto& [i, n] : D.packs[g.pack].cost) {
      const int have = g.have(i, k.now);
      if (have >= n) continue;
      const Rect r{x, y + h, w, 33};
      const bool ov = k.over(r);
      if (ov) c.box(r, Col(0xffffff, .06), 4);
      c.icon(ITEM(i).icon, x + 4, y + h + 2, 29);
      c.text(ITEM(i).name, x + 42, y + h, 15.5, Col(snow), BOLD, 33);
      c.right(S(n - have) + " more", x + w - 8, y + h, 15, Col(bad), BOLD, 33);
      if (asks("bg" + i, ov)) tellOf(i, false);
      else if (k.click("bg" + i, r) && !ask.shown) tellOf(i, true);
      if (ov && !k.in.down[0]) k.tip("Hold or click: where it comes from");
      h += 35;
    }
    if (can(D.packs[g.pack].cost)) {
      c.text("Nothing", x, y + h, 15, Col(ok), BOLD, 22);
      h += 24;
    }
  }
  return h;
}
