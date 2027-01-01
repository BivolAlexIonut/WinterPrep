#include "actor.h"
#include "shaders.h"
#include <cstring>
static const Quality QS[4] = {
    {"low", .9, 1024, false, 46, 2500, 3, 0, false, false, 0, 4, false, false, false, false, false, false, false, false, false},
    {"medium", 1, 2048, true, 56, 6500, 4, 2, true, false, .6, 3, false, true, false, false, false, true, false, false, true},
    {"high", 1.5, 3072, true, 66, 20000, 6, 4, true, true, 1, 2, true, true, true, true, true, true, true, true, true},
    {"ultra", 2, 4096, true, 66, 56000, 6, 4, true, true, 1.35, 1, true, true, true, true, true, true, true, true, true}};
const std::vector<Switch> SWITCHES{
    {"hipoly", "High-poly models", "Every rounded edge gets four times the triangles", &Quality::hipoly},
    {"pbr", "PBR textures", "Photographed wood, stone and ground at twice the sharpness", &Quality::pbr},
    {"ibl", "Image based lighting", "Things are lit by the sky, the snow and the northern lights around them", &Quality::ibl},
    {"soft", "Soft shadows", "Shadows blur with distance from what throws them", &Quality::soft},
    {"mirror", "Planar reflections", "Lakes and ice mirror what stands beside them", &Quality::mirror},
    {"rough", "Roughness maps", "Worn, wet and polished spots shine differently", &Quality::rough},
    {"fog", "Atmospheric fog", "Mist in the hollows, glow round lamps and toward the sun", &Quality::fog},
    {"gpu", "GPU particles", "Tens of thousands of flakes that swirl, land and lie, and sparks from fires", &Quality::gpu},
    {"bloom", "Bloom", "Bright things glow", &Quality::bloom},
    {"aces", "ACES film colours", "Light rolls off like on film", &Quality::aces},
    {"ao", "Contact shadows", "Soft dark where things meet the ground", &Quality::ao}};
const Quality& qualityOf(const Str& id) {
  for (const Quality& q : QS)
    if (id == q.id) return q;
  return QS[2];
}

