// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_CANVAS_TARGET_H
#define VCL_RENDER_CANVAS_TARGET_H

#include <vclib/base.h>
#include <vclib/space/core/point.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <bgfx/bgfx.h>
#endif

#include <type_traits>
#include <variant>

namespace vcl {

/**
 * @brief Axis-aligned rectangle locating a canvas inside its render target, in
 * physical pixels with top-left origin `(0, 0)`.
 *
 * Throughout VCLib's render module, all drawers, editors, shaders, text
 * overlays, picking requests, and screenshots operate in canvas-local
 * coordinates `[0, width) x [0, height)` relative to this rectangle. The canvas
 * maps those local coordinates onto the target surface.
 */
struct CanvasViewport
{
    uint x      = 0;
    uint y      = 0;
    uint width  = 0;
    uint height = 0;

    Point2<uint> origin() const { return {x, y}; }

    Point2<uint> size() const { return {width, height}; }

    bool empty() const { return width == 0 || height == 0; }

    bool operator==(const CanvasViewport&) const = default;
};

/**
 * @brief Render target backed by the canvas's own window swap chain.
 *
 * A canvas targeting its own swap chain always owns frame submission (e.g.
 * calling `bgfx::frame()` in `onPaint()`).
 */
struct SwapChainTarget
{
    bool operator==(const SwapChainTarget&) const = default;
};

/**
 * @brief Render target backed by an offscreen color/depth framebuffer owned by
 * the canvas.
 *
 * Set `ownsFrame = true` (default) for standalone offscreen rendering (such as
 * headless rendering or thumbnail generation), or `ownsFrame = false` when the
 * offscreen texture is sampled inside a host's frame.
 */
struct OffscreenTarget
{
    bool ownsFrame = true;

    bool operator==(const OffscreenTarget&) const = default;
};

/**
 * @brief Render target backed by a framebuffer borrowed from a host.
 *
 * A canvas targeting a borrowed framebuffer never destroys that framebuffer and
 * never submits the frame (`ownsFrame() == false`): the host owns both the
 * surface and frame submission.
 *
 * `surfaceSize` is the full size in physical pixels of the borrowed surface
 * (used by OpenGL backends to convert the top-left `CanvasViewport` origin to
 * OpenGL's bottom-left coordinates).
 */
struct BorrowedTarget
{
    Point2<uint> surfaceSize = {0, 0};
#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::FrameBufferHandle frameBuffer = BGFX_INVALID_HANDLE;
#endif

    bool operator==(const BorrowedTarget& other) const
    {
        return surfaceSize == other.surfaceSize
#ifdef VCLIB_RENDER_BACKEND_BGFX
               && frameBuffer.idx == other.frameBuffer.idx
#endif
            ;
    }
};

/**
 * @brief Explicit render target of a canvas: its own swap chain, an offscreen
 * framebuffer/texture, or a framebuffer borrowed from a host.
 */
using CanvasTarget =
    std::variant<SwapChainTarget, OffscreenTarget, BorrowedTarget>;

/**
 * @brief Returns `true` if a canvas rendering to @p target owns frame
 * submission (e.g. calls `bgfx::frame()`), or `false` when a host owns it.
 */
inline bool canvasTargetOwnsFrame(const CanvasTarget& target)
{
    return std::visit(
        []<typename T>(const T& t) -> bool {
            if constexpr (std::is_same_v<T, SwapChainTarget>)
                return true;
            else if constexpr (std::is_same_v<T, OffscreenTarget>)
                return t.ownsFrame;
            else
                return false;
        },
        target);
}

} // namespace vcl

#endif // VCL_RENDER_CANVAS_TARGET_H
