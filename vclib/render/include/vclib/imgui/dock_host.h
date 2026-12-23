// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_DOCK_HOST_H
#define VCL_IMGUI_DOCK_HOST_H

#include <vclib/render/input.h>
#include <vclib/space/core/point.h>

#include <imgui/imgui.h>

#include <functional>
#include <string>

namespace vcl::imgui {

/**
 * @brief Default docking area for a panel or embedded 3D widget inside a
 * DockHost.
 */
enum class DockArea {
    CENTER,   ///< Central DockSpace region (typically 3D viewports).
    LEFT,     ///< Left split sidebar.
    RIGHT,    ///< Right split sidebar.
    TOP,      ///< Top strip (typically a toolbar).
    BOTTOM,   ///< Bottom strip (typically a logger or console).
    FLOATING, ///< Undocked floating window.
};

/**
 * @brief Descriptor for a dockable ImGui panel hosted by an ImGuiDockDrawer.
 */
struct DockPanel
{
    /// ImGui window name and docking ID (e.g. "Meshes###Meshes").
    std::string title;

    /// Human-readable label shown in the View menu (defaults to title).
    std::string menuLabel;

    /// Initial docking area when building or resetting the layout.
    DockArea defaultArea = DockArea::RIGHT;

    /// Current visibility state (bound to ImGui::Begin's p_open).
    bool visible = true;

    /// Whether the panel exposes a close button ('X').
    bool closable = true;

    /// Whether the panel is listed in the automatic View menu items.
    bool showInViewMenu = true;

    /// Extra ImGuiWindowFlags passed to ImGui::Begin().
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_None;

    /// Optional window padding override; negative values keep the style value.
    Point2f windowPadding = {-1.0f, -1.0f};

    /// Callback invoked between ImGui::Begin() and ImGui::End().
    std::function<void()> drawCallback;

    /**
     * @brief Returns `menuLabel` if non-empty, otherwise falls back to `title`.
     */
    const std::string& displayMenuLabel() const
    {
        return menuLabel.empty() ? title : menuLabel;
    }
};

/**
 * @brief Non-template interface implemented by embedded 3D widgets
 * (RenderApp<imgui::WidgetManager, ...>) registered inside a DockHost.
 */
class WidgetBase
{
public:
    virtual ~WidgetBase() = default;

    /// Returns the ImGui window title / docking identifier of this widget.
    virtual const std::string& widgetTitle() const = 0;

    /// Changes the ImGui window title / docking identifier of this widget.
    virtual void setWidgetTitle(const std::string& title) = 0;

    /// Returns the default DockArea used when building the initial layout.
    virtual DockArea defaultDockArea() const { return DockArea::CENTER; }

    /**
     * @brief Lifecycle hook invoked once when the host rendering context is
     * ready.
     */
    virtual void onHostInit() = 0;

    /**
     * @brief Lifecycle hook invoked before the host window and rendering
     * context are torn down.
     */
    virtual void onHostClose() = 0;

    /**
     * @brief Renders this embedded widget during the host's ImGui frame.
     *
     * Invoked while the host's ImGui context is current. Opens the widget's
     * dockable window, resizes and paints its offscreen canvas, displays the
     * color attachment via `ImGui::Image()`, and updates hover/focus/rect
     * state for input routing.
     */
    virtual void onHostDrawInImGui() = 0;

    /**
     * @brief Invoked after the host submits its backend frame (e.g.
     * `bgfx::frame()`), allowing deferred GPU readbacks to advance.
     *
     * @param[in] frame: Frame counter submitted by the host backend.
     */
    virtual void onHostPostFrame(uint frame) = 0;

    /// Returns true if the cursor is over the 3D viewport image with no other
    /// ImGui item hovered or active.
    virtual bool isViewportHovered() const = 0;

    /// Returns true if this widget's ImGui window currently has focus.
    virtual bool isViewportFocused() const = 0;

    /// Returns true if the viewport window is open and not collapsed/clipped.
    virtual bool isViewportVisible() const = 0;

    /// Returns the ImGui window MoveId used to distinguish viewport drags from
    /// dock splitter/resize drags.
    virtual ImGuiID viewportMoveId() const = 0;

    /// Returns the top-left origin of the 3D image in host physical pixels.
    virtual Point2d viewportOriginPx() const = 0;

    /// Returns the size of the 3D image in physical framebuffer pixels.
    virtual Point2d viewportSizePx() const = 0;

    /// Event forwarding from the host (mouse coordinates already translated to
    /// local viewport physical pixels).
    virtual void onHostSetModifiers(const KeyModifiers& modifiers) = 0;
    virtual void onHostKeyPress(Key::Enum key)                     = 0;
    virtual void onHostKeyRelease(Key::Enum key)                   = 0;
    virtual void onHostMouseMove(double x, double y)               = 0;
    virtual void onHostMousePress(
        MouseButton::Enum button,
        double            x,
        double            y)                                       = 0;
    virtual void onHostMouseRelease(
        MouseButton::Enum button,
        double            x,
        double            y)                                       = 0;
    virtual void onHostMouseDoubleClick(
        MouseButton::Enum button,
        double            x,
        double            y)                                       = 0;
    virtual void onHostMouseScroll(double x, double y)             = 0;
};

/**
 * @brief Non-template host interface passed as ParentType* to
 * vcl::imgui::WidgetManager, decoupling embedded 3D widgets from the OS window
 * manager (GLFW or Qt) used by the host window.
 */
class DockHost
{
public:
    virtual ~DockHost() = default;

    /// Registers an embedded 3D widget with this host (non-owning).
    virtual void registerWidget(WidgetBase* widget) = 0;

    /// Unregisters a previously registered embedded 3D widget.
    virtual void unregisterWidget(WidgetBase* widget) = 0;

    /// Returns true once the host rendering context has been initialized.
    virtual bool isRenderInitialized() const = 0;

    /// Schedules a repaint of the host OS window (required on Qt).
    virtual void requestHostUpdate() = 0;

    /// Enables or disables continuous redraw on the host OS window.
    virtual void setHostContinuousRedraw(bool enabled) = 0;

    /// Executes fn() with the host's rendering context current (OpenGL2).
    virtual void runInHostRenderContext(const std::function<void()>& fn) = 0;

    /// DPI scale of the host window.
    virtual Point2f hostDpiScale() const = 0;

    /// Returns true when the host OS window is minimized.
    virtual bool isHostMinimized() const = 0;

    /// Requests a few extra repaint frames so event-driven hosts (Qt) settle
    /// immediately after ImGui dock layout changes.
    virtual void requestLayoutSettle(uint frames = 2) = 0;
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_DOCK_HOST_H
