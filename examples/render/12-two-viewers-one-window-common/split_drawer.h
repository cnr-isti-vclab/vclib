// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef SPLIT_DRAWER_H
#define SPLIT_DRAWER_H

#include "get_drawable_mesh.h"

#include <vclib/render/canvas.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/headless_manager.h>
#include <vclib/render/render_app.h>

#include <algorithm>
#include <array>
#include <functional>

// The window manager of a viewer that has no window of its own: SplitDrawer
// gives it a part of a window, paints it and sends it the events.
template<typename DerivedRenderApp>
class PartManager : public vcl::HeadlessManager<DerivedRenderApp>
{
    using Base = vcl::HeadlessManager<DerivedRenderApp>;

    vcl::CanvasRect       mArea; // of the window
    std::function<void()> mUpdateWindow;

public:
    using Base::Base;

    // it is initialized by SplitDrawer, together with the window
    static constexpr bool DEFER_RENDER_INIT = true;

    void init(const std::function<void()>& updateWindow)
    {
        mUpdateWindow = updateWindow;
        DerivedRenderApp::WM::init(derived());
    }

    void close() { DerivedRenderApp::WM::close(derived()); }

    void paint(const vcl::ParentSurface& surface)
    {
        mArea = surface.area;
        DerivedRenderApp::WM::setParentSurface(derived(), surface);
        DerivedRenderApp::WM::paint(derived());
    }

    // The viewer asks to be painted: only the window can do it.
    void update()
    {
        if (mUpdateWindow)
            mUpdateWindow();
    }

    // The positions are given in the window, and sent from the top left corner
    // of the area.

    bool contains(double x, double y) const
    {
        return x >= mArea.x && x < mArea.x + mArea.width && y >= mArea.y &&
               y < mArea.y + mArea.height;
    }

    void sendMouseMove(double x, double y)
    {
        DerivedRenderApp::WM::mouseMove(derived(), x - mArea.x, y - mArea.y);
    }

    void sendMousePress(vcl::MouseButton::Enum button, double x, double y)
    {
        DerivedRenderApp::WM::mousePress(
            derived(), button, x - mArea.x, y - mArea.y);
    }

    void sendMouseRelease(vcl::MouseButton::Enum button, double x, double y)
    {
        DerivedRenderApp::WM::mouseRelease(
            derived(), button, x - mArea.x, y - mArea.y);
    }

    void sendMouseDoubleClick(vcl::MouseButton::Enum button, double x, double y)
    {
        DerivedRenderApp::WM::mouseDoubleClick(
            derived(), button, x - mArea.x, y - mArea.y);
    }

    void sendMouseScroll(double dx, double dy)
    {
        DerivedRenderApp::WM::mouseScroll(derived(), dx, dy);
    }

    void sendKeyPress(vcl::Key::Enum key)
    {
        DerivedRenderApp::WM::keyPress(derived(), key);
    }

    void sendKeyRelease(vcl::Key::Enum key)
    {
        DerivedRenderApp::WM::keyRelease(derived(), key);
    }

    void setModifiers(const vcl::KeyModifiers& modifiers)
    {
        DerivedRenderApp::WM::setModifiers(derived(), modifiers);
    }

private:
    auto* derived() { return static_cast<DerivedRenderApp*>(this); }
};

using Viewer = vcl::RenderApp<PartManager, vcl::Canvas, vcl::ViewerDrawer>;

// Splits the window in two viewers, along its longer side.
template<typename DerivedRenderApp>
class SplitDrawer : public vcl::EventDrawer<DerivedRenderApp>
{
    using Base = vcl::EventDrawer<DerivedRenderApp>;

    // between the viewers: here the window shows its own background
    static constexpr vcl::uint LINE_WIDTH = 4;

    std::array<Viewer, 2> mViewers = {
        Viewer("First", 0, 0),
        Viewer("Second", 0, 0)};

    // The viewer under the mouse receives the events. It does not change while
    // a button is pressed, so a drag can go on outside it.
    vcl::uint mActive         = 0;
    vcl::uint mPressedButtons = 0;

public:
    using Base::Base;

    Viewer& viewer(vcl::uint i) { return mViewers.at(i); }

