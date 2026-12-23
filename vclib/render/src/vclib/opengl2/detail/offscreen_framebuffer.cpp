// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/opengl2/detail/offscreen_framebuffer.h>

#include <vclib/opengl2/shared_context.h>

#ifdef VCLIB_WITH_GLFW
#include <vclib/glfw/application.h>

#include <GLFW/glfw3.h>
#endif

#ifdef VCLIB_WITH_QT
#include <QOpenGLContext>
#endif

#ifdef __APPLE__
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>
#endif

#ifndef APIENTRY
#define APIENTRY
#endif

#include <utility>

namespace vcl::detail {

namespace {

// Standard Khronos ARB_framebuffer_object / EXT_framebuffer_object constants
// (not declared in Windows' OpenGL 1.1 <GL/gl.h>).
constexpr GLenum VCL_GL_CLAMP_TO_EDGE        = 0x812F;
constexpr GLenum VCL_GL_DEPTH_COMPONENT24    = 0x81A6;
constexpr GLenum VCL_GL_FRAMEBUFFER_BINDING  = 0x8CA6;
constexpr GLenum VCL_GL_RENDERBUFFER_BINDING = 0x8CA7;
constexpr GLenum VCL_GL_FRAMEBUFFER_COMPLETE = 0x8CD5;
constexpr GLenum VCL_GL_COLOR_ATTACHMENT0    = 0x8CE0;
constexpr GLenum VCL_GL_DEPTH_ATTACHMENT     = 0x8D00;
constexpr GLenum VCL_GL_FRAMEBUFFER          = 0x8D40;
constexpr GLenum VCL_GL_RENDERBUFFER         = 0x8D41;

using GlGenFramebuffersFn     = void(APIENTRY*)(GLsizei, GLuint*);
using GlDeleteFramebuffersFn  = void(APIENTRY*)(GLsizei, const GLuint*);
using GlBindFramebufferFn     = void(APIENTRY*)(GLenum, GLuint);
using GlIsFramebufferFn       = GLboolean(APIENTRY*)(GLuint);
using GlFramebufferTex2DFn    = void(APIENTRY*)(
    GLenum,
    GLenum,
    GLenum,
    GLuint,
    GLint);
using GlCheckFramebufferFn    = GLenum(APIENTRY*)(GLenum);
using GlGenRenderbuffersFn    = void(APIENTRY*)(GLsizei, GLuint*);
using GlDeleteRenderbuffersFn = void(APIENTRY*)(GLsizei, const GLuint*);
using GlBindRenderbufferFn    = void(APIENTRY*)(GLenum, GLuint);
using GlRenderbufferStorageFn = void(APIENTRY*)(
    GLenum,
    GLenum,
    GLsizei,
    GLsizei);
using GlFramebufferRboFn      = void(APIENTRY*)(
    GLenum,
    GLenum,
    GLenum,
    GLuint);

struct FboFunctions
{
    GlGenFramebuffersFn     genFramebuffers         = nullptr;
    GlDeleteFramebuffersFn  deleteFramebuffers      = nullptr;
    GlBindFramebufferFn     bindFramebuffer         = nullptr;
    GlIsFramebufferFn       isFramebuffer           = nullptr;
    GlFramebufferTex2DFn    framebufferTexture2D    = nullptr;
    GlCheckFramebufferFn    checkFramebufferStatus  = nullptr;
    GlGenRenderbuffersFn    genRenderbuffers        = nullptr;
    GlDeleteRenderbuffersFn deleteRenderbuffers     = nullptr;
    GlBindRenderbufferFn    bindRenderbuffer        = nullptr;
    GlRenderbufferStorageFn renderbufferStorage     = nullptr;
    GlFramebufferRboFn      framebufferRenderbuffer = nullptr;

