#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#undef near
#undef far
#endif
#include "net.h"
#include <cstring>
#ifdef _WIN32
static bool again() { return WSAGetLastError() == WSAEWOULDBLOCK; }
static void shut(Sock s) { closesocket(s); }
static void nowait(Sock s) {
  u_long y = 1;
  ioctlsocket(s, FIONBIO, &y);
}
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
static bool again() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }
static void shut(Sock s) { ::close(s); }
static void nowait(Sock s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
void netStart() {
#ifdef _WIN32
  static bool done = false;
  if (!done) {
    WSADATA d;
    WSAStartup(MAKEWORD(2, 2), &d);
    done = true;
  }
#endif
}
static void yes(Sock s, int level, int what) {
  int on = 1;
  setsockopt(s, level, what, (const char*)&on, sizeof on);
}
Wire::Wire(Sock q) : s(q) {
  nowait(s);
  yes(s, IPPROTO_TCP, TCP_NODELAY);
}
void Wire::close() {
  if (s != NOSOCK) shut(s);
  s = NOSOCK;
}
void Wire::send(const std::string& t) {
  if (s == NOSOCK) return;
  const uint32_t n = (uint32_t)t.size();
  const char h[4] = {(char)n, (char)(n >> 8), (char)(n >> 16), (char)(n >> 24)};
  if (sent > 1 << 16) {
    out.erase(0, sent);
    sent = 0;
  }
  out.append(h, 4);
  out += t;
  if (waiting() > 24000000) close();
}
void Wire::pump(const std::function<void(const std::string&)>& got, size_t most) {
  char b[65536];
  for (int k = 0; k < 64 && s != NOSOCK; k++) {
    const auto n = recv(s, b, sizeof b, 0);
    if (n > 0) in.append(b, (size_t)n);
    else {
      if (n == 0 || !again()) close();
      break;
    }
  }
  size_t at = 0;
  while (in.size() - at >= 4) {
    const auto* u = (const uint8_t*)in.data() + at;
    const size_t n = u[0] | u[1] << 8 | u[2] << 16 | (size_t)u[3] << 24;
    if (n > most) {
      close();
      in.clear();
      return;
    }
    if (in.size() - at - 4 < n) break;
    const std::string t = in.substr(at + 4, n);
    at += 4 + n;
    got(t);
  }
  if (at) in.erase(0, at);
  while (s != NOSOCK && sent < out.size()) {
    const auto n = ::send(s, out.data() + sent, (int)std::min<size_t>(out.size() - sent, 1 << 18), MSG_NOSIGNAL);
    if (n > 0) sent += (size_t)n;
    else {
      if (!again()) close();
      break;
    }
  }
  if (sent == out.size()) {
    out.clear();
    sent = 0;
  }
}
/** "host", "host:port" or "[v6]:port" */
bool Wire::connect(Wire& w, const std::string& a, std::string& why) {
  netStart();
  std::string host = a, port = std::to_string(PORT);
  if (!a.empty() && a[0] == '[') {
    const size_t e = a.find(']');
    host = a.substr(1, e == std::string::npos ? e : e - 1);
    if (e != std::string::npos && e + 1 < a.size() && a[e + 1] == ':') port = a.substr(e + 2);
  } else {
    const size_t c = a.rfind(':');
    if (c != std::string::npos && a.find(':') == c) {
      host = a.substr(0, c);
      port = a.substr(c + 1);
    }
  }
  addrinfo hint{}, *l = nullptr;
  hint.ai_socktype = SOCK_STREAM;
  if (getaddrinfo(host.c_str(), port.c_str(), &hint, &l) || !l) {
    why = "There is no camp at that address.";
    return false;
  }
  for (addrinfo* i = l; i; i = i->ai_next) {
    const Sock s = (Sock)::socket(i->ai_family, i->ai_socktype, i->ai_protocol);
    if (s == NOSOCK) continue;
    nowait(s);
    ::connect(s, i->ai_addr, (int)i->ai_addrlen);
    fd_set f, x;
    FD_ZERO(&f);
    FD_ZERO(&x);
    FD_SET(s, &f);
    FD_SET(s, &x);
    timeval t{5, 0};
    int err = 1;
    socklen_t n = sizeof err;
    if (select((int)s + 1, nullptr, &f, &x, &t) > 0 && FD_ISSET(s, &f)) getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&err, &n);
    if (!err) {
      w.close();
      w.s = s;
      yes(s, IPPROTO_TCP, TCP_NODELAY);
      freeaddrinfo(l);
      return true;
    }
    shut(s);
  }
  freeaddrinfo(l);
  why = "The camp did not answer. Check the address, and that your friend has opened the camp.";
  return false;
}
// ---------------------------------------------------------------- hosting
bool Door::open(Str& why) {
  netStart();
  const int first = port;
  for (int p = first; p < first + 8 && p < 65536; p++) {
    ear = (Sock)::socket(AF_INET, SOCK_STREAM, 0);
    if (ear == NOSOCK) break;
#ifndef _WIN32
    yes(ear, SOL_SOCKET, SO_REUSEADDR);
#endif
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons((uint16_t)p);
    if (!bind(ear, (sockaddr*)&a, sizeof a) && !listen(ear, 8)) {
      nowait(ear);
      port = p;
      shout = (Sock)::socket(AF_INET, SOCK_DGRAM, 0);
      if (shout != NOSOCK) {
        yes(shout, SOL_SOCKET, SO_REUSEADDR);
        a.sin_port = htons(PORT);
        if (bind(shout, (sockaddr*)&a, sizeof a)) {
          shut(shout);
          shout = NOSOCK;
        } else nowait(shout);
      }
      return true;
    }
    shut(ear);
    ear = NOSOCK;
  }
  why = "The camp could not be opened on this network.";
  return false;
}
Door::~Door() {
  for (auto& g : guests)
    if (g->in) h.leave(g->id);
  if (ear != NOSOCK) shut(ear);
  if (shout != NOSOCK) shut(shout);
}
void Door::pump(double now) {
  for (;;) {
    const Sock s = (Sock)accept(ear, nullptr, nullptr);
    if (s == NOSOCK) break;
    if (guests.size() >= 12) {
      shut(s);
      continue;
    }
    guests.push_back(std::make_unique<Guest>(s));
    guests.back()->since = guests.back()->heard = now;
  }
  for (size_t i = 0; i < guests.size(); i++) {
    Guest& g = *guests[i];
    g.w.pump(
        [&](const std::string& t) {
          bool ok = false;
          const J m = J::parse(t, &ok);
          if (!ok || !m.isObj()) {
            g.gone = true;
            return;
          }
          g.heard = now;
          if (!g.in) {
            const Str id = m["uid"].str();
            if (m["hello"].i() != PROTOCOL) {
              g.w.send("{\"m\":\"no\",\"x\":\"This camp runs another version of the game. Everyone needs the same one.\"}");
              g.gone = true;
              return;
            }
            if (id.empty() || id.size() > 40) {
              g.gone = true;
              return;
            }
            for (const auto& o : guests)
              if (o->in && o->id == id) {
                g.w.send("{\"m\":\"no\",\"x\":\"You are already in this camp.\"}");
                g.gone = true;
                return;
              }
            const Player* p = h.sim->player(id);
            if (p && p->on) {
              g.w.send("{\"m\":\"no\",\"x\":\"You are already in this camp.\"}");
              g.gone = true;
              return;
            }
            g.id = id;
            g.in = true;
            h.join(&g, m["name"].str(), m["color"].i(), m["hair"].i(), m["ch"].str());
            return;
          }
          if (m["c"].isObj()) {
            h.sim->cmd(g.id, m["c"]);
          } else if (m["s"].isArr()) {
            const J& s = m["s"];
            h.sim->state(
                g.id, {s.at(0).num(), s.at(1).num(), s.at(2).num(), s.at(3).num(), s.at(4).str(), s.at(5).i(), s.at(6).i(), s.at(7).num()});
          }
        },
        1 << 16);
    if (!g.w.alive() || (!g.in && now - g.since > 8) || now - g.heard > 40) g.gone = true;
  }
  for (size_t i = 0; i < guests.size();)
    if (guests[i]->gone) {
      guests[i]->w.pump([](const std::string&) {}, 1 << 16);
      const bool in = guests[i]->in;
      const Str id = guests[i]->id;
      if (in) h.leave(id);
      guests.erase(guests.begin() + i);
    } else i++;
  if (shout != NOSOCK) {
    char b[64];
    sockaddr_in a{};
    socklen_t n = sizeof a;
    auto k = recvfrom(shout, b, sizeof b, 0, (sockaddr*)&a, &n);
    if (k >= 5 && !memcmp(b, "MRKT?", 5)) {
      const Str r = "MRKT!" + J::obj({{"n", name}, {"d", dayOf(h.sim->t)}, {"k", (int)h.sim->online().size()}, {"p", port}}).dump();
      sendto(shout, r.data(), (int)r.size(), 0, (sockaddr*)&a, n);
    }
  }
}
std::vector<Str> Door::addresses() const {
  std::vector<Str> l;
  auto add = [&](uint32_t ip) {
    const uint32_t v = ntohl(ip);
    if (v >> 24 == 127 || v >> 16 == 0xa9fe || !v) return;
    Str s = fmt("%u.%u.%u.%u", v >> 24, v >> 16 & 255, v >> 8 & 255, v & 255);
    if (port != PORT) s += ":" + std::to_string(port);
    if (!has(l, s)) l.push_back(s);
  };
#ifdef _WIN32
  char n[256] = "";
  gethostname(n, sizeof n);
  addrinfo hint{}, *r = nullptr;
  hint.ai_family = AF_INET;
  hint.ai_socktype = SOCK_STREAM;
  if (!getaddrinfo(n, nullptr, &hint, &r)) {
    for (addrinfo* i = r; i; i = i->ai_next) add(((sockaddr_in*)i->ai_addr)->sin_addr.s_addr);
    freeaddrinfo(r);
  }
#else
  ifaddrs* r = nullptr;
  if (!getifaddrs(&r)) {
    for (ifaddrs* i = r; i; i = i->ifa_next)
      if (i->ifa_addr && i->ifa_addr->sa_family == AF_INET && (i->ifa_flags & IFF_UP)) add(((sockaddr_in*)i->ifa_addr)->sin_addr.s_addr);
    freeifaddrs(r);
  }
#endif
  return l;
}
// ---------------------------------------------------------------- joining
bool Away::open(const Str& a, const J& hello, Str& err) {
  if (!Wire::connect(w, a, err)) return false;
  J h = hello;
  h.set("hello", PROTOCOL);
  w.send(h.dump());
  last = *now;
  return true;
}
void Away::pump() {
  if (lost) return;
  w.pump(
      [&](const std::string& t) {
        last = *now;
        bool ok = false;
        const J m = J::parse(t, &ok);
        if (!ok) return;
        if (m["m"].str() == "snap") g.snap(m["s"], *now);
        else if (m["m"].str() == "no") {
          why = m["x"].str();
          lost = true;
        } else g.apply(m);
      },
      32 << 20);
  if (lost) return;
  if (!w.alive()) {
    lost = true;
    if (why.empty()) why = "The camp has closed.";
  } else if (*now - last > 15) {
    lost = true;
    why = "The connection to the camp was lost.";
  }
}
Scout::~Scout() {
  if (s != NOSOCK) shut(s);
}
void Scout::pump(double now) {
  if (s == NOSOCK) {
    netStart();
    s = (Sock)::socket(AF_INET, SOCK_DGRAM, 0);
    if (s == NOSOCK) return;
    nowait(s);
    yes(s, SOL_SOCKET, SO_BROADCAST);
  }
  if (now > next) {
    next = now + 2;
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    a.sin_port = htons(PORT);
    sendto(s, "MRKT?", 5, 0, (sockaddr*)&a, sizeof a);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sendto(s, "MRKT?", 5, 0, (sockaddr*)&a, sizeof a);
  }
  for (int k = 0; k < 16; k++) {
    char b[512];
    sockaddr_in a{};
    socklen_t n = sizeof a;
    const auto r = recvfrom(s, b, sizeof b, 0, (sockaddr*)&a, &n);
    if (r < 6 || memcmp(b, "MRKT!", 5)) break;
    bool ok = false;
    const J j = J::parse({b + 5, (size_t)r - 5}, &ok);
    if (!ok) continue;
    const uint32_t v = ntohl(a.sin_addr.s_addr);
    Camp c{cleanName(j["n"].str()), fmt("%u.%u.%u.%u:%d", v >> 24, v >> 16 & 255, v >> 8 & 255, v & 255, j["p"].i(PORT)), j["d"].i(1),
           j["k"].i(1), now};
    bool old = false;
    for (Camp& q : camps)
      if (q.address == c.address || (q.name == c.name && q.day == c.day)) {
        q.seen = now;
        q.day = c.day;
        q.there = c.there;
        old = true;
      }
    if (!old && camps.size() < 5) camps.push_back(c);
  }
  for (size_t i = 0; i < camps.size();)
    if (now - camps[i].seen > 7) camps.erase(camps.begin() + i);
    else i++;
}
