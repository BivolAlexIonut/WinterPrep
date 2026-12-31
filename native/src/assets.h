/** Models, animations, pictures and letters, read from the pack made by tools/pack.mjs. */
#pragma once
#include <atomic>
#include <map>
#include <mutex>
#include <thread>
#include "data.h"
#include "gl.h"
struct Image {
  int w = 0, h = 0;
  std::vector<uint8_t> px;
};
struct Model {
  Str name;
  int base = 0, start = 0, count = 0;
  /** the same model before its edges were rounded, and how far, in metres, the two are ever apart */
  int start0 = 0, count0 = 0;
  float err = 0;
  V3 lo, hi;
  bool leafy = false;
  int leaf = -1, thin = -1; /** how wide it is at 32 heights: left, right, back, front. Only for things one holds */
  std::vector<std::array<float, 4>> cuts;
  std::array<float, 4> cut(double y) const;
};
struct RigPart {
  Str name;
  int base, start, count, furStart, furCount;
};
struct Clip {
  Str name;
  float dur;
  int frames, first;
};
struct RigNode {
  Str name;
  int parent;
  V3 t;
  Qt q;
  V3 s;
  M4 unrest;
};
struct Rig {
  std::vector<RigNode> nodes;
  std::vector<int> joints;
  std::vector<RigPart> parts;
  std::vector<Clip> clips;
  std::vector<int16_t> pos, rot;
  GLuint vao = 0, vbo = 0, ibo = 0;
  int clip(const Str& n) const {
    for (size_t i = 0; i < clips.size(); i++)
      if (clips[i].name == n) return (int)i;
    return -1;
  }
  int node(const char* n) const {
    for (size_t i = 0; i < nodes.size(); i++)
      if (nodes[i].name == n) return (int)i;
    return -1;
  }
};
/** lines drawn over the surface of a model, see etch.cpp */ struct Etched {
  struct P {
    V3 p, n;
    uint32_t c;
    double glow;
  };
  std::vector<P> v;
  std::vector<int> i;
};
/** a model worked out while playing, a roof for instance; corners in metres */
struct Wrought {
  struct P {
    V3 p, n;
    uint32_t c;
    float u, v;
    int layer;
    float mark; /** which coat of paint it takes, see lib.py: .5 none */
  };
  std::vector<P> v;
  std::vector<int> i;
  int c = 0, c2 = 0;
};
struct Assets {
  std::vector<Model> models;
  std::unordered_map<Str, int> byName;
  GLuint stillVbo = 0, stillIbo = 0;
  GLuint tiles = 0, foliage = 0, icons = 0;
  /** the photographed surfaces, a layer each: colour with roughness or height, and slope. See tools/rig/photos.py */
  GLuint albedo = 0, relief = 0;
  int sharp = 0; /** dots a tile */
  void photos(int px);
  bool finer = false; /** more triangles on every rounded edge, sharper surfaces. Whatever was drawn before must be gone */
  void detail(bool hipoly, bool pbr);
  int iconCols = 1, iconRows = 1;
  std::unordered_map<Str, int> iconAt;
  /** false with a reason when the pack is damaged */
  bool open(const uint8_t* data, size_t size, Str& why);
  bool upload(Str& why);
  int model(const Str& n) const {
    auto i = byName.find(n);
    return i == byName.end() ? -1 : i->second;
  }
  /** the corners of a model, read back from where they are kept */ void mesh(
      int m, std::vector<V3>& p, std::vector<V3>& n,
      std::vector<int>& i) const;            /** a model made while playing; -1 when there is no room left */
  int add(const Str& name, const Etched& e); /** the same for a shape that comes and goes: one name is one place, `free` gives it back */
  int shape(const Str& name, const Wrought& s);
  void free(const Str& name);
  /** animals are unpacked the first time one comes near, not all at start */
  Rig& rig(const Str& kind);
  void prepare();
  void settle();
  void rest();
  ~Assets() { rest(); }
  /** ground speed at which a gait keeps its feet still, 0 when unknown */
  double gait(const Str& kind, const char* g) const { return head["gaits"][kind][g].num(); }
  bool hasRig(const Str& kind) const { return head["rigs"].has(kind); }
  std::vector<uint8_t> blob(const Str& name) const;
  Image picture(const char* name, int channels) const;
  std::vector<Str> signNames() const {
    std::vector<Str> l;
    for (const J& s : head["signs"].items()) l.push_back(s.str());
    return l;
  }

  private:
  void still();
  size_t own = 0, vEnd = 0, iEnd = 0, madeV = 0, madeI = 0;
  /** a stretch of a buffer shared out piece by piece */
  struct Shelf {
    std::map<size_t, size_t> used;
    /** where `n` fit below `cap`, or -1 */
    int64_t take(size_t n, size_t cap) {
      size_t at = 0;
      for (const auto& [b, l] : used) {
        if (b - at >= n) break;
        at = b + l;
      }
      if (at + n > cap) return -1;
      used[at] = n;
      return (int64_t)at;
    }
  } shelfV, shelfI;
  std::map<Str, std::pair<int64_t, int64_t>> shapes;
  size_t shapeV0 = 0, shapeI0 = 0;
  J head;
  const uint8_t* base = nullptr;
  size_t size = 0;
  std::unordered_map<Str, std::unique_ptr<Rig>> rigs;
  struct Spare {
    std::unique_ptr<Rig> g;
    std::vector<uint8_t> v;
    std::vector<uint16_t> i;
  };
  Spare unpackRig(const Str& kind) const;
  Rig& hang(const Str& kind, Spare&& o);
  std::map<Str, Spare> spare; /** unpacked, and waiting for the graphics card */
  std::mutex spareM;
  std::thread unpacker;
  std::atomic<bool> stop{false};
};
extern Assets A;
/** attributes 0..4 of anything that stands still, 5..6 for bones */
void stillAttribs();
