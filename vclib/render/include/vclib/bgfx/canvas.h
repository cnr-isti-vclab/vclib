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
#include <vclib/render/canvas_surface.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/input.h>
#include <vclib/render/read_buffer_types.h>

#include <memory>
#include <optional>
#include <stdexcept>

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
    bgfx::ViewId            mClearViewId     = BGFX_INVALID_VIEW;
    bgfx::ViewId            mOffscreenViewId = BGFX_INVALID_VIEW;
    bgfx::FrameBufferHandle mFbh             = BGFX_INVALID_HANDLE;

    // surface and viewport of the canvas
    CanvasSurface  mSurface;
    CanvasViewport mViewport;
    // position of the canvas in the frame buffer mFbh: the one of its area, on
    // the surface of the parent
    Point2<uint> mOrigin = {0, 0};
    // size of the window, or of the image
    Point2<uint>   mOwnSize          = {0, 0};
    bool           mSurfaceSuspended = false;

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
            vcl::NativeWindowHandleType::DEFAULT) :
            mWinId(winId),
            mSurface(
                winId != nullptr ? CanvasSurface::window() :
                                   CanvasSurface::offscreen()),
            mViewport {0, 0, width, height}
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");

        // the views are drawn in the order they are requested
        auto& ctx    = Context::instance(mWinId, displayId, windowType);
        mClearViewId = ctx.requestViewId();
        mViewId      = ctx.requestViewId();

        // (re)create the framebuffers
        onResize(width, height);
    }

    ~CanvasBGFX() { onClose(); }

    Point2<uint> size() const
    {
        return mSurface.isParent() ? mSurface.area().size() : mOwnSize;
    }

    CanvasViewport viewport() const { return mViewport; }

    const CanvasSurface& surface() const { return mSurface; }

    bool submitsFrame() const { return mSurface.submitsFrame(); }

    bgfx::ViewId viewId() const { return mViewId; }

    bgfx::FrameBufferHandle frameBuffer() const { return mFbh; }

    /**
     * @brief Returns the rectangle of the frame buffer that corresponds to a
     * rectangle of the canvas, as `bgfx::setViewRect()` needs it.
     */
    CanvasRect frameBufferRect(const CanvasRect& rect) const
    {
        return {
            mOrigin.x() + rect.x,
            mOrigin.y() + rect.y,
            rect.width,
            rect.height};
    }

    /**
     * @brief Returns the texture of the offscreen image that the canvas draws
     * on, or `BGFX_INVALID_HANDLE` if there is none.
     */
    bgfx::TextureHandle colorTexture() const
    {
        if (mSurface.isOffscreen() && bgfx::isValid(mFbh)) {
            return bgfx::getTexture(mFbh, 0);
        }
        return BGFX_INVALID_HANDLE;
    }

    void setViewport(const CanvasViewport& vp) { mViewport = vp; }

    void setSurface(const CanvasSurface& surface)
    {
        if (mSurface == surface)
            return;

        if (surface.isWindow() && mWinId == nullptr) {
            throw std::runtime_error(
                "CanvasBGFX: a window surface requires a native window "
                "handle.");
        }

        // Changing only who submits the frame keeps the existing FBO.
        if (mSurface.isOffscreen() && surface.isOffscreen()) {
            mSurface = surface;
            return;
        }

        const bool ctxInitialized = Context::isInitialized();
        const bool validView =
            ctxInitialized && Context::instance().isValidViewId(mViewId);

        // Release the framebuffer of the previous surface.
        if (ownsSurface() && bgfx::isValid(mFbh)) {
            if (validView)
                setViewsFrameBuffer(BGFX_INVALID_HANDLE);
            if (ctxInitialized)
                bgfx::destroy(mFbh);
        }

        mFbh              = BGFX_INVALID_HANDLE;
        mOrigin           = surface.area().origin();
        mSurface          = surface;
        mSurfaceSuspended = false;

        if (mSurface.isParent()) {
            mFbh = mSurface.parentFrameBuffer();
            if (validView)
                setViewsFrameBuffer(mFbh);
        }
        else if (validView) {
            updateOwnSurface();
        }
    }

    void onFrameSubmitted(uint32_t frame)
    {
        mCurrFrame = frame;

        if (Context::isInitialized())
            Context::instance().releaseWaitingResources(mCurrFrame);

        if (mReadRequest != std::nullopt && mReadRequest->isSubmitted()) {
            // read data if available
            const bool done = mReadRequest->performRead(mCurrFrame);
            if (done)
                mReadRequest = std::nullopt;
            // solicit new frame
            derived()->update();
        }
    }

    void setDefaultClearColor(const Color& color)
    {
        mDefaultClearColor = color;
        if (Context::isInitialized() &&
            Context::instance().isValidViewId(mViewId)) {
            bgfx::setViewClear(
                mViewId,
                BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
                color.rgba());
        }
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
     * The screenshot will be populated asynchronously.
     *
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

        const bool hadSubmittedRead =
            mReadRequest != std::nullopt && mReadRequest->isSubmitted();
        const bool hadResources =
            (ownsSurface() && bgfx::isValid(mFbh)) ||
            Context::instance().isValidViewId(mViewId) ||
            Context::instance().isValidViewId(mOffscreenViewId);

        if (hadResources)
            releaseResources();

        if (submitsFrame()) {
            if (hadResources || hadSubmittedRead) {
                // Wait for the render thread to process deferred destruction
                // and to complete a submitted read, which writes into
                // mReadRequest
                bgfx::frame();
                bgfx::frame();
            }
        }
        else if (hadSubmittedRead) {
            // The parent submits the frames: hand the in-flight readback to the
            // context so its CPU buffer stays alive until the parent advances
            // enough frames (or until context shutdown).
            mReadRequest->clearCallback();
            Context::instance().releaseReadbackAfterFrame(
                std::make_unique<ReadFromGPUBuffer>(std::move(*mReadRequest)));
        }
        mReadRequest = std::nullopt;
    }

    void onSurfaceHidden()
    {
        if (!mSurface.isWindow())
            return;

        if (mWinId && bgfx::isValid(mFbh)) {
            // Qt may destroy the native surface when a window is hidden.
            mSurfaceSuspended = true;
            setViewsFrameBuffer(BGFX_INVALID_HANDLE);
            bgfx::destroy(mFbh);
            mFbh = BGFX_INVALID_HANDLE;
            bgfx::frame();
            bgfx::frame();
        }
    }

    void onSurfaceShown(void* winId)
    {
        if (winId != nullptr)
            mWinId = winId;

        if (!mSurface.isWindow())
            return;

        if (mSurfaceSuspended) {
            mSurfaceSuspended = false;
            updateSwapChain();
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
        mOwnSize = {width, height};
        if (ownsSurface())
            updateOwnSurface();
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window asks
     * to repaint.
     */
    void onPaint()
    {
        const Point2<uint>   canvasSize = size();
        const CanvasViewport whole = {0, 0, canvasSize.x(), canvasSize.y()};

        // A window without size (minimized) is painted all the same: its event
        // loop may wait only in bgfx::frame().
        if (mSurfaceSuspended || (whole.empty() && !mSurface.isWindow()))
            return;

        const bool newReadRequested =
            (mReadRequest != std::nullopt && mReadRequest->isPending());

        bool solicit = false;
        if (newReadRequested) {
            solicit = offscreenFrame();
        }

        // a view clears only its rectangle: what is outside the viewport is
        // cleared by another view
        if (mViewport != whole)
            clearView(mClearViewId, whole, Color::Black);
        clearView(mViewId, mViewport, mDefaultClearColor);

        // ask the derived frame to draw all the drawer objects:
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if (submitsFrame()) {
            mCurrFrame = bgfx::frame();
            onFrameSubmitted(mCurrFrame);
        }
        else if (solicit) {
            // solicit new frame from the parent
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
        if (mReadRequest != std::nullopt || mViewport.empty() ||
            point.x() < 0 || point.y() < 0 ||
            uint(point.x()) >= mViewport.width ||
            uint(point.y()) >= mViewport.height) {
            return false;
        }

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::DEPTH,
            mViewport.size(),
            mDefaultClearColor);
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
        if (mReadRequest != std::nullopt || mViewport.empty() ||
            multiplier == 0) {
            return false;
        }

        const Point2<uint> requestedSize = mViewport.size() * multiplier;

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::COLOR,
            requestedSize,
            mDefaultClearColor);
        const Point2<uint> size = mReadRequest->size();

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
        if (mReadRequest != std::nullopt || mViewport.empty() ||
            multiplier == 0) {
            return false;
        }

        const Point2<uint> requestedSize = mViewport.size() * multiplier;

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::COLOR,
            requestedSize,
            mDefaultClearColor);
        const Point2<uint> size = mReadRequest->size();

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
        if (mReadRequest != std::nullopt || mViewport.empty() ||
            point.x() < 0 || point.y() < 0 ||
            uint(point.x()) >= mViewport.width ||
            uint(point.y()) >= mViewport.height) {
            return false;
        }

        mReadRequest.emplace(
            ReadFromGPUBuffer::Target::ID,
            mViewport.size(),
            vcl::Color::White);
        mReadRequest->setPendingRead(point, callback, radius);
        return true;
    }