// ---------------------------------------------------------------- still things
Pools::~Pools() {
  if (vao) {
    gl.DeleteVertexArrays(1, &vao);
    gl.DeleteBuffers(1, &vbo);
  }
}
Pools::Inst Pools::inst(const M4& m, V4 a) {
  Inst i;
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 4; c++) i.m[r * 4 + c] = m.m[c * 4 + r];
  i.a[0] = a.x;
  i.a[1] = a.y;
  i.a[2] = a.z;
  i.a[3] = a.w;
  memset(i.p, 0, 4);
  return i;
}
void Pools::instAttribs(size_t off) {
  constexpr int S = sizeof(Inst);
  for (int k = 0; k < 4; k++) glAttr(7 + k, 4, GL_FLOAT, false, S, off + k * 16, 1);
  glAttr(11, 4, GL_UNSIGNED_BYTE, false, S, off + 64, 1);
}
int Pools::poolFor(int model, bool dim) {
  const int k = model * 2 + dim;
  auto i = where.find(k);
  if (i != where.end()) return i->second;
  auto p = std::make_unique<Pool>();
  p->model = model;
  p->dim = dim;
  pools.push_back(std::move(p));
  return where[k] = (int)pools.size() - 1;
}
void Pools::place(Ref& r, int pool, int tag) {
  Pool& p = *pools[pool];
  r = {pool, (int)p.v.size()};
  p.v.push_back({});
  p.ball.push_back({});
  p.ids.push_back(tag);
}
void Pools::drop(Ref r) {
  if (r.pool < 0) return;
  Pool& p = *pools[r.pool];
  const int l = (int)p.v.size() - 1;
  if (r.at != l) {
    p.v[r.at] = p.v[l];
    p.ball[r.at] = p.ball[l];
    const int t = p.ids[r.at] = p.ids[l];
    (t & 1 ? hs[t >> 1].b : hs[t >> 1].a).at = r.at;
  }
  p.v.pop_back();
  p.ball.pop_back();
  p.ids.pop_back();
}
static bool lowly(const Str& m) {
  for (const char* p : {"rug", "pick_", "i_arrow", "icehole", "tuft", "twigs", "pebbles"})
    if (starts(m, p)) return true;
  return false;
}
int Pools::add(const Str& name, double x, double y, double z, double r, double s, const Look3& o) {
  const int m = A.model(name);
  if (m < 0) {
    SDL_Log("no model %s", name.c_str());
    return 0;
  }
  int id;
  if (!freeIds.empty()) {
    id = freeIds.back();
    freeIds.pop_back();
    hs[id] = {};
  } else {
    id = (int)hs.size();
    hs.emplace_back();
  }
  const bool dim = o.lod > 1 || lowly(name);
  const Model& M = A.models[m];
  const int a = poolFor(m, dim), l = o.lod ? M.thin : M.leaf, b = l < 0 ? -1 : poolFor(l, dim);
  place(hs[id].a, a, id * 2);
  if (b >= 0) place(hs[id].b, b, id * 2 + 1);
  put(id, x, y, z, r, s, o);
  if (Inst* i = get(hs[id].a)) {
    i->p[0] = (uint8_t)o.p1;
    i->p[1] = (uint8_t)o.p2;
    i->p[2] = o.floats;
  }
  if (b >= 0)
    if (Inst* i = get(hs[id].b)) i->p[2] = o.floats;
  return id;
}
void Pools::put(int id, double x, double y, double z, double r, double s, const Look3& o) {
  matrix(id, M4::trs({x, y, z}, yxz(o.rx, r, o.rz), {s, s * o.sy, s}), {o.snow, o.sway, 0, o.veil ? 2. : o.fade ? o.tight ? .75 : 1. : 0});
}
V3 Pools::stands(int id) {
  const Inst* i = id > 0 && id < (int)hs.size() ? get(hs[id].a) : nullptr;
  return i ? V3(i->m[3], i->m[7], i->m[11]) : V3();
}
void Pools::matrix(int id, const M4& m, V4 a) {
  if (id <= 0) return;
  const Inst n = inst(m, a);
  for (Ref r : {hs[id].a, hs[id].b})
    if (Inst* i = get(r)) {
      const uint8_t p0 = i->p[0], p1 = i->p[1], p2 = i->p[2];
      *i = n;
      i->p[0] = p0;
      i->p[1] = p1;
      i->p[2] = p2;
      pools[r.pool]->ball[r.at] = ballOf(pools[r.pool]->model, *i);
    }
}
void Pools::flash(int id, double v) {
  if (id <= 0) return;
  for (Ref r : {hs[id].a, hs[id].b})
    if (Inst* i = get(r)) i->a[2] = (float)v;
}
void Pools::del(int id) {
  if (id <= 0 || hs[id].a.pool < 0) return;
  drop(hs[id].a);
  drop(hs[id].b);
  hs[id] = {};
  freeIds.push_back(id);
}
double Pools::hit(int id, const Ray& ray, double grow) const {
  if (id <= 0) return -1;
  const Ref r = hs[id].a;
  if (r.pool < 0) return -1;
  const Pool& p = *pools[r.pool];
  const Inst& i = p.v[r.at];
  M4 m;
  for (int a = 0; a < 3; a++)
    for (int c = 0; c < 4; c++) m.m[c * 4 + a] = i.m[a * 4 + c];
  const M4 n = m.inverse();
  const V3 o = n.at(ray.o), d = n.dir(ray.d);
  const Model& M = A.models[p.model];
  double t0 = 0, t1 = 1e9;
  const float O[3] = {o.x, o.y, o.z}, K[3] = {d.x, d.y, d.z}, L[3] = {M.lo.x, M.lo.y, M.lo.z}, H[3] = {M.hi.x, M.hi.y, M.hi.z};
  for (int a = 0; a < 3; a++) {
    if (std::fabs(K[a]) < 1e-9) {
      if (O[a] < L[a] - grow || O[a] > H[a] + grow) return -1;
      continue;
    }
    double u = (L[a] - grow - O[a]) / K[a], v = (H[a] + grow - O[a]) / K[a];
    if (u > v) std::swap(u, v);
    t0 = std::max(t0, u);
    t1 = std::min(t1, v);
    if (t0 > t1) return -1;
  }
  return t0;
}
V4 Pools::ballOf(int model, const Inst& i) {
  const Model& M = A.models[model];
  const V3 c = (M.lo + M.hi) * .5f, h = (M.hi - M.lo) * .5f;
  const float* m = i.m;
  const V3 at(m[0] * c.x + m[1] * c.y + m[2] * c.z + m[3], m[4] * c.x + m[5] * c.y + m[6] * c.z + m[7],
              m[8] * c.x + m[9] * c.y + m[10] * c.z + m[11]);
  const float sx = m[0] * m[0] + m[4] * m[4] + m[8] * m[8], sy = m[1] * m[1] + m[5] * m[5] + m[9] * m[9],
              sz = m[2] * m[2] + m[6] * m[6] + m[10] * m[10];
  return V4(at, len(h) * std::sqrt(std::max(sx, std::max(sy, sz))));
}
void Pools::draw(Pass pass) {
  const bool leaves = pass == Leaves || pass == LeafShadow, sh = pass == Shadow || pass == LeafShadow;
  // six planes of the view, pointing inward
  V4 side[6];
  for (int k = 0; k < 6; k++) {
    const int row = k / 2;
    const float sg = k & 1 ? -1.f : 1.f;
    const float* m = eye.vp.m;
    V4 p(m[3] + sg * m[row], m[7] + sg * m[4 + row], m[11] + sg * m[8 + row], m[15] + sg * m[12 + row]);
    const float l = std::max(1e-9f, len(p.xyz()));
    side[k] = V4(p.x / l, p.y / l, p.z / l, p.w / l);
  }
  auto seen = [&](const V4& b, float more) {
    if (eye.all) return true;
    for (const V4& p : side)
      if (p.x * b.x + p.y * b.y + p.z * b.z + p.w < -(b.w + more)) return false;
    return true;
  };
  stream.clear();
  batches.clear();
  /** copies of one model, near ones first: the round ones, then those too far away for it to show */
  auto gather = [&](int model, size_t n, const auto& inst, const auto& ball) {
    const Model& m = A.models[model];
    order.clear();
    for (size_t i = 0; i < n; i++) {
      const Inst& q = inst(i);
      const V4 b = ball(i);
      if (seen(b, .3f + (q.p[2] ? 1.f : 0.f) + q.a[1] * .25f)) order.push_back({len(b.xyz() - eye.at) - b.w, (int)i});
    }
    if (order.empty()) return;
    std::sort(order.begin(), order.end());
    const float far = m.count0 == m.count ? -1e9f : eye.metre > 0 ? (float)(m.err * eye.metre * 2) : -1e9f;
    size_t at = 0;
    while (at < order.size()) {
      const bool plain = eye.all ? false : order[at].first > far;
      Batch q{model, (int)stream.size(), 0, plain, order[at].first};
      for (; at < order.size() && (eye.all ? false : order[at].first > far) == plain; at++, q.n++) stream.push_back(inst(order[at].second));
      batches.push_back(q);
    }
  };
  for (const auto& q : pools) {
    const Pool& p = *q;
    if (p.v.empty() || A.models[p.model].leafy != leaves || (sh && p.dim)) continue;
    gather(p.model, p.v.size(), [&](size_t i) -> const Inst& { return p.v[i]; }, [&](size_t i) { return p.ball[i]; });
  }
  if (!leaves && !loose.empty()) { // things in hands and in the air, the same kinds together
    std::stable_sort(loose.begin(), loose.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (size_t a = 0; a < loose.size();) {
      size_t b = a;
      while (b < loose.size() && loose[b].first == loose[a].first) b++;
      gather(
          loose[a].first, b - a, [&](size_t i) -> const Inst& { return loose[a + i].second; },
          [&](size_t i) { return ballOf(loose[a].first, loose[a + i].second); });
      a = b;
    }
  }
  if (batches.empty()) return;
  std::stable_sort(batches.begin(), batches.end(), [](const Batch& a, const Batch& b) { return a.d < b.d; });
  if (!vao) {
    gl.GenVertexArrays(1, &vao);
    gl.GenBuffers(1, &vbo);
    gl.BindVertexArray(vao);
    stillAttribs();
  }
  gl.BindVertexArray(vao);
  gl.BindBuffer(GL_ARRAY_BUFFER, vbo);
  gl.BufferData(GL_ARRAY_BUFFER, stream.size() * sizeof(Inst), stream.data(), GL_STREAM_DRAW);
  for (const Batch& q : batches) {
    const Model& m = A.models[q.model];
    instAttribs(q.first * sizeof(Inst));
    const int count = q.plain ? m.count0 : m.count, start = q.plain ? m.start0 : m.start;
    gl.DrawElementsInstancedBaseVertex(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, (const void*)((size_t)start * 2), q.n, m.base);
    tris[pass] += count / 3. * q.n;
    calls[pass]++;
  }
}

// ---------------------------------------------------------------- particles, snowfall, fire
static Str head(const Quality* q = nullptr, const char* extra = "") {
  auto on = [&](bool Quality::* k) { return Str(q && q->*k ? "1" : "0"); };
  return Str("#version 330 core\n#define SOFT ") + on(&Quality::soft) + "\n#define IBL " + on(&Quality::ibl) + "\n#define PBR " +
         on(&Quality::pbr) + "\n#define ROUGHMAP " + on(&Quality::rough) + "\n#define FOG " + on(&Quality::fog) + "\n#define RICH " +
         (q && q->rich ? "1" : "0") + "\n#define A2C " + (q && q->msaa ? "1" : "0") + "\n" + extra + "\n" + G_FRAME;
}
Fx3::~Fx3() {
  if (tb[0]) {
    gl.DeleteBuffers(2, tb);
    gl.DeleteVertexArrays(2, ta);
    gl.DeleteVertexArrays(2, td);
  }
}
Fx3::Fx3(int n, bool g_) : flakes(n), gpu(g_) {
  if (gpu && stormP.make("storm", head() + G_DEEP + G_STORM_VS, "#version 330 core\nvoid main(){}", {"tP", "tV"}) &&
      stormDraw.make("stormDraw", head() + G_STORMDRAW_VS, head() + G_STORMDRAW_FS)) {
    std::vector<float> a((size_t)n * 8);
    for (int i = 0; i < n; i++) {
      float* p = &a[(size_t)i * 8];
      p[0] = (float)((R() - .5) * 46);
      p[1] = (float)(R() * 20);
      p[2] = (float)((R() - .5) * 46);
      p[3] = 1;
      p[4] = p[5] = p[6] = 0;
      p[7] = (float)R();
    }
    for (int i = 0; i < 2; i++) {
      gl.GenBuffers(1, &tb[i]);
      gl.GenVertexArrays(1, &ta[i]);
      gl.GenVertexArrays(1, &td[i]);
      gl.BindVertexArray(ta[i]);
      gl.BindBuffer(GL_ARRAY_BUFFER, tb[i]);
      gl.BufferData(GL_ARRAY_BUFFER, a.size() * 4, a.data(), GL_DYNAMIC_COPY);
      glAttr(0, 4, GL_FLOAT, false, 32, 0);
      glAttr(1, 4, GL_FLOAT, false, 32, 16);
      gl.BindVertexArray(td[i]);
      glAttr(0, 4, GL_FLOAT, false, 32, 0, 1);
      glAttr(1, 4, GL_FLOAT, false, 32, 16, 1);
    }
    gl.BindVertexArray(0);
  } else gpu = false;
  dot.make("dot", head() + G_DOT_VS, head() + G_DOT_FS);
  snow.make("snow", head() + G_SNOW_VS, head() + G_SNOW_FS);
  flameP.make("flame", head() + G_FLAME_VS, head() + G_FLAME_FS);
  for (int i = 0; i < 3; i++) {
    gl.GenVertexArrays(1, &vao[i]);
    gl.GenBuffers(1, &vbo[i]);
    gl.BindVertexArray(vao[i]);
    gl.BindBuffer(GL_ARRAY_BUFFER, vbo[i]);
    glAttr(0, 4, GL_FLOAT, false, 32, 0, 1);
    glAttr(1, 4, GL_FLOAT, false, 32, 16, 1);
  }
  std::vector<float> a((size_t)n * 4);
  for (float& v : a) v = (float)R();
  gl.GenVertexArrays(1, &svao);
  gl.GenBuffers(1, &svbo);
  gl.BindVertexArray(svao);
  gl.BindBuffer(GL_ARRAY_BUFFER, svbo);
  gl.BufferData(GL_ARRAY_BUFFER, a.size() * 4, a.data(), GL_STATIC_DRAW);
  glAttr(0, 4, GL_FLOAT, false, 16, 0, 1);
  gl.GenVertexArrays(1, &fvao);
  gl.GenBuffers(1, &fvbo);
  gl.BindVertexArray(fvao);
  gl.BindBuffer(GL_ARRAY_BUFFER, fvbo);
  glAttr(0, 4, GL_FLOAT, false, 24, 0, 1);
  glAttr(1, 2, GL_FLOAT, false, 24, 16, 1);
  gl.BindVertexArray(0);
}
void Fx3::emit(Layer l, double x, double y, double z, const Spark& o) {
  if (p[l].size() >= 1400) return;
  const double a = R() * 6.283, k = std::sqrt(R()) * o.v, life = o.life * (.7 + R() * .6), vy = o.vy * (.7 + R() * .6);
  p[l].push_back({{x, y, z},
                  {std::cos(a) * k + o.dx, vy, std::sin(a) * k + o.dz},
                  (float)o.s,
                  (float)(o.s1 < 0 ? o.s : o.s1),
                  (float)life,
                  (float)life,
                  (float)o.a,
                  (float)o.g,
                  (float)o.d,
                  hexc(o.c) * (float)(.97 + R() * .06)}); // never two quite alike; the shade also tells the wisps apart
}
void Fx3::burst(Layer l, int n, double x, double y, double z, const Spark& o) {
  for (int i = 0; i < n; i++) {
    const double a = (R() - .5) * .3, b = (R() - .5) * .3, c = (R() - .5) * .3;
    emit(l, x + a, y + b, z + c, o);
  }
}
void Fx3::update(double dt_, V3 fo, double wx_, double wz_, double am, V3 ti, double ins) {
  focus = fo;
  tint = ti;
  amt = am;
  inside = ins;
  wx = wx_;
  wz = wz_;
  dt = dt_;
  off += V3(wx * dt * 1.5, -dt * (1.6 + std::hypot(wx, wz) * .25), wz * dt * 1.5);
  const double W[3] = {1, 0, .5};
  for (int k = 0; k < 3; k++) {
    auto& l = p[k];
    auto& o = out[k];
    o.clear();
    const float ax = (float)(wx * W[k]), az = (float)(wz * W[k]), d = (float)dt;
    for (size_t i = 0; i < l.size();) {
      P& q = l[i];
      q.l -= d;
      if (q.l <= 0) {
        q = l.back();
        l.pop_back();
        continue;
      }
      q.v.y -= q.g * d;
      const float f = 1 - q.d * d;
      q.v.x = q.v.x * f + ax * q.d * d;
      q.v.z = q.v.z * f + az * q.d * d;
      if (q.g <= 1) q.v.y *= f;
      q.p += q.v * dt;
      const float t = 1 - q.l / q.L;
      for (float v : {q.p.x, q.p.y, q.p.z, q.s + (q.s1 - q.s) * t, q.c.x, q.c.y, q.c.z, q.a * std::min(1.f, t * 8) * (1 - t)})
        o.push_back(v);
      i++;
    }
  }
}
void Fx3::draw() {
  gl.Enable(GL_BLEND);
  gl.DepthMask(GL_FALSE);
  gl.Disable(GL_CULL_FACE);
  if (!fl.empty()) {
    gl.BlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    flameP.use();
    gl.BindVertexArray(fvao);
    gl.BindBuffer(GL_ARRAY_BUFFER, fvbo);
    gl.BufferData(GL_ARRAY_BUFFER, fl.size() * 4, fl.data(), GL_STREAM_DRAW);
    gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)fl.size() / 6);
  }
  dot.use();
  static const double HARD[3] = {.1, .8, 0};
  for (int k = 0; k < 3; k++) {
    if (out[k].empty()) continue;
    if (k == Glow) gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    else gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    dot.f("uHard", HARD[k]);
    gl.BindVertexArray(vao[k]);
    gl.BindBuffer(GL_ARRAY_BUFFER, vbo[k]);
    gl.BufferData(GL_ARRAY_BUFFER, out[k].size() * 4, out[k].data(), GL_STREAM_DRAW);
    gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)out[k].size() / 8);
  }
  if (gpu) { // one step of the storm on the card itself, then the picture of it
    stormP.use();
    stormP.f4("uC", V4(focus.x, focus.y, focus.z, std::min(.05, dt)));
    stormP.f4("uW", V4(wx, wz, amt, gale));
    for (int i = 0; i < 6; i++) {
      char n[8];
      snprintf(n, sizeof n, "uEm[%d]", i);
      stormP.f4(n, i < (int)embers.size() ? embers[i] : V4(0, 0, 0, 0));
    }
    gl.Enable(GL_RASTERIZER_DISCARD);
    gl.BindVertexArray(ta[cur]);
    gl.BindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, tb[1 - cur]);
    gl.BeginTransformFeedback(GL_POINTS);
    gl.DrawArrays(GL_POINTS, 0, flakes);
    gl.EndTransformFeedback();
    gl.BindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);
    gl.Disable(GL_RASTERIZER_DISCARD);
    cur = 1 - cur;
    gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    stormDraw.use();
    stormDraw.f4("uC", V4(focus.x, focus.y, focus.z, amt));
    stormDraw.f4("uW", V4(wx, wz, gale, 0));
    stormDraw.f4("uTintC", V4(tint, inside));
    gl.BindVertexArray(td[cur]);
    gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, flakes);
  } else if (amt > .001 && inside < .99) {
    gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    snow.use();
    snow.f4("uC", V4(focus, amt));
    snow.f4("uOff", V4(off, 0));
    snow.f4("uTintC", V4(tint, inside));
    gl.BindVertexArray(svao);
    gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, flakes);
  }
  gl.DepthMask(GL_TRUE);
  gl.Disable(GL_BLEND);
  gl.Enable(GL_CULL_FACE);
}
void Flat::tri(V3 a, V3 b, V3 c, V3 col, double al) {
  for (V3 p : {a, b, c}) v.push_back({{p.x, p.y, p.z}, {col.x, col.y, col.z, (float)al}});
}
void Flat::line(V3 a, V3 b, double w, V3 col, double al, V3 eye) {
  const V3 s = norm(cross(b - a, eye - a)) * (w / 2);
  quad(a - s, b - s, b + s, a + s, col, al);
}