    void onInit(vcl::uint) override
    {
        for (Viewer& viewer : mViewers)
            viewer.init([this] { Base::derived()->update(); });
    }

    void onClose() override
    {
        for (Viewer& viewer : mViewers)
            viewer.close();
    }

    // The areas are computed at each paint, so they always fit the window.
    void onDraw(vcl::uint) override
    {
        using DRW = DerivedRenderApp::DRW;

        vcl::ParentSurface surface;
        surface.size = DRW::canvasSize(Base::derived());
#ifdef VCLIB_RENDER_BACKEND_BGFX
        surface.frameBuffer = DRW::canvasFrameBuffer(Base::derived());
#endif

        const vcl::uint w = surface.size.x(), h = surface.size.y();
        const vcl::uint longer = std::max(w, h);
        const vcl::uint half =
            longer > LINE_WIDTH ? (longer - LINE_WIDTH) / 2 : 0;

        const std::array<vcl::CanvasRect, 2> sideBySide = {
            vcl::CanvasRect {0,        0, half, h},
            vcl::CanvasRect {w - half, 0, half, h}
        };
        const std::array<vcl::CanvasRect, 2> stacked = {
            vcl::CanvasRect {0, 0,        w, half},
            vcl::CanvasRect {0, h - half, w, half}
        };

        for (vcl::uint i = 0; i < 2; ++i) {
            surface.area = w >= h ? sideBySide[i] : stacked[i];
            mViewers[i].paint(surface);
        }
    }

    bool onMouseMove(double x, double y, const vcl::KeyModifiers& modifiers)
        override
    {
        activeViewer(x, y, modifiers).sendMouseMove(x, y);
        return false;
    }

    bool onMousePress(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers) override
    {
        activeViewer(x, y, modifiers).sendMousePress(button, x, y);
        ++mPressedButtons;
        return false;
    }

    bool onMouseDoubleClick(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers) override
    {
        activeViewer(x, y, modifiers).sendMouseDoubleClick(button, x, y);
        ++mPressedButtons;
        return false;
    }

    bool onMouseRelease(
        vcl::MouseButton::Enum   button,
        double                   x,
        double                   y,
        const vcl::KeyModifiers& modifiers) override
    {
        activeViewer(x, y, modifiers).sendMouseRelease(button, x, y);
        if (mPressedButtons > 0)
            --mPressedButtons;
        return false;
    }

    bool onMouseScroll(double dx, double dy, const vcl::KeyModifiers& modifiers)
        override
    {
        activeViewer(modifiers).sendMouseScroll(dx, dy);
        return false;
    }

    bool onKeyPress(vcl::Key::Enum key, const vcl::KeyModifiers& modifiers)
        override
    {
        activeViewer(modifiers).sendKeyPress(key);
        return false;
    }

    bool onKeyRelease(vcl::Key::Enum key, const vcl::KeyModifiers& modifiers)
        override
    {
        activeViewer(modifiers).sendKeyRelease(key);
        return false;
    }

private:
    Viewer& activeViewer(const vcl::KeyModifiers& modifiers)
    {
        mViewers[mActive].setModifiers(modifiers);
        return mViewers[mActive];
    }

    Viewer& activeViewer(double x, double y, const vcl::KeyModifiers& modifiers)
    {
        for (vcl::uint i = 0; i < 2 && mPressedButtons == 0; ++i) {
            if (mViewers[i].contains(x, y))
                mActive = i;
        }
        return activeViewer(modifiers);
    }
};

// The viewers show the same mesh, with a different shading.
inline void addMeshes(auto& splitWindow)
{
    using enum vcl::MeshRenderInfo::Surface;

    vcl::DrawableMesh<vcl::TriMesh> drawable = getDrawableMesh<vcl::TriMesh>();
    auto                            settings = drawable.renderSettings();

    for (vcl::uint i = 0; i < 2; ++i) {
        settings.setSurface(i == 0 ? SHADING_FLAT : SHADING_SMOOTH);
        drawable.setRenderSettings(settings);
        splitWindow.viewer(i).pushDrawableObject(drawable);
        splitWindow.viewer(i).fitScene();
    }
}

#endif // SPLIT_DRAWER_H
