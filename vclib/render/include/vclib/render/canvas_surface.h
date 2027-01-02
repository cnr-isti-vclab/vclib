// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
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

namespace vcl {

/**
 * @brief A rectangle in physical pixels. Its position is from the top left
 * corner of what contains it.
 */
struct CanvasRect
{
    uint x      = 0;
    uint y      = 0;
    uint width  = 0;
    uint height = 0;

    Point2<uint> size() const { return {width, height}; }

    bool empty() const { return width == 0 || height == 0; }

    /**
     * @brief Returns the part of the rectangle inside a container of the given
     * size, `{0, 0, 0, 0}` if there is none.
     */
    CanvasRect clippedTo(const Point2<uint>& containerSize) const
    {
        if (empty() || x >= containerSize.x() || y >= containerSize.y())
            return {};

        return {
            x,
            y,
            std::min(width, containerSize.x() - x),
            std::min(height, containerSize.y() - y)};
    }

    bool operator==(const CanvasRect&) const = default;
};

/**
 * @brief The surface of the parent of a canvas, and the area of it that is the
 * canvas.
 *
 * A canvas has a surface of its own, a window or an offscreen image, unless its
 * parent gives it an area of another one. The parent is who shows the canvas
 * together with something else (e.g. other canvases): the surface may be its
 * window, or an image that it shows.
 *
 * |                          | own surface       | surface of the parent |
 * |--------------------------|-------------------|-----------------------|
 * | Size of the canvas       | its last resize   | the area              |
 * | Creates and destroys it  | the canvas        | the parent            |
 * | Submits the frame        | the canvas        | the parent            |
 *
 * The canvas always clears all that is its own, and draws nothing outside it.
 * The parent draws on its surface before the canvases, or it would erase them:
 * with bgfx, its view must have a lower id than the ones of the canvases.
 *
 * The parent closes a canvas after having submitted the frame, not between the
 * paint of the canvas and the frame: what it has drawn may be lost.
 */
struct ParentSurface
{
    /** The size of the whole surface, in physical pixels. */
    Point2<uint> size = {0, 0};

    /** The rectangle of the surface that is the canvas. */
    CanvasRect area;

#ifdef VCLIB_RENDER_BACKEND_BGFX
    /**
     * bgfx draws on the frame buffer it is told: `BGFX_INVALID_HANDLE` is the
     * default window of the Context, that has none.
     */
    bgfx::FrameBufferHandle frameBuffer = BGFX_INVALID_HANDLE;
#endif
};

} // namespace vcl

#endif // VCL_RENDER_CANVAS_SURFACE_H