// ---------------------------------------------------------------- tracks in the snow
constexpr int TR = 1024, TX = 16;
Tracks::Tracks() : data((size_t)TR * TR * 2), pack((size_t)GRID * GRID) {
  tex = texture(TR, TR, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, data.data(), GL_LINEAR, GL_LINEAR, GL_REPEAT);
}
uint8_t Tracks::fill(int px, int pz) const {
  const int x = ifloor((double)px / TX + HALF), z = ifloor((double)pz / TX + HALF);
  return x < 0 || z < 0 || x >= GRID || z >= GRID ? 0 : (uint8_t)(pack[z * GRID + x] * .55);
}
void Tracks::center(double x, double z) {
  const int nx = ifloor(x * TX), nz = ifloor(z * TX), h = TR / 2;
  cxw = x;
  czw = z;
  if (nx == cx && nz == cz) return;
  auto at = [&](int i, int j) -> uint8_t& {
    const size_t q = ((size_t)(j & (TR - 1)) * TR + (i & (TR - 1))) * 2;
    data[q + 1] = 0;
    return data[q];
  };
  if (std::abs(nx - cx) >= TR || std::abs(nz - cz) >= TR) {
    for (int j = nz - h; j < nz + h; j++)
      for (int i = nx - h; i < nx + h; i++) at(i, j) = fill(i, j);
  } else {
    const int sx = nx > cx ? 1 : -1, sz = nz > cz ? 1 : -1;
    for (int i = cx; i != nx; i += sx) {
      const int c = sx > 0 ? i + h : i - h - 1;
      for (int j = nz - h; j < nz + h; j++) at(c, j) = fill(c, j);
    }
    for (int j = cz; j != nz; j += sz) {
      const int c = sz > 0 ? j + h : j - h - 1;
      for (int i = nx - h; i < nx + h; i++) at(i, c) = fill(i, c);
    }
  }
  cx = nx;
  cz = nz;
  dirty = true;
}
void Tracks::stamp(double x, double z, double rx, double rz, double a, double v) {
  if (std::fabs(x * TX - cx) > TR / 2 - 12 || std::fabs(z * TX - cz) > TR / 2 - 12) return;
  const double c = std::cos(a), s = std::sin(a), r = std::max(rx, rz) * 1.3;
  for (int j = ifloor((z - r) * TX), j1 = iceil((z + r) * TX); j <= j1; j++)
    for (int i = ifloor((x - r) * TX), i1 = iceil((x + r) * TX); i <= i1; i++) {
      const double dx = (double)i / TX - x, dz = (double)j / TX - z, u = (dx * c - dz * s) / rx, w = (dx * s + dz * c) / rz,
                   d = u * u + w * w;
      if (d > 1.5) continue;
      const uint8_t k = (uint8_t)(v * clamp(1.5 - d));
      uint8_t& q = data[((size_t)(j & (TR - 1)) * TR + (i & (TR - 1))) * 2];
      if (q < k) q = k;
    }
  dirty = true;
}
void Tracks::bleed(double x, double z, double r, double v) {
  if (std::fabs(x * TX - cx) > TR / 2 - 12 || std::fabs(z * TX - cz) > TR / 2 - 12) return;
  for (int j = ifloor((z - r) * TX), j1 = iceil((z + r) * TX); j <= j1; j++)
    for (int i = ifloor((x - r) * TX), i1 = iceil((x + r) * TX); i <= i1; i++) {
      const double d = std::hypot((double)i / TX - x, (double)j / TX - z) / r + (R() - .5) * .35;
      if (d > 1) continue;
      uint8_t& q = data[((size_t)(j & (TR - 1)) * TR + (i & (TR - 1))) * 2 + 1];
      q = (uint8_t)std::min(255., q + v * (1 - d * d));
    }
  dirty = true;
}
void Tracks::tread(double x, double z, int n) {
  const int i = (int)std::floor(x + HALF + .5), j = (int)std::floor(z + HALF + .5);
  if (i < 0 || j < 0 || i >= GRID || j >= GRID) return;
  uint8_t& p = pack[(size_t)j * GRID + i];
  p = (uint8_t)std::min(255, p + n);
}
double Tracks::packed(double x, double z) const {
  const int i = (int)std::floor(x + HALF + .5), j = (int)std::floor(z + HALF + .5);
  return i < 0 || j < 0 || i >= GRID || j >= GRID ? 0 : pack[(size_t)j * GRID + i] / 255.;
}
void Tracks::update(double dt, double snow) {
  acc += dt * (.15 + snow * 2.6);
  if (acc >= 1) {
    const int k = (int)acc;
    acc -= k;
    for (size_t i = 0; i < data.size(); i += 2) data[i] = data[i] > k ? (uint8_t)(data[i] - k) : 0;
    if (R() < .22 + snow)
      for (size_t i = 1; i < data.size(); i += 2)
        if (data[i]) data[i]--;
    if (R() < .25)
      for (uint8_t& p : pack)
        if (p) p--;
    dirty = true;
  }
  up += dt;
  if (dirty && up > .06) {
    up = 0;
    dirty = false;
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindTexture(GL_TEXTURE_2D, tex);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TR, TR, GL_RG, GL_UNSIGNED_BYTE, data.data());
  }
}

