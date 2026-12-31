#include "assets.h"
#include <atomic>
#include <thread>
#include <cstring>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include <stb_image.h>
#define STB_DXT_IMPLEMENTATION
#define STB_DXT_STATIC
#include <stb_dxt.h>
Assets A;
struct SV {
  float p[3];
  int8_t n[4];
  uint8_t c[4];
  float uv[2];
  uint16_t l[2];
};
struct RV : SV {
  uint8_t j[4], w[4];
};
static_assert(sizeof(SV) == 32 && sizeof(RV) == 40);
bool Assets::open(const uint8_t* d, size_t n, Str& why) {
  if (n < 8 || memcmp(d, "MRKT", 4)) {
    why = "The asset pack is missing or damaged";
    return false;
  }
  const uint32_t l = d[4] | d[5] << 8 | d[6] << 16 | (uint32_t)d[7] << 24;
  bool ok = false;
  if (l <= n - 8) head = J::parse({(const char*)d + 8, l}, &ok);
  if (!ok) {
    why = "The asset pack is damaged";
    return false;
  }
  base = d + 8 + l;
  size = n - 8 - l;
  for (const auto& [k, m] : head["models"].fields()) {
    Model q;
    q.name = k;
    q.base = m.at(0).i();
    q.start = m.at(1).i();
    q.count = m.at(2).i();
    q.lo = {m.at(5).num(), m.at(6).num(), m.at(7).num()};
    q.hi = {m.at(8).num(), m.at(9).num(), m.at(10).num()};
    q.leafy = k.size() > 2 && (k.substr(k.size() - 2) == "_f" || k.substr(k.size() - 2) == "_g");
    byName[k] = (int)models.size();
    models.push_back(q);
  }
  for (Model& m : models) {
    m.leaf = model(m.name + "_f");
    m.thin = model(m.name + "_g");
    if (m.thin < 0) m.thin = m.leaf;
  }
  const J& ic = head["icons"];
  iconCols = ic["cols"].i(1);
  iconRows = ic["rows"].i(1);
  for (const auto& [k, v] : ic["idx"].fields()) iconAt[k] = v.i();
  return true;
}
std::vector<uint8_t> Assets::blob(const Str& name) const {
  const J& c = head["chunks"][name];
  const size_t at = (size_t)c.at(0).num(), len = (size_t)c.at(1).num(), raw = (size_t)c.at(2).num();
  if (c.isNull() || at + len > size) {
    SDL_Log("asset %s is missing", name.c_str());
    return {};
  }
  if (!raw) return {base + at, base + at + len};
  std::vector<uint8_t> o(raw);
  if (stbi_zlib_decode_buffer((char*)o.data(), (int)raw, (const char*)base + at, (int)len) != (int)raw) {
    SDL_Log("asset %s is damaged", name.c_str());
    o.clear();
  }
  return o;
}
/** undo the packing: components apart, as differences, low bytes first */
template <class T> static std::vector<T> unpack(const std::vector<uint8_t>& b, int comps) {
  const size_t total = b.size() / sizeof(T), n = total / comps;
  std::vector<T> o(total);
  size_t p = 0;
  for (int c = 0; c < comps; c++) {
    for (size_t w = 0; w < sizeof(T); w++)
      for (size_t i = 0; i < n; i++) o[i * comps + c] = (T)((uint32_t)o[i * comps + c] | (uint32_t)b[p++] << (8 * w));
    T last = 0;
    for (size_t i = 0; i < n; i++) last = o[i * comps + c] = (T)(o[i * comps + c] + last);
  }
  return o;
}
struct Raw {
  std::vector<int16_t> pos, uv;
  std::vector<int8_t> nor;
  std::vector<uint8_t> col, jo, we;
  std::vector<uint16_t> uv1, idx;
};
static Raw raw(const Str& k, bool skin) {
  Raw r;
  r.pos = unpack<int16_t>(A.blob(k + ".pos"), 3);
  r.nor = unpack<int8_t>(A.blob(k + ".nor"), 3);
  r.col = unpack<uint8_t>(A.blob(k + ".col"), 4);
  r.uv = unpack<int16_t>(A.blob(k + ".uv"), 2);
  r.uv1 = unpack<uint16_t>(A.blob(k + ".uv1"), 2);
  r.idx = unpack<uint16_t>(A.blob(k + ".idx"), 1);
  if (skin) {
    r.jo = unpack<uint8_t>(A.blob(k + ".jo"), 4);
    r.we = unpack<uint8_t>(A.blob(k + ".we"), 4);
  }
  return r;
}
/** the palette was made for flat colours. On photographed wood and stone the same strength looks like toys: less of it, layer by layer */
static void calm(uint8_t* c, uint16_t layer, uint16_t) {
  static const float K[20] = {.86f, .62f, .8f,  .60f, .66f, .84f, .55f, .55f, .7f,  .8f,
                              .95f, .92f, .82f, .72f, 1,    .70f, 1,    .74f, .92f, .55f};
  static const float D[20] = {1, .86f, .92f, .88f, .92f, .92f, .92f, .9f, 1, .95f, 1, 1, 1, .9f, 1, .92f, 1, .9f, 1, .92f};
  const int l = layer >> 11;
  if (l > 19 || c[3] < 230) return;
  const float g = .3f * c[0] + .59f * c[1] + .11f * c[2];
  for (int k = 0; k < 3; k++) c[k] = (uint8_t)std::max(0.f, std::min(255.f, (g + (c[k] - g) * K[l]) * D[l] + .5f));
}
template <class V> static void fill(V& v, const Raw& r, size_t i, float s, float um) {
  for (int k = 0; k < 3; k++) {
    v.p[k] = r.pos[i * 3 + k] / 32767.f * s;
    v.n[k] = r.nor[i * 3 + k];
  }
  v.n[3] = 0;
  memcpy(v.c, &r.col[i * 4], 4);
  v.uv[0] = r.uv[i * 2] / 32767.f * um;
  v.uv[1] = r.uv[i * 2 + 1] / 32767.f * um;
  v.l[0] = r.uv1[i * 2];
  v.l[1] = r.uv1[i * 2 + 1];
  calm(v.c, v.l[0], v.l[1]);
}
template <class V> static void attribs() {
  constexpr int S = sizeof(V);
  glAttr(0, 3, GL_FLOAT, false, S, 0);
  glAttr(1, 3, GL_BYTE, true, S, 12);
  glAttr(2, 4, GL_UNSIGNED_BYTE, true, S, 16);
  glAttr(3, 2, GL_FLOAT, false, S, 20);
  glAttr(4, 2, GL_UNSIGNED_SHORT, true, S, 28);
}
std::array<float, 4> Model::cut(double y) const {
  if (cuts.empty()) return {(float)lo.x, (float)hi.x, (float)lo.z, (float)hi.z};
  const int n = (int)cuts.size();
  int i = (int)clamp((y - lo.y) / std::max(1e-6f, hi.y - lo.y) * n, 0, n - 1);
  for (int d = 0; d < n; d++)
    for (int k : {i + d, i - d})
      if (k >= 0 && k < n && cuts[k][1] >= cuts[k][0]) return cuts[k];
  return {(float)lo.x, (float)hi.x, (float)lo.z, (float)hi.z};
}
void stillAttribs() {
  gl.BindBuffer(GL_ARRAY_BUFFER, A.stillVbo);
  attribs<SV>();
  gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, A.stillIbo);
}
static void buffer(GLenum kind, GLuint& b, const void* d, size_t n) {
  gl.GenBuffers(1, &b);
  gl.BindBuffer(kind, b);
  gl.BufferData(kind, (GLsizeiptr)n, d, GL_STATIC_DRAW);
}
Image Assets::picture(const char* name, int ch) const {
  const auto b = blob(name);
  Image i;
  int c;
  uint8_t* p = stbi_load_from_memory(b.data(), (int)b.size(), &i.w, &i.h, &c, ch);
  if (p) {
    i.px.assign(p, p + (size_t)i.w * i.h * ch);
    stbi_image_free(p);
  }
  return i;
}
/** Rounds off what was modelled round. Every edge whose two sides agree about its slope is cut in the middle and the new
 *  corner pushed out onto the curve the slopes describe; edges that are meant to be sharp, and flat faces, stay as they are.
 *  Both sides of an edge come to the same answer from its ends alone, so nothing tears. */
