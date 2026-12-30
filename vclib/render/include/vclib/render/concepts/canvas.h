// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_CONCEPTS_CANVAS_H
#define VCL_RENDER_CONCEPTS_CANVAS_H

#include <vclib/render/canvas_target.h>
#include <vclib/render/window_managers.h>

#include <vclib/space/core.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <bgfx/bgfx.h>
#endif

namespace vcl {

/**
 * @brief The CanvasConcept concept is used to check if a class satisfies the
 * requirements of the Canvas concept.
 *
 * Each class that satisfies this concept can be used as a canvas in the
 * @ref vcl::RenderApp class (second template parameter). The Canvas class is
 * responsible for managing the render backend and the surface where the Drawer
 * objects can draw.
 *
 * It is a class that is templated on the RenderApp class (using the CRTP
 * pattern). The class is then allowed to access the member functions of the
 * public members of the @ref vcl::RenderApp class and all the members of the
 * @ref vcl::RenderApp::CNV inner class.
 *
 * @par Constructors
 *
 * RenderApp constructs the canvas with `(void* winId, uint width, uint height,
 * void* displayId, NativeWindowHandleType windowType)`. Width and height are
 * in pixels. The window manager supplies the native window handle (or `nullptr`
 * when `NEEDS_NATIVE_WINDOW_HANDLE` is `false` or for a headless canvas), the
 * display handle and the native window handle type.
 *
 * @par Lifecycle
 *
 * The RenderApp calls the member functions of the canvas as follows (see
 * vcl::RenderApp):
 * - constructor: the rendering context may not be ready yet (it is with bgfx,
 *   that may already acquire the resources of the window here);
 * - `onInit`: once, when the rendering context is ready;
 * - `onResize`: when the window is resized, also before `onInit`, never after
 *   `onClose` or after an `onInit` (of the canvas or of a drawer) that has
 *   thrown;
 * - `onPaint`: only between `onInit` and `onClose`;
 * - `onClose`: once, only if `onInit` has returned, with the window alive;
 * - destructor: it releases what is still acquired, because `onClose` may not
 *   have been called (e.g. a window that has never been initialized).
 *
 * With OpenGL, `onInit`, `onResize`, `onPaint` and `onClose` are called with
 * the context of the window current. The canvas sets the state of the context
 * (e.g. viewport, clear color) at each paint: the window manager may give the
 * window a new context without initializing the canvas again.
 *
 * @par Inner types
 *
 * The class must have the following inner types:
 * - `CallbackReadBuffer`: A type that represents the signature of the callback
 * function that will be called when the depth value is read from the depth
 * buffer of the Canvas. See the `onReadDepth` member function for more details.
 *
 * @par Static constants
 *
 * The class must have the following static constants:
 * - `NEEDS_NATIVE_WINDOW_HANDLE`: a `static constexpr bool`. When `true`,
 * RenderApp queries `winId()` from the window manager and passes it to the
 * canvas constructor. When `false` (for example, a canvas that only uses the
 * current graphics context), RenderApp passes `nullptr` for `winId` without
 * asking the window manager for a handle.
 *
 * @par Coordinate system, target, and frame ownership
 *
 * A canvas is the whole surface of its @ref vcl::CanvasTarget
 * (`SwapChainTarget`, `OffscreenTarget`, or `BorrowedTarget`), and draws in its
 * @ref vcl::CanvasViewport, a rectangle of the surface: both are in **canvas
 * coordinates**, in physical pixels from the top left corner.
 *
 * Everything passed to or from drawers, editors, shaders, text overlays,
 * picking requests (`onReadDepth`, `onReadId`), and screenshots is in
 * **viewport coordinates**, `[0, width) x [0, height)`. RenderApp converts the
 * mouse position to them.
 *
 * RenderApp chooses the viewport: the one set by the window manager or by a
 * drawer, clipped to the canvas, or the whole canvas. The canvas only uses it,
 * from the next paint, and never changes its size because of it.
 *
 * Frame submission ownership follows the target (`ownsFrame()`): a canvas on a
 * `SwapChainTarget` (or a standalone `OffscreenTarget`) submits frames itself,
 * whereas a canvas on a `BorrowedTarget` (or host-driven `OffscreenTarget`)
 * does not; its host calls `onFrameSubmitted(frame)` after submitting the
 * frame so deferred GPU readbacks can complete.
 *
 * @par Member functions
 *
 * The class must have the following member functions:
 * - `size() -> Point2Concept`: Returns the size of the canvas (the whole
 * surface of its target), as a Point2i object having the width as x() and
 * height as y().
 * - `viewport() -> CanvasViewport`: Returns the rectangle of the canvas where
 * it draws.
 * - `target() -> const CanvasTarget&` (or `CanvasTarget`): Returns the current
 * render target of the canvas.
 * - `ownsFrame() -> bool`: Returns `true` if the canvas submits frames itself,
 * or `false` when a host owns frame submission.
 * - `viewId() -> uint`: Returns an unsigned integer that represents the view
 * id of the canvas. The view id is used to identify the canvas when drawing
 * content on it, and it is passed to the Drawer objects at each draw call.
 * - `setDefaultClearColor(const Color& color) -> void`: Sets the default clear
 * color of the canvas to the specified color.
 * - `setViewport(const CanvasViewport& viewport) -> void`: Sets the rectangle
 * of the canvas where it draws. RenderApp calls it, before a paint.
 * - `setTarget(const CanvasTarget& target) -> void`: Changes the explicit
 * render target of the canvas.
 * - `onFrameSubmitted(uint32_t frame) -> void`: Called by a host after
 * submitting a frame when `ownsFrame()` is `false`, to advance any deferred GPU
 * readbacks. Can be a no-op on synchronous backends.
 * - `onInit() -> void`: Called once, when the rendering context is ready. This
 * function should contain all the initialization calls that cannot be done in
 * the constructor (e.g. because the WindowManager could not guarantee the
 * initialization of the backend context in the constructor). The state that
 * belongs to the context (e.g. OpenGL state) is set at each paint instead.
 * - `onClose() -> void`: Called once, if `onInit` has returned, when the
 * WindowManager destroys the window (e.g. glfw) or when the RenderApp is
 * destroyed, after the drawers, while the native window is still valid. The
 * function must release all the resources bound to the window, leaving the
 * canvas empty.
 * - `onSurfaceHidden() -> void`: Called when the window's native surface is
 * hidden (while initialized and before `onClose`). Can be a no-op if the
 * backend does not manage a per-window swap chain tied to the native surface.
 * - `onSurfaceShown(void* winId) -> void`: Called when the window's native
 * surface is shown (while initialized and before `onClose`), receiving the
 * canvas window handle (or `nullptr` when `NEEDS_NATIVE_WINDOW_HANDLE` is
 * `false`). Can be a no-op if the backend does not need to recreate a swap
 * chain.
 * - `onResize(uint width, uint height) -> void`: Called when the canvas is
 * resized, also before `onInit`. This function is called by the RenderApp
 * class when the WindowManager of the vcl::RenderApp is resized. The function
 * should resize the canvas to the new size.
 * - `onPaint() -> void`: Called when the canvas must be repainted. This
 * function is called by the RenderApp class when the WindowManager of the
 * vcl::RenderApp is repainted. The function should draw the content of the
 * canvas, by calling the vcl::RenderApp::CNV::draw() member function of the
 * RenderApp class. Before, it clears the whole canvas, or only the viewport on
 * a `BorrowedTarget`. It draws also if the viewport is empty: some drawers
 * (e.g. ImGui) draw on the whole canvas.
 * - `onReadDepth(const vcl::Point2i& point, CallbackReadBuffer callback) ->
 * bool`: Called when a Drawer object asks to read the depth value at the
 * specified point on the canvas. The function should read the depth value at
 * the specified point and call the callback function with the depth value.
 * - `onReadId(const vcl::Point2i& point, CallbackReadBuffer callback, uint
 * radius) -> bool`: Called when a Drawer object asks to read the id of the
 * object drawn at the specified point (within `radius` pixels) on the canvas.
 * A canvas that cannot read ids returns `false`.
 * - `onScreenshot(const std::string& filename, uint multiplier = 1)
 * -> bool`: Called when a Drawer object asks for a screenshot of the canvas.
 * The function should take a screenshot of the canvas and save it to the
 * specified filename.
 * - `onScreenshot(vcl::Image& image, uint multiplier = 1) -> bool`:
 * Called when a Drawer object asks for a screenshot of the canvas in memory.
 *
 * With the bgfx backend, the class must also have:
 * - `frameBuffer() -> bgfx::FrameBufferHandle`: Returns the frame buffer of
 * the canvas, where the Drawer objects draw (an invalid handle when the
 * canvas draws to the default backbuffer of the context).
 */
template<typename T>
concept CanvasConcept = requires (
    T&&                                       obj,
    void*                                     vPtr,
    uint                                      u,
    uint32_t                                  frame,
    vcl::Point2i                              p,
    vcl::Color                                c,
    vcl::CanvasViewport                       vp,
    vcl::CanvasTarget                         tgt,
    typename RemoveRef<T>::CallbackReadBuffer cbrb,
    std::string                               str,
    vcl::Image&                               img) {
    typename RemoveRef<T>::CallbackReadBuffer;

    { RemoveRef<T>::NEEDS_NATIVE_WINDOW_HANDLE } -> std::same_as<const bool&>;

    RemoveRef<T>(vPtr, u, u, vPtr, NativeWindowHandleType::DEFAULT);

    { obj.size() } -> Point2Concept;
    { obj.viewport() } -> std::same_as<CanvasViewport>;
    { obj.target() } -> std::convertible_to<CanvasTarget>;
    { obj.ownsFrame() } -> std::same_as<bool>;
    { obj.viewId() } -> std::convertible_to<uint>;
#ifdef VCLIB_RENDER_BACKEND_BGFX
    { obj.frameBuffer() } -> std::same_as<bgfx::FrameBufferHandle>;
#endif

    // non const requirements
    requires IsConst<T> || requires {
        { obj.setDefaultClearColor(c) } -> std::same_as<void>;
        { obj.setViewport(vp) } -> std::same_as<void>;
        { obj.setTarget(tgt) } -> std::same_as<void>;
        { obj.onFrameSubmitted(frame) } -> std::same_as<void>;

        { obj.onInit() } -> std::same_as<void>; // qt+opengl requires init
        { obj.onResize(u, u) } -> std::same_as<void>;
        { obj.onClose() } -> std::same_as<void>;
        { obj.onSurfaceHidden() } -> std::same_as<void>;
        { obj.onSurfaceShown(vPtr) } -> std::same_as<void>;
        { obj.onPaint() } -> std::same_as<void>;

        { obj.onReadDepth(p, cbrb) } -> std::same_as<bool>;
        { obj.onReadId(p, cbrb, u) } -> std::same_as<bool>;
        { obj.onScreenshot(str) } -> std::same_as<bool>;
        { obj.onScreenshot(str, u) } -> std::same_as<bool>;
        { obj.onScreenshot(img) } -> std::same_as<bool>;
        { obj.onScreenshot(img, u) } -> std::same_as<bool>;
    };
};

} // namespace vcl

#endif // VCL_RENDER_CONCEPTS_CANVAS_H