// ---------------------------------------------------------------- depth of snow, as the shaders see it
constexpr int DN = 256;
Drifts::Drifts() : data((size_t)DN * DN) {
  tex = texture(DN, DN, GL_R16, GL_RED, GL_UNSIGNED_SHORT, data.data(), GL_LINEAR, GL_LINEAR, GL_REPEAT);
}
uint16_t Drifts::look(const WorldState& st, int i, int j) const {
  return (uint16_t)(clamp(st.snow.cell(st, SnowField::key((i + .5) / 2, (j + .5) / 2)) / 3) * 65535);
}
void Drifts::follow(WorldState& st, double x, double z, double dt) {
  const int nx = ifloor(x * 2), nz = ifloor(z * 2), h = DN / 2;
  auto put = [&](int i, int j) {
    uint16_t& q = data[(size_t)(j & (DN - 1)) * DN + (i & (DN - 1))];
    const uint16_t v = look(st, i, j);
    if (q != v) {
      q = v;
      dirty = true;
    }
  };
  if (std::abs(nx - cx) >= h || std::abs(nz - cz) >= h) {
    for (int j = nz - h; j < nz + h; j++)
      for (int i = nx - h; i < nx + h; i++) put(i, j);
  } else {
    const int sx = nx > cx ? 1 : -1, sz = nz > cz ? 1 : -1;
    for (int i = cx; i != nx; i += sx) {
      const int c = sx > 0 ? i + h : i - h - 1;
      for (int j = nz - h; j < nz + h; j++) put(c, j);
    }
    for (int j = cz; j != nz; j += sz) {
      const int c = sz > 0 ? j + h : j - h - 1;
      for (int i = nx - h; i < nx + h; i++) put(i, c);
    }
  }
  cx = nx;
  cz = nz;
  for (const auto& [k, q] : st.snow.changed) {
    const int i = k % SnowField::N - (int)(HALF * 2), j = k / SnowField::N - (int)(HALF * 2);
    if (std::abs(i - cx) < h - 1 && std::abs(j - cz) < h - 1) put(i, j);
  }
  st.snow.changed.clear();
  rush = std::max(0., rush - dt);
  acc += dt * DN / (rush > 0 ? .5 : 4);
  for (; acc >= 1; acc--) {
    row = (row + 1) % DN;
    for (int i = cx - h; i < cx + h; i++) put(i, cz - h + row);
  }
  up += dt;
  if (dirty && up > .03) {
    up = 0;
    dirty = false;
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindTexture(GL_TEXTURE_2D, tex);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, DN, DN, GL_RED, GL_UNSIGNED_SHORT, data.data());
  }
}

