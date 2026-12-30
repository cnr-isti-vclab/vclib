// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_CANVAS_H
#define VCL_BGFX_CANVAS_H

#include <vclib/base.h>
#include <vclib/bgfx/canvas_reads.h>
#include <vclib/bgfx/context.h>
#include <vclib/render/canvas_surface.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/input.h>
#include <vclib/render/read_buffer_types.h>

#include <stdexcept>
#include <utility>

namespace vcl {

/**
 * @brief The Canvas class describes a canvas on which bgfx can draw.
 */
// TODO: write documentation here
template<typename DerivedRenderApp>
class CanvasBGFX
{
    using Reads = detail::CanvasReadsBGFX;

public:
    using CallbackReadBuffer = ReadBufferTypes::CallbackReadBuffer;
    using CallbackImage      = ReadBufferTypes::CallbackImage;

    static constexpr bool NEEDS_NATIVE_WINDOW_HANDLE = true;

private:
    void* mWinId = nullptr;

    // frame buffer for drawing the canvas
    // BGFX_INVALID_HANDLE represents the default frame buffer of the window
    bgfx::ViewId            mViewId      = BGFX_INVALID_VIEW;
    bgfx::ViewId            mClearViewId = BGFX_INVALID_VIEW;
    bgfx::FrameBufferHandle mFbh         = BGFX_INVALID_HANDLE;

    // surface and viewport of the canvas
    CanvasSurface  mSurface;
    CanvasViewport mViewport;
    // where the canvas is in the frame buffer mFbh
    CanvasRect     mArea;
    bool           mSurfaceSuspended = false;

    vcl::Color mDefaultClearColor = vcl::Color::Black;

    Reads mReads;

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

    Point2<uint> size() const { return mArea.size(); }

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
        return {mArea.x + rect.x, mArea.y + rect.y, rect.width, rect.height};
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

        if (surface.isWindow()) {
            throw std::runtime_error(
                "CanvasBGFX: a canvas cannot be moved to a window.");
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
        mSurface          = surface;
        mSurfaceSuspended = false;

        if (mSurface.isParent()) {
            mArea = mSurface.area();
            mFbh  = mSurface.parentFrameBuffer();
            if (validView)
                setViewsFrameBuffer(mFbh);
        }
        else {
            // the image has the size of the canvas, until it is resized
            mArea = {0, 0, mArea.width, mArea.height};
            if (validView)
                updateOffscreenFramebuffer();
        }
    }

    void onFrameSubmitted(uint32_t frame)
    {
        Context::instance().releaseWaitingResources(frame);
        if (mReads.onFrameSubmitted(frame))
            derived()->update(); // the data comes with the next frames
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
        if (!Context::isInitialized() || mViewId == BGFX_INVALID_VIEW)
            return;

        // The context keeps what the current frame, and a read, are using until
        // they are finished, whoever submits the frames.
        auto& ctx = Context::instance();
        mReads.close();

        bgfx::FrameBufferHandle ownFbh = BGFX_INVALID_HANDLE;
        if (ownsSurface())
            ownFbh = mFbh;
        mFbh = BGFX_INVALID_HANDLE;
        ctx.releaseViewAfterFrame(
            std::exchange(mClearViewId, BGFX_INVALID_VIEW));
        ctx.releaseViewAfterFrame(
            std::exchange(mViewId, BGFX_INVALID_VIEW), ownFbh);

        // the native window must live until bgfx has stopped using it
        if (submitsFrame()) {
            for (int i = 0; i < 3; ++i)
                ctx.releaseWaitingResources(bgfx::frame());
        }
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
        // on the surface of the parent, the size is the one of the area
        if (!ownsSurface())
            return;

        mArea = {0, 0, width, height};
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

        const bool reading = mReads.isPending() && drawReadRequest();

        // a view clears only its rectangle: what is outside the viewport is
        // cleared by another view
        if (mViewport != whole)
            clearView(mClearViewId, whole, Color::Black);
        clearView(mViewId, mViewport, mDefaultClearColor);

        // ask the derived frame to draw all the drawer objects:
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if (submitsFrame())
            onFrameSubmitted(bgfx::frame());
        else if (reading) // the parent must submit other frames
            derived()->update();
    }

    bool onReadDepth(const Point2i& point, CallbackReadBuffer callback)
    {
        return mReads.request(
            Reads::Target::DEPTH,
            mViewport.size(),
            mDefaultClearColor,
            point,
            std::move(callback));
    }

    bool onReadId(
        const Point2i&     point,
        CallbackReadBuffer callback,
        uint               radius)
    {
        return mReads.request(
            Reads::Target::ID,
            mViewport.size(),
            Color::White, // UINT_NULL
            point,
            std::move(callback),
            radius);
    }

    bool onScreenshot(CallbackImage callback, uint multiplier)
    {
        return mReads.requestImage(
            mViewport.size() * multiplier,
            mDefaultClearColor,
            std::move(callback));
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

    // gives the size of the canvas to the window or to the image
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
            swapChain.width              = mArea.width;
            swapChain.height             = mArea.height;
            swapChain.formatColor        = Context::DEFAULT_COLOR_FORMAT;
            swapChain.formatDepthStencil = Context::defaultDepthFormat();
            bgfx::updateSwapChain(mFbh, swapChain);
            bgfx::touch(mViewId);
        }
        else {
            mFbh = ctx.createFramebufferAndInitView(
                mWinId,
                mViewId,
                mArea.width,
                mArea.height,
                true,
                mDefaultClearColor.rgba());
        }
        // the canvas framebuffer is non valid for the default window
        assert(ctx.isDefaultWindow(mWinId) == !bgfx::isValid(mFbh));
    }

    void updateOffscreenFramebuffer()
    {
        assert(mSurface.isOffscreen());

        if (mArea.empty())
            return;

        const bgfx::FrameBufferHandle oldFbh = mFbh;

        mFbh = Context::instance().createOffscreenFramebuffer(
            mArea.width, mArea.height);
        assert(bgfx::isValid(mFbh));

        setViewsFrameBuffer(mFbh);
        if (bgfx::isValid(oldFbh))
            bgfx::destroy(oldFbh);
    }

    // draws the content of the viewport in the frame buffer of the request
    bool drawReadRequest()
    {
        const auto&        request  = mReads.current();
        const Point2<uint> readSize = request.size();
        const bool         isId     = request.target() == Reads::Target::ID;

        const auto viewId = std::exchange(mViewId, mReads.begin());
        const auto fbh    = std::exchange(mFbh, request.frameBuffer());
        const auto area =
            std::exchange(mArea, {0, 0, mArea.width, mArea.height});
        const auto viewport =
            std::exchange(mViewport, {0, 0, readSize.x(), readSize.y()});

        resizeDrawers();
        clearView(
            mViewId,
            mViewport,
            isId ? Color(Color::White) : mDefaultClearColor);
        if (isId)
            DerivedRenderApp::CNV::drawId(derived());
        else
            DerivedRenderApp::CNV::drawContent(derived());
        const bool submitted = mReads.submit();

        mViewId   = viewId;
        mFbh      = fbh;
        mArea     = area;
        mViewport = viewport;
        resizeDrawers();
        return submitted;
    }

    void resizeDrawers()
    {
        DerivedRenderApp::CNV::resizeDrawers(
            derived(), mViewport.width, mViewport.height);
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl

#endif // VCL_BGFX_CANVAS_H
