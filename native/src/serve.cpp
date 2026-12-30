#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef near
#undef far
#endif
#include "serve.h"
#include "net.h"
#include "store.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <csignal>
#include <ctime>
#include <iostream>
#include <mutex>
#include <thread>
static std::atomic<bool> enough{false}, finished{false};
static void stopNow(int) { enough = true; }
#ifdef _WIN32
/** Windows gives a closing console a few seconds: long enough to write the winter down */
static BOOL WINAPI closing(DWORD) {
  enough = true;
  for (int i = 0; i < 45 && !finished; i++) Sleep(100);
  return TRUE;
}
#endif
static void say(const Str& t) {
  const std::time_t n = std::time(nullptr);
  char b[16];
  std::strftime(b, sizeof b, "%H:%M:%S", std::localtime(&n));
  std::printf("[%s] %s\n", b, t.c_str());
  std::fflush(stdout);
}
int serve(int argc, char** argv, const Str& dir) {
#ifdef _WIN32
  {
    const HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!h || h == INVALID_HANDLE_VALUE || GetFileType(h) == FILE_TYPE_UNKNOWN) {
      AllocConsole();
      SetConsoleTitleA("Morketid server");
      FILE* f;
      freopen_s(&f, "CONOUT$", "w", stdout);
      freopen_s(&f, "CONOUT$", "w", stderr);
      freopen_s(&f, "CONIN$", "r", stdin);
    }
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    SetConsoleCtrlHandler(closing, TRUE);
  }
