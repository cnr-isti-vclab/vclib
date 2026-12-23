// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_CANVAS_H
#define VCL_BGFX_CANVAS_H

#include <vclib/base.h>
#include <vclib/bgfx/context.h>
#include <vclib/bgfx/read_from_gpu_buffer.h>
#include <vclib/io/image.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/input.h>
#include <vclib/render/read_buffer_types.h>

#include <optional>

namespace vcl {

/**
 * @brief The Canvas class describes a canvas on which bgfx can draw.
 */
// TODO: write documentation here
template<typename DerivedRenderApp>
class CanvasBGFX
{
    using ReadFromGPUBuffer = detail::ReadFromGPUBuffer;

protected:
    using FloatData = ReadBufferTypes::FloatData;
    using ByteData  = ReadBufferTypes::ByteData;
    using ReadData  = ReadBufferTypes::ReadData;

public:
    using CallbackReadBuffer = ReadBufferTypes::CallbackReadBuffer;

    static constexpr bool NEEDS_NATIVE_WINDOW_HANDLE = true;

private:
    void* mWinId = nullptr;

    // frame buffer for drawing the canvas
    // BGFX_INVALID_HANDLE represents the default frame buffer of the window
    bgfx::ViewId            mViewId          = BGFX_INVALID_VIEW;
    bgfx::ViewId            mOffscreenViewId = BGFX_INVALID_VIEW;
    bgfx::FrameBufferHandle mFbh             = BGFX_INVALID_HANDLE;

    // size of the canvas
    Point2<uint> mSize             = {0, 0};
    bool         mSurfaceSuspended = false;

    vcl::Color mDefaultClearColor = vcl::Color::Black;

    // current frame
    uint32_t mCurrFrame = 0;

    // offscreen readback request
    std::optional<ReadFromGPUBuffer> mReadRequest = std::nullopt;

public:
    CanvasBGFX(
        void*                       winId,
        uint                        width,
        uint                        height,
        void*                       displayId = nullptr,
        vcl::NativeWindowHandleType windowType =
            vcl::NativeWindowHandleType::DEFAULT) : mWinId(winId)
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");

        // on screen framebuffer
        mViewId =
            Context::instance(mWinId, displayId, windowType).requestViewId();

        // (re)create the framebuffers
        onResize(width, height);
    }

    ~CanvasBGFX() { onClose(); }

    Point2<uint> size() const { return mSize; }

    bgfx::ViewId viewId() const { return mViewId; }

    bgfx::FrameBufferHandle frameBuffer() const { return mFbh; }

    /**
     * @brief Returns the color attachment texture of the canvas framebuffer.
     *
     * When the canvas renders into an offscreen framebuffer (e.g. embedded
     * inside an ImGui viewport), returns attachment 0. Returns an invalid
     * handle when drawing to the default backbuffer.
     *
     * @return The color attachment texture handle, or `BGFX_INVALID_HANDLE`.
     */
    bgfx::TextureHandle colorTexture() const
    {
        return bgfx::isValid(mFbh) ? bgfx::getTexture(mFbh, 0) :
                                     bgfx::TextureHandle(BGFX_INVALID_HANDLE);
    }

    void setDefaultClearColor(const Color& color)
    {
        mDefaultClearColor = color;
        bgfx::setViewClear(
            mViewId,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            color.rgba());
    }

    /**
     * @brief Request a screenshot of the canvas.
     *
     * The screenshot will be saved asynchronously.
     *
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
     *
     * The screenshot will be populated asynchronously, after one or more
     * frames: @p image is not yet written when this function returns.
     *
     * @param[out] image: The image where the screenshot will be saved. The
     * canvas keeps a reference to it, therefore it must stay alive until it has
     * been written or the canvas has been closed (e.g. do not pass a local
     * variable of a function that returns before the next paint).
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
     */
    void onInit() {}

