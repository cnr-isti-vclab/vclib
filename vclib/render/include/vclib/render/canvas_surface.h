// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_CANVAS_SURFACE_H
#define VCL_RENDER_CANVAS_SURFACE_H

#include <vclib/base.h>
#include <vclib/space/core/point.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <bgfx/bgfx.h>
#endif

#include <algorithm>
#include <type_traits>
#include <variant>

namespace vcl {

/**
 * @brief The rectangle of a canvas where its drawers draw, in physical pixels
 * from the top left corner of the canvas.
 *
 * There are two systems of coordinates:
 * - the canvas coordinates are global: the canvas is the whole surface, e.g. of
 *   a window. The viewport is given in them;
 * - the viewport coordinates are local, `[0, width) x [0, height)`. Drawers,
 *   editors, shaders, text overlays, picking requests, mouse events and
 *   screenshots use them, and never need the position of the viewport.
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

    /**
     * @brief Returns true if the point, in viewport coordinates, is in the
     * viewport or on its border.
     */
    bool contains(const Point2d& point) const
    {
        return !empty() && point.x() >= 0 && point.y() >= 0 &&
               point.x() <= width && point.y() <= height;
    }

    /**
     * @brief Returns the part of the viewport inside a canvas of the given
     * size, `{0, 0, 0, 0}` if there is none.
     */
    CanvasViewport clippedTo(const Point2<uint>& canvasSize) const
    {
        if (empty() || x >= canvasSize.x() || y >= canvasSize.y())
            return {};

        return {
            x,
            y,
            std::min(width, canvasSize.x() - x),
            std::min(height, canvasSize.y() - y)};
    }

    bool operator==(const CanvasViewport&) const = default;
};

/**
 * @brief The canvas is its own window: the viewer covers the whole window, and
 * the canvas submits its frames.
 */
struct WindowSurface
{
    bool operator==(const WindowSurface&) const = default;
};

/**
 * @brief The canvas is an offscreen image of its own, that no window shows by
 * itself.
 *
 * - without a parent (e.g. headless rendering, thumbnails), the canvas submits
 *   its frames: `submitsFrame = true`, the default;
 * - with a parent that shows the image (e.g. in a floating panel), the image is
 *   a part of the frame of the parent: `submitsFrame = false`.
 */
struct OffscreenSurface
{
    bool submitsFrame = true;

    bool operator==(const OffscreenSurface&) const = default;
};

/**
 * @brief The canvas is the surface of its parent, that other canvases may
 * share: each one draws in its CanvasViewport.
 *
 * The parent clears its surface before the canvases draw, destroys it, and
 * submits the frame: the canvas does none of them. With bgfx, the view that
 * clears the surface must have a lower id than the views of the canvases.
 *
 * `size` is the size of the whole surface, in physical pixels: it is the size
 * of the canvas.
 */
struct ParentSurface
{
    Point2<uint> size = {0, 0};
#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::FrameBufferHandle frameBuffer = BGFX_INVALID_HANDLE;
#endif

    bool operator==(const ParentSurface& other) const
    {
        return size == other.size
#ifdef VCLIB_RENDER_BACKEND_BGFX
               && frameBuffer.idx == other.frameBuffer.idx
#endif
            ;
    }
};

/**
 * @brief What a canvas draws on: its own window, an offscreen image of its own,
 * or the surface of its parent.
 *
 * The parent of a canvas is the window that contains the viewer together with
 * other things, and that submits the frame for all of them (e.g. a main window
 * with the viewers in its panels). A viewer that is a Qt widget has no parent
 * in this sense: it submits its own frames.
 */
using CanvasSurface =
    std::variant<WindowSurface, OffscreenSurface, ParentSurface>;

/**
 * @brief Returns `true` if a canvas on @p surface submits its frames (with
 * bgfx, it calls `bgfx::frame()`), or `false` if its parent does it.
 */
inline bool canvasSurfaceSubmitsFrame(const CanvasSurface& surface)
{
    return std::visit(
        []<typename T>(const T& t) -> bool {
            if constexpr (std::is_same_v<T, WindowSurface>)
                return true;
            else if constexpr (std::is_same_v<T, OffscreenSurface>)
                return t.submitsFrame;
            else
                return false;
        },
        surface);
}

/**
 * @brief Returns the size of a canvas on @p surface, in physical pixels: the
 * size of the surface of the parent or, for the other surfaces, @p ownSize, the
 * one of the window or of the offscreen image.
 */
inline Point2<uint> canvasSurfaceSize(
    const CanvasSurface& surface,
    const Point2<uint>&  ownSize)
{
    if (const auto* parent = std::get_if<ParentSurface>(&surface))
        return parent->size;
    return ownSize;
}

} // namespace vcl

#endif // VCL_RENDER_CANVAS_SURFACE_H
