#include "gl.h"
GL gl;
bool GL::load(std::string& miss) {
#define X(n)                                       \
  n = (decltype(n))SDL_GL_GetProcAddress("gl" #n); \
  if (!n) miss += " gl" #n;
  GL11(X)
#undef X
#define X(t, n)                                    \
  n = (decltype(n))SDL_GL_GetProcAddress("gl" #n); \
  if (!n) miss += " gl" #n;
  GLX(X)
#undef X
  return miss.empty();
}
static GLuint shader(const char* name, GLenum kind, const std::string& src) {
  const GLuint s = gl.CreateShader(kind);
  const char* p = src.c_str();
  gl.ShaderSource(s, 1, &p, nullptr);
  gl.CompileShader(s);
  GLint ok = 0;
  gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    gl.GetShaderInfoLog(s, sizeof log, nullptr, log);
    SDL_Log("shader %s (%s): %s", name, kind == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
    return 0;
  }
  return s;
}
bool Program::make(const char* name, const std::string& vs, const std::string& fs, std::vector<const char*> caught) {
  const GLuint a = shader(name, GL_VERTEX_SHADER, vs), b = shader(name, GL_FRAGMENT_SHADER, fs);
  if (!a || !b) return false;
  id = gl.CreateProgram();
  gl.AttachShader(id, a);
  gl.AttachShader(id, b);
  if (!caught.empty()) gl.TransformFeedbackVaryings(id, (GLsizei)caught.size(), caught.data(), GL_INTERLEAVED_ATTRIBS);
  gl.LinkProgram(id);
  GLint ok = 0;
  gl.GetProgramiv(id, GL_LINK_STATUS, &ok);
  gl.DeleteShader(a);
  gl.DeleteShader(b);
  if (!ok) {
    char log[4096];
    gl.GetProgramInfoLog(id, sizeof log, nullptr, log);
    SDL_Log("program %s: %s", name, log);
    return false;
  }
  const GLuint k = gl.GetUniformBlockIndex(id, "Frame");
  if (k != GL_INVALID_INDEX) gl.UniformBlockBinding(id, k, 0);
  gl.UseProgram(id);
  static const char* const T[] = {"uTex", "uFol", "uShadowMap", "uTracks", "uIce", "uCover"};
  for (int i = 0; i < 6; i++) gl.Uniform1i(gl.GetUniformLocation(id, T[i]), i);
  gl.Uniform1i(gl.GetUniformLocation(id, "uCover2"), 8);
  gl.Uniform1i(gl.GetUniformLocation(id, "uCover3"), 9);
  gl.Uniform1i(gl.GetUniformLocation(id, "uAlb"), 16);
  static const char* const T2[] = {"uMat", "uEnv", "uShadowRaw", "uDeep", "uMirror", "uHigh"};
  for (int i = 0; i < 6; i++) gl.Uniform1i(gl.GetUniformLocation(id, T2[i]), 10 + i);
  uM = loc("uM");
  uB = loc("uB");
  uCol = loc("uCol");
  return true;
}
int Program::loc(const char* n) const {
  auto i = cache.find(n);
  if (i != cache.end()) return i->second;
  return cache[n] = gl.GetUniformLocation(id, n);
}
GLuint texture(int w, int h, GLenum internal, GLenum fmt, GLenum type, const void* px, GLenum min, GLenum mag, GLenum wrap) {
  GLuint t;
  gl.GenTextures(1, &t);
  gl.BindTexture(GL_TEXTURE_2D, t);
  gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
  gl.TexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, fmt, type, px);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  if (min == GL_LINEAR_MIPMAP_LINEAR) gl.GenerateMipmap(GL_TEXTURE_2D);
  return t;
}
void Target::drop() {
  if (fbo) gl.DeleteFramebuffers(1, &fbo);
  if (tex) gl.DeleteTextures(1, &tex);
  if (depth) gl.DeleteTextures(1, &depth);
  if (rbc) gl.DeleteRenderbuffers(1, &rbc);
  if (rbd) gl.DeleteRenderbuffers(1, &rbd);
  fbo = tex = depth = rbc = rbd = 0;
  w = h = 0;
}
void Target::make(int w_, int h_, GLenum fmt, bool depthTex, int samples, bool linear) {
  w_ = std::max(1, w_);
  h_ = std::max(1, h_);
  if (fbo && w_ == w && h_ == h && samples == ms) return;
  drop();
  w = w_;
  h = h_;
  ms = samples;
  gl.GenFramebuffers(1, &fbo);
  gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
  if (samples) {
    gl.GenRenderbuffers(1, &rbc);
    gl.BindRenderbuffer(GL_RENDERBUFFER, rbc);
    gl.RenderbufferStorageMultisample(GL_RENDERBUFFER, samples, fmt, w, h);
    gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rbc);
    gl.GenRenderbuffers(1, &rbd);
    gl.BindRenderbuffer(GL_RENDERBUFFER, rbd);
    gl.RenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, w, h);
    gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbd);
  } else {
    if (fmt) {
      const GLenum f = linear ? GL_LINEAR : GL_NEAREST;
      tex = texture(w, h, fmt, fmt == GL_R8 ? GL_RED : GL_RGBA, fmt == GL_RGBA16F ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr, f, f);
      gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    }
    if (depthTex) {
      depth = texture(w, h, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, GL_NEAREST, GL_NEAREST);
      gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    }
    if (!fmt) {
      gl.DrawBuffer(GL_NONE);
      gl.ReadBuffer(GL_NONE);
    }
  }
  if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) SDL_Log("framebuffer %dx%d x%d is not complete", w, h, samples);
}
