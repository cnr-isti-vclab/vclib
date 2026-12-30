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
#include <vclib/bgfx/surface.h>
#include <vclib/render/canvas_surface.h>
#include <vclib/render/concepts/render_app.h>
#include <vclib/render/input.h>
#include <vclib/render/read_buffer_types.h>

#include <utility>

namespace vcl {

/**
 * @brief The canvas for bgfx (see CanvasConcept).
 *
 * It draws on a surface of its own, a window or an offscreen image, or on an
 * area of the surface of its parent.
 */
template<typename DerivedRenderApp>
class CanvasBGFX
{
    using Reads = detail::CanvasReadsBGFX;

public:
    using CallbackReadBuffer = ReadBufferTypes::CallbackReadBuffer;
    using CallbackImage      = ReadBufferTypes::CallbackImage;

    static constexpr bool NEEDS_NATIVE_WINDOW_HANDLE = true;

private:
    // where the drawers draw
    struct Target
    {
        bgfx::ViewId            viewId      = BGFX_INVALID_VIEW;
        bgfx::FrameBufferHandle frameBuffer = BGFX_INVALID_HANDLE;
        CanvasRect              area; // of the frame buffer: the canvas
        CanvasViewport          viewport;
    };

    SurfaceBGFX  mOwnSurface;
    bool         mHasParent = false;
    Target       mTarget;
    bgfx::ViewId mClearViewId = BGFX_INVALID_VIEW;
    Color        mClearColor  = Color::Black;
    Reads        mReads;

public:
    CanvasBGFX(
        void*                  winId,
        uint                   width,
        uint                   height,
        void*                  displayId  = nullptr,
        NativeWindowHandleType windowType = NativeWindowHandleType::DEFAULT) :
            mOwnSurface(winId)
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");

        // the views are drawn in the order they are requested
        auto& ctx        = Context::instance(winId, displayId, windowType);
        mClearViewId     = ctx.requestViewId();
        mTarget.viewId   = ctx.requestViewId();
        mTarget.viewport = {0, 0, width, height};
        onResize(width, height);
    }

    ~CanvasBGFX() { onClose(); }

    Point2<uint> size() const { return mTarget.area.size(); }

    CanvasViewport viewport() const { return mTarget.viewport; }

    bgfx::ViewId viewId() const { return mTarget.viewId; }

    bgfx::FrameBufferHandle frameBuffer() const { return mTarget.frameBuffer; }

    CanvasRect frameBufferRect(const CanvasRect& rect) const
    {
        const CanvasRect& area = mTarget.area;
        return {area.x + rect.x, area.y + rect.y, rect.width, rect.height};
    }

    void setViewport(const CanvasViewport& vp) { mTarget.viewport = vp; }

    void setDefaultClearColor(const Color& color) { mClearColor = color; }

    void setParentSurface(const ParentSurface& surface)
    {
        // from now on the canvas doesn't use the surface of its own
        const bgfx::FrameBufferHandle own = mOwnSurface.release();
        mOwnSurface                       = SurfaceBGFX();
        mHasParent                        = true;
        mTarget.frameBuffer               = surface.frameBuffer;
        mTarget.area = surface.area.clippedTo(surface.size);
        bindViews(mTarget.frameBuffer);
        if (bgfx::isValid(own))
            bgfx::destroy(own);
    }

    void onInit() {}

    void onClose()
    {
        if (!Context::isInitialized() || mTarget.viewId == BGFX_INVALID_VIEW)
            return;

        auto& ctx = Context::instance();
        mReads.close();
        ctx.releaseViewAfterFrame(
            std::exchange(mTarget.viewId, BGFX_INVALID_VIEW),
            mOwnSurface.release());
        ctx.releaseViewAfterFrame(
            std::exchange(mClearViewId, BGFX_INVALID_VIEW));

        // the native window must live until bgfx has stopped using it
        if (!mHasParent) {
            for (int i = 0; i < 3; ++i)
                ctx.releaseWaitingResources(bgfx::frame());
        }
    }

    void onSurfaceHidden()
    {
        if (mHasParent)
            return;
        bindViews(BGFX_INVALID_HANDLE);
        mOwnSurface.hide();
        mTarget.frameBuffer = mOwnSurface.frameBuffer();
    }

