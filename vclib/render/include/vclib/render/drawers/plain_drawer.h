// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_DRAWERS_PLAIN_DRAWER_H
#define VCL_RENDER_DRAWERS_PLAIN_DRAWER_H

#include <vclib/base.h>

#include <type_traits>

namespace vcl {

/**
 * @brief The PlainDrawer class is the base of the drawers: it implements every
 * member function of the DrawerConcept doing nothing. Derive from it (or from
 * EventDrawer, to receive input events) and override what you need.
 *
 * @par What the RenderApp guarantees
 *
 * - `onInit(viewId)` is called once, when the rendering context is ready,
 *   before any other member function. With a window manager that defers the
 *   initialization (Qt with OpenGL 2) this happens when the window is first
 *   shown: a window that is never shown is never initialized. If the
 *   `onInit` of a drawer throws, the drawers initialized before it are
 *   closed, in reverse order, then the canvas; its own `onClose` is not
 *   called, and no other member function is called afterwards.
 * - `onResize` receives the size of the viewport of the canvas, that may be
 *   smaller than the window (see CanvasViewport). Everything a drawer draws or
 *   receives is in the coordinates of the viewport. If it is empty, `onDraw` is
 *   called all the same, for the drawers that draw on the whole canvas (e.g.
 *   ImGui); the others have nothing to draw.
 * - `onResize`, the draw member functions (`onDraw`, `onDrawContent`,
 *   `onDrawId`, `onPostDraw`) and the input events are called only after
 *   `onInit` and before `onClose`. If the window has been resized before
 *   `onInit`, `onResize` is called with the last size right after it, before
 *   the first draw: if it throws, all the drawers are closed, in reverse
 *   order, then the canvas, as for a failed `onInit`.
 * - `onClose()` is called once, only if `onInit` has returned: when the
 *   window manager destroys the window (glfw: when the user closes it, or when
 *   the glfw::Application is destroyed), or else when the RenderApp is
 *   destroyed. The drawers are closed in reverse order, then the canvas. If
 *   the `onClose` of a drawer throws, the others and the canvas are closed all
 *   the same, then the exception propagates.
 * - From `onInit` to `onClose`, the window, the canvas and every drawer are
 *   alive, and `derived()` can be used.
 * - `onInit`, `onResize`, the draw member functions and `onClose` are called
 *   with the rendering context of the window current. The input events are
 *   not: do not render there, store the request and serve it at the next draw.
 *   Exception: a window that outlives its application is closed after the
 *   application has shut the context down. Only headless windows with bgfx
 *   can outlive it: glfw::Application closes its windows, and Qt windows
 *   must be destroyed before the qt::Application. Release the rendering
 *   resources only if the context is still initialized (bgfx:
 *   `vcl::Context::isInitialized()`), as the vclib render objects do.
 *
 * @par What a drawer must do
 *
 * - Acquire the rendering resources (e.g. GPU buffers, view ids) in `onInit`
 *   and release them in `onClose`. Do not rely on the destructor for them: it
 *   may run when no context is current. If `onInit` throws, release first
 *   what it has already acquired, as a constructor would.
 * - Release in the destructor only what the constructor acquired. The
 *   destructor runs after the RenderApp destructor: it must not use
 *   `derived()`.
 * - Do not make contexts current, nor save and restore them: the window
 *   manager does it.
 * - Do not act on the window of any viewer in the draw member functions (e.g.
 *   from a GUI button): do not create, show, hide, resize or close one. The
 *   window manager may run the hooks of that viewer at once, in the middle of
 *   the draw of this window: they make its rendering context (and, with
 *   ImGuiDrawer, its ImGui context) current, and with bgfx they may submit a
 *   frame. Store the request and serve it outside the draw.
 * - Set the state that belongs to the context (e.g. OpenGL 2 `glEnable` and
 *   light parameters) at each draw, not only in `onInit`: the window manager
 *   may give the window a new context (Qt, when a widget changes top-level
 *   window) without initializing the drawers again.
 *
 * Drawable objects (e.g. meshes) are not drawers: they may be shared by
 * several windows and outlive them, and they release their own resources (see
 * DrawableObjectConcept).
 */
template<typename DerivedRenderApp>
class PlainDrawer
{
protected:
    using DRA = DerivedRenderApp;

public:
    PlainDrawer() = default;

    PlainDrawer(uint, uint) {}

    // called once, when the rendering context is ready: acquire the rendering
    // resources here
    virtual void onInit(uint viewId) {}

    virtual void onResize(uint width, uint height) {}

    virtual void onDraw(uint viewId) { onDrawContent(viewId); }

    virtual void onDrawId(uint viewId) {}

    virtual void onDrawContent(uint viewId) {}

    virtual void onPostDraw() {}

    // called once, if onInit has returned, while the window is still
    // alive: release what onInit acquired
    virtual void onClose() {}

protected:
    /**
     * @brief Returns a pointer to the RenderApp, const if the drawer that
     * calls it is const.
     *
     * The cast starts from the drawer that calls the function (deduced as
     * `Self`), which the RenderApp inherits once. It cannot start from
     * PlainDrawer: every drawer of the RenderApp has its own PlainDrawer base,
     * and the cast would be ambiguous.
     *
     * A drawer that calls it declares `using Base::derived;` (where `Base` is
     * its base class) in a protected section, then calls `derived()`: since
     * the base class depends on the template parameter, an unqualified call
     * does not find it without the using-declaration. The section is
     * protected so that the drawers derived from it can declare it too.
     */
    template<typename Self>
    auto* derived(this Self& self)
    {
        using RenderApp =
            std::conditional_t<std::is_const_v<Self>, const DRA, DRA>;
        return static_cast<RenderApp*>(&self);
    }
};

} // namespace vcl

#endif // VCL_RENDER_DRAWERS_PLAIN_DRAWER_H
