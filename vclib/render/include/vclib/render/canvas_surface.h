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

    Point2<uint> origin() const { return {x, y}; }

    Point2<uint> size() const { return {width, height}; }

    bool empty() const { return width == 0 || height == 0; }

    /**
     * @brief Returns true if the point, given from the top left corner of the
     * rectangle, is in the rectangle or on its border.
     */
    bool contains(const Point2d& point) const
    {
        return !empty() && point.x() >= 0 && point.y() >= 0 &&
               point.x() <= width && point.y() <= height;
    }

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
 * @brief The rectangle of a canvas where its drawers draw. Only the drawers
 * choose it; if they don't, it is the whole canvas.
 *
 * There are two systems of coordinates:
 * - the canvas coordinates are global for the drawers: the viewport is given in
 *   them;
 * - the viewport coordinates are local, `[0, width) x [0, height)`. Everything
 *   that a drawer receives or asks for is in them, so it never needs the
 *   position of the viewport.
 */
using CanvasViewport = CanvasRect;

/**
 * @brief What a canvas draws on: its own window, an offscreen image of its own,
 * or an area of the surface of its parent.
 *
 * The parent of a canvas is the window that shows it together with something
 * else (e.g. other canvases), and that submits the frame for all of them. A
 * canvas that covers its whole window has no parent in this sense, even if the
 * window has one (e.g. a Qt widget): it submits its frames.
 *
 * |                   | window() | offscreen() | offscreen(false) | parent() |
 * |-------------------|----------|-------------|------------------|----------|
 * | Size              | window   | last resize | last resize      | its area |
 * | Owner             | canvas   | canvas      | canvas           | parent   |
 * | Submits the frame | canvas   | canvas      | parent           | parent   |
 * | Backends          | all      | bgfx        | bgfx             | all      |
 *
 * The owner of the surface destroys its frame buffer. The canvas always clears
 * all that is its own: on the surface of its parent, only its area.
 */
class CanvasSurface
{
    enum class Type { WINDOW, OFFSCREEN, PARENT };

    Type mType         = Type::WINDOW;
    bool mSubmitsFrame = true;

    // only for the surface of the parent
    Point2<uint> mParentSize = {0, 0};
    CanvasRect   mArea;
#ifdef VCLIB_RENDER_BACKEND_BGFX
    bgfx::FrameBufferHandle mParentFrameBuffer = BGFX_INVALID_HANDLE;
#endif

    CanvasSurface(Type type, bool submitsFrame) :
            mType(type), mSubmitsFrame(submitsFrame)
    {
    }

public:
    /**
     * @brief The default surface is the window of the canvas, see window().
     */
    CanvasSurface() = default;

    /**
     * @brief The canvas is its own window, and submits its frames.
     *
     * A canvas may only be created on its window: it can't be moved to it later
     * from another surface.
     */
    static CanvasSurface window() { return CanvasSurface(); }

    /**
     * @brief The canvas is an offscreen image of its own, that no window shows
     * by itself.
     *
     * @param[in] submitsFrame: true if the canvas has no parent (e.g. headless
     * rendering), so it submits its frames. false if a parent shows the image:
     * then the image is a part of the frame of the parent.
     */
    static CanvasSurface offscreen(bool submitsFrame = true)
    {
        return CanvasSurface(Type::OFFSCREEN, submitsFrame);
    }

    /**
     * @brief The canvas is an area of the surface of its parent. Other canvases
     * may have other areas of it.
     *
     * The canvas doesn't draw outside its area, and its drawers don't know that
     * the surface is larger. The parent submits the frame. It draws on its
     * surface before the canvases, or it would erase them: with bgfx, its view
     * must have a lower id than the ones of the canvases.
     *
     * @param[in] size: The size of the whole surface, in physical pixels.
     * @param[in] frameBuffer: The frame buffer of the surface. Only with bgfx,
     * that draws on the frame buffer it is told, while OpenGL draws on the
     * current context. The parent has created it, so it must be given here:
     * `BGFX_INVALID_HANDLE` if the parent is the default window of the Context,
     * that has none.
     * @param[in] area: The rectangle of the surface that is the canvas. Only
     * its part inside the surface is used.
     */
#ifdef VCLIB_RENDER_BACKEND_BGFX
    static CanvasSurface parent(
        const Point2<uint>&     size,
        bgfx::FrameBufferHandle frameBuffer,
        const CanvasRect&       area)
    {
        CanvasSurface s(Type::PARENT, false);
        s.mParentSize        = size;
        s.mArea              = area.clippedTo(size);
        s.mParentFrameBuffer = frameBuffer;
        return s;
    }
#else
    static CanvasSurface parent(
        const Point2<uint>& size,
        const CanvasRect&   area)
    {
        CanvasSurface s(Type::PARENT, false);
        s.mParentSize = size;
        s.mArea       = area.clippedTo(size);
        return s;
    }
#endif

    bool isWindow() const { return mType == Type::WINDOW; }

    bool isOffscreen() const { return mType == Type::OFFSCREEN; }

    bool isParent() const { return mType == Type::PARENT; }

    /**
     * @brief Returns `true` if the canvas submits its frames (with bgfx, it
     * calls `bgfx::frame()`), or `false` if its parent does it.
     */
    bool submitsFrame() const { return mSubmitsFrame; }

    /**
     * @brief Returns the size of the surface of the parent, if isParent().
     */
    const Point2<uint>& parentSize() const { return mParentSize; }

    /**
     * @brief Returns the area of the surface of the parent that is the canvas,
     * if isParent().
     */
    const CanvasRect& area() const { return mArea; }

#ifdef VCLIB_RENDER_BACKEND_BGFX
    /**
     * @brief Returns the frame buffer of the surface of the parent, if
     * isParent().
     */
    bgfx::FrameBufferHandle parentFrameBuffer() const
    {
        return mParentFrameBuffer;
    }
#endif

    bool operator==(const CanvasSurface& other) const
    {
        return mType == other.mType && mSubmitsFrame == other.mSubmitsFrame &&
#ifdef VCLIB_RENDER_BACKEND_BGFX
               mParentFrameBuffer.idx == other.mParentFrameBuffer.idx &&
#endif
               mParentSize == other.mParentSize && mArea == other.mArea;
    }
};

} // namespace vcl

#endif // VCL_RENDER_CANVAS_SURFACE_H
