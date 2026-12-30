// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_RENDER_APP_H
#define VCL_RENDER_RENDER_APP_H

#include "concepts/blocker_event_drawer.h"
#include "concepts/canvas.h"
#include "concepts/event_drawer.h"
#include "concepts/window_manager.h"
#include "input.h"
#include "read_buffer_types.h"

#include <vclib/io/image.h>
#include <vclib/space/core/point.h>

#include <exception>
#include <iostream>
#include <optional>

namespace vcl {

/**
 * @brief The RenderApp class is a template class that combines a canvas, a
 * window manager, and a set of drawers, allowing them to work together and
 * communicate with each other.
 *
 * The RenderApp class uses the Curiously Recurring Template Pattern (CRTP) to
 * allow the derived classes to access the member functions of the RenderApp
 * class that propagate events from one derived class (e.g. the WindowManager)
 * to another (e.g. the Canvas).
 *
 * Each derived class has a role:
 * - The WindowManager class manages the window and the window events.
 * - The Canvas class manages the render backend and the surface where the
 *   drawers can draw.
 * - The Drawer classes draws the content on the canvas.
 *
 * @par Lifecycle
 *
 * The RenderApp owns the lifecycle of its canvas and drawers:
 * 1. Construction: the window manager, the canvas and the drawers are
 *    constructed, in this order. The rendering context may not be ready yet.
 * 2. Initialization: `onInit()` of the canvas, then of each drawer, called
 *    once, when the rendering context is ready: at the end of the constructor
 *    (inside `WindowManagerType::runInRenderContext()`) or, if the window
 *    manager defers it (Qt with OpenGL 2), when the window is first shown.
 *    If an `onInit()` throws, the drawers already initialized (in reverse
 *    order) and the canvas are closed, the RenderApp is closed as in step 4,
 *    and the exception propagates. The same happens if the first `onResize()`
 *    of the drawers (see step 3) throws.
 * 3. Rendering: resize, paint and input events reach the canvas and the
 *    drawers only between initialization and close. The canvas receives the
 *    resizes also before the initialization; the drawers receive the last
 *    one right after it, before the first paint.
 * 4. Close: `onClose()` of each drawer, in reverse order, then of the canvas,
 *    called once, only if they have been initialized: when the window manager
 *    destroys the window (glfw: when the user closes it, or when the
 *    glfw::Application is destroyed), or else at the beginning of the
 *    RenderApp destructor. If an `onClose()` throws, the others are called all
 *    the same, then the first exception propagates (from the destructor, it
 *    terminates the program). A window closed before the initialization is
 *    never initialized. After the close, the RenderApp can only be
 *    destroyed.
 * 5. Destruction: the drawers, in reverse order, the canvas, then the window
 *    manager.
 *
 * From initialization to close, the window, the canvas and all the drawers
 * are alive. With OpenGL, the context of the window is current for
 * initialization, resize, paint and close (not for input events): the window
 * manager makes it current, or the RenderApp runs the call inside
 * `WindowManagerType::runInRenderContext()` (the initialization at the end of
 * the constructor, the close in the destructor).
 *
 * See PlainDrawer for the rules of a drawer. See WindowManagerConcept,
 * CanvasConcept and RenderApp::WM for the rules of a window manager and a
 * canvas.
 *
 * @tparam WindowManagerT The type of the window manager class. It must satisfy
 * the WindowManagerConcept.
 * @tparam CanvasT The type of the canvas class. It must satisfy the
 * CanvasConcept.
 * @tparam Drawers The types of the drawer classes. They must satisfy the
 * DrawerConcept.
 */
template<
    template<typename> typename WindowManagerT,
    template<typename> typename CanvasT,
    template<typename> typename... Drawers>
class RenderApp :
        public WindowManagerT<RenderApp<WindowManagerT, CanvasT, Drawers...>>,
        public CanvasT<RenderApp<WindowManagerT, CanvasT, Drawers...>>,
        public Drawers<RenderApp<WindowManagerT, CanvasT, Drawers...>>...
{
    using WindowManagerType = WindowManagerT<RenderApp>;
    using CanvasType        = CanvasT<RenderApp>;

    static_assert(
        WindowManagerConcept<WindowManagerType>,
        "The first template parameter type of the RenderApp class must be a "
        "class that satisfies the WindowManagerConcept.");

    static_assert(
        CanvasConcept<CanvasType>,
        "The second template parameter type of the RenderApp class must be a "
        "class that satisfies the CanvasConcept.");

    static_assert(
        (DrawerConcept<Drawers<RenderApp>> && ...),
        "All the Drawer types must satisfy the DrawerConcept.");

    // Lifecycle of the canvas and the drawers, NONE -> INITIALIZED -> CLOSED,
    // or NONE -> CLOSED when the window is closed before the initialization or
    // the initialization fails. NONE: only the canvas receives resizes, the
    // drawers receive the last one when initialized. INITIALIZED: everything
    // is forwarded. CLOSED: nothing is forwarded.
    enum class RenderState { NONE, INITIALIZED, CLOSED };

    KeyModifiers mKeyModifiers = {KeyModifier::NO_MODIFIER};
    RenderState  mRenderState  = RenderState::NONE;

    // the last size received before the initialization, for the drawers
    std::optional<Point2<uint>> mPendingDrawersSize;

    // the viewport set by a drawer. If nobody sets it, the viewport is the
    // whole canvas
    std::optional<CanvasViewport> mRequestedViewport;

    // hide CanvasType member functions
    using CanvasType::frameBufferRect;
    using CanvasType::onClose;
    using CanvasType::onFrameSubmitted;
    using CanvasType::onInit;
    using CanvasType::onPaint;
    using CanvasType::onReadDepth;
    using CanvasType::onResize;
    using CanvasType::onScreenshot;
    using CanvasType::onSurfaceHidden;
    using CanvasType::onSurfaceShown;
    using CanvasType::setDefaultClearColor;
    using CanvasType::setSurface;
    using CanvasType::setViewport;
    using CanvasType::size;
    using CanvasType::submitsFrame;
    using CanvasType::surface;
    using CanvasType::viewport;

    // hide WindowManagerType member functions
    using WindowManagerType::displayId;
    using WindowManagerType::runInRenderContext;
    using WindowManagerType::winId;

protected:
    using CanvasType::viewId;

    // TODO: find a way to hide the Drawer member functions here

public:
    using ParentType = WindowManagerType::ParentType;

    // Attorneys
    class CNV;
    class WM;
    class DRW;

    RenderApp(ParentType* parent = nullptr) :
            RenderApp("RenderApp", 1024, 768, parent)
    {
    }

    RenderApp(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768,
        ParentType*        parent = nullptr) :
            WindowManagerType(windowTitle, width, height, parent),
            CanvasType(
                canvasWindowId(*this),
                width * WindowManagerType::dpiScale().x(),
                height * WindowManagerType::dpiScale().y(),
                WindowManagerType::displayId(),
                WindowManagerType::handleType()),
            Drawers<RenderApp>(
                width * WindowManagerType::dpiScale().x(),
                height * WindowManagerType::dpiScale().y())...
    {
        if constexpr (!windowManagerDefersInit())
            WindowManagerType::runInRenderContext([this] { wmInit(); });
    }

    /**
     * @brief Closes the canvas and the drawers, if they have been initialized
     * and the window manager has not closed them yet (e.g. a Qt window, or a
     * glfw window that is still open).
     *
     * The destructor body runs before the destruction of any base class: the
     * window, the canvas and the drawers are still alive. The close runs inside
     * `WindowManagerType::runInRenderContext()`, so with OpenGL the rendering
     * context of the window is current (see RenderApp::WM::close()).
     */
    ~RenderApp()
    {
        if (mRenderState == RenderState::INITIALIZED)
            WindowManagerType::runInRenderContext([this] { wmClose(); });
    }

    /**
     * @brief Requests a screenshot of the viewport of the canvas, saved to a
     * file as soon as it is ready: it may take some frames.
     *
     * @param[in] filename: The file where the screenshot will be saved.
     * @param[in] multiplier: The multiplier applied to the size of the image.
     * @return true if the screenshot is requested, false otherwise.
     */
    bool screenshot(const std::string& filename, uint multiplier = 1)
    {
        auto save = [filename](Image&& image) {
            try {
                saveImage(image, filename);
            }
            catch (const std::exception& e) {
                std::cerr << "Error saving image: " << e.what() << std::endl;
            }
        };
        return requestScreenshot(save, multiplier);
    }

    /**
     * @brief Requests a screenshot of the viewport of the canvas in memory. It
     * may take some frames: the image must live until then.
     *
     * @param[out] image: The image that will be set.
     * @param[in] multiplier: The multiplier applied to the size of the image.
     * @return true if the screenshot is requested, false otherwise.
     */
    bool screenshot(Image& image, uint multiplier = 1)
    {
        return requestScreenshot(
            [&image](Image&& result) { image = std::move(result); },
            multiplier);
    }

private:
    static void* canvasWindowId(WindowManagerType& windowManager)
    {
        if constexpr (CanvasType::NEEDS_NATIVE_WINDOW_HANDLE)
            return reinterpret_cast<void*>(windowManager.winId());
        return nullptr;
    }

    /**
     * @brief Calls a lambda function - that represents an event - for every
     * Drawer object listed in the template parameter pack.
     *
     * This function checks if the lambda function can be called for the D
     * type, and if it can, it calls it. Then, it calls itself recursively for
     * the other Drawer types in the list.
     *
     * This function will call the lambda function for each Drawer object in the
     * template parameter pack, in the order they are listed, only if several
     * conditions are satisfied:
     * - The D type must satisfy the EventDrawerConcept: if it does not, the
     *   lambda will not be called for that type.
     * - If the D type satisfies the CanBlockEventDrawerConcept, the lambda
     *   function will return a boolean value that will be used to block the
     *   event propagation to the other drawers.
     *
     * @param lambda
     */
    template<typename D, typename... Others>
    void callEventFunForDrawers(auto lambda)
    {
        bool block = false;
        if constexpr (EventDrawerConcept<D>) {
            if constexpr (BlockerEventDrawerConcept<D>) {
                block = lambda.template operator()<D>(this);
            }
            else {
                lambda.template operator()<D>(this);
            }
        }
        if constexpr (sizeof...(Others) > 0) {
            if (!block) {
                callEventFunForDrawers<Others...>(lambda);
            }
        }
    }

    // Base case when there are no drawers
    void callEventFunForDrawers(auto lambda) {}

    // Events reach the drawers only between their initialization and close.
    void dispatchEvent(auto lambda)
    {
        if (mRenderState == RenderState::INITIALIZED)
            callEventFunForDrawers<Drawers<RenderApp>...>(lambda);
    }

    static consteval bool windowManagerDefersInit()
    {
        return WindowManagerType::DEFER_RENDER_INIT;
    }

    template<
        template<typename> typename D,
        template<typename> typename... Others>
    void initDrawers()
    {
        static_cast<D<RenderApp>*>(this)->onInit(CanvasType::viewId());
        if constexpr (sizeof...(Others) > 0) {
            try {
                initDrawers<Others...>();
            }
            catch (...) {
                static_cast<D<RenderApp>*>(this)->onClose();
                throw;
            }
        }
    }

    template<
        template<typename> typename D,
        template<typename> typename... Others>
    void closeDrawers(std::exception_ptr& error)
    {
        if constexpr (sizeof...(Others) > 0) {
            closeDrawers<Others...>(error);
        }
        callClose(
            [this] { static_cast<D<RenderApp>*>(this)->onClose(); }, error);
    }

    // calls an onClose, storing the exception it throws, unless another one
    // has already been stored
    static void callClose(auto&& onClose, std::exception_ptr& error)
    {
        try {
            onClose();
        }
        catch (...) {
            if (!error)
                error = std::current_exception();
        }
    }

    /***** Member functions called by WindowManagerType *****/
    // Documentation is in the RenderApp::WM inner class

    // If an onInit, or the delivery of the last resize received before the
    // initialization, throws, what has been initialized is closed, in reverse
    // order, before rethrowing, and the state becomes CLOSED: nothing is
    // forwarded any more.
    void wmInit()
    {
        if (mRenderState != RenderState::NONE)
            return;

        try {
            CanvasType::onInit();
        }
        catch (...) {
            mRenderState = RenderState::CLOSED;
            throw;
        }
        if constexpr (sizeof...(Drawers) > 0) {
            try {
                initDrawers<Drawers...>();
            }
            catch (...) {
                mRenderState = RenderState::CLOSED;
                CanvasType::onClose();
                throw;
            }
        }
        mRenderState = RenderState::INITIALIZED;

        if (mPendingDrawersSize) {
            const Point2<uint> size = *mPendingDrawersSize;
            mPendingDrawersSize.reset();
            try {
                cnvResizeDrawers(size.x(), size.y());
            }
            catch (...) {
                wmClose();
                throw;
            }
        }
    }

    void wmResize(uint width, uint height)
    {
        if (mRenderState == RenderState::CLOSED)
            return;

        CanvasType::onResize(width, height);
        updateViewport();
        updateDrawersSize();
    }

    // Gives the canvas the requested viewport, clipped to the canvas, or the
    // whole canvas. Returns true if the size of the viewport has changed.
    bool updateViewport()
    {
        const Point2<uint>   canvasSize = CanvasType::size();
        const CanvasViewport whole = {0, 0, canvasSize.x(), canvasSize.y()};
        const CanvasViewport vp =
            mRequestedViewport.value_or(whole).clippedTo(canvasSize);

        const Point2<uint> oldSize = CanvasType::viewport().size();
        CanvasType::setViewport(vp);
        return vp.size() != oldSize;
    }

    void updateDrawersSize()
    {
        const Point2<uint> size = CanvasType::viewport().size();
        if (mRenderState == RenderState::INITIALIZED)
            cnvResizeDrawers(size.x(), size.y());
        else
            mPendingDrawersSize = size;
    }

    void wmSetSurface(const CanvasSurface& surface)
    {
        if (mRenderState == RenderState::CLOSED)
            return;

        const Point2<uint> oldSize = CanvasType::size();
        CanvasType::setSurface(surface);

        // the drawers may choose the viewport from the size of the canvas
        const bool canvasResized = CanvasType::size() != oldSize;
        if (updateViewport() || canvasResized)
            updateDrawersSize();
    }

    void wmFrameSubmitted(uint32_t frame)
    {
        if (mRenderState == RenderState::INITIALIZED)
            CanvasType::onFrameSubmitted(frame);
    }

    void wmPaint()
    {
        if (mRenderState != RenderState::INITIALIZED)
            return;

        // a drawer may have set the viewport
        if (updateViewport())
            updateDrawersSize();
        CanvasType::onPaint();
    }

    void wmSurfaceHidden()
    {
        if (mRenderState == RenderState::INITIALIZED)
            CanvasType::onSurfaceHidden();
    }

    void wmSurfaceShown()
    {
        if (mRenderState == RenderState::INITIALIZED)
            CanvasType::onSurfaceShown(canvasWindowId(*this));
    }

    void wmClose()
    {
        // a window closed before the initialization is never initialized
        const bool initialized = mRenderState == RenderState::INITIALIZED;
        mRenderState           = RenderState::CLOSED;
        if (!initialized)
            return;

        // release the resources of the drawers (in reverse order of
        // initialization), then the ones of the canvas: if an onClose throws,
        // the others are called all the same, then the first exception
        // propagates
        std::exception_ptr error;
        if constexpr (sizeof...(Drawers) > 0) {
            closeDrawers<Drawers...>(error);
        }
        callClose([this] { CanvasType::onClose(); }, error);
        if (error)
            std::rethrow_exception(error);
    }

    void wmSetModifiers(const KeyModifiers& modifiers)
    {
        mKeyModifiers = modifiers;
    }

    void wmKeyPress(Key::Enum key)
    {
        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onKeyPress(key, mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    void wmKeyRelease(Key::Enum key)
    {
        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onKeyRelease(key, mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    // from canvas (global) to viewport (local) coordinates
    Point2d toViewport(double x, double y) const
    {
        const CanvasViewport vp = CanvasType::viewport();
        return Point2d(x - vp.x, y - vp.y);
    }

    void wmMouseMove(double x, double y)
    {
        const Point2d p = toViewport(x, y);

        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onMouseMove(p.x(), p.y(), mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    void wmMousePress(MouseButton::Enum button, double x, double y)
    {
        const Point2d p = toViewport(x, y);
        if (!CanvasType::viewport().contains(p))
            return;

        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onMousePress(
                button, p.x(), p.y(), mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    void wmMouseRelease(MouseButton::Enum button, double x, double y)
    {
        const Point2d p = toViewport(x, y);

        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onMouseRelease(
                button, p.x(), p.y(), mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    void wmMouseDoubleClick(MouseButton::Enum button, double x, double y)
    {
        const Point2d p = toViewport(x, y);
        if (!CanvasType::viewport().contains(p))
            return;

        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onMouseDoubleClick(
                button, p.x(), p.y(), mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    void wmMouseScroll(double x, double y)
    {
        // given this object t and the type of a Drawer D, call the event member
        // function of the Drawer object
        auto lambda = [&]<typename D>(auto* t) {
            // NOTE: use static_cast<Drawers*>(this)->function() to call the
            // right VIRTUAL function of the Drawer object.
            return static_cast<D*>(t)->onMouseScroll(x, y, mKeyModifiers);
        };

        // call the lambda for all the drawers
        dispatchEvent(lambda);
    }

    /***** Member functions called by CanvasType *****/
    // Documentation is in the RenderApp::CNV inner class

    void cnvDraw()
    {
        // call the onDraw member function of each Drawer object.
        // NOTE: use static_cast<Drawers*>(this)->function() to call the
        // right VIRTUAL function of the Drawer object.
        (static_cast<Drawers<RenderApp>*>(this)->onDraw(CanvasType::viewId()),
         ...);
    }

    void cnvDrawContent()
    {
        // call the onDrawContent member function of each Drawer object.
        // NOTE: use static_cast<Drawers*>(this)->function() to call the
        // right VIRTUAL function of the Drawer object.
        (static_cast<Drawers<RenderApp>*>(this)->onDrawContent(
             CanvasType::viewId()),
         ...);
    }

    void cnvDrawId()
    {
        // call the onDrawId member function of each Drawer object.
        // NOTE: use static_cast<Drawers*>(this)->function() to call the
        // right VIRTUAL function of the Drawer object.
        (static_cast<Drawers<RenderApp>*>(this)->onDrawId(CanvasType::viewId()),
         ...);
    }

    void cnvPostDraw()
    {
        // call the onPostDraw member function of each Drawer object.
        // NOTE: use static_cast<Drawers*>(this)->function() to call the
        // right VIRTUAL function of the Drawer object.
        (..., static_cast<Drawers<RenderApp>*>(this)->onPostDraw());
    }

    void cnvResizeDrawers(uint width, uint height)
    {
        // call the onResize member function of each Drawer object.
        // NOTE: use static_cast<Drawers*>(this)->function() to call the
        // right VIRTUAL function of the Drawer object.
        (static_cast<Drawers<RenderApp>*>(this)->onResize(width, height), ...);
    }

    /***** Member functions called by Drawer objects *****/
    // Documentation is in the RenderApp::DRW inner class

    uint dCanvasViewId() const { return CanvasType::viewId(); }

    vcl::Point2<uint> dCanvasSize() const { return CanvasType::size(); }

    vcl::CanvasViewport dCanvasViewport() const
    {
        return CanvasType::viewport();
    }

    // the viewport changes at the next paint (see wmPaint())
    void dSetCanvasViewport(const std::optional<CanvasViewport>& vp)
    {
        if (vp == mRequestedViewport)
            return;

        mRequestedViewport = vp;
        WindowManagerType::update();
    }

    void dSetCanvasDefaultClearColor(const Color& color)
    {
        CanvasType::setDefaultClearColor(color);
    }

    auto dCanvasFrameBuffer() const { return CanvasType::frameBuffer(); }

    CanvasRect dCanvasFrameBufferRect(const CanvasRect& rect) const
    {
        return CanvasType::frameBufferRect(rect);
    }

    [[nodiscard]] bool dReadDepth(
        const Point2i&                      point,
        ReadBufferTypes::CallbackReadBuffer callback = nullptr)
    {
        return isInViewport(point) && CanvasType::onReadDepth(point, callback);
    }

    [[nodiscard]] bool dReadId(
        const Point2i&                      point,
        ReadBufferTypes::CallbackReadBuffer callback = nullptr,
        uint                                radius   = 0)
    {
        return isInViewport(point) &&
               CanvasType::onReadId(point, callback, radius);
    }

    bool isInViewport(const Point2i& point) const
    {
        const Point2<uint> size = CanvasType::viewport().size();
        return point.x() >= 0 && point.y() >= 0 && uint(point.x()) < size.x() &&
               uint(point.y()) < size.y();
    }

    bool requestScreenshot(
        ReadBufferTypes::CallbackImage callback,
        uint                           multiplier)
    {
        return !CanvasType::viewport().empty() && multiplier > 0 &&
               CanvasType::onScreenshot(std::move(callback), multiplier);
    }

    void dSetContinuousRedraw(bool enabled)
    {
        WindowManagerType::setContinuousRedraw(enabled);
    }
};

/*** Inner classes: Attorneys ***/
// (https://tinyurl.com/kp8m28je)

/**
 * @brief The RenderApp::WM inner class is an Attorney that allow access to some
 * private member functions of the RenderApp class to the WindowManagerType
 * class.
 *
 * The member functions of the RenderApp::WM inner class can be called only by
 * the WindowManagerType class. For example, a window manager that defers
 * render initialization signals that its context is ready with (`derived()`
 * returns the window manager as the RenderApp it is a base of):
 *
 * @code{.cpp}
 * RenderApp::WM::init(derived());
 * @endcode
 *
 * The RenderApp ignores the calls that do not fit the lifecycle (see
 * RenderApp): before the initialization only `resize` reaches the canvas, and
 * after the close every call is ignored. A window manager does not need to
 * track the lifecycle, but it must make the rendering context of the window
 * current (with OpenGL) before calling `init`, `resize`, `paint` and `close`.
 */
template<
    template<typename> typename WindowManagerT,
    template<typename> typename CanvasT,
    template<typename> typename... Drawers>
class RenderApp<WindowManagerT, CanvasT, Drawers...>::WM
{
    using WindowManagerType = WindowManagerT<RenderApp>;

    friend WindowManagerType;

    /**
     * @brief A window manager that defers initialization
     * (`DEFER_RENDER_INIT == true`) calls this when its rendering context is
     * ready and current, before the first paint. The RenderApp initializes the
     * canvas, then the drawers.
     *
     * Only the first call initializes: the window manager may call it again
     * (e.g. Qt, when it gives the widget a new context), and the following
     * calls do nothing. The canvas and the drawers set the state of the new
     * context at each paint. A window manager that does not defer
     * initialization does not call it: the RenderApp constructor initializes,
     * inside `WindowManagerType::runInRenderContext(fn)`.
     *
     * If an `onInit()`, or the first `onResize()` of the drawers, throws, the
     * RenderApp closes what has been initialized and ignores the following
     * calls, and the exception propagates.
     */
    static void init(RenderApp* r)
    {
        if constexpr (windowManagerDefersInit())
            r->wmInit();
    }

    /**
     * @brief The WindowManagerType calls this member function when the window
     * is resized, telling the new width and height in pixels. The RenderApp
     * propagates the resize event to the CanvasType (also before the
     * initialization) and to each Drawer object (only after it: the drawers
     * receive the last size received before the initialization right after
     * it), by calling the `onResize(uint, uint)` member function.
     *
     * @param width
     * @param height
     */
    static void resize(RenderApp* r, uint width, uint height)
    {
        r->wmResize(width, height);
    }

    /**
     * @brief Sets what the canvas draws on (see CanvasSurface), at once: do not
     * call it during a paint. The drawers are told if the size of the canvas
     * changes. It does nothing if the surface is the one already set.
     *
     * An offscreen image takes the size that the canvas has, until resize() is
     * called.
     *
     * @throws std::runtime_error if the canvas can't draw on the surface: a
     * window, if it isn't already the one of the canvas, or an offscreen image,
     * if the backend doesn't support it.
     */
    static void setSurface(RenderApp* r, const CanvasSurface& surface)
    {
        r->wmSetSurface(surface);
    }

    /**
     * @brief Tells a canvas that doesn't submit its frames that its parent has
     * submitted @p frame, so that the pending reads can complete.
     */
    static void frameSubmitted(RenderApp* r, uint32_t frame)
    {
        r->wmFrameSubmitted(frame);
    }

    static CanvasViewport canvasViewport(const RenderApp* r)
    {
        return r->CanvasType::viewport();
    }

    static decltype(auto) canvasSurface(const RenderApp* r)
    {
        return r->CanvasType::surface();
    }

    static bool canvasSubmitsFrame(const RenderApp* r)
    {
        return r->CanvasType::submitsFrame();
    }

    /**
     * @brief The WindowManagerType calls this member function when the window
     * triggers a paint event, with the rendering context current. It is
     * ignored before the initialization and after the close.
     */
    static void paint(RenderApp* r) { r->wmPaint(); }

    // Suspend and recreate a canvas swap chain when its native surface changes
    // (ignored before the initialization and after the close).
    static void surfaceHidden(RenderApp* r) { r->wmSurfaceHidden(); }

    static void surfaceShown(RenderApp* r) { r->wmSurfaceShown(); }

    /**
     * @brief A WindowManagerType that destroys its native window while the
     * RenderApp is still alive (e.g. glfw, when the window is closed) calls
     * this member function right before destroying it, while the native window
     * is still valid and its rendering context current.
     *
     * The RenderApp propagates the close event to each Drawer object (in
     * reverse order) and to the CanvasType, by calling their `onClose()` member
     * function, that must release the resources bound to the window. It does
     * so only once, and only if they have been initialized; later calls of any
     * RenderApp::WM member function are ignored, also when the window is
     * closed before the initialization. If an `onClose()` throws, the others
     * are called all the same, then the first exception propagates: the window
     * manager destroys the window anyway.
     *
     * Window managers whose native window lives as long as the RenderApp do not
     * need to call it: the RenderApp destructor closes the canvas and the
     * drawers, before any base class is destroyed, running the close inside
     * `WindowManagerType::runInRenderContext(fn)` (which with OpenGL makes the
     * context of the window current and restores the previous one afterwards,
     * even if `fn` throws).
     */
    static void close(RenderApp* r) { r->wmClose(); }

    /**
     * @brief The WindowManagerType calls this member function when the current
     * modifiers are updated.
     */
    static void setModifiers(RenderApp* r, const KeyModifiers& modifiers)
    {
        r->wmSetModifiers(modifiers);
    }

    /**
     * @brief The WindowManagerType calls this member function when a key is
     * pressed.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onKeyPress(Key::Enum, KeyModifiers)` member function.
     *
     * @param key
     */
    static void keyPress(RenderApp* r, Key::Enum key) { r->wmKeyPress(key); }

    /**
     * @brief The WindowManagerType calls this member function when a key is
     * released.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onKeyRelease(Key::Enum, KeyModifiers)` member function.
     *
     * @param key
     */
    static void keyRelease(RenderApp* r, Key::Enum key)
    {
        r->wmKeyRelease(key);
    }

    /**
     * @brief The WindowManagerType calls this member function when the mouse
     * cursor is moved.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onMouseMove(double, double, KeyModifiers)` member function.
     *
     * @param x, y: the position in canvas coordinates: in physical pixels from
     * the top left corner of the canvas. The drawers receive it in viewport
     * coordinates.
     */
    static void mouseMove(RenderApp* r, double x, double y)
    {
        r->wmMouseMove(x, y);
    }

    /**
     * @brief The WindowManagerType calls this member function when a mouse
     * button is pressed.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onMousePress(MouseButton::Enum, double, double, KeyModifiers)` member
     * function. A press outside the viewport is ignored; the moves and the
     * releases are not, because a drag can go on outside.
     *
     * @param button
     * @param x, y: the position in canvas coordinates: in physical pixels from
     * the top left corner of the canvas. The drawers receive it in viewport
     * coordinates.
     */
    static void mousePress(
        RenderApp*        r,
        MouseButton::Enum button,
        double            x,
        double            y)
    {
        r->wmMousePress(button, x, y);
    }

    /**
     * @brief The WindowManagerType calls this member function when a mouse
     * button is released.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onMouseRelease(MouseButton::Enum, double, double, KeyModifiers)` member
     * function.
     *
     * @param button
     * @param x, y: the position in canvas coordinates: in physical pixels from
     * the top left corner of the canvas. The drawers receive it in viewport
     * coordinates.
     */
    static void mouseRelease(
        RenderApp*        r,
        MouseButton::Enum button,
        double            x,
        double            y)
    {
        r->wmMouseRelease(button, x, y);
    }

    /**
     * @brief The WindowManagerType calls this member function when a mouse
     * button is double clicked.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onMouseDoubleClick(MouseButton::Enum, double, double, KeyModifiers)`
     * member function. It is ignored outside the viewport, as a press.
     *
     * @param button
     * @param x, y: the position in canvas coordinates: in physical pixels from
     * the top left corner of the canvas. The drawers receive it in viewport
     * coordinates.
     */
    static void mouseDoubleClick(
        RenderApp*        r,
        MouseButton::Enum button,
        double            x,
        double            y)
    {
        r->wmMouseDoubleClick(button, x, y);
    }

    /**
     * @brief The WindowManagerType calls this member function when the mouse
     * wheel is scrolled.
     *
     * The event (along with the current key modifiers) is propagated to each
     * Drawer object that is a EventDrawer object, by calling the
     * `onMouseScroll(double, double, KeyModifiers)` member function.
     *
     * @param button
     * @param x
     * @param y
     */
    static void mouseScroll(RenderApp* r, double x, double y)
    {
        r->wmMouseScroll(x, y);
    }
};

/**
 * @brief The RenderApp::CNV inner class is an Attorney that allow access to
 * some private member functions of the RenderApp class to the CanvasType class.
 *
 * The member functions of the RenderApp::CNV inner class can be called only by
 * the CanvasType class. For example, to call the draw member function,
 * the CanvasType passes itself as the RenderApp it is a base of (`derived()`):
 *
 * @code{.cpp}
 * RenderApp::CNV::draw(derived());
 * @endcode
 */
template<
    template<typename> typename WindowManagerT,
    template<typename> typename CanvasT,
    template<typename> typename... Drawers>
class RenderApp<WindowManagerT, CanvasT, Drawers...>::CNV
{
    using CanvasType = CanvasT<RenderApp>;

    friend CanvasType;

    /**
     * @brief The CanvasType is ready to draw, and asks the RenderApp to call
     * the `onDraw(uint())` function for every Drawer object.
     */
    static void draw(RenderApp* r) { r->cnvDraw(); }

    /**
     * @brief The CanvasType wants to draw only the content of the objects,
     * without any decorator (e.g. axis, trackball, grid, etc.).
     * This scenario is useful when the user wants to take a snapshot of the
     * scene without any decoration. It asks the RenderApp to call the
     * `onDrawContent(uint())` function for every Drawer object.
     */
    static void drawContent(RenderApp* r) { r->cnvDrawContent(); }

    /**
     * @brief The CanvasType wants to draw only the IDs of the objects, without
     * any decorator (e.g. axis, trackball, grid, etc.).
     * This scenario is useful when the user wants to take a snapshot of the
     * scene without any decoration. It asks the RenderApp to call the
     * `onDrawId(uint())` function for every Drawer object.
     */
    static void drawId(RenderApp* r) { r->cnvDrawId(); }

    /**
     * @brief The CanvasType has finished drawing and has submitted the new
     * frame, and asks the RenderApp to call the `onPostDraw()` function for
     * every Drawer object.
     */
    static void postDraw(RenderApp* r) { r->cnvPostDraw(); }

    /**
     * @brief The CanvasType has changed the size of its viewport, and asks the
     * RenderApp to call the `onResize(uint, uint)` function for every Drawer
     * object.
     *
     * @param width The new width of the viewport.
     * @param height The new height of the viewport.
     */
    static void resizeDrawers(RenderApp* r, uint width, uint height)
    {
        r->cnvResizeDrawers(width, height);
    }
};

/**
 * @brief The RenderApp::DRW inner class is an Attorney that allow access to
 * some private member functions of the RenderApp class to the Drawer classes.
 *
 * The member functions of the RenderApp::DRW inner class can be called only by
 * the Drawer classes. For example, to call the canvasFrameBuffer member
 * function, the Drawer passes the RenderApp returned by PlainDrawer::derived():
 *
 * @code{.cpp}
 * RenderApp::DRW::canvasFrameBuffer(derived());
 * @endcode
 */
template<
    template<typename> typename WindowManagerT,
    template<typename> typename CanvasT,
    template<typename> typename... Drawers>
class RenderApp<WindowManagerT, CanvasT, Drawers...>::DRW
{
    // TODO: right now all the function in this inner class are public,
    // because variadic friends are still not allowed in C++.
    // It will allowed in C++26: https://stackoverflow.com/a/78246001/5851101
    // As soon as this feature will be available on all the major compilers,
    // the functions will be made private.
    // friend Drawers<RenderApp<WindowManagerT, CanvasT, Drawers...>>...;

public:
    /**
     * @brief A Drawer object can request the viewId of the canvas. This
     * function is called by the Drawer object to request the viewId of the
     * canvas.
     *
     * @return The viewId of the canvas.
     */
    static uint canvasViewId(const RenderApp* r) { return r->dCanvasViewId(); }

    /**
     * @brief A Drawer object can request the size of the canvas, e.g. of the
     * whole window. The Drawer objects draw in its viewport: for the size of
     * what they draw, use canvasViewport().
     *
     * @return The size of the canvas, in physical pixels.
     */
    static Point2<uint> canvasSize(const RenderApp* r)
    {
        return r->dCanvasSize();
    }

    /**
     * @brief A Drawer object can request the viewport: the rectangle of the
     * canvas where the Drawer objects draw. It defines their local coordinates
     * (see CanvasViewport).
     *
     * @return The viewport of the canvas.
     */
    static CanvasViewport canvasViewport(const RenderApp* r)
    {
        return r->dCanvasViewport();
    }

    /**
     * @brief A Drawer object can set the viewport of the canvas, to draw only
     * in a part of it. Only the Drawer objects change the viewport.
     *
     * The viewport changes at the next paint, that is requested by this
     * function: all the Drawer objects have the same viewport for a whole
     * paint. It can be called at each paint: it does nothing if the viewport is
     * the one already set.
     *
     * The viewport is kept when the window is resized. If a part of it is
     * outside the canvas, only the part inside is used. What is outside the
     * viewport is black.
     *
     * @param[in] vp: The viewport, or std::nullopt for the whole canvas.
     */
    static void setCanvasViewport(
        RenderApp*                           r,
        const std::optional<CanvasViewport>& vp)
    {
        r->dSetCanvasViewport(vp);
    }

    /**
     * @brief A Drawer object can request the DPI scale of the window.
     * @return The DPI scale of the window.
     */
    static auto dpiScale(const RenderApp* r)
    {
        return r->WindowManagerType::dpiScale();
    }

    /**
     * @brief A Drawer object can set the default clear color of the canvas.
     *
     * This function is called by the Drawer object to set the color that clears
     * the viewport of the canvas at each paint.
     *
     * @param color: The new default clear color of the canvas.
     */
    static void setCanvasDefaultClearColor(RenderApp* r, const Color& color)
    {
        r->dSetCanvasDefaultClearColor(color);
    }

    /**
     * @brief A Drawer object can request the frame buffer of the canvas.
     *
     * This function is called by the Drawer object to request the frame buffer
     * of the canvas, that can be used to draw on it.
     *
     * @warning This function is supported only if the backend is bgfx.
     *
     * @return The frame buffer of the canvas.
     */
    static auto canvasFrameBuffer(const RenderApp* r)
    {
        return r->dCanvasFrameBuffer();
    }

    /**
     * @brief A Drawer object can request where a rectangle of the canvas is in
     * the frame buffer, that may be larger than the canvas.
     *
     * It is needed only by a Drawer object that draws in rectangles of its own,
     * instead of in the viewport of the canvas: e.g. the two halves of a split
     * screen, each one with its own bgfx view.
     *
     * @param[in] rect: The rectangle, in canvas coordinates. It must be inside
     * the canvas.
     * @return The rectangle to give to `bgfx::setViewRect()` or to
     * `glViewport()`.
     */
    static CanvasRect canvasFrameBufferRect(
        const RenderApp*  r,
        const CanvasRect& rect)
    {
        return r->dCanvasFrameBufferRect(rect);
    }

    /**
     * @brief A Drawer object can request the depth value at a specific point
     * on the canvas. This function is called by the Drawer object to request
     * the depth value at the specified point.
     *
     * @param[in] point: The point where the depth value must be read, in
     * viewport coordinates.
     * @param[in] callback: The callback function that will be called when the
     * depth value is read. The callback function should have the following
     * signature: `void callback(const ReadData& value)`, where `value` float
     * depth value read from the canvas.
     *
     * @return true if the depth requeste is successfully submitted, false
     * otherwise.
     */
    [[nodiscard]] static bool readDepth(
        RenderApp*                          r,
        const Point2i&                      point,
        ReadBufferTypes::CallbackReadBuffer callback = nullptr)
    {
        return r->dReadDepth(point, callback);
    }

    /**
     * @brief A Drawer object can request the ID at a specific point on the
     * canvas. This function is called by the Drawer object to request the ID at
     * the specified point.
     *
     * @param[in] point: The point where the ID must be read, in viewport
     * coordinates.
     * @param[in] callback: The callback function that will be called when the
     * ID is read. The callback function should have the following signature:
     * `void callback(const ReadData& value)`, where `value` is a `ByteData`
     * buffer containing 8 bytes per pixel in the `(2 * radius + 1)` window
     * around `point`: the first 4 bytes (`uint32_t`) pack the Object ID in
     * the lower 16 bits and an optional Custom ID in the upper 16 bits, while
     * the next 4 bytes (`uint32_t`) store the Element ID.
     * @param[in] radius: The radius of the area around the point where the ID
     * must be read. If radius is 0, only the point is read.
     *
     * @return true if the ID request is successfully submitted, false
     * otherwise.
     */
    [[nodiscard]] static bool readId(
        RenderApp*                          r,
        const Point2i&                      point,
        ReadBufferTypes::CallbackReadBuffer callback = nullptr,
        uint                                radius   = 0)
    {
        return r->dReadId(point, callback, radius);
    }

    /**
     * @brief A Drawer object can request a screenshot of the canvas. This
     * function is called by the Drawer object to request a screenshot of the
     * viewport of the canvas.
     *
     * @param[in] filename: The filename where the screenshot will be saved.
     * @param[in] multiplier: The multiplier that will be applied to the
     * canvas image. The default value is 1.
     */
    static void screenshot(
        RenderApp*         r,
        const std::string& filename,
        uint               multiplier = 1)
    {
        r->screenshot(filename, multiplier);
    }

    /**
     * @brief A Drawer object can request to enable/disable continuous redraw.
     */
    static void setContinuousRedraw(RenderApp* r, bool enabled)
    {
        r->dSetContinuousRedraw(enabled);
    }
};

} // namespace vcl

#endif // VCL_RENDER_RENDER_APP_H
