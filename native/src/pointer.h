/** What the mouse looks like: an arrowhead of bone, a mitten, a staff. The system moves it, so it never lags behind the picture. */
#pragma once
#include "assets.h"
#include <SDL3/SDL.h>
struct Pointer {
  enum Kind { Arrow, Hand, Grab, Text, Aim };
  /** `badge` is the icon of a tool that hangs beside the arrow, `px` how large it is in dots; 0 gives the system's own */
  void set(Kind k, const Str& badge, bool down, int px);
  /** as it would look, for pictures taken by scripts */ Image look(Kind k, const Str& badge, bool down, int px) const;
  ~Pointer();

  private:
  bool ready();
  Image sheet, icons;
  bool tried = false;
  Str is = "?";
  std::map<Str, SDL_Cursor*> made;
};
