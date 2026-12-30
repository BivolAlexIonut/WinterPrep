#include "store.h"
#include <SDL3/SDL.h>
void Store::open(const std::string& d) {
  dir = d;
  settings = read("settings.json");
  if (!settings.isObj()) settings = J::obj();
}
J Store::read(const std::string& n) const {
  for (const char* x : {"", ".old"}) {
    size_t l = 0;
    char* p = (char*)SDL_LoadFile((dir + n + x).c_str(), &l);
    if (!p) continue;
    bool ok = false;
    J j = J::parse({p, l}, &ok);
    SDL_free(p);
    if (ok) return j;
  }
  return J();
}
bool Store::write(const std::string& n, const J& j) const {
  const std::string t = j.dump(), f = dir + n;
  if (!SDL_SaveFile((f + ".new").c_str(), t.data(), t.size())) return false;
  SDL_RemovePath((f + ".old").c_str());
  SDL_RenamePath(f.c_str(), (f + ".old").c_str());
  return SDL_RenamePath((f + ".new").c_str(), f.c_str());
}
void Store::remove(const std::string& n) const {
  SDL_RemovePath((dir + n).c_str());
  SDL_RemovePath((dir + n + ".old").c_str());
}
