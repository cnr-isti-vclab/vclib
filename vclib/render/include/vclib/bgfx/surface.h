// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_SURFACE_H
#define VCL_BGFX_SURFACE_H

#include <vclib/bgfx/context.h>

#include <vclib/base.h>
#include <vclib/space/core/point.h>

#include <utility>

namespace vcl {

/**
 * @brief A surface where bgfx can draw, with its frame buffer: a native window
 * or, without a window, an offscreen image.
 */
class SurfaceBGFX
{
    void* mWinId = nullptr;

    // invalid for the default window of the context, that has none
    bgfx::FrameBufferHandle mFbh    = BGFX_INVALID_HANDLE;
    bool                    mHidden = false;

public:
    explicit SurfaceBGFX(void* winId = nullptr) : mWinId(winId) {}

    bool isWindow() const { return mWinId != nullptr; }

    bool isHidden() const { return mHidden; }

    bgfx::FrameBufferHandle frameBuffer() const { return mFbh; }

    /**
     * @brief Creates the frame buffer, or gives it a new size. A hidden window
     * and an image without size have none.
     */
    void resize(const Point2<uint>& size, bgfx::ViewId viewId)
    {
        if (mHidden || (!isWindow() && (size.x() == 0 || size.y() == 0)))
            return;

        if (isWindow() && bgfx::isValid(mFbh)) {
            // Recreating a swapchain in the same frame can cause bgfx to
            // destroy the old native surface before its queued destruction.
            bgfx::SwapChain swapChain;
            swapChain.nwh                = mWinId;
            swapChain.width              = size.x();
            swapChain.height             = size.y();
            swapChain.formatColor        = Context::DEFAULT_COLOR_FORMAT;
            swapChain.formatDepthStencil = Context::defaultDepthFormat();
            bgfx::updateSwapChain(mFbh, swapChain);
            bgfx::touch(viewId);
            return;
        }

        const bgfx::FrameBufferHandle old = release();
        mFbh = Context::instance().createFramebufferAndInitView(
            mWinId, viewId, size.x(), size.y());
        if (bgfx::isValid(old))
            bgfx::destroy(old);
    }

    /**
     * @brief Destroys the frame buffer of a window that is going to be hidden:
     * the native surface may be destroyed (e.g. by Qt).
     */
    void hide()
    {
        if (!isWindow() || !bgfx::isValid(mFbh))
            return;

        mHidden = true;
        bgfx::destroy(release());
        Context::instance().submitFrame();
        Context::instance().submitFrame();
    }

    /**
     * @brief Tells that the window is shown again, maybe with another native
     * handle. The frame buffer is created by the next resize().
     */
    void show(void* winId)
    {
        if (winId != nullptr)
            mWinId = winId;
        mHidden = false;
    }

    /**
     * @brief Returns the frame buffer, that must be destroyed by the caller.
     */
    bgfx::FrameBufferHandle release()
    {
        return std::exchange(mFbh, BGFX_INVALID_HANDLE);
    }
};

} // namespace vcl

#endif // VCL_BGFX_SURFACE_H