template <class V> static void round_(std::vector<V>& v, size_t base, size_t verts, std::vector<uint16_t>& idx,
                                      const std::vector<std::pair<int, int>>& ranges, std::vector<uint16_t>& out,
                                      std::vector<std::pair<int, int>>& cut, float* apart = nullptr) {
  struct P3 {
    int32_t x, y, z;
    bool operator==(const P3& o) const { return x == o.x && y == o.y && z == o.z; }
    bool operator<(const P3& o) const { return x != o.x ? x < o.x : y != o.y ? y < o.y : z < o.z; }
  };
  struct Key {
    P3 a, b;
    bool operator==(const Key& o) const { return a == o.a && b == o.b; }
  };
  struct Hash {
    size_t operator()(const Key& k) const {
      size_t h = 1469598103u;
      for (int32_t q : {k.a.x, k.a.y, k.a.z, k.b.x, k.b.y, k.b.z}) h = (h ^ (size_t)(uint32_t)q) * 1099511628211ull;
      return h;
    }
  };
  float big = 1e-6f;
  for (size_t i = 0; i < verts; i++)
    for (int k = 0; k < 3; k++) big = std::max(big, std::fabs(v[base + i].p[k]));
  const float q = 100000 / big;
  auto at = [&](int i) {
    const float* p = v[base + i].p;
    return P3{(int32_t)std::lround(p[0] * q), (int32_t)std::lround(p[1] * q), (int32_t)std::lround(p[2] * q)};
  };
  auto nor = [&](int i) {
    const int8_t* n = v[base + i].n;
    return norm(V3(n[0], n[1], n[2]));
  };
  struct Edge {
    V3 a{0}, b{0}, a0{0}, b0{0};
    bool sharp = false, set = false;
  };
  std::unordered_map<Key, Edge, Hash> E;
  auto look = [&](int i, int j, bool& flip) {
    Key k{at(i), at(j)};
    flip = k.b < k.a;
    if (flip) std::swap(k.a, k.b);
    return k;
  };
  for (const auto& [s, n] : ranges)
    for (int t = 0; t + 2 < n; t += 3)
      for (int e = 0; e < 3; e++) {
        int i = idx[s + t + e], j = idx[s + t + (e + 1) % 3];
        bool f;
        const Key k = look(i, j, f);
        if (f) std::swap(i, j);
        const V3 a = nor(i), b = nor(j);
        Edge& g = E[k];
        if (!g.set) {
          g.set = true;
          g.a = g.a0 = a;
          g.b = g.b0 = b;
        } else {
          if (dot(a, g.a0) < .80f || dot(b, g.b0) < .80f) g.sharp = true;
          g.a = g.a + a;
          g.b = g.b + b;
        }
      }
  std::unordered_map<uint32_t, int> made;
  auto middle = [&](int i, int j) -> int { // -1 when this edge is left alone
    bool f;
    const Key k = look(i, j, f);
    const Edge& g = E[k];
    if (g.sharp) return -1;
    const V3 na = norm(g.a), nb = norm(g.b);
    if (dot(na, nb) > .9975f) return -1;
    const uint32_t id = i < j ? (uint32_t)i << 16 | j : (uint32_t)j << 16 | i;
    auto it = made.find(id);
    if (it != made.end()) return it->second;
    if (v.size() - base >= 65500) return -1;
    const V &A0 = v[base + (f ? j : i)], &B0 = v[base + (f ? i : j)];
    const V3 a(A0.p[0], A0.p[1], A0.p[2]), b(B0.p[0], B0.p[1], B0.p[2]);
    const float wa = dot(b - a, na), wb = dot(a - b, nb);
    const V3 m = (a + b) * .5f - (na * wa + nb * wb) * .125f;
    if (apart) *apart = std::max(*apart, len(na * wa + nb * wb) * .125f);
    V c = A0;
    c.p[0] = m.x;
    c.p[1] = m.y;
    c.p[2] = m.z;
    const int8_t *x = v[base + i].n, *y = v[base + j].n;
    const V3 nn = norm(norm(V3(x[0], x[1], x[2])) + norm(V3(y[0], y[1], y[2])));
    c.n[0] = (int8_t)std::lround(nn.x * 127);
    c.n[1] = (int8_t)std::lround(nn.y * 127);
    c.n[2] = (int8_t)std::lround(nn.z * 127);
    for (int q2 = 0; q2 < 4; q2++) c.c[q2] = (uint8_t)((A0.c[q2] + B0.c[q2] + 1) / 2);
    c.uv[0] = (A0.uv[0] + B0.uv[0]) / 2;
    c.uv[1] = (A0.uv[1] + B0.uv[1]) / 2;
    c.l[1] = (uint16_t)((A0.l[1] + B0.l[1]) / 2);
    if constexpr (sizeof(V) == 40) {
      int w[8], jn[8], n = 0;
      for (const V* p : {&A0, &B0})
        for (int q2 = 0; q2 < 4; q2++)
          if (p->w[q2]) {
            int z = 0;
            while (z < n && jn[z] != p->j[q2]) z++;
            if (z == n) {
              jn[n] = p->j[q2];
              w[n++] = 0;
            }
            w[z] += p->w[q2];
          }
      for (int z = 0; z < n; z++)
        for (int u = z + 1; u < n; u++)
          if (w[u] > w[z]) {
            std::swap(w[u], w[z]);
            std::swap(jn[u], jn[z]);
          }
      int sum = 0;
      for (int z = 0; z < std::min(4, n); z++) sum += w[z];
      int left = 255;
      for (int z = 0; z < 4; z++) {
        c.j[z] = z < n ? (uint8_t)jn[z] : 0;
        c.w[z] = z < n && sum ? (uint8_t)std::min(left, w[z] * 255 / sum) : 0;
        left -= c.w[z];
      }
      c.w[0] = (uint8_t)(c.w[0] + left);
    }
    v.push_back(c);
    return made[id] = (int)(v.size() - 1 - base);
  };
  cut.clear();
  for (const auto& [s, n] : ranges) {
    const int from = (int)out.size();
    for (int t = 0; t + 2 < n; t += 3) {
      const int a = idx[s + t], b = idx[s + t + 1], c = idx[s + t + 2];
      const int x = middle(a, b), y = middle(b, c), z = middle(c, a);
      auto T = [&](int i, int j, int k) {
        out.push_back((uint16_t)i);
        out.push_back((uint16_t)j);
        out.push_back((uint16_t)k);
      };
      const int m = (x >= 0) + (y >= 0) * 2 + (z >= 0) * 4;
      switch (m) {
        case 0: T(a, b, c); break;
        case 1:
          T(a, x, c);
          T(x, b, c);
          break;
        case 2:
          T(b, y, a);
          T(y, c, a);
          break;
        case 4:
          T(c, z, b);
          T(z, a, b);
          break;
        case 3:
          T(x, b, y);
          T(a, x, y);
          T(a, y, c);
          break;
        case 6:
          T(y, c, z);
          T(b, y, z);
          T(b, z, a);
          break;
        case 5:
          T(z, a, x);
          T(c, z, x);
          T(c, x, b);
          break;
        default:
          T(a, x, z);
          T(x, b, y);
          T(z, y, c);
          T(x, y, z);
      }
    }
    cut.push_back({from, (int)out.size() - from});
  }
}
static void buffer(GLenum kind, GLuint& b, const void* d, size_t n);
/** room behind the models of the pack for what is made while playing */ static constexpr size_t ROOM_V = 90000, ROOM_I = 330000,
                                                                                                 SHAPE_V = 480000, SHAPE_I = 2400000;