// ---------------------------------------------------------------- the ground
constexpr int CH = 32;
Terrain::Terrain(const World& w, const WorldState& st, double res_) : w(w), st(st), res(res_) {
  high = texture(GRID, GRID, GL_R16F, GL_RED, GL_FLOAT, w.h.data());
  const int N = w.gen == 3 ? 640 : 256;
  std::vector<uint8_t> d((size_t)N * N * 4);
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      const double x = (i + .5) / N * HALF * 2 - HALF, z = (j + .5) / N * HALF * 2 - HALF, a = w.ice(x, z, 0), b = w.ice(x, z, 10);
      uint8_t* q = &d[((size_t)j * N + i) * 4];
      q[0] = (uint8_t)(clamp((a + 1) / 3) * 255);
      q[1] = (uint8_t)(clamp((b - a) / 2) * 255);
      q[2] = (uint8_t)(clamp(-w.height(x, z) / 2.6) * 255);
      q[3] = w.gen == 3 && w.open(x, z) && w.sea(x, z) > 10 && w.pool(x, z) > 4 ? 255 : 0;
    }
  ice = texture(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, d.data());
  cover = texture(384, 384, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, w.cover.data());
  cover2 = texture(384, 384, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, w.cover2.data());
  cover3 = texture(384, 384, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, w.cover3.data());
  const int m = (int)(CH / res);
  n = m + 1;
  std::vector<uint16_t> ix;
  for (int j = 0; j < m; j++)
    for (int i = 0; i < m; i++) {
      const uint16_t a = (uint16_t)(j * n + i), b = (uint16_t)(a + 1), c = (uint16_t)(a + n), e = (uint16_t)(c + 1);
      const uint16_t odd[6] = {a, c, b, b, c, e}, even[6] = {a, c, e, a, e, b};
      for (int q = 0; q < 6; q++) ix.push_back((i + j) & 1 ? odd[q] : even[q]);
    }
  count = (int)ix.size();
  gl.BindVertexArray(0);
  gl.GenBuffers(1, &ibo);
  gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
  gl.BufferData(GL_ELEMENT_ARRAY_BUFFER, ix.size() * 2, ix.data(), GL_STATIC_DRAW);
}
void Terrain::drop(Chunk& c) {
  if (c.vao) {
    gl.DeleteVertexArrays(1, &c.vao);
    gl.DeleteBuffers(1, &c.vbo);
    c = {};
  }
}
Terrain::~Terrain() {
  for (auto& [k, c] : chunks) drop(c);
  gl.DeleteBuffers(1, &ibo);
  gl.DeleteTextures(1, &ice);
  gl.DeleteTextures(1, &cover);
  gl.DeleteTextures(1, &cover2);
  gl.DeleteTextures(1, &cover3);
  gl.DeleteTextures(1, &high);
}
Terrain::Chunk Terrain::build(int k) {
  const int cx = (k >> 8) - 64, cz = (k & 255) - 64;
  const double x0 = cx * CH, z0 = cz * CH, R = res;
  bool any = false, floors = false;
  for (const auto& [i, f] : st.floors)
    if (f->x > x0 - 2 && f->x < x0 + CH + 2 && f->z > z0 - 2 && f->z < z0 + CH + 2) {
      floors = true;
      break;
    }
  // gentle wind-blown drifts, visual only and small enough that feet stay on the snow. Heights with a margin, so slopes need no second look
  const int g = n + 4;
  std::vector<float> H((size_t)g * g);
  for (int j = 0; j < g; j++)
    for (int i = 0; i < g; i++) {
      const double x = x0 + (i - 2) * R, z = z0 + (j - 2) * R, h = w.height(x, z);
      H[(size_t)j * g + i] = (float)(h > .5 ? h + (noise(x * .55, z * .55, 5) + .5 * noise(x * 1.3, z * 1.3, 6) - 1.35) * .045 : h);
    }
  struct Vx {
    float p[3], n[3], k;
  };
  std::vector<Vx> v((size_t)n * n);
  const int s = 1;
  for (int j = 0; j < n; j++)
    for (int i = 0; i < n; i++) {
      const float* h = &H[(size_t)(j + 2) * g + i + 2];
      const double x = x0 + i * R, z = z0 + j * R;
      double y = h[0];
      float cl = 1;
      if (floors)
        for (int q = 0; q < 4; q++) {
          const auto f = st.floors.find(ck(cellOf(x + (q & 1 ? .3 : -.3)), cellOf(z + (q & 2 ? .3 : -.3))));
          if (f == st.floors.end()) continue;
          cl = 0;
          if (y > f->second->y - .06) y = f->second->y - .06;
        }
      if (y > -.4) any = true;
      const V3 m = norm({h[-s] - h[s], 2 * s * R, h[-s * g] - h[s * g]});
      v[(size_t)j * n + i] = {{(float)x, (float)y, (float)z}, {m.x, m.y, m.z}, cl};
    }
  Chunk c;
  if (!any) return c;
  c.lo = 1e9;
  c.hi = -1e9;
  for (const Vx& q : v) {
    c.lo = std::min(c.lo, (double)q.p[1]);
    c.hi = std::max(c.hi, (double)q.p[1] + 2.5);
  }
  gl.GenVertexArrays(1, &c.vao);
  gl.GenBuffers(1, &c.vbo);
  gl.BindVertexArray(c.vao);
  gl.BindBuffer(GL_ARRAY_BUFFER, c.vbo);
  gl.BufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vx), v.data(), GL_STATIC_DRAW);
  glAttr(0, 3, GL_FLOAT, false, 28, 0);
  glAttr(1, 3, GL_FLOAT, false, 28, 12);
  glAttr(2, 1, GL_FLOAT, false, 28, 24);
  gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
  gl.BindVertexArray(0);
  return c;
}
void Terrain::update(double x, double z, bool all) {
  const int cx = ifloor(x / CH), cz = ifloor(z / CH);
  std::vector<std::pair<int, int>> want;
  for (int a = -2; a <= 2; a++)
    for (int b = -2; b <= 2; b++)
      if (std::abs((cx + a) * CH) <= HALF + CH && std::abs((cz + b) * CH) <= HALF + CH)
        want.push_back({a * a + b * b, ((cx + a + 64) << 8) | (cz + b + 64)});
  for (auto i = chunks.begin(); i != chunks.end();) {
    bool keep = false;
    for (const auto& q : want)
      if (q.second == i->first) keep = true;
    if (keep) ++i;
    else {
      drop(i->second);
      i = chunks.erase(i);
    }
  }
  std::sort(want.begin(), want.end());
  for (const auto& q : want)
    if (!chunks.count(q.second)) {
      chunks[q.second] = build(q.second);
      if (!all) break;
    }
}
void Terrain::touch(double x, double z) {
  std::set<int> l;
  for (int q = 0; q < 4; q++) l.insert(((ifloor((x + (q & 1 ? 1 : -1)) / CH) + 64) << 8) | (ifloor((z + (q & 2 ? 1 : -1)) / CH) + 64));
  for (int k : l)
    if (auto i = chunks.find(k); i != chunks.end()) {
      drop(i->second);
      i->second = build(k);
    }
}
/** only the tiles the camera sees */
void Terrain::draw(const Program& p, const M4& vp) const {
  p.f4("uAt", {});
  for (const auto& [k, c] : chunks)
    if (c.vao) {
      const double x0 = ((k >> 8) - 64) * CH, z0 = ((k & 255) - 64) * CH;
      int out[5] = {};
      for (int q = 0; q < 8; q++) {
        const V4 v = vp.full({x0 + (q & 1) * CH, q & 4 ? c.hi : c.lo, z0 + (q >> 1 & 1) * CH});
        out[0] += v.x < -v.w;
        out[1] += v.x > v.w;
        out[2] += v.y < -v.w;
        out[3] += v.y > v.w;
        out[4] += v.w < 0;
      }
      bool gone = false;
      for (int q : out) gone |= q == 8;
      if (gone) continue;
      gl.BindVertexArray(c.vao);
      gl.DrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, nullptr);
    }
}

