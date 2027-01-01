#include "draw2d.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>
#include <stb_image.h>
#include <cstring>
constexpr int AT = 2048;
static const char* VS = R"(#version 330 core
layout(location=0) in vec4 r; layout(location=1) in vec4 uv; layout(location=2) in vec4 cl; layout(location=3) in vec4 pr; layout(location=4) in vec4 a; layout(location=5) in vec4 b; layout(location=6) in vec4 c; layout(location=7) in float turn;
uniform vec2 uS; out vec2 p,t,at; flat out vec4 fa,fb,fc,fp,fcl; flat out vec2 sz; void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1); vec2 g=r.zw+2.; vec2 l=q*g-1.; p=l; sz=r.zw; t=mix(uv.xy,uv.zw,l/r.zw); vec2 o=l-r.zw*.5; float s=sin(turn),k=cos(turn); o=vec2(o.x*k-o.y*s,o.x*s+o.y*k); at=r.xy+r.zw*.5+o; fa=a; fb=b; fc=c; fp=pr; fcl=cl; gl_Position=vec4(at/uS*2.-1.,0.,1.); gl_Position.y=-gl_Position.y; })";
static const char* FS = R"(#version 330 core
in vec2 p,t,at; flat in vec4 fa,fb,fc,fp,fcl; flat in vec2 sz; out vec4 o; uniform sampler2D uFont,uIcons,uSigns,uImg;
float rb(vec2 q,vec2 h,float r){ vec2 d=abs(q)-h+r; return length(max(d,0.))+min(max(d.x,d.y),0.)-r; }
float pat(vec2 u,float k){ vec2 p=u*7.; vec2 f=fract(p)-.5; if(k<.5) return 0.; if(k<1.5) return step(.5,fract(p.y*.9)); if(k<2.5){ float a=step(.55,fract(p.x*.8)),b=step(.55,fract(p.y*.8)); return max(a*b,(a+b)*.42)+step(.94,fract(p.x*.8+.3))*.5+step(.94,fract(p.y*.8+.3))*.5; } if(k<3.5) return step(abs(fract(p.y*.8+abs(fract(p.x)-.5)*.8)-.5),.2); if(k<4.5) return step(abs(f.x)+abs(f.y),.36)*step(.13,abs(f.x)+abs(f.y)); if(k<5.5){ vec2 q=p*1.7; q.x+=step(1.,mod(q.y,2.))*.5; vec2 g=fract(q)-.5; return step(max(abs(g.x)*1.5,abs(g.y)),.2); } if(k<6.5){ vec2 a=abs(f); float d=max(a.x,a.y),e=min(a.x,a.y); return step(d,.43)*step(e*1.9,d)*step(.06,abs(d-e*1.4)); } float r=mod(floor(p.y*1.5),3.); vec2 g=vec2(fract(p.x*1.5)-.5,fract(p.y*1.5)-.5); return r<.5?step(abs(g.y+abs(g.x)*1.2-.3),.17):r<1.5?step(max(abs(g.x),abs(g.y)),.2):step(abs(g.x)+abs(g.y),.4); }
void main(){ if(at.x<fcl.x||at.y<fcl.y||at.x>=fcl.z||at.y>=fcl.w) discard; int k=int(fp.w+.5); vec4 c=fa; vec2 h=sz*.5;
 if(k==1){ if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,sz))) discard; c.a*=texture(uFont,t).r; }
 else if(k==2){ if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,sz))) discard; vec4 q=texture(uIcons,t); q.rgb=mix(q.rgb,vec3(dot(q.rgb,vec3(.3,.59,.11)))*.8,fp.x); c=vec4(q.rgb,q.a*fa.a); }
 else if(k==3) { if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,sz))) discard; c.a*=texture(uSigns,t).a; }
 else if(k==4){ if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,sz))) discard; vec4 q=texture(uImg,t); c=fp.x>.5?vec4(mix(q.rgb,fb.rgb,fp.y),q.a*fa.a):vec4(q.rgb,1.); }
 else if(k==5){ vec2 q=p-h; float d=length(q),R=h.x; float an=atan(q.x,-q.y); an=an<0.?an+6.28318:an; c=an<=fp.y*6.28318?fa:fb; c.a*=clamp(R-d+.5,0.,1.)*clamp(d-(R-fp.x)+.5,0.,1.); }
 else if(k==6){ float d=rb(p-h,h-fp.y,fp.x); c.a*=pow(1.-smoothstep(-fp.y,fp.y,d),1.6); }
 else if(k==7){ vec2 q=floor(vec2(mod(p.x*14./sz.y,28.),p.y*14./sz.y)); if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,sz))) discard; bool w=q.y<1.||q.y>=13.; vec2 a=abs(q-vec2(6.5,6.5)); if(q.x<14.){ float s=a.x+a.y; w=w||(s>2.6&&s<4.6&&max(a.x,a.y)<4.); } else { a=abs(q-vec2(20.5,6.5)); w=w||(abs(a.x-a.y)<1.1&&a.x<4.); } c=w?fb:fa; }
 else if(k==8){ vec2 q=p-h; float d=rb(q,h,3.); vec2 u=p/sz.y*.42; c=mix(fa,fb,clamp(pat(u,fp.x),0.,1.)*.95); c.a*=clamp(.5-d,0.,1.); }
 else if(k==9){ vec2 q=(p/sz-.5)*2.; float d=length(q)*.72; float a=d<.48?0.:d<.78?mix(0.,.4,(d-.48)/.3):mix(.4,.85,min(1.,(d-.78)/.22)); c.a*=a; }
 else if(k==11){ float d=rb(p-h,h,fp.x); c=mod(p.x+p.y*0.,10.)<5.?fa:fb; c.a*=clamp(.5-d,0.,1.); }
 else { float d=rb(p-h,h,min(fp.x,min(h.x,h.y))); c=mix(fa,fb,clamp(k==10?p.x/sz.x:p.y/sz.y,0.,1.)); if(fp.y>0.){ float e=clamp(d+fp.y+.5,0.,1.)*fc.a; c.rgb=mix(c.rgb,fc.rgb,e); c.a=mix(c.a,1.,e); } c.a*=clamp(.5-d,0.,1.); }
 if(c.a<.002) discard; o=c; })";
