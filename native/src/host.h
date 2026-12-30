/** Runs the rules for any number of players, near or far. */
#pragma once
#include "sim.h"
struct Peer {
  virtual ~Peer() = default;
  Str id; /** messages for this player, and now and then a snapshot */
  virtual void deliver(const std::vector<const J*>& ms, const J* snap) = 0;
};
Str cleanName(const Str& s);
struct Host {
  std::unique_ptr<Sim> sim;
  std::vector<Peer*> peers;
  bool paused = false;
  explicit Host(std::unique_ptr<Sim> s) : sim(std::move(s)) {}
  void join(Peer* p, const Str& name, int color, int hair, const Str& ch) {
    drop(p->id);
    flush(nullptr);
    peers.push_back(p);
    sim->join(p->id, cleanName(name), std::abs(color) % 6, std::abs(hair) % 10, ch);
    flush(nullptr);
  }
  void leave(const Str& id) {
    if (!drop(id)) return;
    sim->leave(id);
    flush(nullptr);
  }
  void tick(double dt) {
    if (!paused && !peers.empty()) sim->step(dt);
    const J s = sim->snapshot();
    flush(&s);
  }
  void flush(const J* snap) {
    const auto ms = sim->drain();
    if (ms.empty() && !snap) return;
    for (Peer* p : std::vector<Peer*>(peers)) {
      std::vector<const J*> l;
      for (const J& m : ms) {
        const J& to = m["to"];
        if (to.isNull() || to.str() == p->id) l.push_back(&m);
      }
      p->deliver(l, snap);
    }
  }

  private:
  bool drop(const Str& id) {
    for (size_t i = 0; i < peers.size(); i++)
      if (peers[i]->id == id) {
        peers.erase(peers.begin() + i);
        return true;
      }
    return false;
  }
};
