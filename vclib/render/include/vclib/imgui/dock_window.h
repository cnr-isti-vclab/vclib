// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_DOCK_WINDOW_H
#define VCL_IMGUI_DOCK_WINDOW_H

#ifdef VCLIB_WITH_GLFW
#include <vclib/glfw/window_manager.h>
#endif

#include <vclib/imgui/dock_host.h>
#include <vclib/imgui/imgui_dock_drawer.h>
#include <vclib/render/canvas.h>
#include <vclib/render/render_app.h>

#include <functional>
#include <string>
#include <vector>

namespace vcl::imgui {

/**
 * @brief Top-level OS window hosting a Dear ImGui DockSpace, dockable GUI
 * panels, and one or more embedded 3D widgets (RenderApp<imgui::WidgetManager,
 * ...>).
 *
 * This is the ImGui counterpart of QMainWindow: it can be backed by either
 * vcl::glfw::WindowManager or vcl::qt::WidgetManager, and implements DockHost
 * so embedded widgets can be attached to it independently of the OS window
 * backend.
 *
 * @tparam WindowManagerT The OS window manager (e.g. glfw::WindowManager or
 * qt::WidgetManager).
 */
template<template<typename> typename WindowManagerT>
class DockWindowT : public DockHost
{
    using HostApp = vcl::RenderApp<
        WindowManagerT,
        vcl::Canvas,
        vcl::imgui::ImGuiDockDrawer>;

    HostApp mApp;

public:
    using ParentType      = typename HostApp::ParentType;
    using LayoutBuilderFn = typename ImGuiDockDrawer<HostApp>::LayoutBuilderFn;

    explicit DockWindowT(
        const std::string& title  = "VCLib",
        uint               width  = 1280,
        uint               height = 800,
        ParentType*        parent = nullptr) :
            mApp(title, width, height, parent)
    {
    }

    ~DockWindowT() override = default;

    // --- Window operations ---

    void show() { mApp.show(); }

    void showMaximized() { mApp.showMaximized(); }

    void hide() { mApp.hide(); }

    void resize(uint width, uint height) { mApp.resize(width, height); }

    void update() { mApp.update(); }

    std::string windowTitle() const { return mApp.windowTitle(); }

    void setWindowTitle(const std::string& title)
    {
        mApp.setWindowTitle(title);
    }

    uint width() const { return mApp.width(); }

    uint height() const { return mApp.height(); }

    // --- Docking, panels, and menus ---

    void setIniFilename(const std::string& filename)
    {
        mApp.setIniFilename(filename);
    }

    const std::string& iniFilename() const { return mApp.iniFilename(); }

    void setMenuBarCallback(std::function<void()> callback)
    {
        mApp.setMenuBarCallback(std::move(callback));
    }

    void setStatusBarCallback(std::function<void()> callback)
    {
        mApp.setStatusBarCallback(std::move(callback));
    }

    void setOverlayCallback(std::function<void()> callback)
    {
        mApp.setOverlayCallback(std::move(callback));
    }

    void setDefaultLayoutBuilder(LayoutBuilderFn builder)
    {
        mApp.setDefaultLayoutBuilder(std::move(builder));
    }

    void resetLayout() { mApp.resetLayout(); }

    size_t addDockPanel(DockPanel panel)
    {
        return mApp.addDockPanel(std::move(panel));
    }

    std::vector<DockPanel>& dockPanels() { return mApp.dockPanels(); }

    const std::vector<DockPanel>& dockPanels() const
    {
        return mApp.dockPanels();
    }

    DockPanel* findDockPanel(const std::string& title)
    {
        return mApp.findDockPanel(title);
    }

    void drawViewMenuItems() { mApp.drawViewMenuItems(); }

    const std::vector<WidgetBase*>& dockWidgets() const
    {
        return mApp.dockWidgets();
    }

    // --- DockHost implementation ---

    void registerWidget(WidgetBase* widget) override
    {
        mApp.registerDockWidget(widget);
    }

    void unregisterWidget(WidgetBase* widget) override
    {
        mApp.unregisterDockWidget(widget);
    }

    bool isRenderInitialized() const override
    {
        return mApp.isDockInitialized();
    }

    void requestHostUpdate() override { mApp.update(); }

    void setHostContinuousRedraw(bool enabled) override
    {
        mApp.setContinuousRedraw(enabled);
    }

    void runInHostRenderContext(const std::function<void()>& fn) override
    {
        static_cast<WindowManagerT<HostApp>&>(mApp).runInRenderContext(fn);
    }

    Point2f hostDpiScale() const override { return mApp.dpiScale(); }

    bool isHostMinimized() const override { return mApp.isMinimized(); }

    void requestLayoutSettle(uint frames = 2) override
    {
        mApp.requestLayoutSettle(frames);
    }
};

#ifdef VCLIB_WITH_GLFW
using DockWindow = DockWindowT<glfw::WindowManager>;
#endif

} // namespace vcl::imgui

#endif // VCL_IMGUI_DOCK_WINDOW_H
