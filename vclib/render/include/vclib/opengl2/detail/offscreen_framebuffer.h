// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_OPENGL2_DETAIL_OFFSCREEN_FRAMEBUFFER_H
#define VCL_OPENGL2_DETAIL_OFFSCREEN_FRAMEBUFFER_H

#include <vclib/base.h>

namespace vcl::detail {

/**
 * @brief Minimal OpenGL 2.1 offscreen framebuffer (RGBA8 color texture + 24-bit
 * depth renderbuffer) used by embedded canvases (`OWNS_FRAME == false`).
 *
 * Resolves ARB/EXT framebuffer object entry points dynamically from the active
 * GLFW or Qt OpenGL context, with no external GL loader dependency.
 *
 * All member functions except the non-throwing accessors must be called with an
 * OpenGL context current.
 */
class OffscreenFramebuffer
{
    uint        mFbo             = 0;
    uint        mColorTex        = 0;
    uint        mDepthRbo        = 0;
    uint        mWidth           = 0;
    uint        mHeight          = 0;
    const void* mOwnerContext    = nullptr;
    uint        mOwnerGeneration = 0;

public:
    OffscreenFramebuffer() = default;
    ~OffscreenFramebuffer();

    OffscreenFramebuffer(const OffscreenFramebuffer&)            = delete;
    OffscreenFramebuffer& operator=(const OffscreenFramebuffer&) = delete;

    OffscreenFramebuffer(OffscreenFramebuffer&& other) noexcept;
    OffscreenFramebuffer& operator=(OffscreenFramebuffer&& other) noexcept;

    /**
     * @brief Returns true if both the FBO and its color texture have been
     * created.
     */
    bool isValid() const { return mFbo != 0 && mColorTex != 0; }

    /**
     * @brief Returns the OpenGL 2D texture ID of the RGBA8 color attachment
     * (0 if not created).
     */
    uint colorTexture() const { return mColorTex; }

    /**
     * @brief Returns the allocated framebuffer width in pixels (0 if invalid).
     */
    uint width() const { return mWidth; }

    /**
     * @brief Returns the allocated framebuffer height in pixels (0 if invalid).
     */
    uint height() const { return mHeight; }

    /**
     * @brief Ensures the offscreen framebuffer exists in the current OpenGL
     * context with the requested dimensions in pixels.
     *
     * Preserves the caller's framebuffer, renderbuffer and 2D texture bindings.
     *
     * @param[in] width: Requested width in pixels.
     * @param[in] height: Requested height in pixels.
     * @return true if the framebuffer is complete and ready to bind, false
     * otherwise (e.g. zero size or unsupported FBO extension).
     */
    bool ensureCreated(uint width, uint height);

    /**
     * @brief Binds this offscreen framebuffer as the active draw/read target.
     *
     * @return The previously bound framebuffer ID so the caller can restore it
     * via bindFramebuffer() (essential for QOpenGLWidget, whose default FBO is
     * not 0).
     */
    int bind() const;

    /**
     * @brief Releases the framebuffer, color texture, and depth renderbuffer in
     * the current OpenGL context.
     */
    void destroy();

    /**
     * @brief Binds the given framebuffer ID (e.g. the value returned by bind())
     * in the current OpenGL context.
     *
     * @param[in] fbo: OpenGL framebuffer name to bind (0 for default backbuffer).
     */
    static void bindFramebuffer(int fbo);
};

} // namespace vcl::detail

#endif // VCL_OPENGL2_DETAIL_OFFSCREEN_FRAMEBUFFER_H