    bool isComplete() const
    {
        return genFramebuffers && deleteFramebuffers && bindFramebuffer &&
               isFramebuffer && framebufferTexture2D &&
               checkFramebufferStatus && genRenderbuffers &&
               deleteRenderbuffers && bindRenderbuffer && renderbufferStorage &&
               framebufferRenderbuffer;
    }
};

const void* currentOpenGLContext()
{
#ifdef VCLIB_WITH_QT
    if (const QOpenGLContext* ctx = QOpenGLContext::currentContext())
        return ctx;
#endif
#ifdef VCLIB_WITH_GLFW
    if (glfw::Application::instance()) {
        if (const GLFWwindow* win = glfwGetCurrentContext())
            return win;
    }
#endif
    return nullptr;
}

void* getGLProcAddress(const char* name)
{
#ifdef VCLIB_WITH_QT
    if (QOpenGLContext* ctx = QOpenGLContext::currentContext()) {
        if (auto fn = ctx->getProcAddress(name))
            return reinterpret_cast<void*>(fn);
    }
#endif
#ifdef VCLIB_WITH_GLFW
    if (glfw::Application::instance() && glfwGetCurrentContext() != nullptr) {
        if (auto fn = glfwGetProcAddress(name))
            return reinterpret_cast<void*>(fn);
    }
#endif
    return nullptr;
}

// Resolves an FBO entry point, preferring ARB/core names and falling back to
// EXT_framebuffer_object for older OpenGL 2.1 drivers.
template<typename Fn>
Fn loadFboProc(const char* coreName, const char* extName)
{
    void* ptr = getGLProcAddress(coreName);
    if (!ptr)
        ptr = getGLProcAddress(extName);
    return reinterpret_cast<Fn>(ptr);
}

const FboFunctions& loadFboFunctions()
{
    // Function pointers are resolved lazily once an OpenGL context is current.
    static FboFunctions fns;
    if (!fns.isComplete() && currentOpenGLContext() != nullptr) {
        fns.genFramebuffers = loadFboProc<GlGenFramebuffersFn>(
            "glGenFramebuffers", "glGenFramebuffersEXT");
        fns.deleteFramebuffers = loadFboProc<GlDeleteFramebuffersFn>(
            "glDeleteFramebuffers", "glDeleteFramebuffersEXT");
        fns.bindFramebuffer = loadFboProc<GlBindFramebufferFn>(
            "glBindFramebuffer", "glBindFramebufferEXT");
        fns.isFramebuffer = loadFboProc<GlIsFramebufferFn>(
            "glIsFramebuffer", "glIsFramebufferEXT");
        fns.framebufferTexture2D = loadFboProc<GlFramebufferTex2DFn>(
            "glFramebufferTexture2D", "glFramebufferTexture2DEXT");
        fns.checkFramebufferStatus = loadFboProc<GlCheckFramebufferFn>(
            "glCheckFramebufferStatus", "glCheckFramebufferStatusEXT");
        fns.genRenderbuffers = loadFboProc<GlGenRenderbuffersFn>(
            "glGenRenderbuffers", "glGenRenderbuffersEXT");
        fns.deleteRenderbuffers = loadFboProc<GlDeleteRenderbuffersFn>(
            "glDeleteRenderbuffers", "glDeleteRenderbuffersEXT");
        fns.bindRenderbuffer = loadFboProc<GlBindRenderbufferFn>(
            "glBindRenderbuffer", "glBindRenderbufferEXT");
        fns.renderbufferStorage = loadFboProc<GlRenderbufferStorageFn>(
            "glRenderbufferStorage", "glRenderbufferStorageEXT");
        fns.framebufferRenderbuffer = loadFboProc<GlFramebufferRboFn>(
            "glFramebufferRenderbuffer", "glFramebufferRenderbufferEXT");
    }
    return fns;
}

} // namespace

OffscreenFramebuffer::~OffscreenFramebuffer()
{
    destroy();
}

OffscreenFramebuffer::OffscreenFramebuffer(
    OffscreenFramebuffer&& other) noexcept :
        mFbo(std::exchange(other.mFbo, 0u)),
        mColorTex(std::exchange(other.mColorTex, 0u)),
        mDepthRbo(std::exchange(other.mDepthRbo, 0u)),
        mWidth(std::exchange(other.mWidth, 0u)),
        mHeight(std::exchange(other.mHeight, 0u)),
        mOwnerContext(std::exchange(other.mOwnerContext, nullptr)),
        mOwnerGeneration(std::exchange(other.mOwnerGeneration, 0u))
{
}

OffscreenFramebuffer& OffscreenFramebuffer::operator=(
    OffscreenFramebuffer&& other) noexcept
{
    if (this != &other) {
        destroy();
        mFbo             = std::exchange(other.mFbo, 0u);
        mColorTex        = std::exchange(other.mColorTex, 0u);
        mDepthRbo        = std::exchange(other.mDepthRbo, 0u);
        mWidth           = std::exchange(other.mWidth, 0u);
        mHeight          = std::exchange(other.mHeight, 0u);
        mOwnerContext    = std::exchange(other.mOwnerContext, nullptr);
        mOwnerGeneration = std::exchange(other.mOwnerGeneration, 0u);
    }
    return *this;
}

bool OffscreenFramebuffer::ensureCreated(uint width, uint height)
{
    if (width == 0 || height == 0)
        return false;

    const void* currCtx = currentOpenGLContext();
    if (!currCtx)
        return false;

    const FboFunctions& fns = loadFboFunctions();
    if (!fns.isComplete())
        return false;

    const uint currGen = sharedOpenGLContextGeneration();

    // FBOs are per-context objects (not shared across OpenGL contexts).
    // Only reuse mFbo when the current context and share-group generation
    // match the owning context that created it.
    if (mFbo != 0 && mColorTex != 0 && mWidth == width && mHeight == height &&
        mOwnerContext == currCtx && mOwnerGeneration == currGen &&
        fns.isFramebuffer(mFbo)) {
        return true;
    }

    destroy();

    // Save caller's bindings (e.g. QOpenGLWidget's backing FBO and ImGui's
    // bound texture) so they can be restored after setup.
    GLint prevFbo = 0;
    GLint prevRbo = 0;
    GLint prevTex = 0;
    glGetIntegerv(VCL_GL_FRAMEBUFFER_BINDING, &prevFbo);
    glGetIntegerv(VCL_GL_RENDERBUFFER_BINDING, &prevRbo);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);

