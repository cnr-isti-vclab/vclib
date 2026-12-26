// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_OPENGL2_CANVAS_H
#define VCL_OPENGL2_CANVAS_H

#include "detail/offscreen_framebuffer.h"

#include <vclib/render/concepts/render_app.h>
#include <vclib/render/read_buffer_types.h>
#include <vclib/render/window_managers.h>

#include <vclib/base.h>
#include <vclib/io.h>
#include <vclib/space/core.h>

#include <functional>
#include <iostream>
#include <utility>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>
#endif

namespace vcl {

/**
 * @brief Canvas that draws into the window manager's current OpenGL context.
 *
 * Construction stores the initial viewport size. RenderApp calls onInit()
 * when the context is ready and onPaint() to draw each frame.
 */
template<typename DerivedRenderApp>
class CanvasOpenGL2
{
protected:
    using FloatData = ReadBufferTypes::FloatData;
    using ByteData  = ReadBufferTypes::ByteData;
    using ReadData  = ReadBufferTypes::ReadData;

public:
    using CallbackReadBuffer = ReadBufferTypes::CallbackReadBuffer;

    static constexpr bool NEEDS_NATIVE_WINDOW_HANDLE = false;

private:
    Point2<uint> mSize = {0, 0};

    vcl::Color mDefaultClearColor = vcl::Color::Black;

    CallbackReadBuffer mReadBufferCallback = nullptr;
    Point2i            mReadDepthPoint     = Point2i(-1, -1);

    std::function<void(const std::vector<std::uint8_t>&, uint, uint)>
        mScreenshotCallback = nullptr;

    // Offscreen framebuffer used only when !DerivedRenderApp::OWNS_FRAME
    detail::OffscreenFramebuffer mOffscreenFb;

public:
    CanvasOpenGL2(
        void*,
        uint width,
        uint height,
        void*                       = nullptr,
        vcl::NativeWindowHandleType = vcl::NativeWindowHandleType::DEFAULT) :
            mSize(width, height)
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");
    }

    ~CanvasOpenGL2() {}

    Point2<uint> size() const { return mSize; }

    uint viewId() const { return 0; }

    /**
     * @brief Returns the OpenGL color texture ID when rendering into an
     * offscreen framebuffer (`OWNS_FRAME == false`), or 0 for standalone
     * surfaces.
     *
     * @return The OpenGL 2D texture name, or 0 if not applicable/not created.
     */
    uint colorTexture() const
    {
        if constexpr (!DerivedRenderApp::OWNS_FRAME) {
            return mOffscreenFb.colorTexture();
        }
        return 0;
    }

    void setDefaultClearColor(const Color& color)
    {
        mDefaultClearColor = color;
    }

    /**
     * @brief Request a screenshot of the canvas.
     *
     * The screenshot will be saved asynchronously during the next paint.
     *
     * @param[in] filename: The filename where the screenshot will be saved.
     * @param[in] multiplier: The multiplier applied to the canvas image
     * (currently ignored on OpenGL2).
     * @return true if the screenshot is requested, false otherwise.
     */
    bool screenshot(const std::string& filename, uint multiplier = 1)
    {
        return onScreenshot(filename, multiplier);
    }

    /**
     * @brief Request a screenshot of the canvas in memory.
     *
     * The screenshot will be populated asynchronously during the next paint:
     * @p image is not yet written when this function returns.
     *
     * @param[out] image: The image where the screenshot will be saved. The
     * canvas keeps a reference to it, therefore it must stay alive until it has
     * been written or the canvas has been closed (e.g. do not pass a local
     * variable of a function that returns before the next paint).
     * @param[in] multiplier: The multiplier applied to the canvas image
     * (currently ignored on OpenGL2).
     * @return true if the screenshot is requested, false otherwise.
     */
    bool screenshot(vcl::Image& image, uint multiplier = 1)
    {
        return onScreenshot(image, multiplier);
    }

    /// Functions called by the DerivedRenderApp.