    /**
     * @brief Automatically called by the DerivedRenderApp when the window is
     * closed, before the native window is destroyed. It releases all the bgfx
     * resources bound to the window. The canvas is left empty.
     */
    void onClose()
    {
        if (!Context::isInitialized())
            return;

        if (bgfx::isValid(mFbh) || Context::instance().isValidViewId(mViewId)) {
            releaseResources();
            // Wait for the render thread to process deferred destruction and
            // to complete a submitted read, which writes into mReadRequest
            bgfx::frame();
            bgfx::frame();
        }
        mReadRequest = std::nullopt;
    }

    void onSurfaceHidden()
    {
        if (mWinId && bgfx::isValid(mFbh)) {
            // Qt may destroy the native surface when a window is hidden.
            mSurfaceSuspended = true;
            bgfx::setViewFrameBuffer(mViewId, BGFX_INVALID_HANDLE);
            bgfx::destroy(mFbh);
            mFbh = BGFX_INVALID_HANDLE;
            bgfx::frame();
            bgfx::frame();
        }
    }

    void onSurfaceShown(void* winId)
    {
        if (mSurfaceSuspended) {
            mWinId            = winId;
            mSurfaceSuspended = false;
            onResize(mSize.x(), mSize.y());
        }
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window
     * is resized.
     * @param width
     * @param height
     */
    void onResize(uint width, uint height)
    {
        // Skip redundant offscreen FB recreation when size is unchanged.
        if (!mSurfaceSuspended && !mWinId && bgfx::isValid(mFbh) &&
            mSize.x() == width && mSize.y() == height) {
            return;
        }

        mSize = {width, height};
        if (mSurfaceSuspended || width == 0 || height == 0)
            return;

        auto& ctx = Context::instance();
        if (mWinId && bgfx::isValid(mFbh)) {
            // Recreating a swapchain in the same frame can cause bgfx to
            // destroy the old native surface before its queued destruction.
            bgfx::SwapChain swapChain;
            swapChain.nwh                = mWinId;
            swapChain.width              = width;
            swapChain.height             = height;
            swapChain.formatColor        = Context::DEFAULT_COLOR_FORMAT;
            swapChain.formatDepthStencil = Context::defaultDepthFormat();
            bgfx::updateSwapChain(mFbh, swapChain);
            bgfx::setViewRect(mViewId, 0, 0, width, height);
            bgfx::touch(mViewId);
        }
        else {
            if (bgfx::isValid(mFbh))
                bgfx::destroy(mFbh);
            mFbh = ctx.createFramebufferAndInitView(
                mWinId,
                mViewId,
                width,
                height,
                true,
                mDefaultClearColor.rgba());
        }
        // the canvas framebuffer is non valid for the default window
        assert(ctx.isDefaultWindow(mWinId) == !bgfx::isValid(mFbh));
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window asks
     * to repaint.
     */
    void onPaint()
    {
        if (mSurfaceSuspended || mSize.x() == 0 || mSize.y() == 0)
            return;

        const bool newReadRequested =
            (mReadRequest != std::nullopt && mReadRequest->isPending());

        bool solicit = false;
        if (newReadRequested) {
            solicit = offscreenFrame();
        }

        bgfx::setViewFrameBuffer(mViewId, mFbh);
        bgfx::touch(mViewId);
        bgfx::setViewClear(
            mViewId,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            mDefaultClearColor.rgba());
        bgfx::setViewRect(mViewId, 0, 0, mSize.x(), mSize.y());

        // ask the derived frame to draw all the drawer objects:
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if constexpr (DerivedRenderApp::OWNS_FRAME) {
            // Standalone surface: submit the bgfx frame, then notify drawers
            // (e.g. ImGuiDockDrawer) and advance this canvas's readbacks.
            mCurrFrame = bgfx::frame();
            DerivedRenderApp::CNV::postFrame(derived(), mCurrFrame);

            if (solicit) {
                // solicit new frame
                derived()->update();
            }

            onPostFrame(mCurrFrame);
        }
        else {
            // Embedded surface: the host submits bgfx::frame() and will call
            // onPostFrame() once the frame number is known.
            if (solicit) {
                // solicit new frame
                derived()->update();
            }
        }
    }

    /**
     * @brief Advances pending GPU readbacks after a backend frame has been
     * submitted.
     *
     * Called directly from `onPaint()` when `OWNS_FRAME == true`, or forwarded
     * by the host via `RenderApp::WM::postFrame()` for embedded surfaces.
     *
     * @param[in] frame: The frame number returned by `bgfx::frame()`.
     */
    void onPostFrame(uint frame)
    {
        mCurrFrame = frame;
        if (mReadRequest != std::nullopt && mReadRequest->isSubmitted()) {
            // read depth/id/color data if available
            const bool done = mReadRequest->performRead(mCurrFrame);
            if (done)
                mReadRequest = std::nullopt;
            // solicit new frame
            derived()->update();
        }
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
        if (mReadRequest != std::nullopt      // read already requested
            || point.x() < 0 || point.y() < 0 // point out of bounds
            || point.x() >= mSize.x() || point.y() >= mSize.y()) {
            return false;
        }

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::DEPTH, mSize, mDefaultClearColor);
        mReadRequest->setPendingRead(point, callback);
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * for a screenshot. Also called by the public member function screenshot().
     *
     * @param filename
     * @param multiplier multiplier applied to the canvas image.
     * @return true if the screenshot is requested, false otherwise.
     * @note this function is asynchronous, the screenshot will be saved later.
     */
    bool onScreenshot(const std::string& filename, uint multiplier = 1)
    {
        if (mReadRequest != std::nullopt) { // read already requested
            return false;
        }

        // get size
        auto size = mSize * multiplier;

        // color data callback
        CallbackReadBuffer callback = [=](const ReadData& data) {
            assert(std::holds_alternative<ReadFromGPUBuffer::ByteData>(data));
            const auto& d = std::get<ReadFromGPUBuffer::ByteData>(data);

            // save rgb image data into file using stb depending on file
            // TODO: maybe useful to save it asynchronously
            try {
                vcl::saveImageData(filename, size.x(), size.y(), d.data());
            }
            catch (const std::exception& e) {
                std::cerr << "Error saving image: " << e.what() << std::endl;
            }
        };

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::COLOR, size, mDefaultClearColor);
        mReadRequest->setPendingRead(callback);
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * for a screenshot in memory. Also called by the public member function
     * screenshot().
     *
     * @param image
     * @param multiplier multiplier applied to the canvas image.
     * @return true if the screenshot is requested, false otherwise.
     * @note this function is asynchronous, the screenshot will be populated
     * later.
     */
    bool onScreenshot(vcl::Image& image, uint multiplier = 1)
    {
        if (mReadRequest != std::nullopt) { // read already requested
            return false;
        }

        // get size
        auto size = mSize * multiplier;

        // color data callback
        CallbackReadBuffer callback = [&image, size](const ReadData& data) {
            assert(std::holds_alternative<ReadFromGPUBuffer::ByteData>(data));
            const auto& d = std::get<ReadFromGPUBuffer::ByteData>(data);

            image = vcl::Image(
                d.data(),
                size.x(),
                size.y(),
                false,
                vcl::Color::Format::ABGR); // BGFX reads back in RGBA bytes,
                                           // which is ABGR as uint32_t
        };

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::COLOR, size, mDefaultClearColor);
        mReadRequest->setPendingRead(callback);
        return true;
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when a drawer asks
     * to read the ID at a specific point.
     *
     * @param point: The point where the ID must be read.
     * @param callback: The callback function that will be called when the ID is
     * read.
     * @param radius: The radius of the area around the point where the ID must
     * be read. If radius is 0, only the point is read.
     * @return true id the red Id request is successfully submitted, false
     * otherwise.
     */
    [[nodiscard]] bool onReadId(
        const Point2i&     point,
        CallbackReadBuffer callback = nullptr,
        uint               radius   = 0)
    {
        if (mReadRequest != std::nullopt      // read already requested
            || point.x() < 0 || point.y() < 0 // point out of bounds
            || point.x() >= mSize.x() || point.y() >= mSize.y()) {
            return false;
        }

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::ID, mSize, vcl::Color::White);
        mReadRequest->setPendingRead(point, callback, radius);
        return true;
    }

private:
    // draw offscreen frame
    bool offscreenFrame()
    {
        assert(mReadRequest != std::nullopt && mReadRequest->isPending());

        auto originalSize   = mSize;
        auto originalFbh    = mFbh;
        auto originalViewId = mViewId;

        // Use a permanent view ID for offscreen rendering.
        // It's high priority so it gets a low view ID and executes before the
        // readback blit.
        if (mOffscreenViewId == BGFX_INVALID_VIEW) {
            mOffscreenViewId = Context::instance().requestViewId(true);
        }
        mViewId = mOffscreenViewId;

        // the view mode depends on the type of read request (e.g. Sequential
        // for ID picking)
        bgfx::setViewMode(mOffscreenViewId, mReadRequest->preferredViewMode());

        // Disable clear on the read request view, since its ID is higher and
        // it executes after additional views. We use mViewId to clear instead.
        bgfx::setViewClear(mReadRequest->viewId(), BGFX_CLEAR_NONE);
        bgfx::setViewFrameBuffer(
            mReadRequest->viewId(), mReadRequest->frameBuffer());
        bgfx::touch(mReadRequest->viewId());

        mSize = mReadRequest->size();
        DerivedRenderApp::CNV::resizeDrawers(derived(), mSize.x(), mSize.y());

        mFbh = mReadRequest->frameBuffer();

        bgfx::setViewFrameBuffer(mViewId, mFbh);

        uint32_t clearValue = mDefaultClearColor.rgba();
        if (mReadRequest->target() == ReadFromGPUBuffer::Target::ID) {
            clearValue = Color(UINT_NULL, Color::Format::RGBA).abgr();
        }
        bgfx::setViewClear(
            mViewId,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            clearValue);

        bgfx::setViewRect(mViewId, 0, 0, mSize.x(), mSize.y());

        bgfx::touch(mViewId);

        switch (mReadRequest->target()) {
        case ReadFromGPUBuffer::Target::COLOR:
        case ReadFromGPUBuffer::Target::DEPTH:
            DerivedRenderApp::CNV::drawContent(derived());
            break;
        case ReadFromGPUBuffer::Target::ID:
            DerivedRenderApp::CNV::drawId(derived());
            break;
        default: assert(false && "unsupported readback type"); break;
        }

        // submit the calls for blitting the offscreen depth buffer BEFORE
        // frame() so it happens in the same execution pass
        // (mViewOffscreenId executes last)
        const bool solecit = mReadRequest->submit();

        // Restore view state for the main view now that the frame has been
        // submitted
        mFbh    = originalFbh;
        mSize   = originalSize;
        mViewId = originalViewId;

        // Restore drawers size
        DerivedRenderApp::CNV::resizeDrawers(derived(), mSize.x(), mSize.y());

        return solecit;
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }

    void releaseResources()
    {
        if (bgfx::isValid(mFbh))
            bgfx::destroy(mFbh);
        mFbh = BGFX_INVALID_HANDLE;

        auto& ctx = Context::instance();
        if (ctx.isValidViewId(mOffscreenViewId))
            ctx.releaseViewId(mOffscreenViewId);
        mOffscreenViewId = BGFX_INVALID_VIEW;

        if (ctx.isValidViewId(mViewId))
            ctx.releaseViewId(mViewId);
        mViewId = BGFX_INVALID_VIEW;
    }
};

} // namespace vcl

#endif // VCL_BGFX_CANVAS_H
