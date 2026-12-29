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
#include <vclib/render/canvas_target.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/input.h>
#include <vclib/render/read_buffer_types.h>

#include <algorithm>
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
    bgfx::ViewId            mOffscreenViewId = BGFX_INVALID_VIEW;
    bgfx::FrameBufferHandle mFbh             = BGFX_INVALID_HANDLE;

    // target and viewport of the canvas
    CanvasTarget   mTarget;
    CanvasViewport mViewport;
    Point2<uint>   mSurfaceSize      = {0, 0};
    Point2<uint>   mSwapChainSize    = {0, 0};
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
            mTarget(
                winId != nullptr ? CanvasTarget(SwapChainTarget {}) :
                                   CanvasTarget(OffscreenTarget {true}))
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

    Point2<uint> size() const { return mViewport.size(); }

    CanvasViewport viewport() const { return mViewport; }

    const CanvasTarget& target() const { return mTarget; }

    bool ownsFrame() const { return canvasTargetOwnsFrame(mTarget); }

    bgfx::ViewId viewId() const { return mViewId; }

    bgfx::FrameBufferHandle frameBuffer() const { return mFbh; }

    /**
     * @brief Returns the color attachment texture when targeting an
     * `OffscreenTarget` with a valid framebuffer, or `BGFX_INVALID_HANDLE`
     * otherwise.
     */
    bgfx::TextureHandle colorTexture() const
    {
        if (std::holds_alternative<OffscreenTarget>(mTarget) &&
            bgfx::isValid(mFbh)) {
            return bgfx::getTexture(mFbh, 0);
        }
        return BGFX_INVALID_HANDLE;
    }

    void setViewport(const CanvasViewport& vp)
    {
        mViewport = vp;

        if (std::holds_alternative<OffscreenTarget>(mTarget) && !vp.empty()) {
            if (vp.x == 0 && vp.y == 0) {
                recreateOffscreenFramebuffer(vp.width, vp.height);
            }
            else if (
                !bgfx::isValid(mFbh) ||
                mSurfaceSize.x() < vp.x + vp.width ||
                mSurfaceSize.y() < vp.y + vp.height) {
                recreateOffscreenFramebuffer(
                    std::max(mSurfaceSize.x(), vp.x + vp.width),
                    std::max(mSurfaceSize.y(), vp.y + vp.height));
            }
        }

        if (Context::isInitialized() &&
            Context::instance().isValidViewId(mViewId)) {
            bgfx::setViewRect(
                mViewId,
                int16_t(mViewport.x),
                int16_t(mViewport.y),
                uint16_t(mViewport.width),
                uint16_t(mViewport.height));
        }
    }

    void setTarget(const CanvasTarget& target)
    {
        if (mTarget == target)
            return;

        if (std::holds_alternative<SwapChainTarget>(target) &&
            mWinId == nullptr) {
            throw std::runtime_error(
                "CanvasBGFX: SwapChainTarget requires a native window handle.");
        }

        // Switching only OffscreenTarget::ownsFrame keeps the existing FBO.
        if (std::holds_alternative<OffscreenTarget>(mTarget) &&
            std::holds_alternative<OffscreenTarget>(target)) {
            mTarget = target;
            if (!mViewport.empty() && !bgfx::isValid(mFbh)) {
                recreateOffscreenFramebuffer(
                    mViewport.x + mViewport.width,
                    mViewport.y + mViewport.height);
            }
            return;
        }

        const bool ctxInitialized = Context::isInitialized();
        const bool validView =
            ctxInitialized && Context::instance().isValidViewId(mViewId);

        // Release any framebuffer owned by the previous target.
        if (ownsFrameBuffer() && bgfx::isValid(mFbh)) {
            if (validView)
                bgfx::setViewFrameBuffer(mViewId, BGFX_INVALID_HANDLE);
            if (ctxInitialized)
                bgfx::destroy(mFbh);
        }

        mFbh              = BGFX_INVALID_HANDLE;
        mTarget           = target;
        mSurfaceSuspended = false;

        if (!ctxInitialized || !validView) {
            if (const auto* bt = std::get_if<BorrowedTarget>(&mTarget)) {
                mFbh         = bt->frameBuffer;
                mSurfaceSize = bt->surfaceSize;
            }
            else {
                mSurfaceSize = {0, 0};
            }
            return;
        }

        if (const auto* bt = std::get_if<BorrowedTarget>(&mTarget)) {
            mFbh         = bt->frameBuffer;
            mSurfaceSize = bt->surfaceSize;
            bgfx::setViewFrameBuffer(mViewId, mFbh);
            bgfx::setViewRect(
                mViewId,
                int16_t(mViewport.x),
                int16_t(mViewport.y),
                uint16_t(mViewport.width),
                uint16_t(mViewport.height));
        }
        else if (std::holds_alternative<OffscreenTarget>(mTarget)) {
            mSurfaceSize = {0, 0};
            if (!mViewport.empty()) {
                recreateOffscreenFramebuffer(
                    mViewport.x + mViewport.width,
                    mViewport.y + mViewport.height);
            }
        }
        else {
            // SwapChainTarget
            const uint swapW =
                mSwapChainSize.x() > 0 ? mSwapChainSize.x() : mViewport.width;
            const uint swapH =
                mSwapChainSize.y() > 0 ? mSwapChainSize.y() : mViewport.height;
            updateSwapChain(swapW, swapH);
        }
    }

    void onFrameSubmitted(uint32_t frame)
    {
        mCurrFrame = frame;

        if (Context::isInitialized())
            Context::instance().collectRetiredResources(mCurrFrame);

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
            (ownsFrameBuffer() && bgfx::isValid(mFbh)) ||
            Context::instance().isValidViewId(mViewId) ||
            Context::instance().isValidViewId(mOffscreenViewId);

        if (hadResources)
            releaseResources();

        if (ownsFrame()) {
            if (hadResources || hadSubmittedRead) {
                // Wait for the render thread to process deferred destruction
                // and to complete a submitted read, which writes into
                // mReadRequest
                bgfx::frame();
                bgfx::frame();
            }
        }
        else if (hadSubmittedRead) {
            // Never call bgfx::frame() from a non-frame-owning canvas: hand
            // the in-flight readback to the context so its CPU buffer stays
            // alive until the host advances enough frames (or until context
            // shutdown).
            mReadRequest->clearCallback();
            Context::instance().retireReadback(
                std::make_unique<ReadFromGPUBuffer>(std::move(*mReadRequest)));
        }
        mReadRequest = std::nullopt;
    }

    void onSurfaceHidden()
    {
        if (!std::holds_alternative<SwapChainTarget>(mTarget))
            return;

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
        if (winId != nullptr)
            mWinId = winId;

        if (!std::holds_alternative<SwapChainTarget>(mTarget))
            return;

        if (mSurfaceSuspended) {
            mSurfaceSuspended = false;
            updateSwapChain(mSwapChainSize.x(), mSwapChainSize.y());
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
        mViewport = {0, 0, width, height};
        if (mWinId != nullptr)
            mSwapChainSize = {width, height};

        if (std::holds_alternative<SwapChainTarget>(mTarget)) {
            updateSwapChain(width, height);
        }
        else if (std::holds_alternative<OffscreenTarget>(mTarget)) {
            recreateOffscreenFramebuffer(width, height);
        }
        else {
            // BorrowedTarget: host owns the framebuffer; only update viewport.
            if (Context::isInitialized() &&
                Context::instance().isValidViewId(mViewId)) {
                bgfx::setViewRect(
                    mViewId,
                    int16_t(mViewport.x),
                    int16_t(mViewport.y),
                    uint16_t(mViewport.width),
                    uint16_t(mViewport.height));
            }
        }
    }

    /**
     * @brief Automatically called by the DerivedRenderApp when the window asks
     * to repaint.
     */
    void onPaint()
    {
        if (mSurfaceSuspended || mViewport.empty())
            return;

        if (std::holds_alternative<OffscreenTarget>(mTarget) &&
            !bgfx::isValid(mFbh)) {
            recreateOffscreenFramebuffer(
                std::max(mSurfaceSize.x(), mViewport.x + mViewport.width),
                std::max(mSurfaceSize.y(), mViewport.y + mViewport.height));
        }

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
        bgfx::setViewRect(
            mViewId,
            int16_t(mViewport.x),
            int16_t(mViewport.y),
            uint16_t(mViewport.width),
            uint16_t(mViewport.height));

        // ask the derived frame to draw all the drawer objects:
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if (ownsFrame()) {
            mCurrFrame = bgfx::frame();
            onFrameSubmitted(mCurrFrame);
        }
        else if (solicit) {
            // solicit new frame from host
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
    bool ownsFrameBuffer() const
    {
        return !std::holds_alternative<BorrowedTarget>(mTarget);
    }

    void updateSwapChain(uint width, uint height)
    {
        assert(std::holds_alternative<SwapChainTarget>(mTarget));
        assert(mWinId != nullptr);

        mSwapChainSize = {width, height};
        mSurfaceSize   = {width, height};
        if (mSurfaceSuspended)
            return;

        auto& ctx = Context::instance();
        if (bgfx::isValid(mFbh)) {
            // Recreating a swapchain in the same frame can cause bgfx to
            // destroy the old native surface before its queued destruction.
            bgfx::SwapChain swapChain;
            swapChain.nwh                = mWinId;
            swapChain.width              = width;
            swapChain.height             = height;
            swapChain.formatColor        = Context::DEFAULT_COLOR_FORMAT;
            swapChain.formatDepthStencil = Context::defaultDepthFormat();
            bgfx::updateSwapChain(mFbh, swapChain);
            bgfx::setViewRect(
                mViewId,
                int16_t(mViewport.x),
                int16_t(mViewport.y),
                uint16_t(mViewport.width),
                uint16_t(mViewport.height));
            bgfx::touch(mViewId);
        }
        else {
            mFbh = ctx.createFramebufferAndInitView(
                mWinId,
                mViewId,
                width,
                height,
                true,
                mDefaultClearColor.rgba());
            bgfx::setViewRect(
                mViewId,
                int16_t(mViewport.x),
                int16_t(mViewport.y),
                uint16_t(mViewport.width),
                uint16_t(mViewport.height));
        }
        // the canvas framebuffer is non valid for the default window
        assert(ctx.isDefaultWindow(mWinId) == !bgfx::isValid(mFbh));
    }

    void recreateOffscreenFramebuffer(uint width, uint height)
    {
        assert(std::holds_alternative<OffscreenTarget>(mTarget));

        if (width == 0 || height == 0)
            return;

        if (bgfx::isValid(mFbh) && mSurfaceSize == Point2<uint>(width, height))
            return;

        auto& ctx = Context::instance();
        if (bgfx::isValid(mFbh)) {
            if (ctx.isValidViewId(mViewId))
                bgfx::setViewFrameBuffer(mViewId, BGFX_INVALID_HANDLE);
            bgfx::destroy(mFbh);
            mFbh = BGFX_INVALID_HANDLE;
        }

        mFbh =
            ctx.createOffscreenFramebuffer(uint16_t(width), uint16_t(height));
        assert(bgfx::isValid(mFbh));
        mSurfaceSize = {width, height};

        if (ctx.isValidViewId(mViewId)) {
            bgfx::setViewFrameBuffer(mViewId, mFbh);
            bgfx::setViewClear(
                mViewId,
                BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
                mDefaultClearColor.rgba());
            bgfx::setViewRect(
                mViewId,
                int16_t(mViewport.x),
                int16_t(mViewport.y),
                uint16_t(mViewport.width),
                uint16_t(mViewport.height));
        }
    }

    // draw offscreen frame
    bool offscreenFrame()
    {
        assert(mReadRequest != std::nullopt && mReadRequest->isPending());

        const CanvasViewport originalViewport = mViewport;
        const auto           originalFbh      = mFbh;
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
        if (ownsFrame()) {
            if (ctx.isValidViewId(mViewId))
                bgfx::setViewFrameBuffer(mViewId, BGFX_INVALID_HANDLE);

            if (ownsFrameBuffer() && bgfx::isValid(mFbh))
                bgfx::destroy(mFbh);
            mFbh = BGFX_INVALID_HANDLE;

            if (ctx.isValidViewId(mOffscreenViewId))
                ctx.releaseViewId(mOffscreenViewId);
            mOffscreenViewId = BGFX_INVALID_VIEW;

            if (ctx.isValidViewId(mViewId))
                ctx.releaseViewId(mViewId);
            mViewId = BGFX_INVALID_VIEW;
        }
        else {
            // Defer detachment, FBO destruction, and view-ID recycling until
            // the host submits the current frame so queued draws on mViewId
            // are neither redirected to the default backbuffer nor clobbered
            // by a recycled view ID.
            bgfx::FrameBufferHandle ownedFbh = BGFX_INVALID_HANDLE;
            if (ownsFrameBuffer())
                ownedFbh = mFbh;
            if (ctx.isValidViewId(mViewId) || bgfx::isValid(ownedFbh))
                ctx.retireView(mViewId, ownedFbh);
            mFbh    = BGFX_INVALID_HANDLE;
            mViewId = BGFX_INVALID_VIEW;

            if (ctx.isValidViewId(mOffscreenViewId))
                ctx.retireView(mOffscreenViewId);
            mOffscreenViewId = BGFX_INVALID_VIEW;
        }
    }
};

} // namespace vcl

#endif // VCL_BGFX_CANVAS_H
