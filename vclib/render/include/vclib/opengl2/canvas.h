// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_OPENGL2_CANVAS_H
#define VCL_OPENGL2_CANVAS_H

#include <vclib/render/canvas_surface.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/read_buffer_types.h>
#include <vclib/render/window_managers.h>

#include <vclib/base.h>
#include <vclib/io.h>
#include <vclib/space/core.h>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>
#endif

#include <stdexcept>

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
    CanvasSurface  mSurface;
    CanvasViewport mViewport;
    CanvasRect     mArea; // where the canvas is in the frame buffer

    vcl::Color mDefaultClearColor = vcl::Color::Black;

    CallbackReadBuffer mReadBufferCallback = nullptr;
    Point2i            mReadDepthPoint     = Point2i(-1, -1);

public:
    CanvasOpenGL2(
        void*,
        uint width,
        uint height,
        void*                       = nullptr,
        vcl::NativeWindowHandleType = vcl::NativeWindowHandleType::DEFAULT) :
            mViewport {0, 0, width, height}, mArea {0, 0, width, height}
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");
    }

    ~CanvasOpenGL2() {}

    Point2<uint> size() const { return mArea.size(); }

    CanvasViewport viewport() const { return mViewport; }

    const CanvasSurface& surface() const { return mSurface; }

    bool submitsFrame() const { return mSurface.submitsFrame(); }

    uint viewId() const { return 0; }

    /**
     * @brief Returns the rectangle of the frame buffer that corresponds to a
     * rectangle of the canvas, as `glViewport()` needs it: its position is from
     * the bottom left corner.
     */
    CanvasRect frameBufferRect(const CanvasRect& rect) const
    {
        const uint surfaceHeight =
            mSurface.isParent() ? mSurface.parentSize().y() : mArea.height;
        return {
            mArea.x + rect.x,
            surfaceHeight - (mArea.y + rect.y + rect.height),
            rect.width,
            rect.height};
    }

    void setViewport(const CanvasViewport& vp) { mViewport = vp; }

    void setSurface(const CanvasSurface& surface)
    {
        if (mSurface == surface)
            return;

        if (surface.isWindow()) {
            throw std::runtime_error(
                "CanvasOpenGL2: a canvas cannot be moved to a window.");
        }

        if (surface.isOffscreen()) {
            throw std::runtime_error(
                "CanvasOpenGL2: an offscreen surface is not supported in the "
                "OpenGL2 backend.");
        }

        // only the surface of the parent is left
        mSurface = surface;
        mArea    = surface.area();
    }

    void onFrameSubmitted(uint32_t) {}

    void setDefaultClearColor(const Color& color)
    {
        mDefaultClearColor = color;
    }

    /**
     * @brief Request a screenshot of the canvas.
     * @param[in] filename: The filename where the screenshot will be saved.
     * @param[in] multiplier: The multiplier applied to the canvas image.
     * @return true if the screenshot is requested, false otherwise.
     */
    bool screenshot(const std::string& filename, uint multiplier = 1)
    {
        return onScreenshot(filename, multiplier);
    }

    /**
     * @brief Request a screenshot of the canvas in memory.
     * @param[in] image: The image where the screenshot will be saved.
     * @param[in] multiplier: The multiplier applied to the canvas image.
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
     * closed, before the native window is destroyed. The canvas does not own
     * any OpenGL resource, therefore there is nothing to release.
     */
    void onClose() {}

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
    void onResize(uint width, uint height)
    {
        // on the surface of the parent, the size is the one of the area
        if (!mSurface.isParent())
            mArea = {0, 0, width, height};
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window asks
     * to repaint.
     */
    void onPaint()
    {
        const Point2<uint>   canvasSize = size();
        const CanvasViewport whole = {0, 0, canvasSize.x(), canvasSize.y()};

        const ScopedViewportAndScissor scope(frameBufferRect(mViewport));

        // what is outside the viewport is cleared too
        if (mViewport != whole) {
            const ScopedViewportAndScissor wholeScope(frameBufferRect(whole));
            glClearColor(0.f, 0.f, 0.f, 1.f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
        glClearColor(
            mDefaultClearColor.redF(),
            mDefaultClearColor.greenF(),
            mDefaultClearColor.blueF(),
            mDefaultClearColor.alphaF());
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // if depth requested, read it
        if (mReadBufferCallback) {
            DerivedRenderApp::CNV::drawContent(derived());
            readDepthData();
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());
    }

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
        if (mViewport.empty() || point.x() < 0 || point.y() < 0 ||
            uint(point.x()) >= mViewport.width ||
            uint(point.y()) >= mViewport.height) {
            return false;
        }

        mReadDepthPoint     = point;
        mReadBufferCallback = callback;
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * for a screenshot.
     *
     * @param filename
     * @param width
     * @param height
     * @return
     */
    bool onScreenshot(const std::string& filename, uint multiplier = 1)
    {
        (void) multiplier; // not used

        if (mViewport.empty())
            return false;

        std::vector<std::uint8_t> buffer(
            mViewport.width * mViewport.height * 4);
        // read pixels
        const CanvasRect rect = frameBufferRect(mViewport);
        glReadPixels(
            GLint(rect.x),
            GLint(rect.y),
            GLsizei(rect.width),
            GLsizei(rect.height),
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            buffer.data());

        // write image using stb
        bool ret = true;
        stbi_flip_vertically_on_write(1);
        try {
            saveImageData(
                filename, mViewport.width, mViewport.height, buffer.data());
        }
        catch (const std::exception& e) {
            ret = false;
        }
        stbi_flip_vertically_on_write(0);

        return ret;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * for a screenshot in memory. Also called by the public member function
     * screenshot().
     *
     * @param image
     * @param multiplier multiplier applied to the canvas image.
     * @return true if the screenshot is requested, false otherwise.
     */
    bool onScreenshot(vcl::Image& image, uint multiplier = 1)
    {
        (void) multiplier; // not used

        if (mViewport.empty())
            return false;

        std::vector<std::uint8_t> buffer(
            mViewport.width * mViewport.height * 4);
        // read pixels
        const CanvasRect rect = frameBufferRect(mViewport);
        glReadPixels(
            GLint(rect.x),
            GLint(rect.y),
            GLsizei(rect.width),
            GLsizei(rect.height),
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            buffer.data());

        image = vcl::Image(
            buffer.data(),
            mViewport.width,
            mViewport.height,
            true, // flip vertically since opengl origin is bottom-left
            vcl::Color::Format::ABGR);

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
    struct ScopedViewportAndScissor
    {
        GLint     prevViewport[4]   = {0, 0, 0, 0};
        GLint     prevScissorBox[4] = {0, 0, 0, 0};
        GLboolean prevScissorTest   = GL_FALSE;

        ScopedViewportAndScissor(const CanvasRect& rect)
        {
            const GLint   x = GLint(rect.x), y = GLint(rect.y);
            const GLsizei w = GLsizei(rect.width), h = GLsizei(rect.height);

            glGetIntegerv(GL_VIEWPORT, prevViewport);
            glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
            prevScissorTest = glIsEnabled(GL_SCISSOR_TEST);

            glViewport(x, y, w, h);
            glEnable(GL_SCISSOR_TEST);
            glScissor(x, y, w, h);
        }

        ~ScopedViewportAndScissor()
        {
            glViewport(
                prevViewport[0],
                prevViewport[1],
                prevViewport[2],
                prevViewport[3]);
            glScissor(
                prevScissorBox[0],
                prevScissorBox[1],
                prevScissorBox[2],
                prevScissorBox[3]);
            if (prevScissorTest)
                glEnable(GL_SCISSOR_TEST);
            else
                glDisable(GL_SCISSOR_TEST);
        }
    };

    void readDepthData()
    {
        // get depth range
        std::array<GLfloat, 2> depthRange = {0, 0};
        glGetFloatv(GL_DEPTH_RANGE, depthRange.data());

        // get current viewport (x, y, width, height) in OpenGL bottom-left
        // coordinates
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);

        // read the depth at the point, that is in viewport coordinates
        GLfloat depth = depthRange[1];
        if (mReadDepthPoint.x() >= 0 && mReadDepthPoint.y() >= 0 &&
            mReadDepthPoint.x() < viewport[2] &&
            mReadDepthPoint.y() < viewport[3]) {
            glReadPixels(
                viewport[0] + GLint(mReadDepthPoint.x()),
                viewport[1] + viewport[3] - GLint(mReadDepthPoint.y()) - 1,
                1,
                1,
                GL_DEPTH_COMPONENT,
                GL_FLOAT,
                &depth);
        }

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