void Assets::still() {
  if (!own) own = models.size();
  while (models.size() > own) {
    byName.erase(models.back().name);
    models.pop_back();
  }
  {
    const Raw r = raw("still", false);
    const size_t n = r.pos.size() / 3;
    if (!n || r.idx.empty()) return;
    {
      size_t q = 0;
      for (const auto& [name, m] : head["models"].fields()) {
        models[q].base = m.at(0).i();
        models[q].start = m.at(1).i();
        models[q++].count = m.at(2).i();
      }
    }
    std::vector<SV> v(n);
    size_t k = 0;
    for (const auto& [name, m] : head["models"].fields()) {
      const size_t b = (size_t)m.at(0).i(), e = ++k < models.size() ? (size_t)models[k].base : n;
      for (size_t i = b; i < e; i++) fill(v[i], r, i, (float)m.at(3).num(), (float)m.at(4).num());
    }
    for (Model& m : models)
      if (starts(m.name, "i_") && m.hi.y > m.lo.y) {
        constexpr int N = 32;
        m.cuts.assign(N, {1e9f, -1e9f, 1e9f, -1e9f});
        const double h = m.hi.y - m.lo.y;
        auto put = [&](const float* a, const float* b) {
          const double y0 = (a[1] - m.lo.y) / h * N, y1 = (b[1] - m.lo.y) / h * N;
          const int i0 = (int)clamp(std::floor(std::min(y0, y1)), 0, N - 1), i1 = (int)clamp(std::floor(std::max(y0, y1)), 0, N - 1);
          for (int i = i0; i <= i1; i++) {
            const double t = std::fabs(y1 - y0) < 1e-6 ? 0 : clamp((i + .5 - y0) / (y1 - y0));
            const float x = (float)(a[0] + (b[0] - a[0]) * t), z = (float)(a[2] + (b[2] - a[2]) * t);
            auto& c = m.cuts[i];
            c[0] = std::min(c[0], x);
            c[1] = std::max(c[1], x);
            c[2] = std::min(c[2], z);
            c[3] = std::max(c[3], z);
          }
        };
        for (int t = 0; t + 2 < m.count; t += 3) {
          const float* p[3];
          for (int q = 0; q < 3; q++) p[q] = v[(size_t)m.base + r.idx[m.start + t + q]].p;
          for (int q = 0; q < 3; q++) put(p[q], p[(q + 1) % 3]);
        }
      }
    std::vector<uint16_t> ix = r.idx;
    if (finer) { // each model apart, so that its corners stay within reach of short numbers; shared out over the machine's cores
      struct Part {
        std::vector<SV> v;
        std::vector<uint16_t> i;
      };
      std::vector<Part> made(models.size());
      auto one = [&](size_t q) {
        Model& m = models[q];
        Part& P = made[q];
        const size_t b = (size_t)m.base, e = q + 1 < models.size() ? (size_t)models[q + 1].base : v.size();
        P.v.assign(v.begin() + b, v.begin() + e);
        m.err = 0;
        // trunks and stones are made round already
        static const char* const ROUND[] = {"spruce", "pine",       "birch",   "sapling",    "rock",       "boulder", "mossrock",
                                            "crag",   "pick_stone", "pebbles", "lit_stones", "flue_stone", "hearth"};
        const bool done = std::any_of(std::begin(ROUND), std::end(ROUND), [&](const char* q_) { return starts(m.name, q_); });
        const bool flat = m.leafy || done || m.count > 36000 || (e - b) * 2.6 > 65000;
        if (flat) P.i.assign(ix.begin() + m.start, ix.begin() + m.start + m.count);
        else {
          std::vector<std::pair<int, int>> c;
          round_(P.v, 0, e - b, ix, {{m.start, m.count}}, P.i, c, &m.err);
        }
      };
      std::atomic<size_t> next{0};
      std::vector<std::thread> crew;
      auto work = [&] {
        for (size_t q; (q = next++) < models.size();) one(q);
      };
      for (int k = 1; k < (int)clamp(std::thread::hardware_concurrency(), 1, 8); k++) crew.emplace_back(work);
      work();
      for (std::thread& t : crew) t.join();
      std::vector<SV> V2;
      std::vector<uint16_t> I2;
      size_t nv = 0, ni = 0;
      for (size_t q = 0; q < models.size(); q++) nv += made[q].v.size(), ni += made[q].i.size() + models[q].count;
      V2.reserve(nv);
      I2.reserve(ni);
      for (size_t q = 0; q < models.size(); q++) {
        Model& m = models[q];
        Part& P = made[q];
        const int plain = m.start, plainN = m.count;
        m.base = (int)V2.size();
        m.start0 = m.start = (int)I2.size();
        m.count0 = m.count = (int)P.i.size();
        V2.insert(V2.end(), P.v.begin(), P.v.end());
        I2.insert(I2.end(), P.i.begin(), P.i.end());
        if (m.err > 0) { // rounding only adds corners, so the plain model is still there: keep its list as well
          m.start0 = (int)I2.size();
          m.count0 = plainN;
          I2.insert(I2.end(), ix.begin() + plain, ix.begin() + plain + plainN);
        }
        P = {};
      }
      v.swap(V2);
      ix.swap(I2);
    } else
      for (Model& m : models) {
        m.start0 = m.start;
        m.count0 = m.count;
        m.err = 0;
      }
    if (stillVbo) {
      gl.DeleteBuffers(1, &stillVbo);
      gl.DeleteBuffers(1, &stillIbo);
    }
    gl.BindVertexArray(0);
    vEnd = v.size();
    iEnd = ix.size();
    madeV = madeI = 0;
    shapeV0 = vEnd + ROOM_V;
    shapeI0 = iEnd + ROOM_I;
    shelfV = shelfI = {};
    shapes.clear();
    buffer(GL_ARRAY_BUFFER, stillVbo, nullptr, (vEnd + ROOM_V + SHAPE_V) * sizeof(SV));
    gl.BufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(vEnd * sizeof(SV)), v.data());
    buffer(GL_ELEMENT_ARRAY_BUFFER, stillIbo, nullptr, (iEnd + ROOM_I + SHAPE_I) * 2);
    gl.BufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, (GLsizeiptr)(iEnd * 2), ix.data());
  }
}
void Assets::mesh(int m, std::vector<V3>& p, std::vector<V3>& n, std::vector<int>& ix) const {
  const Model& M = models[m];
  std::vector<uint16_t> q((size_t)M.count);
  gl.BindVertexArray(0);
  gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, stillIbo);
  gl.GetBufferSubData(GL_ELEMENT_ARRAY_BUFFER, (GLintptr)M.start * 2, (GLsizeiptr)q.size() * 2, q.data());
  size_t top = 0;
  for (uint16_t i : q) {
    top = std::max<size_t>(top, i + 1u);
    ix.push_back(i);
  }
  std::vector<SV> v(top);
  gl.BindBuffer(GL_ARRAY_BUFFER, stillVbo);
  gl.GetBufferSubData(GL_ARRAY_BUFFER, (GLintptr)((size_t)M.base * sizeof(SV)), (GLsizeiptr)(top * sizeof(SV)), v.data());
  for (const SV& s : v) {
    p.push_back({s.p[0], s.p[1], s.p[2]});
    n.push_back(norm(V3(s.n[0], s.n[1], s.n[2]) + V3(0, 1e-6, 0)));
  }
}
int Assets::add(const Str& name, const Etched& e) {
  Model m;
  m.name = name;
  m.base = (int)vEnd;
  m.start = (int)iEnd;
  const bool room = e.v.size() < 65000 && madeV + e.v.size() <= ROOM_V && madeI + e.i.size() <= ROOM_I;
  if (room && !e.i.empty()) {
    std::vector<SV> v;
    v.reserve(e.v.size());
    auto lin = [](int c) { return (uint8_t)std::lround(std::pow(c / 255., 2.2) * 255); };
    m.lo = V3(1e9);
    m.hi = V3(-1e9);
    for (const auto& q : e.v) {
      SV s{};
      s.p[0] = q.p.x;
      s.p[1] = q.p.y;
      s.p[2] = q.p.z;
      s.n[0] = (int8_t)std::lround(q.n.x * 127);
      s.n[1] = (int8_t)std::lround(q.n.y * 127);
      s.n[2] = (int8_t)std::lround(q.n.z * 127);
      s.c[0] = lin(q.c >> 16 & 255);
      s.c[1] = lin(q.c >> 8 & 255);
      s.c[2] = lin(q.c & 255);
      s.c[3] = (uint8_t)std::lround((1 - q.glow) * 255);
      s.uv[0] = q.p.x * 2;
      s.uv[1] = q.p.y * 2;
      s.l[0] = (uint16_t)(.5 / 32 * 65535);
      s.l[1] = 32768;
      v.push_back(s);
      m.lo = {std::min(m.lo.x, q.p.x), std::min(m.lo.y, q.p.y), std::min(m.lo.z, q.p.z)};
      m.hi = {std::max(m.hi.x, q.p.x), std::max(m.hi.y, q.p.y), std::max(m.hi.z, q.p.z)};
    }
    std::vector<uint16_t> ix(e.i.begin(), e.i.end());
    gl.BindVertexArray(0);
    gl.BindBuffer(GL_ARRAY_BUFFER, stillVbo);
    gl.BufferSubData(GL_ARRAY_BUFFER, (GLintptr)(vEnd * sizeof(SV)), (GLsizeiptr)(v.size() * sizeof(SV)), v.data());
    gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, stillIbo);
    gl.BufferSubData(GL_ELEMENT_ARRAY_BUFFER, (GLintptr)(iEnd * 2), (GLsizeiptr)(ix.size() * 2), ix.data());
    m.count = (int)ix.size();
    vEnd += v.size();
    iEnd += ix.size();
    madeV += v.size();
    madeI += ix.size();
  }
  m.start0 = m.start;
  m.count0 = m.count;
  byName[name] = (int)models.size();
  models.push_back(m);
  return (int)models.size() - 1;
}
void Assets::free(const Str& name) {
  const auto i = shapes.find(name);
  if (i == shapes.end()) return;
  shelfV.used.erase((size_t)i->second.first);
  shelfI.used.erase((size_t)i->second.second);
  shapes.erase(i);
}
int Assets::shape(const Str& name, const Wrought& e) {
  free(name);
  if (e.i.empty() || e.v.size() > 65000) return -1;
  const int64_t a = shelfV.take(e.v.size(), SHAPE_V), b = a < 0 ? -1 : shelfI.take(e.i.size(), SHAPE_I);
  if (b < 0) {
    if (a >= 0) shelfV.used.erase((size_t)a);
    SDL_Log("no room left for %s", name.c_str());
    return -1;
  }
  shapes[name] = {a, b};
  Model m;
  m.name = name;
  m.base = (int)(shapeV0 + (size_t)a);
  m.start = m.start0 = (int)(shapeI0 + (size_t)b);
  m.count = m.count0 = (int)e.i.size();
  m.lo = V3(1e9);
  m.hi = V3(-1e9);
  auto lin = [](int c) { return (uint8_t)std::lround(std::pow(c / 255., 2.2) * 255); };
  std::vector<SV> v(e.v.size());
  for (size_t i = 0; i < v.size(); i++) {
    const Wrought::P& q = e.v[i];
    SV& s = v[i];
    s = {};
    s.p[0] = q.p.x;
    s.p[1] = q.p.y;
    s.p[2] = q.p.z;
    s.n[0] = (int8_t)std::lround(q.n.x * 127);
    s.n[1] = (int8_t)std::lround(q.n.y * 127);
    s.n[2] = (int8_t)std::lround(q.n.z * 127);
    s.c[0] = lin(q.c >> 16 & 255);
    s.c[1] = lin(q.c >> 8 & 255);
    s.c[2] = lin(q.c & 255);
    s.c[3] = 255;
    s.uv[0] = q.u;
    s.uv[1] = q.v;
    s.l[0] = (uint16_t)((q.layer + .5) / 32 * 65535);
    s.l[1] = (uint16_t)((1 - q.mark) * 65535);
    calm(s.c, s.l[0], s.l[1]);
    m.lo = {std::min(m.lo.x, q.p.x), std::min(m.lo.y, q.p.y), std::min(m.lo.z, q.p.z)};
    m.hi = {std::max(m.hi.x, q.p.x), std::max(m.hi.y, q.p.y), std::max(m.hi.z, q.p.z)};
  }
  const std::vector<uint16_t> ix(e.i.begin(), e.i.end());
  gl.BindVertexArray(0);
  gl.BindBuffer(GL_ARRAY_BUFFER, stillVbo);
  gl.BufferSubData(GL_ARRAY_BUFFER, (GLintptr)((size_t)m.base * sizeof(SV)), (GLsizeiptr)(v.size() * sizeof(SV)), v.data());
  gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, stillIbo);
  gl.BufferSubData(GL_ELEMENT_ARRAY_BUFFER, (GLintptr)((size_t)m.start * 2), (GLsizeiptr)(ix.size() * 2), ix.data());
  if (const int at = model(name); at >= 0) {
    models[(size_t)at] = m;
    return at;
  }
  byName[name] = (int)models.size();
  models.push_back(m);
  return (int)models.size() - 1;
}
void Assets::detail(bool hipoly, bool pbr) {
  if (hipoly != finer) {
    const bool busy = unpacker.joinable();
    rest();
    finer = hipoly;
    for (auto& [k, g] : rigs)
      if (g) {
        gl.DeleteVertexArrays(1, &g->vao);
        gl.DeleteBuffers(1, &g->vbo);
        gl.DeleteBuffers(1, &g->ibo);
      }
    rigs.clear();
    still();
    if (busy) prepare();
  }
  photos(pbr ? 1024 : 512);
}
/** unpacks the photographs on all cores, makes the smaller copies, and packs them the way graphics cards like: a byte a dot for the
 *  colour, a byte a dot for the slope. A quarter of the room, and faster to read */