    void onSurfaceShown(void* winId)
    {
        if (mHasParent)
            return;
        const bool wasHidden = mOwnSurface.isHidden();
        mOwnSurface.show(winId);
        if (wasHidden)
            onResize(size().x(), size().y());
    }

    void onResize(uint width, uint height)
    {
        if (mHasParent) // the parent decides the size
            return;
        mTarget.area = {0, 0, width, height};
        mOwnSurface.resize(size(), mTarget.viewId);
        mTarget.frameBuffer = mOwnSurface.frameBuffer();
    }

    void onPaint()
    {
        const CanvasRect whole = {0, 0, size().x(), size().y()};

        // A window without size (minimized) is painted all the same: its event
        // loop may wait only in bgfx::frame().
        if (mOwnSurface.isHidden() ||
            (whole.empty() && !mOwnSurface.isWindow()))
            return;

        const bool reading = mReads.isPending() && drawReadRequest();

        // a view clears only its rectangle: what is outside the viewport is
        // cleared by another view
        if (mTarget.viewport != whole)
            clearView(mClearViewId, whole, Color::Black);
        clearView(mTarget.viewId, mTarget.viewport, mClearColor);

        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if (!mHasParent)
            onFrameSubmitted(bgfx::frame());
        else if (reading) // the parent must submit other frames
            derived()->update();
    }

    void onFrameSubmitted(uint32_t frame)
    {
        Context::instance().releaseWaitingResources(frame);
        if (mReads.onFrameSubmitted(frame))
            derived()->update(); // the data comes with the next frames
    }

    bool onReadDepth(const Point2i& point, CallbackReadBuffer callback)
    {
        return mReads.request(
            Reads::Target::DEPTH,
            mTarget.viewport.size(),
            mClearColor,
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
            mTarget.viewport.size(),
            Color::White, // UINT_NULL
            point,
            std::move(callback),
            radius);
    }

    bool onScreenshot(CallbackImage callback, uint multiplier)
    {
        return mReads.requestImage(
            mTarget.viewport.size() * multiplier,
            mClearColor,
            std::move(callback));
    }

private:
    void bindViews(bgfx::FrameBufferHandle fbh)
    {
        bgfx::setViewFrameBuffer(mClearViewId, fbh);
        bgfx::setViewFrameBuffer(mTarget.viewId, fbh);
    }

    // sets the view to draw in a rectangle of the canvas, after clearing it
    void clearView(
        bgfx::ViewId      view,
        const CanvasRect& rect,
        const Color&      color)
    {
        const CanvasRect r = frameBufferRect(rect);
        bgfx::setViewFrameBuffer(view, mTarget.frameBuffer);
        bgfx::setViewRect(view, r.x, r.y, r.width, r.height);
        // bgfx would clear a pixel also if the rectangle is empty
        bgfx::setViewClear(
            view,
            rect.empty() ?
                BGFX_CLEAR_NONE :
                BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            color.rgba());
        bgfx::touch(view);
    }

    // draws the content of the viewport in the frame buffer of the request
    bool drawReadRequest()
    {
        const auto&  request = mReads.current();
        const Target read    = {
            mReads.begin(),
            request.frameBuffer(),
            {0, 0, size().x(),         size().y()        },
            {0, 0, request.size().x(), request.size().y()}
        };
        const bool   isId   = request.target() == Reads::Target::ID;
        const Target canvas = std::exchange(mTarget, read);

        resizeDrawers();
        clearView(
            read.viewId,
            read.viewport,
            isId ? Color(Color::White) : mClearColor);
        if (isId)
            DerivedRenderApp::CNV::drawId(derived());
        else
            DerivedRenderApp::CNV::drawContent(derived());
        const bool submitted = mReads.submit();

        mTarget = canvas;
        resizeDrawers();
        return submitted;
    }

    void resizeDrawers()
    {
        DerivedRenderApp::CNV::resizeDrawers(
            derived(), mTarget.viewport.width, mTarget.viewport.height);
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl

#endif // VCL_BGFX_CANVAS_H