uint32_t nextChar(const Str& s, size_t& i) {
  const uint8_t c = (uint8_t)s[i++];
  int n = c < 0x80 ? 0 : c >> 5 == 6 ? 1 : c >> 4 == 14 ? 2 : c >> 3 == 30 ? 3 : 0;
  uint32_t v = n == 0 ? c : n == 1 ? c & 31 : n == 2 ? c & 15 : c & 7;
  while (n-- && i < s.size()) v = v << 6 | ((uint8_t)s[i++] & 63);
  return v;
}
bool Canvas::init(Str& why) {
  if (!p.make("interface", VS, FS)) {
    why = "The interface could not be prepared";
    return false;
  }
  static const char* const N[4] = {"font.body", "font.bold", "font.heavy", "font.title"};
  for (int i = 0; i < 4; i++) {
    Face& f = faces[i];
    f.data = A.blob(N[i]);
    f.info.resize(sizeof(stbtt_fontinfo));
    auto* k = (stbtt_fontinfo*)f.info.data();
    if (f.data.empty() || !stbtt_InitFont(k, f.data.data(), 0)) {
      why = "The letters could not be read";
      return false;
    }
    int a, d, g;
    stbtt_GetFontVMetrics(k, &a, &d, &g);
    const float s = stbtt_ScaleForMappingEmToPixels(k, 1);
    f.asc = a * s;
    f.desc = d * s;
  }
  atlas = texture(AT, AT, GL_R8, GL_RED, GL_UNSIGNED_BYTE, std::vector<uint8_t>((size_t)AT * AT).data());
  const auto b = A.blob("signs");
  int w, h, c;
  uint8_t* px = stbi_load_from_memory(b.data(), (int)b.size(), &w, &h, &c, 4);
  if (!px) {
    why = "The signs could not be read";
    return false;
  }
  signs = texture(w, h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px, GL_LINEAR_MIPMAP_LINEAR);
  stbi_image_free(px);
  signN = w / h;
  for (const Str& s : A.signNames()) {
    const int k = (int)signAt.size();
    signAt[s] = k;
  }
  gl.GenVertexArrays(1, &vao);
  gl.GenBuffers(1, &vbo);
  gl.BindVertexArray(vao);
  gl.BindBuffer(GL_ARRAY_BUFFER, vbo);
  constexpr int S = sizeof(Q);
  static_assert(S == 80);
  for (int i = 0; i < 4; i++) glAttr(i, 4, GL_FLOAT, false, S, i * 16, 1);
  for (int i = 0; i < 3; i++) glAttr(4 + i, 4, GL_UNSIGNED_BYTE, true, S, 64 + i * 4, 1);
  glAttr(7, 1, GL_FLOAT, false, S, 76, 1);
  gl.BindVertexArray(0);
  p.use();
  p.i("uFont", 0);
  p.i("uIcons", 1);
  p.i("uSigns", 2);
  p.i("uImg", 3);
  return true;
}
void Canvas::begin(double pw, double ph, double s) {
  scale = s;
  W = pw / s;
  H = ph / s;
  q.clear();
  clips.clear();
  clipsW.clear();
  warps.clear();
  wp = {};
  alpha = 1;
  dry = false;
}
void Canvas::put(Rect r, int kind, Col a, Col b, Col c, double p0, double p1, double turn, std::array<double, 4> uv) {
  if (dry) return;
  const bool raw = kind == 1;
  if (wp.k != 1 || wp.x || wp.y) {
    const double u = raw ? scale : 1;
    r = {r.x * wp.k + wp.x * u, r.y * wp.k + wp.y * u, r.w * wp.k, r.h * wp.k};
    if (kind == 0 || kind == 5 || kind == 6 || kind == 10 || kind == 11) p0 *= wp.k;
    if (kind == 6) p1 *= wp.k;
  }
  const Rect k = clipsW.empty() ? Rect{0, 0, W, H} : clipsW.back();
  const Rect t = raw ? Rect{r.x / scale, r.y / scale, r.w / scale, r.h / scale} : r;
  if (!turn && (t.x > k.x + k.w || t.y > k.y + k.h || t.x + t.w < k.x || t.y + t.h < k.y)) return;
  const float s = (float)scale;
  const auto snap = [&](double v) { return (float)std::floor(v * scale + .5); };
  Q o;
  if (raw) {
    o.r[0] = (float)r.x;
    o.r[1] = (float)r.y;
    o.r[2] = (float)r.w;
    o.r[3] = (float)r.h;
  } else {
    o.r[0] = snap(r.x);
    o.r[1] = snap(r.y);
    o.r[2] = std::max(1.f, snap(r.x + r.w) - o.r[0]);
    o.r[3] = std::max(1.f, snap(r.y + r.h) - o.r[1]);
  }
  for (int i = 0; i < 4; i++) o.uv[i] = (float)uv[i];
  o.clip[0] = (float)k.x * s;
  o.clip[1] = (float)k.y * s;
  o.clip[2] = (float)(k.x + k.w) * s;
  o.clip[3] = (float)(k.y + k.h) * s;
  o.par[0] = (float)p0;
  o.par[1] = (float)p1;
  o.par[2] = 0;
  o.par[3] = (float)kind;
  o.a = a.fade(alpha);
  o.b = b.fade(alpha);
  o.c = c.fade(alpha);
  o.turn = (float)turn;
  q.push_back(o);
}
void Canvas::box(Rect r, Col t, Col b, double rad, Col line, double lw, bool across) {
  put(r, across ? 10 : 0, t, b, line, rad * scale, lw ? std::max(1., std::floor(lw * scale + .3)) : 0, 0, {0, 0, 1, 1});
}
void Canvas::shadow(Rect r, double rad, double blur, Col c) {
  put({r.x - blur, r.y - blur, r.w + 2 * blur, r.h + 2 * blur}, 6, c, {}, {}, (rad + blur / 2) * scale, blur * scale, 0, {0, 0, 1, 1});
}
void Canvas::line(double x0, double y0, double x1, double y1, double w, Col c) {
  const double l = std::hypot(x1 - x0, y1 - y0);
  if (l < .1) return;
  const double a = std::atan2(y1 - y0, x1 - x0);
  put({(x0 + x1) / 2 - l / 2 - w * .3, (y0 + y1) / 2 - w / 2, l + w * .6, w}, 0, c, c, {}, w / 2 * scale, 0, a ? a : 1e-5, {0, 0, 1, 1});
}
void Canvas::ring(double x, double y, double r, double th, double part, Col c, Col rest) {
  put({x - r, y - r, 2 * r, 2 * r}, 5, c, rest, {}, th * scale, part, 0, {0, 0, 1, 1});
}
void Canvas::icon(const Str& n, double x, double y, double s, double al, double grey) {
  auto i = A.iconAt.find(n);
  if (i == A.iconAt.end()) { // better an empty place than the wrong picture
    lost.insert(n);
    return;
  }
  const int k = i->second, c = k % A.iconCols, r = k / A.iconCols;
  const double e = .002 / A.iconCols;
  put({x, y, s, s}, 2, Col(0xffffff, al), {}, {}, grey, 0, 0,
      {(double)c / A.iconCols + e, (double)r / A.iconRows + e, (c + 1.) / A.iconCols - e, (r + 1.) / A.iconRows - e});
}
void Canvas::sign(const Str& n, double x, double y, double s, Col c, double rot) {
  auto i = signAt.find(n);
  if (i == signAt.end()) return;
  const double k = i->second, m = s * .0667;
  put({x - m, y - m, s + 2 * m, s + 2 * m}, 3, c, {}, {}, 0, 0, rot, {k / signN, 0, (k + 1) / signN, 1});
}
void Canvas::knit(double x, double y, double w, double h) { put({x, y, w, h}, 7, Col(pal::red), Col(0xf4efe4), {}, 0, 0, 0, {0, 0, 1, 1}); }
void Canvas::pattern(Rect r, int k, Col a, Col b) { put(r, 8, a, b, {}, k, 0, 0, {0, 0, 1, 1}); }
void Canvas::planks(Rect r, double rad) { put(r, 11, Col(0xa87b4f), Col(0x946941), {}, rad * scale, 0, 0, {0, 0, 1, 1}); }
void Canvas::frost(double k) {
  if (k > .004) put({0, 0, W, H}, 9, Col(0xe6f2fc, std::min(1., k)), {}, {}, 0, 0, 0, {0, 0, 1, 1});
}
void Canvas::clip(Rect r) {
  const Rect k = clipped();
  const double x = std::max(r.x, k.x), y = std::max(r.y, k.y);
  clips.push_back({x, y, std::max(0., std::min(r.x + r.w, k.x + k.w) - x), std::max(0., std::min(r.y + r.h, k.y + k.h) - y)});
  Rect w{r.x * wp.k + wp.x, r.y * wp.k + wp.y, r.w * wp.k, r.h * wp.k};
  if (!clipsW.empty()) {
    const Rect& p = clipsW.back();
    const double a = std::max(w.x, p.x), b = std::max(w.y, p.y);
    w = {a, b, std::max(0., std::min(w.x + w.w, p.x + p.w) - a), std::max(0., std::min(w.y + w.h, p.y + p.h) - b)};
  }
  clipsW.push_back(w);
}
void Canvas::push(double cx, double cy, double k, double dx, double dy) {
  warps.push_back(wp);
  const Warp o = wp;
  wp.k = o.k * k;
  wp.x = o.x + o.k * (cx + dx - cx * k);
  wp.y = o.y + o.k * (cy + dy - cy * k);
}
void Canvas::pop() {
  if (!warps.empty()) {
    wp = warps.back();
    warps.pop_back();
  }
}
std::shared_ptr<Canvas::Echo> Canvas::keep(size_t from) const {
  auto e = std::make_shared<Echo>();
  if (from < q.size()) e->q.assign(q.begin() + from, q.end());
  return e;
}
void Canvas::replay(const Echo& e, double cx, double cy, double k, double dy, double al) {
  const float X = (float)(cx * scale), Y = (float)(cy * scale), K = (float)k, D = (float)(dy * scale);
  for (Q o : e.q) {
    if ((int)(o.par[3] + .5f) == 4) continue;
    o.r[0] = X + (o.r[0] - X) * K;
    o.r[1] = Y + (o.r[1] - Y) * K + D;
    o.r[2] *= K;
    o.r[3] *= K;
    o.clip[0] = X + (o.clip[0] - X) * K;
    o.clip[1] = Y + (o.clip[1] - Y) * K + D;
    o.clip[2] = X + (o.clip[2] - X) * K;
    o.clip[3] = Y + (o.clip[3] - Y) * K + D;
    o.a = o.a.fade(al);
    o.b = o.b.fade(al);
    o.c = o.c.fade(al);
    q.push_back(o);
  }
}
void Canvas::unclip() {
  if (!clips.empty()) {
    clips.pop_back();
    clipsW.pop_back();
  }
}
double Canvas::advance(Font f, double size, uint32_t cp) {
  auto* k = (stbtt_fontinfo*)faces[f].info.data();
  int a, l;
  stbtt_GetCodepointHMetrics(k, (int)cp, &a, &l);
  return a * stbtt_ScaleForMappingEmToPixels(k, 1) * size;
}
const Canvas::Glyph& Canvas::glyph(Font f, int px, uint32_t cp, int sub) {
  const uint64_t key = (uint64_t)f << 60 | (uint64_t)sub << 56 | (uint64_t)px << 32 | cp;
  auto i = cache.find(key);
  if (i != cache.end()) return i->second;
  auto* k = (stbtt_fontinfo*)faces[f].info.data();
  const float s = stbtt_ScaleForMappingEmToPixels(k, px / 8.f);
  int x0, y0, x1, y1;
  stbtt_GetCodepointBitmapBoxSubpixel(k, (int)cp, s, s, sub / 4.f, 0, &x0, &y0, &x1, &y1);
  const int w = x1 - x0, h = y1 - y0;
  if (sx + w + 2 > AT) {
    sx = 0;
    sy += rowH + 1;
    rowH = 0;
  }
  if (sy + h + 2 > AT) {
    cache.clear();
    sx = sy = rowH = 0;
  }
  Glyph g{0, 0, 0, 0, w, h, x0, y0, 0};
  if (w > 0 && h > 0) {
    std::vector<uint8_t> b((size_t)w * h);
    stbtt_MakeCodepointBitmapSubpixel(k, b.data(), w, h, w, s, s, sub / 4.f, 0, (int)cp);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindTexture(GL_TEXTURE_2D, atlas);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.TexSubImage2D(GL_TEXTURE_2D, 0, sx, sy, w, h, GL_RED, GL_UNSIGNED_BYTE, b.data());
    g.u0 = (float)sx / AT;
    g.v0 = (float)sy / AT;
    g.u1 = (float)(sx + w) / AT;
    g.v1 = (float)(sy + h) / AT;
    sx += w + 1;
    rowH = std::max(rowH, h);
  }
  return cache[key] = g;
}
double Canvas::width(const Str& s, double size, Font f) {
  double w = 0;
  for (size_t i = 0; i < s.size();) w += advance(f, size, nextChar(s, i));
  return w;
}
double Canvas::text(const Str& s, double x, double y, double size, Col c, Font f, double lh, bool glow) {
  const double px = size * scale;
  if (dry) return width(s, size, f);
  if (glow) {
    Col d(0x000000, .75);
    for (const auto& o : {std::pair{0., 1.}, {1., 0.}, {-1., 0.}, {0., 2.}, {0., -1.}})
      text(s, x + o.first / scale, y + o.second / scale, size, d.fade(.6), f, lh);
  }
  const Face& F = faces[f];
  const double line = lh ? lh : size * 1.35, base = std::floor((y + (line - (F.asc - F.desc) * size) / 2 + F.asc * size) * scale + .5);
  double p = x * scale;
  const int k = (int)std::round(px * 8);
  for (size_t i = 0; i < s.size();) {
    const uint32_t cp = nextChar(s, i);
    const double at = std::floor(p * 4 + .5) / 4, whole = std::floor(at);
    const Glyph g = glyph(f, k, cp, (int)((at - whole) * 4));
    if (g.w > 0) put({whole + g.ox, base + g.oy, (double)g.w, (double)g.h}, 1, c, {}, {}, 0, 0, 0, {g.u0, g.v0, g.u1, g.v1});
    p += advance(f, px, cp);
  }
  return p / scale - x;
}
std::vector<Str> Canvas::wrap(const Str& s, double w, double size, Font f) {
  std::vector<Str> l;
  Str line;
  double lw = 0;
  const double sp = width(" ", size, f);
  size_t i = 0;
  while (i <= s.size()) {
    size_t e = i;
    while (e < s.size() && s[e] != ' ' && s[e] != '\n') e++;
    const Str word = s.substr(i, e - i);
    const double ww = width(word, size, f);
    if (!line.empty() && lw + sp + ww > w + .01) {
      l.push_back(line);
      line = word;
      lw = ww;
    } else {
      if (!line.empty()) {
        line += ' ';
        lw += sp;
      }
      line += word;
      lw += ww;
    }
    if (e < s.size() && s[e] == '\n') {
      l.push_back(line);
      line.clear();
      lw = 0;
    }
    if (e >= s.size()) break;
    i = e + 1;
  }
  if (!line.empty() || l.empty()) l.push_back(line);
  return l;
}
double Canvas::para(const Str& s, double x, double y, double w, double size, Col c, Font f, double lh) {
  if (!lh) lh = size * 1.35;
  double h = 0;
  for (const Str& l : wrap(s, w, size, f)) {
    text(l, x, y + h, size, c, f, lh);
    h += lh;
  }
  return h;
}
Str Canvas::fit(const Str& s, double w, double size, Font f) {
  if (width(s, size, f) <= w) return s;
  Str o;
  const double e = width("…", size, f);
  double k = 0;
  for (size_t i = 0; i < s.size();) {
    const size_t b = i;
    const double a = advance(f, size, nextChar(s, i));
    if (k + a + e > w) break;
    k += a;
    o += s.substr(b, i - b);
  }
  return o + "…";
}
void Canvas::flush(GLuint fbo, int pw, int ph) {
  if (q.empty()) return;
  gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
  gl.Viewport(0, 0, pw, ph);
  gl.Disable(GL_DEPTH_TEST);
  gl.Disable(GL_CULL_FACE);
  gl.Enable(GL_BLEND);
  gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  p.use();
  p.f2("uS", pw, ph);
  bindTex(0, atlas);
  bindTex(1, A.icons);
  bindTex(2, signs);
  bindTex(3, image);
  gl.BindVertexArray(vao);
  gl.BindBuffer(GL_ARRAY_BUFFER, vbo);
  gl.BufferData(GL_ARRAY_BUFFER, q.size() * sizeof(Q), q.data(), GL_STREAM_DRAW);
  gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)q.size());
  gl.Disable(GL_BLEND);
  gl.ActiveTexture(GL_TEXTURE0);
}