void Assets::photos(int px) {
  if (sharp == px) return;
  int L = 0;
  while (head["chunks"].has(fmt("mat.a_%02d", L))) L++;
  if (!L) return;
  GLint n = 0;
  bool s3 = false;
  gl.GetIntegerv(GL_NUM_EXTENSIONS, &n);
  for (int i = 0; i < n && !s3; i++) s3 = !strcmp((const char*)gl.GetStringi(GL_EXTENSIONS, (GLuint)i), "GL_EXT_texture_compression_s3tc");
  if (SDL_getenv("MORKETID_PLAIN")) s3 = false; // for measuring on machines without a graphics card, which unpack slowly
  int levels = 1;
  while (px >> levels) levels++;
  auto wide = [&](int m) { return std::max(1, px >> m); };
  auto bytes = [&](int m) { return s3 ? (size_t)((wide(m) + 3) / 4) * ((wide(m) + 3) / 4) * 16 : (size_t)wide(m) * wide(m) * 4; };
  std::vector<std::vector<uint8_t>> C((size_t)levels), R((size_t)levels);
  for (int m = 0; m < levels; m++) {
    C[(size_t)m].resize(bytes(m) * L);
    R[(size_t)m].resize(bytes(m) * L);
  }
  std::atomic<int> next{0};
  auto work = [&] {
    for (int l; (l = next++) < L;) {
      const Image a = picture(fmt("mat.a_%02d", l).c_str(), 3), b = picture(fmt("mat.n_%02d", l).c_str(), 3);
      if (a.w < px || a.h != a.w || b.w != a.w || b.h != a.w) {
        SDL_Log("surface %d has the wrong size", l);
        continue;
      }
      const bool thing = l < 20;
      // together: colour, roughness or height, slope
      std::vector<float> t((size_t)px * px * 6);
      const int k = a.w / px;
      for (int j = 0; j < px; j++)
        for (int i = 0; i < px; i++) {
          float s[6] = {};
          for (int v = 0; v < k; v++)
            for (int u = 0; u < k; u++) {
              const size_t q = ((size_t)(a.h - 1 - (j * k + v)) * a.w + i * k + u) * 3;
              s[0] += a.px[q], s[1] += a.px[q + 1], s[2] += a.px[q + 2], s[3] += b.px[q + 2], s[4] += b.px[q] - 127.5f,
                  s[5] += b.px[q + 1] - 127.5f;
            }
          for (int c = 0; c < 6; c++) t[((size_t)j * px + i) * 6 + c] = s[c] / (k * k);
        }
      for (int m = 0; m < levels; m++) {
        const int w = wide(m);
        if (m) { // half the size; what gets lost of the slope makes the surface duller, or it would glitter from afar
          std::vector<float> h((size_t)w * w * 6);
          const int W = wide(m - 1);
          for (int j = 0; j < w; j++)
            for (int i = 0; i < w; i++) {
              float s[6] = {}, sq = 0;
              for (int v = 0; v < 2; v++)
                for (int u = 0; u < 2; u++) {
                  const float* p = &t[((size_t)std::min(W - 1, j * 2 + v) * W + std::min(W - 1, i * 2 + u)) * 6];
                  for (int c = 0; c < 6; c++) s[c] += p[c] * .25f;
                  sq += (p[4] * p[4] + p[5] * p[5]) * .25f;
                }
              if (thing) s[3] = std::min(250.f, s[3] + (sq - s[4] * s[4] - s[5] * s[5]) * (1.6f / 127.5f));
              memcpy(&h[((size_t)j * w + i) * 6], s, sizeof s);
            }
          t.swap(h);
        }
        uint8_t *oc = &C[(size_t)m][bytes(m) * l], *on = &R[(size_t)m][bytes(m) * l];
        auto at = [&](int i, int j, int c) {
          const float v = t[((size_t)std::min(j, w - 1) * w + std::min(i, w - 1)) * 6 + c] + (c > 3 ? 127.5f : 0);
          return (uint8_t)clamp(v + .5f, 0, 255);
        };
        if (!s3)
          for (int j = 0; j < w; j++)
            for (int i = 0; i < w; i++, oc += 4, on += 4) {
              for (int c = 0; c < 4; c++) oc[c] = at(i, j, c);
              on[0] = at(i, j, 4);
              on[1] = at(i, j, 5);
              on[2] = 0;
              on[3] = 255;
            }
        else
          for (int j = 0; j < w; j += 4)
            for (int i = 0; i < w; i += 4, oc += 16, on += 16) {
              uint8_t c4[64], n2[32];
              for (int y = 0; y < 4; y++)
                for (int x = 0; x < 4; x++) {
                  for (int c = 0; c < 4; c++) c4[(y * 4 + x) * 4 + c] = at(i + x, j + y, c);
                  for (int c = 0; c < 2; c++) n2[(y * 4 + x) * 2 + c] = at(i + x, j + y, 4 + c);
                }
              stb_compress_dxt_block(oc, c4, 1, STB_DXT_NORMAL);
              stb_compress_bc5_block(on, n2);
            }
      }
    }
  };
  std::vector<std::thread> crew;
  for (int k = 1; k < (int)clamp(std::thread::hardware_concurrency(), 1, 12); k++) crew.emplace_back(work);
  work();
  for (std::thread& t : crew) t.join();
  for (auto [t, d, f] : {std::tuple{&albedo, &C, 0x83F3}, std::tuple{&relief, &R, 0x8DBD}}) {
    if (*t) gl.DeleteTextures(1, t);
    gl.GenTextures(1, t);
    gl.BindTexture(GL_TEXTURE_2D_ARRAY, *t);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int m = 0; m < levels; m++)
      if (s3)
        gl.CompressedTexImage3D(GL_TEXTURE_2D_ARRAY, m, (GLenum)f, wide(m), wide(m), L, 0, (GLsizei)(*d)[(size_t)m].size(),
                                (*d)[(size_t)m].data());
      else gl.TexImage3D(GL_TEXTURE_2D_ARRAY, m, GL_RGBA8, wide(m), wide(m), L, 0, GL_RGBA, GL_UNSIGNED_BYTE, (*d)[(size_t)m].data());
    for (GLenum w : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) gl.TexParameteri(GL_TEXTURE_2D_ARRAY, w, GL_REPEAT);
    gl.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.TexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, px > 512 ? 4 : 2);
  }
  sharp = px;
}
bool Assets::upload(Str& why) {
  still();
  if (!stillVbo) {
    why = "The models could not be read";
    return false;
  }
  { // unpack the tile sheet into a mip-mapped array: r brightness, g white mask, ba normal
    const Image im = picture("materials", 3);
    constexpr int N = 256;
    const int L = im.w / N;
    if (L < 19) {
      why = "The materials could not be read";
      return false;
    }
    static const float STR[19] = {1,    2.6f, 1.3f, 1.5f, 1.6f, 1.2f, 1.6f, 2.6f, 1.0f, 1.6f,
                                  2.4f, 2.6f, 2.0f, 2.4f, 2.4f, 2.2f, .5f,  2.4f, 2.6f};
    std::vector<uint8_t> o((size_t)N * N * 4 * L);
    auto byte = [](float v) { return (uint8_t)std::max(0.f, std::min(255.f, v)); };
    for (int l = 0; l < L; l++)
      for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++) {
          auto at = [&](int a, int b, int r) {
            return im.px[((size_t)(r * N + (N - 1 - ((b + N) & 255))) * im.w + l * N + ((a + N) & 255)) * 3];
          };
          const size_t q = ((size_t)l * N * N + j * N + i) * 4;
          const float s = l < 19 ? STR[l] : 1, gx = (at(i - 1, j, 1) - at(i + 1, j, 1)) / 255.f * s,
                      gy = (at(i, j - 1, 1) - at(i, j + 1, 1)) / 255.f * s;
          o[q] = at(i, j, 0);
          o[q + 1] = at(i, j, 2);
          o[q + 2] = byte(127.5f + gx * 127.5f);
          o[q + 3] = byte(127.5f + gy * 127.5f);
        }
    gl.GenTextures(1, &tiles);
    gl.BindTexture(GL_TEXTURE_2D_ARRAY, tiles);
    gl.TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, N, N, L, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
    for (GLenum w : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) gl.TexParameteri(GL_TEXTURE_2D_ARRAY, w, GL_REPEAT);
    gl.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.TexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, 4);
    gl.GenerateMipmap(GL_TEXTURE_2D_ARRAY);
  }
  const Image f = picture("foliage", 4), ic = picture("icons", 4);
  if (f.px.empty() || ic.px.empty()) {
    why = "The pictures could not be read";
    return false;
  }
  foliage = texture(f.w, f.h, GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, f.px.data(), GL_LINEAR_MIPMAP_LINEAR);
  gl.TexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 4);
  icons = texture(ic.w, ic.h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, ic.px.data(), GL_LINEAR_MIPMAP_LINEAR);
  return true;
}
/** the heavy half of unpacking a body: no drawing, so any core may do it */
Assets::Spare Assets::unpackRig(const Str& kind) const {
  Spare o;
  o.g = std::make_unique<Rig>();
  Rig& g = *o.g;
  const J& h = head["rigs"][kind];
  std::vector<M4> world;
  for (const J& n : h["nodes"].items()) {
    RigNode q;
    q.name = n.at(0).str();
    q.parent = n.at(1).i();
    q.t = {n.at(2).num(), n.at(3).num(), n.at(4).num()};
    q.q = {(float)n.at(5).num(), (float)n.at(6).num(), (float)n.at(7).num(), (float)n.at(8).num()};
    q.s = {n.at(9).num(), n.at(10).num(), n.at(11).num()};
    const M4 l = M4::trs(q.t, q.q, q.s);
    world.push_back(q.parent < 0 ? l : world[q.parent] * l);
    q.unrest = world.back().inverse();
    g.nodes.push_back(q);
  }
  for (const J& j : h["joints"].items()) g.joints.push_back(j.i());
  int first = 0;
  for (const J& c : h["clips"].items()) {
    g.clips.push_back({c.at(0).str(), (float)c.at(1).num(), c.at(2).i(), first});
    first += c.at(2).i();
  }
  const int nn = (int)g.nodes.size();
  g.pos = unpack<int16_t>(blob(kind + ".ap"), 3 * nn);
  g.rot = unpack<int16_t>(blob(kind + ".ar"), 4 * nn);
  const Raw r = raw(kind, true);
  std::vector<RV> v(r.pos.size() / 3);
  const auto& parts = h["parts"].items();
  for (size_t k = 0; k < parts.size(); k++) {
    const J& q = parts[k];
    g.parts.push_back({q.at(0).str(), q.at(1).i(), q.at(2).i(), q.at(3).i(), q.at(4).i(), q.at(5).i()});
    const size_t b = (size_t)q.at(1).i(), e = k + 1 < parts.size() ? (size_t)parts[k + 1].at(1).i() : v.size();
    for (size_t i = b; i < e; i++) {
      fill(v[i], r, i, (float)q.at(6).num(), (float)q.at(7).num());
      memcpy(v[i].j, &r.jo[i * 4], 4);
      memcpy(v[i].w, &r.we[i * 4], 4);
    }
  }
  std::vector<uint16_t> ix = r.idx;
  if (finer) {
    std::vector<RV> V2;
    std::vector<uint16_t> I2;
    for (size_t k = 0; k < g.parts.size(); k++) {
      RigPart& q = g.parts[k];
      const size_t b = (size_t)q.base, e = k + 1 < g.parts.size() ? (size_t)parts[k + 1].at(1).i() : v.size(), at = V2.size();
      V2.insert(V2.end(), v.begin() + b, v.begin() + e);
      std::vector<std::pair<int, int>> c;
      if ((e - b) * 3.2 > 65000) {
        const int f = (int)I2.size();
        I2.insert(I2.end(), ix.begin() + q.start, ix.begin() + q.start + q.count);
        const int f2 = (int)I2.size();
        I2.insert(I2.end(), ix.begin() + q.furStart, ix.begin() + q.furStart + q.furCount);
        q.start = f;
        q.furStart = f2;
      } else {
        round_(V2, at, e - b, ix, {{q.start, q.count}, {q.furStart, q.furCount}}, I2, c);
        q.start = c[0].first;
        q.count = c[0].second;
        q.furStart = c[1].first;
        q.furCount = c[1].second;
      }
      q.base = (int)at;
    }
    v.swap(V2);
    ix.swap(I2);
  }
  o.v.resize(v.size() * sizeof(RV));
  memcpy(o.v.data(), v.data(), o.v.size());
  o.i = std::move(ix);
  return o;
}
Rig& Assets::hang(const Str& kind, Spare&& o) {
  auto& p = rigs[kind];
  p = std::move(o.g);
  Rig& g = *p;
  gl.GenVertexArrays(1, &g.vao);
  gl.BindVertexArray(g.vao);
  buffer(GL_ARRAY_BUFFER, g.vbo, o.v.data(), o.v.size());
  attribs<RV>();
  gl.EnableVertexAttribArray(5);
  gl.VertexAttribIPointer(5, 4, GL_UNSIGNED_BYTE, sizeof(RV), (const void*)32);
  glAttr(6, 4, GL_UNSIGNED_BYTE, true, sizeof(RV), 36);
  buffer(GL_ELEMENT_ARRAY_BUFFER, g.ibo, o.i.data(), o.i.size() * 2);
  gl.BindVertexArray(0);
  return g;
}
Rig& Assets::rig(const Str& kind) {
  if (auto i = rigs.find(kind); i != rigs.end() && i->second) return *i->second;
  Spare o;
  {
    std::lock_guard<std::mutex> l(spareM);
    if (auto i = spare.find(kind); i != spare.end()) {
      o = std::move(i->second);
      spare.erase(i);
    }
  }
  return hang(kind, o.g ? std::move(o) : unpackRig(kind));
}
/** bodies are unpacked on another core while somebody plays, so that nothing stops when the first bear comes out of the wood */
void Assets::prepare() {
  rest();
  std::vector<Str> l;
  for (const auto& [k, v] : head["rigs"].fields())
    if (!rigs.count(k) || !rigs[k]) l.push_back(k);
  stop = false;
  unpacker = std::thread([this, l] {
    for (const Str& k : l) {
      while (!stop && [&] {
        std::lock_guard<std::mutex> m(spareM);
        return spare.size() > 2;
      }())
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
      if (stop) return;
      Spare o = unpackRig(k);
      std::lock_guard<std::mutex> m(spareM);
      spare[k] = std::move(o);
    }
  });
}
/** once a frame: hand one finished body over to the graphics card */
void Assets::settle() {
  Spare o;
  Str k;
  {
    std::lock_guard<std::mutex> l(spareM);
    if (spare.empty()) return;
    k = spare.begin()->first;
    o = std::move(spare.begin()->second);
    spare.erase(spare.begin());
  }
  if (!rigs.count(k) || !rigs[k]) hang(k, std::move(o));
}
void Assets::rest() {
  stop = true;
  if (unpacker.joinable()) unpacker.join();
  spare.clear();
}
