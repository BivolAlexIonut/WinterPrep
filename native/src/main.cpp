#include "script.h"
#include "serve.h"
#include <SDL3/SDL_main.h>
extern "C" {
extern const uint8_t game_json[], game_json_end[], assets_bin[], assets_bin_end[];
}
/** the driver's own words are worth more than ours when a computer cannot draw the game */
static int sorry(const Str& why) {
  SDL_Log("%s", why.c_str());
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Mørketid", why.c_str(), nullptr);
  return 1;
}
#ifdef _WIN32
/** laptops with two graphics chips: ask for the stronger one */
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif
/** what went wrong, kept beside the saves for when someone asks */
static FILE* diary = nullptr;
static void SDLCALL note(void*, int, SDL_LogPriority, const char* m) {
  std::fprintf(stderr, "%s\n", m);
  if (diary) {
    std::fprintf(diary, "%s\n", m);
    std::fflush(diary);
  }
}
int main(int argc, char** argv) {
  for (int i = 1; i < argc; i++)
    if (Str(argv[i]) == "--serve") {
      Str d;
      for (int k = 1; k + 1 < argc; k++)
        if (Str(argv[k]) == "--dir") d = Str(argv[k + 1]) + "/";
      loadData({(const char*)game_json, (size_t)(game_json_end - game_json)});
      if (d.empty()) {
        char* p = SDL_GetPrefPath(nullptr, "Morketid-cpp");
        d = p ? p : "";
        SDL_free(p);
      } else SDL_CreateDirectory(d.c_str());
      const int r = serve(argc, argv, d);
      std::fflush(stdout);
      SDL_Quit();
      std::_Exit(r);
    }
  Script script;
  Str dir;
  int w = 1280, h = 720;
  bool sized = false;
  for (int i = 1; i < argc; i++) {
    const Str a = argv[i];
    if (a == "--script" && i + 1 < argc) {
      if (!script.load(argv[++i])) {
        SDL_Log("cannot read %s", argv[i]);
        return 2;
      }
    } else if (a == "--dir" && i + 1 < argc) dir = Str(argv[++i]) + "/";
    else if (a == "--size" && i + 1 < argc) sized = sscanf(argv[++i], "%dx%d", &w, &h) == 2;
    else if (a == "--version") {
      std::printf("Mørketid %s\n", VERSION);
      return 0;
    }
  }
  SDL_SetAppMetadata("Mørketid", VERSION, "no.morketid.native");
  if (!SDL_Init(SDL_INIT_VIDEO)) return sorry(Str("The window could not be opened: ") + SDL_GetError());
  loadData({(const char*)game_json, (size_t)(game_json_end - game_json)});
  Str why;
  if (!A.open(assets_bin, (size_t)(assets_bin_end - assets_bin), why)) return sorry(why);
  if (dir.empty()) {
    char* p = SDL_GetPrefPath(nullptr, "Morketid-cpp");
    dir = p ? p : "";
    SDL_free(p);
  } else SDL_CreateDirectory(dir.c_str());
  diary = std::fopen((dir + "log.txt").c_str(), "w");
  SDL_SetLogOutputFunction(note, nullptr);
  SDL_Log("Mørketid %s on %s", VERSION, SDL_GetPlatform());
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
  if (!sized) {
    SDL_Rect r;
    if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &r)) {
      w = std::min(1600, (int)(r.w * .86));
      h = std::min(900, (int)(r.h * .86));
    }
  }
  SDL_Window* win = SDL_CreateWindow("Mørketid", w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if (!win) return sorry(Str("The window could not be opened: ") + SDL_GetError());
  SDL_SetWindowMinimumSize(win, 800, 500);
  SDL_GLContext ctx = SDL_GL_CreateContext(win);
  if (!ctx) return sorry(Str("This computer's graphics driver is too old. The game needs OpenGL 3.3.\n\n") + SDL_GetError());
  if (!gl.load(why)) return sorry("This computer's graphics driver lacks something the game needs:" + why);
  SDL_Log("%s, %s", gl.GetString(GL_RENDERER), gl.GetString(GL_VERSION));
  int code = 0;
  {
    App app;
    app.now = SDL_GetTicksNS() / 1e9;
    if (!app.start(win, dir, why)) return sorry(why);
    if (script.on()) SDL_GL_SetSwapInterval(0);
    else {
      if (app.store.yes("full", false)) app.fullScreen(true);
      app.pace();
    }
    double last = SDL_GetTicksNS() / 1e9, due = last;
    const bool auto_ = script.on();
    while (!app.quit) {
      SDL_Event e;
      while (SDL_PollEvent(&e))
        if (!auto_ ||
            (e.type != SDL_EVENT_MOUSE_MOTION && e.type != SDL_EVENT_WINDOW_FOCUS_LOST && e.type != SDL_EVENT_WINDOW_FOCUS_GAINED))
          app.event(e);
      double t = SDL_GetTicksNS() / 1e9;
      const double lim = auto_ ? 0 : app.frameLimit();
      if (lim && t < due) {
        SDL_DelayPrecise((Uint64)((due - t) * 1e9));
        t = SDL_GetTicksNS() / 1e9;
      }
      if (lim) due = std::max(due + 1 / lim, t - .5 / lim);
      if (SDL_GetWindowFlags(win) & SDL_WINDOW_MINIMIZED) SDL_Delay(50);
      if (app.film.step > 0) t = last + app.film.step;
      app.now = t;
      if (auto_) {
        script.step(app);
        if (!script.on() && t > script.until) app.quit = true;
      }
      app.frame(std::min(.5, t - last));
      last = t;
      if (auto_) script.roll(app);
      SDL_GL_SwapWindow(win);
      if (const GLenum g = gl.GetError()) {
        static int n = 0;
        if (n++ < 5) SDL_Log("OpenGL says %x", g);
        if (auto_) script.failed++;
      }
    }
    app.leave();
    code = script.failed ? 3 : 0;
  }
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();
  if (diary) std::fclose(diary);
  return code;
}
