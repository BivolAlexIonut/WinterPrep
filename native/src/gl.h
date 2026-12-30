/** OpenGL 3.3 core, reached through SDL, plus the few helpers the game needs. */
#pragma once
#include "vec.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#undef near
#undef far
#include <unordered_map>
#include <vector>
#define GL11(X)                                                                                                                         \
  X(Clear)                                                                                                                              \
  X(ClearColor)                                                                                                                         \
  X(Enable)                                                                                                                             \
  X(Disable)                                                                                                                            \
  X(Viewport)                                                                                                                           \
  X(DepthMask)                                                                                                                          \
  X(DepthFunc)                                                                                                                          \
  X(ColorMask)                                                                                                                          \
  X(CullFace) X(BlendFunc) X(TexImage2D) X(TexSubImage2D) X(TexParameteri) X(TexParameterf) X(BindTexture) X(GenTextures)               \
      X(DeleteTextures) X(DrawElements) X(DrawArrays) X(GetIntegerv) X(GetFloatv) X(GetError) X(GetString) X(ReadPixels) X(PixelStorei) \
          X(Scissor) X(DrawBuffer) X(ReadBuffer) X(PolygonOffset) X(Finish)
#define GLX(X)                                                                                                                            \
  X(ACTIVETEXTURE, ActiveTexture)                                                                                                         \
  X(TEXIMAGE3D, TexImage3D)                                                                                                               \
  X(TEXSUBIMAGE3D, TexSubImage3D)                                                                                                         \
  X(GETSTRINGI, GetStringi)                                                                                                               \
  X(COMPRESSEDTEXIMAGE3D, CompressedTexImage3D)                                                                                           \
  X(GENERATEMIPMAP, GenerateMipmap) X(CREATESHADER, CreateShader) X(SHADERSOURCE, ShaderSource) X(COMPILESHADER, CompileShader)           \
      X(GETSHADERIV, GetShaderiv) X(GETSHADERINFOLOG, GetShaderInfoLog) X(DELETESHADER, DeleteShader) X(CREATEPROGRAM, CreateProgram) X(  \
          ATTACHSHADER, AttachShader) X(LINKPROGRAM, LinkProgram) X(GETPROGRAMIV, GetProgramiv) X(GETPROGRAMINFOLOG, GetProgramInfoLog)   \
          X(USEPROGRAM, UseProgram) X(DELETEPROGRAM, DeleteProgram) X(GETUNIFORMLOCATION, GetUniformLocation)                             \
              X(BINDATTRIBLOCATION, BindAttribLocation) X(BINDFRAGDATALOCATION, BindFragDataLocation) X(UNIFORM1I, Uniform1i) X(          \
                  UNIFORM1F, Uniform1f) X(UNIFORM2F, Uniform2f) X(UNIFORM3F, Uniform3f) X(UNIFORM4F, Uniform4f) X(UNIFORM4FV, Uniform4fv) \
                  X(UNIFORMMATRIX4FV, UniformMatrix4fv) X(GETUNIFORMBLOCKINDEX, GetUniformBlockIndex) X(                                  \
                      UNIFORMBLOCKBINDING, UniformBlockBinding) X(BINDBUFFERBASE, BindBufferBase) X(GENBUFFERS, GenBuffers)               \
                      X(DELETEBUFFERS, DeleteBuffers) X(BINDBUFFER, BindBuffer) X(BUFFERDATA, BufferData) X(BUFFERSUBDATA, BufferSubData) \
                          X(GETBUFFERSUBDATA, GetBufferSubData) X(GENVERTEXARRAYS, GenVertexArrays)                                       \
                              X(DELETEVERTEXARRAYS, DeleteVertexArrays) X(BINDVERTEXARRAY, BindVertexArray) X(                            \
                                  ENABLEVERTEXATTRIBARRAY, EnableVertexAttribArray) X(VERTEXATTRIBPOINTER, VertexAttribPointer)           \
                                  X(VERTEXATTRIBIPOINTER, VertexAttribIPointer) X(                                                        \
                                      VERTEXATTRIBDIVISOR, VertexAttribDivisor) X(DRAWELEMENTSBASEVERTEX, DrawElementsBaseVertex)         \
                                      X(DRAWELEMENTSINSTANCEDBASEVERTEX, DrawElementsInstancedBaseVertex) X(                              \
                                          DRAWARRAYSINSTANCED, DrawArraysInstanced) X(GENFRAMEBUFFERS, GenFramebuffers)                   \
                                          X(DELETEFRAMEBUFFERS, DeleteFramebuffers) X(                                                    \
                                              BINDFRAMEBUFFER, BindFramebuffer) X(FRAMEBUFFERTEXTURE2D, FramebufferTexture2D)             \
                                              X(CHECKFRAMEBUFFERSTATUS, CheckFramebufferStatus) X(GENRENDERBUFFERS, GenRenderbuffers) X(  \
                                                  DELETERENDERBUFFERS, DeleteRenderbuffers) X(BINDRENDERBUFFER, BindRenderbuffer)         \
                                                  X(RENDERBUFFERSTORAGEMULTISAMPLE, RenderbufferStorageMultisample)                       \
                                                      X(FRAMEBUFFERRENDERBUFFER, FramebufferRenderbuffer) X(                              \
                                                          BLITFRAMEBUFFER, BlitFramebuffer) X(BLENDFUNCSEPARATE, BlendFuncSeparate)       \
                                                          X(GENQUERIES, GenQueries) X(BEGINQUERY, BeginQuery) X(ENDQUERY, EndQuery)       \
                                                              X(GETQUERYOBJECTUI64V, GetQueryObjectui64v)                                 \
                                                                  X(GETQUERYOBJECTIV, GetQueryObjectiv) X(GENSAMPLERS, GenSamplers)       \
                                                                      X(DELETESAMPLERS, DeleteSamplers) X(BINDSAMPLER, BindSampler)       \
                                                                          X(SAMPLERPARAMETERI, SamplerParameteri)                         \
                                                                              X(TRANSFORMFEEDBACKVARYINGS, TransformFeedbackVaryings)     \
                                                                                  X(BEGINTRANSFORMFEEDBACK, BeginTransformFeedback)       \
                                                                                      X(ENDTRANSFORMFEEDBACK, EndTransformFeedback)
