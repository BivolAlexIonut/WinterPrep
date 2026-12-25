/** Compares valleys with reference lines written by tools/world_ref.ts (read from stdin). */
#include "../src/calendar.h"
#include "../src/world.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
int main(int, char** v) {
  std::ifstream f(v[1]); std::stringstream b; b << f.rdbuf(); loadData(b.str()); Str line; int bad = 0, n = 0; double ms = 0; while (std::getline(std::cin, line)) { const J j = J::parse(line); const int seed = j["seed"].i(); auto t = std::chrono::steady_clock::now(); World w(seed); ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); n++;
    double e = 0, eh = 0, em = 0, en = 0, ew = 0; int kinds = 0; if (w.pois.size() != j["pois"].size()) e = 1e9; else for (size_t i = 0; i < w.pois.size(); i++) { const J& p = j["pois"].at(i); if (p.at(0).str() != w.pois[i].id) e = 1e9; e = std::max({e, std::fabs(p.at(1).num() - w.pois[i].x), std::fabs(p.at(2).num() - w.pois[i].z), std::fabs(p.at(3).num() - w.pois[i].y), std::fabs(p.at(4).num() - w.pois[i].rot)}); }
    for (int i = 0; i < 400; i++) { const double x = ((i * 7919) % 760) - 380 + .3, z = ((long long)i * 104729 % 760) - 380 + .7; eh = std::max(eh, std::fabs(w.height(x, z) - j["h"].at(i).num())); em = std::max({em, std::fabs(w.forest(x, z) - j["misc"].at(i * 4).num()), std::fabs(w.ice(x, z, 3.3) - j["misc"].at(i * 4 + 1).num()), std::fabs(w.sea(x, z) - j["misc"].at(i * 4 + 2).num()), std::fabs(w.slope(x, z) - j["misc"].at(i * 4 + 3).num())}); }
    if ((int)w.nodes.size() == j["nodes"].i()) for (size_t i = 0, k = 0; i < w.nodes.size(); i += 97, k++) { const J& q = j["sample"].at(k); const Node& d = w.nodes[i]; if (q.at(0).str() != d.name() || q.at(6).i() != d.v) kinds++; en = std::max({en, std::fabs(q.at(1).num() - d.x), std::fabs(q.at(3).num() - d.y), std::fabs(q.at(4).num() - d.r), std::fabs(q.at(5).num() - d.s)}); } else kinds = 9999;
    int k = 0; for (double t2 = .1; t2 < 15; t2 += .37) { const Weather q = weatherAt(seed, t2); for (double x : {q.snow, q.wind, q.cloud, q.fog, q.aurora, q.windDir, airTemp(seed, t2, q, 1)}) ew = std::max(ew, std::fabs(x - j["sky"].at(k++).num())); }
    const bool ok = e < 1e-6 && eh < 1e-4 && em < 1e-4 && en < 1e-4 && !kinds && ew < 1e-9 && j["name"].str() == valleyName(seed); if (!ok) { bad++; printf("seed %d %s pois %.3g heights %.3g fields %.3g nodes %.3g kinds %d (%zu/%d) weather %.3g\n", seed, valleyName(seed).c_str(), e, eh, em, en, kinds, w.nodes.size(), j["nodes"].i(), ew); } }
  printf("%d valleys, %d differ from the TypeScript version, %.0f ms each\n", n, bad, ms / n); return bad ? 1 : 0;
}
