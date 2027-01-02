// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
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
    // where the drawers draw: an area of a frame buffer
    struct Target
    {
        bgfx::ViewId            viewId      = BGFX_INVALID_VIEW;
        bgfx::FrameBufferHandle frameBuffer = BGFX_INVALID_HANDLE;
        CanvasRect              area;
    };

    SurfaceBGFX mOwnSurface;
    bool        mHasParent = false;
    Target      mTarget;
    Color       mClearColor = Color::Black;
    Reads       mReads;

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

        auto& ctx      = Context::instance(winId, displayId, windowType);
        mTarget.viewId = ctx.requestViewId();
        onResize(width, height);
    }

    ~CanvasBGFX() { onClose(); }

    Point2<uint> size() const { return mTarget.area.size(); }

    bgfx::ViewId viewId() const { return mTarget.viewId; }

    bgfx::FrameBufferHandle frameBuffer() const { return mTarget.frameBuffer; }

    CanvasRect frameBufferRect() const { return mTarget.area; }

    void setDefaultClearColor(const Color& color) { mClearColor = color; }

    void setParentSurface(const ParentSurface& surface)
    {
        // from now on the canvas doesn't use the surface of its own
        const bgfx::FrameBufferHandle own = mOwnSurface.release();
        mOwnSurface                       = SurfaceBGFX();
        mHasParent                        = true;
        mTarget.frameBuffer               = surface.frameBuffer;
        mTarget.area = surface.area.clippedTo(surface.size);
        bgfx::setViewFrameBuffer(mTarget.viewId, mTarget.frameBuffer);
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
        ctx.releaseViewId(std::exchange(mTarget.viewId, BGFX_INVALID_VIEW));

        const bgfx::FrameBufferHandle own = mOwnSurface.release();
        if (bgfx::isValid(own))
            bgfx::destroy(own);

        // the native window must live until bgfx has stopped using it
        if (!mHasParent) {
            for (int i = 0; i < 3; ++i)
                ctx.submitFrame();
        }
    }

    void onSurfaceHidden()
    {
        if (mHasParent)
            return;
        bgfx::setViewFrameBuffer(mTarget.viewId, BGFX_INVALID_HANDLE);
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
        // A window without size (minimized) is painted all the same: its event
        // loop may wait only in bgfx::frame().
        if (mOwnSurface.isHidden() ||
            (mTarget.area.empty() && !mOwnSurface.isWindow()))
            return;

        // what has been read in the frames that the parent has submitted
        if (mHasParent)
            completeReads();
        const bool reading = mReads.isPending() && drawReadRequest();

        clearTarget(mClearColor);
        DerivedRenderApp::CNV::draw(derived());
        DerivedRenderApp::CNV::postDraw(derived());

        if (!mHasParent) {
            Context::instance().submitFrame();
            completeReads();
        }
        else if (reading) {
            derived()->update();
        }
    }

    bool onReadDepth(const Point2i& point, CallbackReadBuffer callback)
    {
        return mReads.request(
            Reads::Target::DEPTH,
            size(),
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
            size(),
            Color::White, // UINT_NULL
            point,
            std::move(callback),
            radius);
    }

    bool onScreenshot(CallbackImage callback, uint multiplier)
    {
        return mReads.requestImage(
            size() * multiplier, mClearColor, std::move(callback));
    }

private:
    // sets the view to draw on the target, after clearing it
    void clearTarget(const Color& color)
    {
        const auto& [view, fbh, area] = mTarget;
        bgfx::setViewFrameBuffer(view, fbh);
        bgfx::setViewRect(view, area.x, area.y, area.width, area.height);
        bgfx::setViewClear(
            view,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            color.rgba());
        bgfx::touch(view);
    }

    // the data comes some frames after the request
    void completeReads()
    {
        if (mReads.complete(Context::instance().lastFrame()))
            derived()->update();
    }

    // draws the content of the canvas in the frame buffer of the request
    bool drawReadRequest()
    {
        const auto&  request = mReads.current();
        const Target read    = {
            mReads.begin(),
            request.frameBuffer(),
            {0, 0, request.size().x(), request.size().y()}
        };
        const bool   isId   = request.target() == Reads::Target::ID;
        const Target canvas = std::exchange(mTarget, read);

        resizeDrawers();
        clearTarget(isId ? Color(Color::White) : mClearColor);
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
        DerivedRenderApp::CNV::resizeDrawers(derived(), size().x(), size().y());
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl

#endif // VCL_BGFX_CANVAS_H