    /**
     * @brief Automatically called by the DerivedRenderApp when the window
     * initializes.
     * Initialization is requires in some backends+window manager combinations,
     * and therefore it must be implemented (also if empty) in every Canvas
     * class.
     *
     * The OpenGL state of the canvas (viewport and clear color) is set at each
     * paint instead: the window manager may give the window a new context
     * (e.g. Qt, when a widget changes top-level window).
     */
    void onInit() {}

    /**
     * @brief Automatically called by the DerivedRenderApp when the window is
     * closed, before the native window is destroyed. Releases the offscreen
     * framebuffer if this canvas owns one (embedded mode).
     */
    void onClose()
    {
        mReadBufferCallback = nullptr;
        mScreenshotCallback = nullptr;
        if constexpr (!DerivedRenderApp::OWNS_FRAME) {
            mOffscreenFb.destroy();
        }
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window's
     * native surface is hidden. No-op for OpenGL2.
     */
    void onSurfaceHidden() {}

    /**
     * @brief Automatically called by the DerivedRenderApp when the window's
     * native surface is shown. No-op for OpenGL2.
     */
    void onSurfaceShown(void*) {}

    /**
     * @brief Automatically called by the DerivedRenderApp when the window
     * is resized.
     * @param width
     * @param height
     */
    void onResize(uint width, uint height) { mSize = {width, height}; }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window asks
     * to repaint.
     */
    void onPaint()
    {
        if (mSize.x() == 0 || mSize.y() == 0)
            return;

        int   prevFbo         = 0;
        GLint prevViewport[4] = {0, 0, 0, 0};
        if constexpr (!DerivedRenderApp::OWNS_FRAME) {
            // Save the host's FBO and viewport (QOpenGLWidget uses a non-zero
            // default FBO) before redirecting rendering to the offscreen FBO.
            if (!mOffscreenFb.ensureCreated(mSize.x(), mSize.y()))
                return;
            glGetIntegerv(GL_VIEWPORT, prevViewport);
            prevFbo = mOffscreenFb.bind();
        }

        glViewport(0, 0, mSize.x(), mSize.y());
        glClearColor(
            mDefaultClearColor.redF(),
            mDefaultClearColor.greenF(),
            mDefaultClearColor.blueF(),
            mDefaultClearColor.alphaF());
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // if depth or screenshot requested, draw content without decorators and
        // read back while the canvas context and framebuffer are active
        if (mReadBufferCallback || mScreenshotCallback) {
            DerivedRenderApp::CNV::drawContent(derived());
            if (mScreenshotCallback)
                readScreenshotData();
            if (mReadBufferCallback)
                readDepthData();
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if constexpr (!DerivedRenderApp::OWNS_FRAME) {
            // The host blends the color texture: make it opaque, since blending
            // (e.g. of the trackball) and translucent colors leave alpha < 1.
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

            // Restore host FBO and viewport so subsequent ImGui rendering
            // targets the host surface.
            detail::OffscreenFramebuffer::bindFramebuffer(prevFbo);
            glViewport(
                prevViewport[0],
                prevViewport[1],
                prevViewport[2],
                prevViewport[3]);
        }
        else {
            // Notify drawers (e.g. ImGuiDockDrawer) that the frame completed.
            DerivedRenderApp::CNV::postFrame(derived(), 0);
            onPostFrame(0);
        }
    }

    /**
     * @brief Called after a backend frame has been submitted.
     *
     * No-op for OpenGL2 because depth and screenshot readbacks complete during
     * onPaint().
     *
     * @param[in] frame: Frame counter forwarded by the host (unused).
     */
    void onPostFrame(uint /*frame*/) {}

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * to read the depth buffer at a specific point.
     *
     * @param point
     * @param callback
     * @return
     */
    [[nodiscard]] bool onReadDepth(
        const Point2i&     point,
        CallbackReadBuffer callback = nullptr)
    {
        if (point.x() < 0 || point.y() < 0 || // point out of bounds
            point.x() >= mSize.x() || point.y() >= mSize.y()) {
            return false;
        }

        mReadDepthPoint     = point;
        mReadBufferCallback = callback;
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * for a screenshot. Also called by the public member function screenshot().
     *
     * Queues the readback for the next onPaint() so it always executes with the
     * canvas OpenGL context current and its framebuffer bound.
     *
     * @param[in] filename: The filename where the screenshot will be saved.
     * @param[in] multiplier: The multiplier applied to the canvas image
     * (currently ignored on OpenGL2).
     * @return true if the screenshot is requested, false otherwise.
     * @note this function is asynchronous, the screenshot will be saved on the
     * next paint.
     */
    bool onScreenshot(const std::string& filename, uint multiplier = 1)
    {
        (void) multiplier; // not used

        if (mScreenshotCallback)
            return false;

        mScreenshotCallback =
            [filename](
                const std::vector<std::uint8_t>& buffer, uint w, uint h) {
                stbi_flip_vertically_on_write(1);
                try {
                    saveImageData(filename, w, h, buffer.data());
                }
                catch (const std::exception& e) {
                    std::cerr << "Error saving image: " << e.what()
                              << std::endl;
                }
                stbi_flip_vertically_on_write(0);
            };

        derived()->update();
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * for a screenshot in memory. Also called by the public member function
     * screenshot().
     *
     * Queues the readback for the next onPaint() so it always executes with the
     * canvas OpenGL context current and its framebuffer bound.
     *
     * @param[out] image: The image where the screenshot will be saved.
     * @param[in] multiplier: The multiplier applied to the canvas image
     * (currently ignored on OpenGL2).
     * @return true if the screenshot is requested, false otherwise.
     * @note this function is asynchronous, the screenshot will be populated on
     * the next paint.
     */
    bool onScreenshot(vcl::Image& image, uint multiplier = 1)
    {
        (void) multiplier; // not used

        if (mScreenshotCallback)
            return false;

        mScreenshotCallback =
            [&image](
                const std::vector<std::uint8_t>& buffer, uint w, uint h) {
                image = vcl::Image(
                    buffer.data(),
                    w,
                    h,
                    true, // flip vertically since opengl origin is bottom-left
                    vcl::Color::Format::ABGR);
            };

        derived()->update();
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * to read the ID at a specific point.
     *
     * @param[in] point: The point where the ID must be read.
     * @param[in] callback: The callback function that will be called when the
     * ID is read.
     * @param[in] radius: The radius of the area around the point where the ID
     * must be read. If radius is 0, only the point is read.
     * @return always false
     * @note this function is not supported in opengl2
     */
    [[nodiscard]] bool onReadId(
        const Point2i&     point,
        CallbackReadBuffer callback = nullptr,
        uint               radius   = 0)
    {
        return false;
    }

private:
    void readScreenshotData()
    {
        auto callback = std::exchange(mScreenshotCallback, nullptr);

        std::vector<std::uint8_t> buffer(
            static_cast<std::size_t>(mSize.x()) * mSize.y() * 4);
        glReadPixels(
            0,
            0,
            GLsizei(mSize.x()),
            GLsizei(mSize.y()),
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            buffer.data());

        callback(buffer, mSize.x(), mSize.y());
    }

    void readDepthData()
    {
        // get depth range
        std::array<GLfloat, 2> depthRange = {0, 0};
        glGetFloatv(GL_DEPTH_RANGE, depthRange.data());

        // get viewport heigth only
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);

        // read depth
        GLfloat depth = depthRange[1];
        glReadPixels(
            GLint(mReadDepthPoint.x()),
            GLint(viewport[3] - mReadDepthPoint.y() - 1),
            1,
            1,
            GL_DEPTH_COMPONENT,
            GL_FLOAT,
            &depth);

        // normalize depth into [0,1] interval
        depth = (depth - depthRange[0]) / (depthRange[1] - depthRange[0]);

        ReadData rd = FloatData({depth});

        // callback
        mReadBufferCallback(rd);

        // cleanup
        mReadDepthPoint     = {-1, -1};
        mReadBufferCallback = nullptr;
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl

#endif // VCL_OPENGL2_CANVAS_H