// ---------------------------------------------------------------- putting a picture together
bool Renderer::init(const Quality& qu, Str& why) {
  q = qu;
  auto H = [&](const char* x) { return head(&q, x); };
  const Str C = G_COMMON, DP = G_DEEP, HARD = "#undef SOFT\n#define SOFT 0\n", CUTS = Str("in vec3 vW; in vec4 vI;\n") + G_CUT;
  const char *S0 = "#define LEAFY 0\n#define FUR 0\n#define SKINNED 0\n#define SPACE uVP",
             *S1 = "#define LEAFY 1\n#define FUR 0\n#define SKINNED 0\n#define SPACE uVP",
             *S2 = "#define LEAFY 0\n#define FUR 0\n#define SKINNED 1\n#define SPACE uVP",
             *S3 = "#define LEAFY 0\n#define FUR 1\n#define SKINNED 1\n#define SPACE uVP",
             *D0 = "#define LEAFY 0\n#define FUR 0\n#define SPACE uShadow", *D1 = "#define LEAFY 1\n#define FUR 0\n#define SPACE uShadow";
  const bool ok = still.make("still", H(S0) + DP + G_STILL_VS, H(S0) + C + CUTS + G_LIT_FS) &&
                  leaf.make("leaf", H(S1) + DP + G_STILL_VS, H(S1) + HARD + C + CUTS + G_LEAF_FS) &&
                  skin.make("skin", H(S2) + G_SKIN_VS, H(S2) + C + CUTS + G_LIT_FS) &&
                  fur.make("fur", H(S3) + G_SKIN_VS, H(S3) + HARD + C + CUTS + G_FUR_FS) &&
                  depth.make("depth", H(D0) + DP + G_STILL_VS, H(D0) + G_DEPTH_FS) &&
                  depthLeaf.make("depthLeaf", H(D1) + DP + G_STILL_VS, H(D1) + G_DEPTH_FS) &&
                  depthSkin.make("depthSkin", H(D0) + G_SKIN_VS, H(D0) + G_DEPTH_FS) &&
                  land.make("ground", H("") + DP + G_LAND_VS, H("") + C + DP + G_TRACK + G_GROUND_FS) &&
                  water.make("water", H("") + G_GROUND_VS, H("") + C + G_TRACK + G_WATER_FS) &&
                  envP.make("env", H("") + G_FULL_VS, H("") + HARD + "#undef IBL\n#define IBL 0\n" + C + G_ENV_FS) &&
                  flatP.make("flat", H("") + G_FLAT_VS, H("") + G_FLAT_FS) &&
                  ghostP.make("ghost", H(S0) + DP + G_STILL_VS, H(S0) + C + G_GHOST_FS) &&
                  aoP.make("ao", H("") + G_FULL_VS, H("") + G_AO_FS) && aoBlur.make("aoBlur", H("") + G_FULL_VS, H("") + G_AOBLUR_FS) &&
                  bright.make("bright", H("") + G_FULL_VS, H("") + G_BRIGHT_FS) &&
                  blur.make("blur", H("") + G_FULL_VS, H("") + G_BLUR_FS) && final.make("final", H("") + G_FULL_VS, H("") + G_FINAL_FS);
  if (!ok) {
    why = "The graphics driver could not prepare the picture. Updating it usually helps";
    return false;
  }
  gl.GenBuffers(1, &ubo);
  gl.BindBuffer(GL_UNIFORM_BUFFER, ubo);
  gl.BufferData(GL_UNIFORM_BUFFER, sizeof(FrameData), nullptr, GL_DYNAMIC_DRAW);
  gl.BindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
  gl.GenVertexArrays(1, &empty);
  for (int i = 0; i < (int)D.paints.size() && i < 24; i++)
    f.paint[i] = V4(hexc(D.paints[i].hex.empty() ? Str("ffffff") : D.paints[i].hex), 1);
  sm.make(q.shadow, q.shadow, 0, true);
  gl.BindTexture(GL_TEXTURE_2D, sm.depth);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gl.GenSamplers(1, &rawShadow);
  gl.SamplerParameteri(rawShadow, GL_TEXTURE_COMPARE_MODE, GL_NONE);
  gl.SamplerParameteri(rawShadow, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  gl.SamplerParameteri(rawShadow, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  gl.SamplerParameteri(rawShadow, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gl.SamplerParameteri(rawShadow, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  if (q.ibl) {
    gl.Enable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    cube(env);
    gl.GenFramebuffers(1, &envFbo);
    envAt = -1;
  }
  gl.GenVertexArrays(1, &wvao);
  gl.GenBuffers(1, &wvbo);
  gl.BindVertexArray(wvao);
  gl.BindBuffer(GL_ARRAY_BUFFER, wvbo);
  glAttr(0, 3, GL_FLOAT, false, 12, 0);
  gl.GenVertexArrays(1, &fvao);
  gl.GenBuffers(1, &fvbo);
  gl.BindVertexArray(fvao);
  gl.BindBuffer(GL_ARRAY_BUFFER, fvbo);
  glAttr(0, 3, GL_FLOAT, false, 28, 0);
  glAttr(1, 4, GL_FLOAT, false, 28, 12);
  gl.BindVertexArray(0);
  ready = true;
  return true;
}
void Renderer::cube(GLuint& t) {
  gl.GenTextures(1, &t);
  gl.BindTexture(GL_TEXTURE_CUBE_MAP, t);
  for (int l = 0; l < 6; l++)
    for (int k = 0; k < 6; k++)
      gl.TexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + k, l, GL_RGBA16F, 128 >> l, 128 >> l, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
  gl.TexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  gl.TexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gl.TexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 5);
  for (GLenum w : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) gl.TexParameteri(GL_TEXTURE_CUBE_MAP, w, GL_CLAMP_TO_EDGE);
}
Renderer::~Renderer() {
  for (Target* t : {&stMs, &stHdr, &stOut}) t->drop();
  if (envS) gl.DeleteTextures(1, &envS);
  if (standP.id) gl.DeleteProgram(standP.id);
  for (Target* t : {&sm, &ms, &hdr, &aoA, &aoB, &mir}) t->drop();
  if (env) gl.DeleteTextures(1, &env);
  if (envFbo) gl.DeleteFramebuffers(1, &envFbo);
  if (rawShadow) gl.DeleteSamplers(1, &rawShadow);
  for (int i = 0; i < 5; i++) {
    bl[i].drop();
    bt[i].drop();
  }
  for (Program* p : {&still, &leaf, &skin, &fur, &depth, &depthLeaf, &depthSkin, &land, &water, &flatP, &ghostP, &aoP, &aoBlur, &bright,
                     &blur, &final, &envP})
    if (p->id) gl.DeleteProgram(p->id);
  for (GLuint* b : {&ubo, &fvbo, &wvbo, &gvbo})
    if (*b) gl.DeleteBuffers(1, b);
  for (GLuint* v : {&empty, &fvao, &wvao, &gvao})
    if (*v) gl.DeleteVertexArrays(1, v);
}
void Renderer::resize(int w, int h, double scale) {
  const int a = std::max(320, (int)(w * scale)), b = std::max(180, (int)(h * scale));
  hdr.make(a, b, GL_RGBA16F, true);
  if (q.mirror) {
    mir.make(a / 2, b / 2, GL_RGBA16F, true);
    gl.BindTexture(GL_TEXTURE_2D, mir.tex);
    gl.GenerateMipmap(GL_TEXTURE_2D);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  }
  if (q.msaa) ms.make(a, b, GL_RGBA16F, false, q.msaa);
  if (q.ao) {
    aoA.make(a / 2, b / 2, GL_R8);
    aoB.make(a / 2, b / 2, GL_R8);
  }
  if (q.bloom)
    for (int i = 0; i < 5; i++) {
      bl[i].make(a >> (i + 1), b >> (i + 1), GL_RGBA16F);
      bt[i].make(a >> (i + 1), b >> (i + 1), GL_RGBA16F);
    }
}
void Renderer::people(const Program& p, const std::vector<Actor*>& l, bool fu, bool shadow) {
  p.use();
  for (const Actor* a : l) {
    if (!a->visible) continue;
    gl.BindVertexArray(a->rig.vao);
    gl.UniformMatrix4fv(p.uM, 1, GL_FALSE, a->world().m);
    if (!shadow) {
      p.f("uSee", a->see ? 1 : 0);
      p.f("uSnowy", a->snowy);
    }
    gl.UniformMatrix4fv(p.uB, (GLsizei)a->bones.size(), GL_FALSE, a->bones[0].m);
    static const std::unordered_map<Str, int> LEN{
        {"human", 20},     {"wolf", 42},      {"fox", 34},       {"hare", 22}, {"reindeer", 30}, {"moose", 44}, {"bear", 62},
        {"polarbear", 58}, {"arcticfox", 34}, {"roedeer", 24},   {"stoat", 9}, {"otter", 18},    {"lynx", 36},  {"wolverine", 46},
        {"muskox", 80},    {"wisent", 60},    {"forestcat", 30}, {"dog", 36},  {"reddeer", 26},  {"sheep", 64}, {"boar", 46},
        {"beaver", 36},    {"badger", 34},    {"squirrel", 20},  {"nokk", 14}, {"skogselg", 40}};
    double len = 0;
    if (fu) {
      auto i = LEN.find(a->kind);
      if (i == LEN.end()) continue;
      len = i->second;
      p.f("uFurLen", len);
    }
    for (size_t i = 0; i < a->parts.size(); i++) {
      const Wear& w = a->parts[i];
      const RigPart& r = a->rig.parts[i];
      if (!w.on || (fu && !w.furry)) continue;
      if (!shadow) {
        p.f4("uTintC", V4(w.tint * a->tint * (float)a->lift, 1));
        p.f4("uDy1", w.d1);
        p.f4("uDy2", w.d2);
        if (!fu) p.f("uPat", w.pat);
      }
      calls++;
      if (fu)
        gl.DrawElementsInstancedBaseVertex(GL_TRIANGLES, r.furCount, GL_UNSIGNED_SHORT, (const void*)((size_t)r.furStart * 2), a->layers,
                                           r.base);
      else gl.DrawElementsBaseVertex(GL_TRIANGLES, r.count, GL_UNSIGNED_SHORT, (const void*)((size_t)r.start * 2), r.base);
    }
  }
}
void Renderer::flush(Flat& l) {
  if (l.v.empty()) return;
  flatP.use();
  gl.BindVertexArray(fvao);
  gl.BindBuffer(GL_ARRAY_BUFFER, fvbo);
  gl.BufferData(GL_ARRAY_BUFFER, l.v.size() * sizeof(Flat::V), l.v.data(), GL_STREAM_DRAW);
  gl.DrawArrays(GL_TRIANGLES, 0, (GLsizei)l.v.size());
}
/** a few faces of the surroundings each frame; six levels, the last one is the light a matt thing gets */
void Renderer::surroundings(int steps) {
  if (!q.ibl) return;
  const bool all = envAt < 0;
  if (all) {
    envAt = 0;
    steps = 36;
  }
  gl.BindFramebuffer(GL_FRAMEBUFFER, envFbo);
  gl.Disable(GL_DEPTH_TEST);
  gl.Disable(GL_CULL_FACE);
  gl.Disable(GL_BLEND);
  gl.BindVertexArray(empty);
  envP.use();
  bindTex(11, 0, GL_TEXTURE_CUBE_MAP);
  for (; steps > 0; steps--) {
    const int k = envAt % 6, l = envAt / 6;
    envAt = (envAt + 1) % 36;
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + k, env, l);
    gl.Viewport(0, 0, 128 >> l, 128 >> l);
    envP.f4("uFace", V4(k, std::min(1., l / 4.), l == 5 ? 1 : 0, 0));
    full();
  }
  gl.Enable(GL_DEPTH_TEST);
  gl.Enable(GL_CULL_FACE);
}
/** everything solid. In the mirror nothing is furry and nothing lies under the water */
void Renderer::scenery(Pools& pools, const std::vector<Actor*>& actors, const Terrain& ground, bool mirrored, const M4& view) {
  // leaves first and without touching alpha: there alpha says where contact shadows may fall
  const bool cover = q.msaa && !mirrored;
  gl.Disable(GL_CULL_FACE);
  if (!mirrored) gl.ColorMask(1, 1, 1, 0);
  if (cover) gl.Enable(GL_SAMPLE_ALPHA_TO_COVERAGE);
  leaf.use();
  pools.draw(Pools::Leaves);
  lap(mirrored ? "mirror leaves" : "leaves");
  if (cover) gl.Disable(GL_SAMPLE_ALPHA_TO_COVERAGE);
  gl.ColorMask(1, 1, 1, 1);
  gl.Enable(GL_CULL_FACE);
  still.use();
  pools.draw(Pools::Solid);
  lap(mirrored ? "mirror solid" : "solid");
  people(skin, actors, false, false);
  lap(mirrored ? "mirror people" : "people");
  land.use();
  ground.draw(land, view);
  lap(mirrored ? "mirror land" : "land");
}
GLuint Renderer::stand(Pools& pools, const std::vector<Actor*>& a, FrameData d, int px) {
  if (!standP.id && !standP.make("stand", head(&q) + G_FULL_VS, head(&q) + G_STAND_FS)) return 0;
  if (stOut.w != px) {
    if (q.msaa) stMs.make(px, px, GL_RGBA16F, false, 4);
    stHdr.make(px, px, GL_RGBA16F, true);
    stOut.make(px, px, GL_RGBA8);
  }
  for (int i = 0; i < 24; i++) d.paint[i] = f.paint[i];
  auto frame = [&](const FrameData& w) {
    gl.BindBuffer(GL_UNIFORM_BUFFER, ubo);
    gl.BufferSubData(GL_UNIFORM_BUFFER, 0, sizeof w, &w);
    gl.BindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
  };
  frame(d);
  gl.Disable(GL_BLEND);
  gl.Disable(GL_SCISSOR_TEST);
  gl.ColorMask(1, 1, 1, 1);
  bindTex(0, A.tiles, GL_TEXTURE_2D_ARRAY);
  bindTex(1, A.foliage);
  bindTex(10, A.relief, GL_TEXTURE_2D_ARRAY);
  bindTex(16, A.albedo, GL_TEXTURE_2D_ARRAY);
  if (q.ibl && !envS) {
    cube(envS);
    std::swap(env, envS);
    const int at = envAt;
    envAt = -1;
    surroundings(36);
    envAt = at;
    std::swap(env, envS);
  }
  bindTex(11, envS, GL_TEXTURE_CUBE_MAP);
  bindTex(13, deepTex);
  bindTex(2, sm.depth);
  gl.BindSampler(12, 0);
  if (q.soft) {
    bindTex(12, sm.depth);
    gl.BindSampler(12, rawShadow);
  }
  const Target& T = q.msaa ? stMs : stHdr;
  T.bind();
  gl.ClearColor(0, 0, 0, 0);
  gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  gl.Enable(GL_DEPTH_TEST);
  gl.DepthFunc(GL_LEQUAL);
  gl.DepthMask(GL_TRUE);
  gl.Disable(GL_CULL_FACE);
  pools.eye.all = true;
  leaf.use();
  pools.draw(Pools::Leaves);
  gl.Enable(GL_CULL_FACE);
  gl.CullFace(GL_BACK);
  still.use();
  pools.draw(Pools::Solid);
  people(skin, a, false, false);
  if (q.rich) {
    fur.use();
    fur.f("uFurA", 1);
    people(fur, a, true, false);
    fur.f("uFurA", 0);
  }
  gl.BindSampler(12, 0);
  if (q.msaa) {
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, stMs.fbo);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, stHdr.fbo);
    gl.BlitFramebuffer(0, 0, px, px, 0, 0, px, px, GL_COLOR_BUFFER_BIT, GL_NEAREST);
  }
  gl.Disable(GL_DEPTH_TEST);
  gl.Disable(GL_CULL_FACE);
  gl.BindVertexArray(empty);
  stOut.bind();
  standP.use();
  standP.i("uSrc", 6);
  bindTex(6, stHdr.tex);
  full();
  gl.ActiveTexture(GL_TEXTURE0);
  return stOut.tex;
}
void Renderer::lap(const char* n) {
  if (!timing) return;
  gl.Finish();
  const double t = SDL_GetTicksNS() / 1e6;
  if (n) laps[n] += t - lapT;
  lapT = t;
}
void Renderer::draw(Pools& pools, const std::vector<Actor*>& actors, Fx3& fx, const Terrain& ground, const Tracks& tracks, bool shadows,
                    int winW, int winH, GLuint out) {
  auto frame = [&](const FrameData& d) {
    gl.BindBuffer(GL_UNIFORM_BUFFER, ubo);
    gl.BufferSubData(GL_UNIFORM_BUFFER, 0, sizeof d, &d);
    gl.BindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
  };
  frame(f);
  gl.Enable(GL_DEPTH_TEST);
  gl.DepthFunc(GL_LEQUAL);
  gl.DepthMask(GL_TRUE);
  gl.Enable(GL_CULL_FACE);
  gl.CullFace(GL_BACK);
  gl.Disable(GL_BLEND);
  gl.Disable(GL_SCISSOR_TEST);
  gl.ColorMask(1, 1, 1, 1);
  bindTex(0, A.tiles, GL_TEXTURE_2D_ARRAY);
  bindTex(1, A.foliage);
  bindTex(3, tracks.tex);
  bindTex(4, ground.ice);
  bindTex(5, ground.cover);
  bindTex(8, ground.cover2);
  bindTex(9, ground.cover3);
  bindTex(10, A.relief, GL_TEXTURE_2D_ARRAY);
  bindTex(16, A.albedo, GL_TEXTURE_2D_ARRAY);
  bindTex(12, 0);
  bindTex(13, deepTex);
  bindTex(14, 0);
  bindTex(15, ground.high);
  calls = 0;
  gl.BindSampler(12, 0);
  lap(nullptr);
  surroundings(1);
  lap("surroundings");
  bindTex(11, env, GL_TEXTURE_CUBE_MAP);
  if (shadows) {
    bindTex(2, 0);
    sm.bind();
    gl.Clear(GL_DEPTH_BUFFER_BIT);
    pools.eye = {f.shadow, V3(0), 0, false};
    depth.use();
    pools.draw(Pools::Shadow);
    people(depthSkin, actors, false, true);
    gl.Disable(GL_CULL_FACE);
    depthLeaf.use();
    pools.draw(Pools::LeafShadow);
    gl.Enable(GL_CULL_FACE);
    lap("shadows");
  }
  bindTex(2, sm.depth);
  if (q.soft) {
    bindTex(12, sm.depth);
    gl.BindSampler(12, rawShadow);
  }
  const bool mirror = q.mirror && water_;
  if (mirror) { // the world upside down, seen from under the ice
    FrameData g = f;
    M4 m;
    m.m[5] = -1;
    g.vp = f.vp * m;
    g.eye.y = -g.eye.y;
    g.fwd.y = -g.fwd.y;
    g.focus.w = 0;
    g.more.z = 1;
    frame(g);
    mir.bind();
    gl.ClearColor(0, 0, 0, 0);
    gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl.Enable(GL_CLIP_DISTANCE0);
    gl.CullFace(GL_FRONT);
    pools.eye = {g.vp, g.eye.xyz(), 0, false};
    scenery(pools, actors, ground, true, g.vp);
    gl.CullFace(GL_BACK);
    gl.Disable(GL_CLIP_DISTANCE0);
    bindTex(14, mir.tex);
    gl.GenerateMipmap(GL_TEXTURE_2D);
    frame(f);
    lap("mirror");
  }
  const Target& T = q.msaa ? ms : hdr;
  T.bind();
  gl.ClearColor(f.fog.x, f.fog.y, f.fog.z, 0);
  gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  pools.eye = {f.vp, f.eye.xyz(), winH / (2 * tanY), false};
  scenery(pools, actors, ground, false, f.vp);
  if (!wet.empty()) {
    water.use();
    water.f4("uAt", {0, 0, 0, 0});
    water.f4("uMir", V4(1. / T.w, 1. / T.h, mirror ? 1 : 0, 0));
    gl.BindVertexArray(wvao);
    if (wetV) {
      wetV = 0;
      gl.BindBuffer(GL_ARRAY_BUFFER, wvbo);
      gl.BufferData(GL_ARRAY_BUFFER, wet.size() * sizeof(V3), wet.data(), GL_DYNAMIC_DRAW);
    }
    gl.DrawArrays(GL_TRIANGLES, 0, (GLsizei)wet.size());
  }
  lap("water");
  if (q.rich) people(fur, actors, true, false);
  lap("fur");
  gl.Disable(GL_CULL_FACE);
  flush(under);
  gl.Enable(GL_CULL_FACE);
  if (ghost.on) {
    if (!gvao) {
      gl.GenVertexArrays(1, &gvao);
      gl.GenBuffers(1, &gvbo);
      gl.BindVertexArray(gvao);
      stillAttribs();
      gl.BindBuffer(GL_ARRAY_BUFFER, gvbo);
      for (int k = 0; k < 4; k++) glAttr(7 + k, 4, GL_FLOAT, false, 80, k * 16, 1);
      glAttr(11, 4, GL_FLOAT, false, 80, 64, 1);
    }
    gl.Enable(GL_BLEND);
    gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    gl.DepthMask(GL_FALSE);
    ghostP.use();
    ghostP.f("uOk", ghost.ok);
    gl.BindVertexArray(gvao);
    for (size_t gi = 0; gi < ghost.parts.size(); gi++) {
      const auto& [m, at] = ghost.parts[gi];
      const Model& M = A.models[m];
      const bool fine = ghost.bad.empty() ? ghost.ok : !ghost.bad[gi];
      if (!ghost.bad.empty()) ghostP.f("uOk", fine);
      float v[20] = {};
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++) v[r * 4 + c] = at.m[c * 4 + r];
      gl.BindBuffer(GL_ARRAY_BUFFER, gvbo);
      gl.BufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_STREAM_DRAW);
      ghostP.f4("uTintC", V4(fine ? hexc(0xbfffd0) : hexc(0xff7a6a), M.leafy ? -1 : 1));
      gl.DrawElementsInstancedBaseVertex(GL_TRIANGLES, M.count, GL_UNSIGNED_SHORT, (const void*)((size_t)M.start * 2), 1, M.base);
    }
    gl.DepthMask(GL_TRUE);
    gl.Disable(GL_BLEND);
  }
  if (!flat.v.empty()) {
    gl.Enable(GL_BLEND);
    gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    gl.DepthMask(GL_FALSE);
    gl.Disable(GL_CULL_FACE);
    flush(flat);
    gl.DepthMask(GL_TRUE);
    gl.Enable(GL_CULL_FACE);
    gl.Disable(GL_BLEND);
  }
  bindTex(0, A.tiles, GL_TEXTURE_2D_ARRAY);
  fx.draw();
  lap("particles");
  gl.BindSampler(12, 0);
  if (q.msaa) {
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, ms.fbo);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fbo);
    gl.BlitFramebuffer(0, 0, ms.w, ms.h, 0, 0, hdr.w, hdr.h, GL_COLOR_BUFFER_BIT | (q.ao ? GL_DEPTH_BUFFER_BIT : 0), GL_NEAREST);
  }
  gl.Disable(GL_DEPTH_TEST);
  gl.Disable(GL_CULL_FACE);
  gl.BindVertexArray(empty);
  auto pass = [&](const Program& p, const Target& t, GLuint src, double px, double py) {
    t.bind();
    p.use();
    p.i("uSrc", 6);
    bindTex(6, src);
    p.f2("uPx", px, py);
    full();
  };
  lap("resolve");
  if (q.ao) {
    const V4 pr(tanX, tanY, nearZ, farZ);
    aoP.use();
    aoP.i("uDepth", 7);
    aoP.f4("uPr", pr);
    aoP.f2("uPx", 1. / hdr.w, 1. / hdr.h);
    bindTex(7, hdr.depth);
    aoA.bind();
    full();
    aoBlur.use();
    aoBlur.i("uDepth", 7);
    aoBlur.f4("uPr", pr);
    pass(aoBlur, aoB, aoA.tex, 1. / aoA.w, 1. / aoA.h);
  }
  lap("contact shadows");
  if (q.bloom) {
    GLuint src = hdr.tex;
    for (int i = 0; i < 5; i++) {
      if (!i) pass(bright, bl[0], src, 1. / hdr.w, 1. / hdr.h);
      else pass(blur, bl[i], src, 0, 1. / bl[i - 1].h);
      pass(blur, bt[i], bl[i].tex, 1. / bl[i].w, 0);
      pass(blur, bl[i], bt[i].tex, 0, 1. / bl[i].h);
      src = bl[i].tex;
    }
  }
  lap("bloom");
  gl.BindFramebuffer(GL_FRAMEBUFFER, out);
  gl.Viewport(0, 0, winW, winH);
  final.use();
  final.i("uSrc", 6);
  bindTex(6, hdr.tex);
  final.i("uAo", 7);
  bindTex(7, q.ao ? aoB.tex : 0);
  static const char* const B[5] = {"uB0", "uB1", "uB2", "uB3", "uB4"};
  for (int i = 0; i < 5; i++) {
    final.i(B[i], 8 + i);
    bindTex(8 + i, q.bloom ? bl[i].tex : 0);
  }
  final.f4("uV", {post.expose, post.grey, post.vig, post.red});
  final.f4("uTint", V4(post.tint, 1));
  final.f("uT", std::fmod(f.eye.w, 10));
  final.f("uBloom", q.bloom ? post.bloom : 0);
  final.f("uAoK", q.ao ? .85 : 0);
  final.f("uAces", q.aces ? 1 : 0);
  full();
  lap("final");
  gl.ActiveTexture(GL_TEXTURE0);
}