    GLuint fbo = 0;
    GLuint tex = 0;
    GLuint rbo = 0;

    fns.genFramebuffers(1, &fbo);
    fns.bindFramebuffer(VCL_GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        GLsizei(width),
        GLsizei(height),
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, VCL_GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, VCL_GL_CLAMP_TO_EDGE);
    fns.framebufferTexture2D(
        VCL_GL_FRAMEBUFFER, VCL_GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);

    fns.genRenderbuffers(1, &rbo);
    fns.bindRenderbuffer(VCL_GL_RENDERBUFFER, rbo);
    fns.renderbufferStorage(
        VCL_GL_RENDERBUFFER,
        VCL_GL_DEPTH_COMPONENT24,
        GLsizei(width),
        GLsizei(height));
    fns.framebufferRenderbuffer(
        VCL_GL_FRAMEBUFFER,
        VCL_GL_DEPTH_ATTACHMENT,
        VCL_GL_RENDERBUFFER,
        rbo);

    const GLenum status = fns.checkFramebufferStatus(VCL_GL_FRAMEBUFFER);

    // Restore caller's bindings before returning.
    glBindTexture(GL_TEXTURE_2D, GLuint(prevTex));
    fns.bindRenderbuffer(VCL_GL_RENDERBUFFER, GLuint(prevRbo));
    fns.bindFramebuffer(VCL_GL_FRAMEBUFFER, GLuint(prevFbo));

    if (status != VCL_GL_FRAMEBUFFER_COMPLETE) {
        if (rbo != 0)
            fns.deleteRenderbuffers(1, &rbo);
        if (tex != 0)
            glDeleteTextures(1, &tex);
        if (fbo != 0)
            fns.deleteFramebuffers(1, &fbo);
        return false;
    }

    mFbo             = fbo;
    mColorTex        = tex;
    mDepthRbo        = rbo;
    mWidth           = width;
    mHeight          = height;
    mOwnerContext    = currCtx;
    mOwnerGeneration = currGen;
    return true;
}

int OffscreenFramebuffer::bind() const
{
    if (!currentOpenGLContext())
        return 0;

    GLint prevFbo = 0;
    glGetIntegerv(VCL_GL_FRAMEBUFFER_BINDING, &prevFbo);

    const FboFunctions& fns = loadFboFunctions();
    if (fns.isComplete() && mFbo != 0 &&
        currentOpenGLContext() == mOwnerContext &&
        sharedOpenGLContextGeneration() == mOwnerGeneration) {
        fns.bindFramebuffer(VCL_GL_FRAMEBUFFER, mFbo);
    }
    return int(prevFbo);
}

void OffscreenFramebuffer::destroy()
{
    const void* currCtx = currentOpenGLContext();
    const uint  currGen = sharedOpenGLContextGeneration();
    if (!currCtx || currCtx != mOwnerContext || currGen != mOwnerGeneration) {
        // Never call glDelete* against a different OpenGL context (whose FBO
        // and attachment IDs may collide with ours).
        mFbo             = 0;
        mColorTex        = 0;
        mDepthRbo        = 0;
        mWidth           = 0;
        mHeight          = 0;
        mOwnerContext    = nullptr;
        mOwnerGeneration = 0;
        return;
    }

    const FboFunctions& fns = loadFboFunctions();
    if (mFbo != 0) {
        if (fns.isComplete() && fns.isFramebuffer(mFbo)) {
            const GLuint fbo = mFbo;
            fns.deleteFramebuffers(1, &fbo);
        }
        mFbo = 0;
    }
    if (mDepthRbo != 0) {
        if (fns.isComplete()) {
            const GLuint rbo = mDepthRbo;
            fns.deleteRenderbuffers(1, &rbo);
        }
        mDepthRbo = 0;
    }
    if (mColorTex != 0) {
        const GLuint tex = mColorTex;
        glDeleteTextures(1, &tex);
        mColorTex = 0;
    }
    mWidth           = 0;
    mHeight          = 0;
    mOwnerContext    = nullptr;
    mOwnerGeneration = 0;
}

void OffscreenFramebuffer::bindFramebuffer(int fbo)
{
    const FboFunctions& fns = loadFboFunctions();
    if (fns.isComplete()) {
        fns.bindFramebuffer(VCL_GL_FRAMEBUFFER, GLuint(fbo));
    }
}

} // namespace vcl::detail