private:
    bool ownsSurface() const { return !mSurface.isParent(); }

    void setViewsFrameBuffer(bgfx::FrameBufferHandle fbh)
    {
        bgfx::setViewFrameBuffer(mClearViewId, fbh);
        bgfx::setViewFrameBuffer(mViewId, fbh);
    }

    // sets the view to draw in the given rectangle of the canvas, after
    // clearing it
    void clearView(
        bgfx::ViewId      viewId,
        const CanvasRect& canvasRect,
        const Color&      color)
    {
        const CanvasRect rect = frameBufferRect(canvasRect);

        bgfx::setViewFrameBuffer(viewId, mFbh);
        bgfx::touch(viewId);
        // bgfx would clear a pixel also if the rectangle is empty
        bgfx::setViewClear(
            viewId,
            rect.empty() ?
                BGFX_CLEAR_NONE :
                BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            color.rgba());
        bgfx::setViewRect(
            viewId,
            int16_t(rect.x),
            int16_t(rect.y),
            uint16_t(rect.width),
            uint16_t(rect.height));
    }

    // gives the size mOwnSize to the window or to the image
    void updateOwnSurface()
    {
        if (mSurface.isWindow())
            updateSwapChain();
        else
            updateOffscreenFramebuffer();
    }

    void updateSwapChain()
    {
        assert(mSurface.isWindow());
        assert(mWinId != nullptr);

        if (mSurfaceSuspended)
            return;

        auto& ctx = Context::instance();
        if (bgfx::isValid(mFbh)) {
            // Recreating a swapchain in the same frame can cause bgfx to
            // destroy the old native surface before its queued destruction.
            bgfx::SwapChain swapChain;
            swapChain.nwh                = mWinId;
            swapChain.width              = mOwnSize.x();
            swapChain.height             = mOwnSize.y();
            swapChain.formatColor        = Context::DEFAULT_COLOR_FORMAT;
            swapChain.formatDepthStencil = Context::defaultDepthFormat();
            bgfx::updateSwapChain(mFbh, swapChain);
            bgfx::touch(mViewId);
        }
        else {
            mFbh = ctx.createFramebufferAndInitView(
                mWinId,
                mViewId,
                mOwnSize.x(),
                mOwnSize.y(),
                true,
                mDefaultClearColor.rgba());
        }
        // the canvas framebuffer is non valid for the default window
        assert(ctx.isDefaultWindow(mWinId) == !bgfx::isValid(mFbh));
    }

    void updateOffscreenFramebuffer()
    {
        assert(mSurface.isOffscreen());

        if (mOwnSize.x() == 0 || mOwnSize.y() == 0)
            return;

        const bgfx::FrameBufferHandle oldFbh = mFbh;

        mFbh = Context::instance().createOffscreenFramebuffer(
            mOwnSize.x(), mOwnSize.y());
        assert(bgfx::isValid(mFbh));

        setViewsFrameBuffer(mFbh);
        if (bgfx::isValid(oldFbh))
            bgfx::destroy(oldFbh);
    }

    // draw offscreen frame
    bool offscreenFrame()
    {
        assert(mReadRequest != std::nullopt && mReadRequest->isPending());

        const CanvasViewport originalViewport = mViewport;
        const auto           originalFbh      = mFbh;
        const auto           originalOrigin   = mOrigin;
        const auto           originalViewId   = mViewId;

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

        const Point2<uint> readSize = mReadRequest->size();
        mViewport                   = {0, 0, readSize.x(), readSize.y()};
        DerivedRenderApp::CNV::resizeDrawers(
            derived(), mViewport.width, mViewport.height);

        mFbh    = mReadRequest->frameBuffer();
        mOrigin = {0, 0};

        bgfx::setViewFrameBuffer(mViewId, mFbh);

        uint32_t clearValue = mDefaultClearColor.rgba();
        if (mReadRequest->target() == ReadFromGPUBuffer::Target::ID) {
            clearValue = Color(UINT_NULL, Color::Format::RGBA).abgr();
        }
        bgfx::setViewClear(
            mViewId,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            clearValue);

        bgfx::setViewRect(
            mViewId, 0, 0, uint16_t(mViewport.width), uint16_t(mViewport.height));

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
        const bool solicit = mReadRequest->submit();

        // Restore view state for the main view now that the frame has been
        // submitted
        mFbh      = originalFbh;
        mOrigin   = originalOrigin;
        mViewport = originalViewport;
        mViewId   = originalViewId;

        // Restore drawers size
        DerivedRenderApp::CNV::resizeDrawers(
            derived(), mViewport.width, mViewport.height);

        return solicit;
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }

    void releaseResources()
    {
        auto& ctx = Context::instance();
        if (submitsFrame()) {
            if (ctx.isValidViewId(mViewId))
                setViewsFrameBuffer(BGFX_INVALID_HANDLE);

            if (ownsSurface() && bgfx::isValid(mFbh))
                bgfx::destroy(mFbh);
            mFbh = BGFX_INVALID_HANDLE;

            if (ctx.isValidViewId(mClearViewId))
                ctx.releaseViewId(mClearViewId);
            mClearViewId = BGFX_INVALID_VIEW;

            if (ctx.isValidViewId(mOffscreenViewId))
                ctx.releaseViewId(mOffscreenViewId);
            mOffscreenViewId = BGFX_INVALID_VIEW;

            if (ctx.isValidViewId(mViewId))
                ctx.releaseViewId(mViewId);
            mViewId = BGFX_INVALID_VIEW;
        }
        else {
            // Defer detachment, FBO destruction, and view-ID recycling until
            // the parent submits the current frame so queued draws on mViewId
            // are neither redirected to the default backbuffer nor clobbered
            // by a recycled view ID.
            bgfx::FrameBufferHandle ownedFbh = BGFX_INVALID_HANDLE;
            if (ownsSurface())
                ownedFbh = mFbh;
            if (ctx.isValidViewId(mViewId) || bgfx::isValid(ownedFbh))
                ctx.releaseViewAfterFrame(mViewId, ownedFbh);
            mFbh    = BGFX_INVALID_HANDLE;
            mViewId = BGFX_INVALID_VIEW;

            if (ctx.isValidViewId(mClearViewId))
                ctx.releaseViewAfterFrame(mClearViewId);
            mClearViewId = BGFX_INVALID_VIEW;

            if (ctx.isValidViewId(mOffscreenViewId))
                ctx.releaseViewAfterFrame(mOffscreenViewId);
            mOffscreenViewId = BGFX_INVALID_VIEW;
        }
    }
};

} // namespace vcl

#endif // VCL_BGFX_CANVAS_H
