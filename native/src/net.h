/** Playing together: one player's game keeps the camp, friends connect to it. Plain TCP, each message a length and its text. */
#pragma once
#include "host.h"
#include "game.h"
#include <set>
constexpr int PORT = 24816, PROTOCOL = 29;
#ifdef _WIN32
using Sock = uintptr_t;
#else
using Sock = int;
#endif
constexpr Sock NOSOCK = (Sock)-1;
/** one end of a connection: whole messages in, whole messages out, never waiting */
class Wire {
  public:
  ~Wire() { close(); }
  Wire() = default;
  explicit Wire(Sock s);
  Wire(const Wire&) = delete;
  bool alive() const { return s != NOSOCK; }
  void close();
  void send(const std::string& text); /** reads and writes what it can; hands over each complete message */
  void pump(const std::function<void(const std::string&)>& got, size_t most);
  size_t waiting() const { return out.size() - sent; }
  static bool connect(Wire& w, const std::string& address, std::string& why);

  private:
  Sock s = NOSOCK;
  std::string in, out;
  size_t sent = 0;
};
/** your own game, with the rules running beside it */
struct Alone : Link, Peer {
  Host& h;
  Game& g;
  double* now;
  Alone(Host& h, Game& g, double* now, const Str& uid) : h(h), g(g), now(now) { id = uid; }
  void deliver(const std::vector<const J*>& ms, const J* snap) override {
    for (const J* m : ms) g.apply(*m);
    if (snap) g.snap(*snap, *now);
  }
  void send(const J& c) override {
    h.sim->cmd(id, c);
    h.flush(nullptr);
  }
  void state(const Sim::Report& r) override { h.sim->state(id, r); }
};
/** the open door of a camp */
class Door {
  public:
  Door(Host& h, Str name) : h(h), name(std::move(name)) {}
  ~Door();
  bool open(Str& why);
  void pump(double now);
  int inside() const {
    int n = 0;
    for (const auto& g : guests)
      if (g->in) n++;
    return n;
  }
  std::vector<Str> addresses() const;
  int port = PORT;

  private:
  struct Guest : Peer {
    Wire w;
    bool in = false, gone = false;
    double since = 0, heard = 0;
    explicit Guest(Sock s) : w(s) {}
    void deliver(const std::vector<const J*>& ms, const J* snap) override {
      for (const J* m : ms) w.send(m->dump());
      if (snap && w.waiting() < 400000) w.send("{\"m\":\"snap\",\"s\":" + snap->dump() + "}");
    }
  };
  Host& h;
  Str name;
  Sock ear = NOSOCK, shout = NOSOCK;
  std::vector<std::unique_ptr<Guest>> guests;
};
/** a friend's camp, over the network */
struct Away : Link {
  Wire w;
  Game& g;
  double* now;
  Str why;
  bool lost = false;
  double last = 0;
  Away(Game& g, double* now) : g(g), now(now) { role = Joined; }
  bool open(const Str& address, const J& hello, Str& err);
  void pump();
  void send(const J& c) override { w.send(J::obj({{"c", c}}).dump()); }
  void state(const Sim::Report& r) override { w.send(J::obj({{"s", J::arr({r.x, r.z, r.y, r.r, r.a, r.h, r.f, r.t})}}).dump()); }
};
/** camps open on the same home network */
struct Camp {
  Str name, address;
  int day = 1, there = 1;
  double seen = 0;
};
class Scout {
  public:
  ~Scout();
  void pump(double now);
  std::vector<Camp> camps;

  private:
  Sock s = NOSOCK;
  double next = 0;
};
void netStart();
