// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_CONCEPTS_CANVAS_H
#define VCL_RENDER_CONCEPTS_CANVAS_H

#include <vclib/render/window_managers.h>

#include <vclib/space/core.h>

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
 * in pixels. The window manager supplies the native window handle (null for a
 * headless canvas), the display handle and the native window handle type.
 *
 * A canvas that only needs the current graphics context may declare
 * `static constexpr bool NEEDS_NATIVE_WINDOW_HANDLE = false;`. RenderApp then
 * passes nullptr for winId without asking the window manager for a handle.
 *
 * @par Inner types
 *
 * The class must have the following inner types:
 * - `CallbackReadBuffer`: A type that represents the signature of the callback
 * function that will be called when the depth value is read from the depth
 * buffer of the Canvas. See the `onReadDepth` member function for more details.
 *
 * @par Member functions
 *
 * The class must have the following member functions:
 * - `size() -> Point2Concept`: Returns the size of the canvas, as a Point2i
 * object having the width as x() and height as y().
 * - `viewId() -> uint`: Returns an unsigned integer that represents the view
 * id of the canvas. The view id is used to identify the canvas when drawing
 * content on it, and it is passed to the Drawer objects at each draw call.
 * - `setDefaultClearColor(const Color& color) -> void`: Sets the default clear
 * color of the canvas to the specified color.
 * - `onInit() -> void`: Called when the canvas is initialized. This function
 * is called by the RenderApp class when the rendering context is ready. This
 * function should contain all the initialization calls that cannot be done in
 * the constructor (e.g. because the WindowManager could not guarantee the
 * initialization of the backend context in the constructor). With Qt and
 * OpenGL it is called again when Qt recreates the context, so it must only
 * (re)set the state of the current context.
 * - `onClose() -> void`: Called when a WindowManager destroys the native window
 * while the RenderApp is still alive (e.g. glfw, when the window is closed),
 * while the native window is still valid. The function must release all the
 * resources bound to the window, leaving the canvas empty; it must be safe to
 * call it more than once. The destructor must release them as well, because
 * other window managers do not call it.
 * - `onResize(uint width, uint height) -> void`: Called when the canvas is
 * resized. This function is called by the RenderApp class when the
 * WindowManager of the vcl::RenderApp is resized. The function should resize
 * the canvas to the new size.
 * - `onPaint() -> void`: Called when the canvas must be repainted. This
 * function is called by the RenderApp class when the WindowManager of the
 * vcl::RenderApp is repainted. The function should draw the content of the
 * canvas, by calling the vcl::RenderApp::CNV::draw() member function of the
 * RenderApp class.
 * - `onReadDepth(const vcl::Point2i& point, CallbackReadBuffer callback) ->
 * bool`: Called when a Drawer object asks to read the depth value at the
 * specified point on the canvas. The function should read the depth value at
 * the specified point and call the callback function with the depth value.
 * - `onScreenshot(const std::string& filename, uint multiplier = 1)
 * -> bool`: Called when a Drawer object asks for a screenshot of the canvas.
 * The function should take a screenshot of the canvas and save it to the
 * specified filename.
 * - `onScreenshot(vcl::Image& image, uint multiplier = 1) -> bool`:
 * Called when a Drawer object asks for a screenshot of the canvas in memory.
 */
template<typename T>
concept CanvasConcept = requires (
    T&&                                       obj,
    void*                                     vPtr,
    uint                                      u,
    vcl::Point2i                              p,
    vcl::Color                                c,
    typename RemoveRef<T>::CallbackReadBuffer cbrb,
    std::string                               str,
    vcl::Image&                               img) {
    typename RemoveRef<T>::CallbackReadBuffer;

    RemoveRef<T>(vPtr, u, u, vPtr, NativeWindowHandleType::DEFAULT);

    { obj.size() } -> Point2Concept;
    { obj.viewId() } -> std::convertible_to<uint>;

    // non const requirements
    requires IsConst<T> || requires {
        { obj.setDefaultClearColor(c) } -> std::same_as<void>;

        { obj.onInit() } -> std::same_as<void>; // qt+opengl requires init
        { obj.onResize(u, u) } -> std::same_as<void>;
        { obj.onClose() } -> std::same_as<void>;
        { obj.onPaint() } -> std::same_as<void>;

        { obj.onReadDepth(p, cbrb) } -> std::same_as<bool>;
        { obj.onScreenshot(str) } -> std::same_as<bool>;
        { obj.onScreenshot(str, u) } -> std::same_as<bool>;
        { obj.onScreenshot(img) } -> std::same_as<bool>;
        { obj.onScreenshot(img, u) } -> std::same_as<bool>;
    };
};

} // namespace vcl

#endif // VCL_RENDER_CONCEPTS_CANVAS_H
