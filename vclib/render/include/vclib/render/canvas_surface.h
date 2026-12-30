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
 * @brief The rectangle of a canvas where its drawers draw, in physical pixels
 * from the top left corner of the canvas.
 *
 * There are two systems of coordinates:
 * - the canvas coordinates are global: the canvas is the whole surface, e.g. of
 *   a window. The viewport is given in them;
 * - the viewport coordinates are local, `[0, width) x [0, height)`. Everything
 *   that a drawer receives or asks for is in them, so it never needs the
 *   position of the viewport.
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
 * @brief What a canvas draws on: its own window, an offscreen image of its own,
 * or the surface of its parent.
 *
 * The parent of a canvas is the window that shows it together with something
 * else (e.g. other canvases), and that submits the frame for all of them. A
 * canvas that covers its whole window has no parent in this sense, even if the
 * window has one (e.g. a Qt widget): it submits its frames.
 *
 * |                   | window() | offscreen() | offscreen(false) | parent() |
 * |-------------------|----------|-------------|------------------|----------|
 * | Size              | window   | last resize | last resize      | given    |
 * | Owner             | canvas   | canvas      | canvas           | parent   |
 * | Submits the frame | canvas   | canvas      | parent           | parent   |
 * | Backends          | all      | bgfx        | bgfx             | all      |
 *
 * The owner of the surface clears it, and destroys its frame buffer. On the
 * surface of its parent, the canvas clears only its viewport.
 */
class CanvasSurface
{
    enum class Type { WINDOW, OFFSCREEN, PARENT };

    Type mType         = Type::WINDOW;
    bool mSubmitsFrame = true;

    // only for the surface of the parent
    Point2<uint> mParentSize = {0, 0};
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
     * @brief The canvas is the surface of its parent, that other canvases may
     * share: each one draws in its CanvasViewport.
     *
     * The parent clears its surface before the canvases draw, destroys it, and
     * submits the frame: the canvas does none of them. With bgfx, the view that
     * clears the surface must have a lower id than the views of the canvases.
     *
     * @param[in] size: The size of the whole surface, in physical pixels: it is
     * the size of the canvas.
     * @param[in] frameBuffer: The frame buffer of the surface. Only with bgfx,
     * that draws on the frame buffer it is told, while OpenGL draws on the
     * current context. The parent has created it, so it must be given here:
     * `BGFX_INVALID_HANDLE` if the parent is the default window of the Context,
     * that has none.
     */
#ifdef VCLIB_RENDER_BACKEND_BGFX
    static CanvasSurface parent(
        const Point2<uint>&     size,
        bgfx::FrameBufferHandle frameBuffer)
    {
        CanvasSurface s(Type::PARENT, false);
        s.mParentSize        = size;
        s.mParentFrameBuffer = frameBuffer;
        return s;
    }
#else
    static CanvasSurface parent(const Point2<uint>& size)
    {
        CanvasSurface s(Type::PARENT, false);
        s.mParentSize = size;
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
               mParentSize == other.mParentSize;
    }
};

} // namespace vcl

#endif // VCL_RENDER_CANVAS_SURFACE_H
