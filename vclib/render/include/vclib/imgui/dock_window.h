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

    /**
     * @brief Constructs a top-level dockable ImGui window.
     *
     * @param[in] title: Window title.
     * @param[in] width: Initial logical window width.
     * @param[in] height: Initial logical window height.
     * @param[in] parent: Optional parent object (used by Qt widget hosts).
     */
    explicit DockWindowT(
        const std::string& title  = "VCLib",
        uint               width  = 1280,
        uint               height = 800,
        ParentType*        parent = nullptr) :
            mApp(title, width, height, parent)
    {
    }

    ~DockWindowT() override = default;

    DockWindowT(const DockWindowT&)            = delete;
    DockWindowT& operator=(const DockWindowT&) = delete;
    DockWindowT(DockWindowT&&)                 = delete;
    DockWindowT& operator=(DockWindowT&&)      = delete;

    // --- Window operations ---

    /// Shows the host OS window.
    void show() { mApp.show(); }

    /// Shows the host OS window maximized.
    void showMaximized() { mApp.showMaximized(); }

    /// Hides the host OS window.
    void hide() { mApp.hide(); }

    /// Resizes the host OS window to the given logical dimensions.
    void resize(uint width, uint height) { mApp.resize(width, height); }

    /// Requests a repaint of the host OS window.
    void update() { mApp.update(); }

    /// Returns the current title of the host OS window.
    std::string windowTitle() const { return mApp.windowTitle(); }

    /// Sets the title of the host OS window.
    void setWindowTitle(const std::string& title)
    {
        mApp.setWindowTitle(title);
    }

    /// Returns the logical width of the host OS window.
    uint width() const { return mApp.width(); }

    /// Returns the logical height of the host OS window.
    uint height() const { return mApp.height(); }

    // --- Docking, panels, and menus ---

    /**
     * @brief Sets the ImGui `.ini` layout persistence file path.
     *
     * Pass an empty string to disable automatic `.ini` persistence. Should be
     * called before the first rendered frame.
     *
     * @param[in] filename: Path to the `.ini` file, or empty to disable.
     */
    void setIniFilename(const std::string& filename)
    {
        mApp.setIniFilename(filename);
    }

    /// Returns the configured ImGui `.ini` filename (empty if disabled).
    const std::string& iniFilename() const { return mApp.iniFilename(); }

    /**
     * @brief Sets a callback invoked inside `ImGui::BeginMainMenuBar()` /
     * `ImGui::EndMainMenuBar()`.
     */
    void setMenuBarCallback(std::function<void()> callback)
    {
        mApp.setMenuBarCallback(std::move(callback));
    }

    /**
     * @brief Sets a callback invoked inside a fixed bottom status bar strip.
     */
    void setStatusBarCallback(std::function<void()> callback)
    {
        mApp.setStatusBarCallback(std::move(callback));
    }

    /**
     * @brief Sets a callback invoked after all panels and viewports (e.g. for
     * modals, popups, or floating overlays).
     */
    void setOverlayCallback(std::function<void()> callback)
    {
        mApp.setOverlayCallback(std::move(callback));
    }

    /**
     * @brief Overrides the default DockBuilder layout routine.
     */
    void setDefaultLayoutBuilder(LayoutBuilderFn builder)
    {
        mApp.setDefaultLayoutBuilder(std::move(builder));
    }

    /// Rebuilds the default dock layout on the next rendered frame.
    void resetLayout() { mApp.resetLayout(); }

    /**
     * @brief Registers a dockable GUI panel and returns its index in
     * `dockPanels()`.
     */
    size_t addDockPanel(DockPanel panel)
    {
        return mApp.addDockPanel(std::move(panel));
    }

    /// Returns a mutable reference to the registered dock panels.
    std::vector<DockPanel>& dockPanels() { return mApp.dockPanels(); }

    /// Returns a const reference to the registered dock panels.
    const std::vector<DockPanel>& dockPanels() const
    {
        return mApp.dockPanels();
    }

    /**
     * @brief Looks up a registered dock panel by its `title` or `menuLabel`.
     * @return Pointer to the matching panel, or `nullptr` if not found.
     */
    DockPanel* findDockPanel(const std::string& title)
    {
        return mApp.findDockPanel(title);
    }

    const DockPanel* findDockPanel(const std::string& title) const
    {
        return mApp.findDockPanel(title);
    }

    /**
     * @brief Draws toggle menu items for registered panels plus "Reset Layout".
     * Must be called inside an open `ImGui::BeginMenu()` block.
     */
    void drawViewMenuItems() { mApp.drawViewMenuItems(); }

    /// Returns the non-owning list of embedded 3D widgets registered with this
    /// host.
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
        // Cast to the WindowManager base because RenderApp privately hides
        // WindowManagerType::runInRenderContext().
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
/**
 * @brief Convenience alias for a GLFW-backed ImGui DockWindowT.
 */
using DockWindow = DockWindowT<glfw::WindowManager>;
#endif

} // namespace vcl::imgui

#endif // VCL_IMGUI_DOCK_WINDOW_H