#endif
  Str name = "Our winter", diff;
  int port = PORT, seed = 0;
  double quit = 0;
  for (int i = 1; i < argc; i++) {
    const Str a = argv[i];
    const bool more = i + 1 < argc && Str(argv[i + 1]).rfind("--", 0) != 0;
    if (a == "--serve") {
      if (more) name = argv[++i];
    } else if (a == "--port" && more) port = std::atoi(argv[++i]);
    else if (a == "--seed" && more) seed = std::atoi(argv[++i]);
    else if (a == "--diff" && more) diff = argv[++i];
    else if (a == "--dir" && more) i++;
    else if (a == "--stop-after" && more) quit = std::atof(argv[++i]);
    else {
      say("I do not know " + a + ". Use: --serve \"Name of the winter\" [--port 24816] [--seed 7] [--diff cosy|normal|fimbul]");
      return 2;
    }
  }
  if (port < 1 || port > 65535) {
    say("A port is a number from 1 to 65535");
    return 2;
  }
  if (!diff.empty() && diff != "cosy" && diff != "normal" && diff != "fimbul") {
    say("--diff is cosy, normal or fimbul");
    return 2;
  }
  std::signal(SIGINT, stopNow);
  std::signal(SIGTERM, stopNow);
  // the same shelf the game keeps its winters on: what is played here can be opened there, and the other way round
  Store store;
  store.open(dir);
  J shelf = store.read("worlds.json"), mine;
  if (!shelf.isArr()) shelf = J::arr();
  for (const J& q : shelf.items())
    if (q["name"].str() == name) mine = q;
  const bool fresh = !mine.isObj();
  if (fresh) {
    int id = 1;
    for (;; id++) {
      bool used = store.read("w-" + std::to_string(id) + ".json").isObj();
      for (const J& q : shelf.items()) used |= q["id"].str() == std::to_string(id);
      if (!used) break;
    }
    if (!seed) seed = 1 + (int)(std::time(nullptr) % 99991);
    mine = J::obj({{"autos", J::arr()},
                   {"id", std::to_string(id)},
                   {"name", name},
                   {"diff", diff.empty() ? Str("normal") : diff},
                   {"hero", ""},
                   {"seed", seed},
                   {"day", 1440},
                   {"t", 0},
                   {"played", 0},
                   {"at", (double)std::time(nullptr)},
                   {"lessons", false}});
  }
  const Str file = "w-" + mine["id"].str() + ".json";
  const J old = store.read(file);
  if (!fresh && !old.isObj()) {
    say("The save of \"" + name + "\" cannot be read. Nothing was changed");
    return 1;
  }
  say(fresh ? "A new winter: " + name + ", valley " + std::to_string(mine["seed"].i()) : "Opening " + name);
  std::unique_ptr<Sim> sim;
  if (fresh) sim = std::make_unique<Sim>(mine["seed"].i(1), mine["diff"].str());
  else sim = std::make_unique<Sim>(old);
  sim->day = mine["day"].num(1440);
  Host host(std::move(sim));
  Sim& s = *host.sim;
  auto keep = [&](bool tell) {
    if (s.over) return true;
    mine.set("t", s.t);
    mine.set("at", (double)std::time(nullptr));
    if (!store.write(file, s.save())) {
      say("The winter could not be saved. Is the disk full?");
      return false;
    }
    J l = J::arr();
    l.push(mine);
    const J now_ = store.read("worlds.json");
    for (const J& q : now_.items())
      if (q["id"].str() != mine["id"].str()) l.push(q);
    if (!store.write("worlds.json", l)) {
      say("The list of winters could not be written");
      return false;
    }
    if (tell) say("Saved, day " + std::to_string(dayOf(s.t)));
    return true;
  };
  int code = 0;
  {
    Door door(host, name);
    door.port = port;
    Str why;
    if (!door.open(why)) {
      say(why);
      finished = true;
      return 1;
    }
    if (door.port != port) say("Port " + std::to_string(port) + " is taken, using " + std::to_string(door.port));
    if (!keep(false)) code = 1;
    say("The camp is open. Friends press \"Join a friend's camp\" and type:");
    const auto at = door.addresses();
    for (const Str& a : at) say("    " + a);
    if (at.empty()) say("    (no address found: type ipconfig in another window and look for IPv4)");
    say("Over the internet: your public address or a Tailscale one, port " + std::to_string(door.port) + " (TCP)");
    say("Type who, save, say <words> or stop. Time stands still while nobody is here");
    auto lock = std::make_shared<std::mutex>();
    auto typed = std::make_shared<std::vector<Str>>();
    std::thread([lock, typed] {
      Str l;
      while (std::getline(std::cin, l)) {
        std::lock_guard<std::mutex> g(*lock);
        typed->push_back(l);
      }
    }).detach();
    auto clock = [] { return SDL_GetTicksNS() / 1e9; };
    const double born = clock();
    double last = born, acc = 0, saveAt = born + 60;
    std::map<Str, Str> here;
    while (!enough) {
      const double now = clock();
      acc = std::min(.5, acc + now - last);
      last = now;
      door.pump(now);
      while (acc >= .1) {
        acc -= .1;
        host.tick(.1);
      }
      std::map<Str, Str> is;
      for (Peer* p : host.peers)
        if (const Player* q = s.player(p->id)) is[p->id] = q->name;
      if (is != here) {
        const bool left = here.size() > is.size();
        for (const auto& [i, n] : is)
          if (!here.count(i)) say(n + " came in. " + std::to_string(is.size()) + " here");
        for (const auto& [i, n] : here)
          if (!is.count(i)) say(n + " left. " + std::to_string(is.size()) + " here");
        here = is;
        if (left) keep(true);
      }
      if (now > saveAt) {
        saveAt = now + 60;
        if (!here.empty()) keep(false);
      }
      std::vector<Str> l;
      {
        std::lock_guard<std::mutex> g(*lock);
        l.swap(*typed);
      }
      for (Str t : l) {
        while (!t.empty() && (t.back() == '\r' || t.back() == ' ')) t.pop_back();
        if (t == "stop" || t == "quit" || t == "exit") enough = true;
        else if (t == "save") keep(true);
        else if (t == "who") {
          Str o;
          for (const auto& [i, n] : here) o += (o.empty() ? "" : ", ") + n;
          say("Day " + std::to_string(dayOf(s.t)) + ", " + (o.empty() ? Str("nobody here") : o));
        } else if (t.rfind("say ", 0) == 0) {
          s.toast(t.substr(4), "", "good");
          host.flush(nullptr);
        } else if (!t.empty()) say("who, save, say <words>, stop");
      }
      if (s.over) {
        say("Everyone has fallen, and in a Fimbulwinter that is the end. The last save is untouched");
        enough = true;
      }
      if (quit && now - born > quit) enough = true;
      SDL_Delay(host.peers.empty() ? 30 : 8);
    }
    for (const Str& i : [&] {
           std::vector<Str> v;
           for (Peer* p : host.peers) v.push_back(p->id);
           return v;
         }())
      s.toast("The camp closes. Everything is saved", i, "warn");
    host.flush(nullptr);
    if (!keep(true)) code = 1;
  }
  say("The camp is closed");
  finished = true;
#ifdef _WIN32
  TerminateProcess(GetCurrentProcess(),
                   (UINT)code); // everything is written. An ordinary goodbye would wait for the thread that still listens to the keyboard
#endif
  return code;
}
