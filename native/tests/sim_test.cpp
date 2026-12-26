/** Replays what play_ref.ts recorded and compares every message, snapshot and dice roll with the TypeScript rules. */
#include "../src/sim.h"
#include <fstream>
#include <iostream>
#include <sstream>
static bool same(const J& a, const J& b) {
  if (a.type() == J::Num || a.type() == J::Bool || b.type() == J::Num || b.type() == J::Bool) return (a.isNull() ? 0. : a.num(1e18)) == (b.isNull() ? 0. : b.num(-1e18)) || std::fabs(a.num(1e18) - b.num(-1e18)) < 1e-7 * std::max(1., std::fabs(a.num())); if (a.isNull() || b.isNull()) return !(bool)a && !(bool)b; if (a.isStr() || b.isStr()) return a.str() == b.str();
  if (a.isArr()) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); i++) if (!same(a.at(i), b.at(i))) return false; return true; } for (const auto& [k, v] : a.fields()) if (k != "at" && k != "by" && k != "blown" && k != "done" && k != "stats" && !same(v, b[k])) return false; return true;
}
int main(int argc, char** argv) {
  std::ifstream f("data/game.json"); std::stringstream ss; ss << f.rdbuf(); loadData(ss.str()); simSalt = 12345; int failed = 0;
  for (int fi = 1; fi < argc; fi++) {
    std::ifstream in(argv[fi]); std::string line; std::getline(in, line); const J h = J::parse(line); Sim S(h["seed"].i(), h["diff"].str()); S.join("p1", "Ann", 1, 2, h["ch"].str()); if (h["ch2"].isStr()) S.join("p2", "Bo", 2, 3, h["ch2"].str()); int n = 0, bad = 0; std::vector<Str> last;
    auto fail = [&](const Str& what, const J& a, const J& b) { bad++; std::cout << argv[fi] << " op " << n << " " << what << "\n  ts  " << a.dump().substr(0, 600) << "\n  c++ " << b.dump().substr(0, 600) << "\n"; if (bad == 1) for (const Str& l : last) std::cout << "  before: " << l.substr(0, 200) << "\n"; };
    while (std::getline(in, line) && bad < 3) {
      const J r = J::parse(line); n++; if (r["end"]) { if (!same(r["goals"], J::list(S.goals))) fail("goals", r["goals"], J::list(S.goals)); if (r["structs"].i() != (int)S.st.structs.size()) fail("structs", r["structs"], (int)S.st.structs.size()); break; }
      const J& o = r["op"]; const Str k = o.at(0).str(); last.push_back(o.dump()); if (last.size() > 6) last.erase(last.begin()); Player* p = S.player(o.at(1).str());
      if (k == "cmd") S.cmd(p->id, o.at(2)); else if (k == "give") S.give(*p, o.at(2).str(), o.at(3).i(), -1, true); else if (k == "tp") { p->x = o.at(2).num(); p->z = o.at(3).num(); p->y = S.st.stand(p->x, p->z, 99); } else if (k == "xp") p->xp += o.at(2).num(); else if (k == "time") S.t += o.at(1).num(); else if (k == "hold") p->h = o.at(2).i(); else if (k == "step") for (int i = 0; i < o.at(1).i(); i++) S.step(.1);
      else if (k == "walk" || k == "state") { const J& s = o.at(k == "walk" ? 5 : 2); if (k == "walk") { const double a = o.at(2).num(), l = o.at(3).num(); const Pos q = S.st.move(p->x, p->z, m::sin(a) * l, m::cos(a) * l, .3, false, p->y); if (std::fabs(q.x - s["x"].num()) + std::fabs(q.z - s["z"].num()) + std::fabs(q.y - s["y"].num()) > 1e-9) fail("move", s, J::arr({q.x, q.z, q.y})); } S.state(p->id, {s["x"].num(), s["z"].num(), s["y"].num(), s["r"].num(), s["a"].str(), s["h"].i(), s["f"].i()}); }
      auto ms = S.drain(); auto ts = r["ms"].items(); auto tidy = [](std::vector<J>& l) { auto grown = [](const J& m) { return m["m"].str() == "node" && m["d"].isNull(); }; for (size_t i = 0; i < l.size(); i++) if (grown(l[i])) { size_t e = i; while (e < l.size() && grown(l[e])) e++; std::sort(l.begin() + i, l.begin() + e, [](const J& a, const J& b) { return a["id"].num() < b["id"].num(); }); i = e; } }; tidy(ms); tidy(ts); // regrown nodes come in any order
      auto packs = [](std::vector<J>& l) { size_t b = l.size(); while (b && l[b - 1]["m"].str() == "inv") b--; std::stable_sort(l.begin() + b, l.end(), [](const J& a, const J& c) { return a["to"].str() < c["to"].str(); }); }; packs(ms); packs(ts); // and so do the packs of different people
      for (size_t i = 0; i < std::max(ms.size(), ts.size()) && bad < 3; i++) { const J none, &a = i < ts.size() ? ts[i] : none, &b = i < ms.size() ? ms[i] : none; if (a["m"].str() == "init" && b["m"].str() == "init") continue; if (!same(a, b)) fail("message", a, b); }
      if (k == "step" && bad < 3) { const J s = S.snapshot(); if (!same(r["snap"], s)) fail("snapshot", r["snap"], s); const Player& q = *S.player("p1"); const J at = J::arr({q.x, q.z, q.y}); if (!same(r["at"], at)) fail("position", r["at"], at); if (!same(r["xp"], q.xp)) fail("xp", r["xp"], q.xp); if (r["nx"].i() != S.next) fail("next id", r["nx"], S.next); const double rv = S.R(); if (r["rv"].num() != rv) fail("dice", r["rv"], rv); }
    }
    // a save must come back as the same game
    bool down = false; for (const auto& [id, p] : S.players) if (p->down) down = true; if (!bad && !down) { const Str a = S.save().dump(); Sim T(J::parse(a), S.world); const Str b = T.save().dump(); if (a != b) { size_t i = 0; while (i < a.size() && a[i] == b[i]) i++; std::cout << argv[fi] << " save differs: " << a.substr(i > 80 ? i - 80 : 0, 200) << "\n" << b.substr(i > 80 ? i - 80 : 0, 200) << "\n"; bad++; } } if (bad) failed++; else std::cout << argv[fi] << " same, " << n << " steps, " << S.goals.size() << " goals, " << S.st.structs.size() << " pieces\n";
  } std::cout << (argc - 1 - failed) << " of " << argc - 1 << " games identical\n"; return failed ? 1 : 0;
}