struct GL {
#define X(n) decltype(&::gl##n) n = nullptr;
  GL11(X)
#undef X
#define X(t, n) PFNGL##t##PROC n = nullptr;
  GLX(X)
#undef X
  /** false when the driver lacks something */
  bool load(std::string& missing);
};
extern GL gl;
struct Program {
  GLuint id = 0;
  int uM = -1, uB = -1, uCol = -1;
  bool make(const char* name, const std::string& vs, const std::string& fs, std::vector<const char*> caught = {});
  void use() const { gl.UseProgram(id); }
  int loc(const char* n) const;
  void i(const char* n, int v) const { gl.Uniform1i(loc(n), v); }
  void f(const char* n, double v) const { gl.Uniform1f(loc(n), (float)v); }
  void f2(const char* n, double a, double b) const { gl.Uniform2f(loc(n), (float)a, (float)b); }
  void f4(const char* n, V4 v) const { gl.Uniform4f(loc(n), v.x, v.y, v.z, v.w); }
  void m4(const char* n, const M4& m) const { gl.UniformMatrix4fv(loc(n), 1, GL_FALSE, m.m); }

  private:
  mutable std::unordered_map<std::string, int> cache;
};
/** a picture that can be drawn into */
struct Target {
  GLuint fbo = 0, tex = 0, depth = 0, rbc = 0, rbd = 0;
  int w = 0, h = 0, ms = 0;
  void make(int w, int h, GLenum fmt, bool depthTex = false, int samples = 0, bool linear = true);
  void drop();
  void bind() const {
    gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl.Viewport(0, 0, w, h);
  }
};
GLuint texture(int w, int h, GLenum internal, GLenum fmt, GLenum type, const void* px, GLenum min = GL_LINEAR, GLenum mag = GL_LINEAR,
               GLenum wrap = GL_CLAMP_TO_EDGE);
inline void bindTex(int unit, GLuint t, GLenum kind = GL_TEXTURE_2D) {
  gl.ActiveTexture(GL_TEXTURE0 + unit);
  gl.BindTexture(kind, t);
}
inline void glAttr(int i, int n, GLenum t, bool norm, int stride, size_t off, int div = 0) {
  gl.EnableVertexAttribArray(i);
  gl.VertexAttribPointer(i, n, t, norm, stride, (const void*)off);
  gl.VertexAttribDivisor(i, div);
}
