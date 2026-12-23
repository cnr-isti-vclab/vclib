// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_IMGUI_DOCK_DRAWER_H
#define VCL_IMGUI_IMGUI_DOCK_DRAWER_H

#include "dock_host.h"
#include "imgui_drawer.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include <algorithm>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vcl::imgui {

/**
 * @brief ImGui drawer that hosts a fullscreen DockSpace, dockable GUI panels,
 * and one or more embedded 3D widgets (`WidgetBase` / `imgui::WidgetManager`).
 *
 * Extends `ImGuiDrawer` without altering its overlay behavior for existing
 * examples. Enables `ImGuiConfigFlags_DockingEnable` and
 * `ConfigWindowsMoveFromTitleBarOnly`, builds or restores the dock layout,
 * renders registered panels and embedded 3D viewports, and routes input events
 * (with physical-pixel local coordinates, drag capture, and smart keyboard
 * focus) to the embedded widgets.
 *
 * Because the fullscreen DockSpace owns the entire host window surface, all
 * input event handlers return `true` to block further propagation to any
 * drawers placed after `ImGuiDockDrawer` on the host `RenderApp`.
 *
 * @tparam DerivedRenderApp The CRTP host `RenderApp` type.
 */
template<typename DerivedRenderApp>
class ImGuiDockDrawer : public ImGuiDrawer<DerivedRenderApp>
{
    using Base = ImGuiDrawer<DerivedRenderApp>;

public:
    /// Signature for custom DockBuilder layout callbacks.
    using LayoutBuilderFn =
        std::function<void(ImGuiID dockSpaceId, const ImVec2& dockSpaceSize)>;

private:
    bool mInitialized = false;

    // .ini persistence (kept alive as std::string because ImGuiIO stores a
    // raw const char* pointer)
    std::string mIniFilename;
    bool        mDisableIni = false;

    // DockSpace and layout state
    std::string     mDockSpaceName        = "VCLibDockSpace";
    ImGuiID         mDockSpaceId          = 0;
    bool            mLayoutInitialized    = false;
    bool            mResetLayoutRequested = false;
    LayoutBuilderFn mCustomLayoutBuilder;

    float mTopDefaultHeightPx = 48.0f;
    float mLeftSplitRatio     = 0.22f;
    float mRightSplitRatio    = 0.25f;
    float mBottomSplitRatio   = 0.22f;

    // UI callbacks and registered panels/widgets
    std::function<void()> mMenuBarCallback;
    std::function<void()> mStatusBarCallback;
    std::function<void()> mOverlayCallback;

    std::vector<DockPanel>   mPanels;
    std::vector<WidgetBase*> mWidgets;

    // Keeps panel callbacks alive across mPanels reallocations/mutations
    // without copying stateful callable objects on each frame.
    struct SharedDrawCallback
    {
        std::shared_ptr<std::function<void()>> fn;

        void operator()() const { (*fn)(); }
    };

    // Event routing state
    WidgetBase*  mCapturedWidget       = nullptr;
    WidgetBase*  mFocusedWidget        = nullptr;
    uint32_t     mCapturedButtonsMask  = 0;
    Point2d      mCapturePressLocalPos = {0.0, 0.0};
    KeyModifiers mLastModifiers        = {KeyModifier::NO_MODIFIER};

    // Extra repaint frames requested on event-driven hosts (Qt) after layout
    // transitions
    uint mLayoutSettleFrames = 0;

protected:
    using DRA = DerivedRenderApp;
    using Base::derived;
    using Base::imguiContext;

public:
    ImGuiDockDrawer() = default;

    ImGuiDockDrawer(uint width, uint height) : Base(width, height) {}

    /// Returns true once `onInit()` has initialized the ImGui context and
    /// docking configuration, and before `onClose()`.
    bool isDockInitialized() const { return mInitialized; }

    // --- Configuration ---

    /**
     * @brief Sets the path to the ImGui `.ini` layout file.
     *
     * Passing an empty string disables automatic `.ini` persistence. Should be
     * called before the first rendered frame so ImGui loads or skips the file
     * on its initial `ImGui::NewFrame()`.
     *
     * @param[in] filename: Path to the `.ini` file, or empty to disable.
     */
    void setIniFilename(const std::string& filename)
    {
        mIniFilename = filename;
        mDisableIni  = filename.empty();
        if (ImGuiContext* ctx = imguiContext()) {
            ImGuiContext* prev = ImGui::GetCurrentContext();
            ImGui::SetCurrentContext(ctx);
            ImGui::GetIO().IniFilename =
                mDisableIni ? nullptr : mIniFilename.c_str();
            if (prev != ctx)
                ImGui::SetCurrentContext(prev);
        }
    }

    /// Returns the configured `.ini` filename (empty if disabled or default).
    const std::string& iniFilename() const { return mIniFilename; }

    /**
     * @brief Sets the callback invoked inside `ImGui::BeginMainMenuBar()`.
     */
    void setMenuBarCallback(std::function<void()> callback)
    {
        mMenuBarCallback = std::move(callback);
    }

    /**
     * @brief Sets the callback invoked inside the bottom status bar strip.
     */
    void setStatusBarCallback(std::function<void()> callback)
    {
        mStatusBarCallback = std::move(callback);
    }

    /**
     * @brief Sets an optional callback invoked after all panels and viewports
     * (useful for modal dialogs, popups, or floating overlays).
     */
    void setOverlayCallback(std::function<void()> callback)
    {
        mOverlayCallback = std::move(callback);
    }

    /**
     * @brief Overrides the default DockBuilder layout routine.
     */
    void setDefaultLayoutBuilder(LayoutBuilderFn builder)
    {
        mCustomLayoutBuilder = std::move(builder);
    }

    /**
     * @brief Requests rebuilding the default dock layout on the next frame.
     */
    void resetLayout()
    {
        mResetLayoutRequested = true;
        requestLayoutSettle(2);
    }

    /**
     * @brief Schedules @p frames extra host repaint frames so event-driven
     * hosts (Qt) settle multi-frame ImGui dock layout transitions immediately.
     *
     * @param[in] frames: Minimum number of extra repaint frames to schedule.
     */
    void requestLayoutSettle(uint frames = 2)
    {
        mLayoutSettleFrames = std::max(mLayoutSettleFrames, frames);
        derived()->update();
    }

    // --- Panels ---

    /**
     * @brief Appends a dockable GUI panel and returns its index in
     * `dockPanels()`.
     */
    size_t addDockPanel(DockPanel panel)
    {
        mPanels.push_back(std::move(panel));
        return mPanels.size() - 1;
    }

    /// Returns a mutable reference to the registered dock panels.
    std::vector<DockPanel>& dockPanels() { return mPanels; }

    /// Returns a const reference to the registered dock panels.
    const std::vector<DockPanel>& dockPanels() const { return mPanels; }

    /**
     * @brief Finds a registered dock panel matching @p title against either
     * `DockPanel::title` or `DockPanel::menuLabel`.
     *
     * @return Pointer to the panel, or `nullptr` if not found.
     */
    DockPanel* findDockPanel(const std::string& title)
    {
        for (auto& panel : mPanels) {
            if (panel.title == title || panel.menuLabel == title)
                return &panel;
        }
        return nullptr;
    }

    const DockPanel* findDockPanel(const std::string& title) const
    {
        for (const auto& panel : mPanels) {
            if (panel.title == title || panel.menuLabel == title)
                return &panel;
        }
        return nullptr;
    }

    /**
     * @brief Draws standard View menu items (toggle per panel + Reset Layout).
     * Must be called inside an open `ImGui::BeginMenu("View")` block.
     */
    void drawViewMenuItems()
    {
        bool anyPanel = false;
        for (auto& panel : mPanels) {
            if (!panel.showInViewMenu)
                continue;
            anyPanel = true;
            if (ImGui::MenuItem(
                    panel.displayMenuLabel().c_str(), nullptr, &panel.visible)) {
                requestLayoutSettle(2);
            }
        }
        if (anyPanel) {
            ImGui::Separator();
        }
        if (ImGui::MenuItem("Reset Layout")) {
            resetLayout();
        }
    }

    // --- Embedded 3D Widgets ---

    /**
     * @brief Registers a non-owning pointer to an embedded 3D widget.
     *
     * Duplicate registrations are ignored. The first registered widget becomes
     * the initial keyboard focus target. A widget whose title is already in use
     * gets a "##N" suffix, which is not displayed: ImGui identifies the
     * windows by their title.
     */
    void registerDockWidget(WidgetBase* widget)
    {
        if (!widget)
            return;
        if (std::find(mWidgets.begin(), mWidgets.end(), widget) ==
            mWidgets.end()) {
            const std::string title  = widget->widgetTitle();
            std::string       unique = title;
            for (uint i = 2; hasWidgetTitled(unique); ++i) {
                unique = title + "##" + std::to_string(i);
            }
            widget->setWidgetTitle(unique);

            mWidgets.push_back(widget);
            if (!mFocusedWidget)
                mFocusedWidget = widget;
            if (mInitialized) {
                requestLayoutSettle(2);
            }
        }
    }

    /**
     * @brief Unregisters an embedded 3D widget and clears any active
     * capture/focus references pointing to it.
     */
    void unregisterDockWidget(WidgetBase* widget)
    {
        if (!widget)
            return;
        if (mCapturedWidget == widget) {
            mCapturedWidget      = nullptr;
            mCapturedButtonsMask = 0;
        }
        if (mFocusedWidget == widget) {
            mFocusedWidget = nullptr;
        }
        std::erase(mWidgets, widget);
        if (!mFocusedWidget && !mWidgets.empty()) {
            mFocusedWidget = mWidgets.front();
        }
    }

    /// Returns the registered embedded 3D widgets in registration order.
    const std::vector<WidgetBase*>& dockWidgets() const { return mWidgets; }

    // --- Drawer lifecycle ---

    void onInit(uint viewId) override
    {
        Base::onInit(viewId);

        ImGuiContext* ctx = imguiContext();
        ImGui::SetCurrentContext(ctx);
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        // Prevent dragging the 3D canvas area from moving floating viewports.
        io.ConfigWindowsMoveFromTitleBarOnly = true;
        if (mDisableIni) {
            io.IniFilename = nullptr;
        }
        else if (!mIniFilename.empty()) {
            io.IniFilename = mIniFilename.c_str();
        }

        size_t initializedCount = 0;
        try {
            for (; initializedCount < mWidgets.size(); ++initializedCount) {
                mWidgets[initializedCount]->onHostInit();
            }
        }
        catch (...) {
            // Roll back already-initialized widgets and ImGui backend/context,
            // because RenderApp::wmInit() will not call onClose() on a drawer
            // whose onInit() threw.
            for (size_t i = initializedCount; i > 0; --i) {
                try {
                    mWidgets[i - 1]->onHostClose();
                }
                catch (...) {
                }
            }
            mInitialized = false;
            try {
                Base::onClose();
            }
            catch (...) {
            }
            throw;
        }
        mInitialized = true;
    }

    void onClose() override
    {
        // Close embedded 3D widgets in reverse order while the host window,
        // rendering context, and ImGui context are still alive, preserving the
        // first exception so full teardown always completes.
        std::exception_ptr error;
        for (auto it = mWidgets.rbegin(); it != mWidgets.rend(); ++it) {
            try {
                (*it)->onHostClose();
            }
            catch (...) {
                if (!error)
                    error = std::current_exception();
            }
        }
        mCapturedWidget      = nullptr;
        mFocusedWidget       = nullptr;
        mCapturedButtonsMask = 0;
        mInitialized         = false;

        try {
            Base::onClose();
        }
        catch (...) {
            if (!error)
                error = std::current_exception();
        }

        if (error)
            std::rethrow_exception(error);
    }

    void onDraw(uint viewId) override
    {
        Base::onDraw(viewId); // starts the ImGui frame

        // 1. Optional main menu bar
        if (mMenuBarCallback && ImGui::BeginMainMenuBar()) {
            mMenuBarCallback();
            ImGui::EndMainMenuBar();
        }

        // 2. Fullscreen DockSpace host window covering the viewport work area
        const ImGuiViewport* viewport = ImGui::GetMainViewport();

        float statusBarHeight = 0.0f;
        if (mStatusBarCallback) {
            statusBarHeight = ImGui::GetFrameHeight();
        }

        ImVec2 dockPos  = viewport->WorkPos;
        ImVec2 dockSize = viewport->WorkSize;
        dockSize.y      = std::max(1.0f, dockSize.y - statusBarHeight);

        ImGui::SetNextWindowPos(dockPos);
        ImGui::SetNextWindowSize(dockSize);
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGuiWindowFlags hostFlags =
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoDocking;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("##VCLibDockSpaceHost", nullptr, hostFlags);
        ImGui::PopStyleVar(3);

        mDockSpaceId = ImGui::GetID(mDockSpaceName.c_str());

        if ((!mLayoutInitialized || mResetLayoutRequested) &&
            dockSize.x > 1.0f && dockSize.y > 1.0f) {
            const ImGuiDockNode* existingNode =
                ImGui::DockBuilderGetNode(mDockSpaceId);
            const bool hasSavedLayout =
                (existingNode != nullptr &&
                 (existingNode->ChildNodes[0] != nullptr ||
                  existingNode->ChildNodes[1] != nullptr ||
                  existingNode->Windows.Size > 0));

            if (mResetLayoutRequested || !hasSavedLayout) {
                if (mCustomLayoutBuilder) {
                    mCustomLayoutBuilder(mDockSpaceId, dockSize);
                }
                else {
                    buildDefaultLayout(mDockSpaceId, dockSize);
                }
                mLayoutSettleFrames = std::max(mLayoutSettleFrames, 2u);
            }
            mLayoutInitialized    = true;
            mResetLayoutRequested = false;
        }

        ImGui::DockSpace(
            mDockSpaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
        ImGui::End();

        // 3. Optional bottom status bar
        if (mStatusBarCallback && statusBarHeight > 0.0f) {
            ImGui::SetNextWindowPos(
                ImVec2(dockPos.x, dockPos.y + dockSize.y));
            ImGui::SetNextWindowSize(ImVec2(dockSize.x, statusBarHeight));
            ImGui::SetNextWindowViewport(viewport->ID);

            ImGuiWindowFlags statusFlags =
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            ImGui::PushStyleVar(
                ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 2.0f));
            if (ImGui::Begin("##VCLibStatusBar", nullptr, statusFlags)) {
                mStatusBarCallback();
            }
            ImGui::End();
            ImGui::PopStyleVar(3);
        }

        // 4. Dockable GUI panels (drawn before 3D viewports so setting changes
        // made in panels are reflected in the 3D scene on the very same frame).
        // Iterate by index and avoid holding references across drawCallback()
        // so callbacks may safely call addDockPanel().
        const size_t panelCount = mPanels.size();
        for (size_t i = 0; i < panelCount && i < mPanels.size(); ++i) {
            if (!mPanels[i].visible)
                continue;

            const bool customPadding =
                (mPanels[i].windowPadding.x() >= 0.0f &&
                 mPanels[i].windowPadding.y() >= 0.0f);
            if (customPadding) {
                ImGui::PushStyleVar(
                    ImGuiStyleVar_WindowPadding,
                    ImVec2(
                        mPanels[i].windowPadding.x(),
                        mPanels[i].windowPadding.y()));
            }

            bool       open  = mPanels[i].visible;
            bool*      pOpen = mPanels[i].closable ? &open : nullptr;
            const bool shown = ImGui::Begin(
                mPanels[i].title.c_str(), pOpen, mPanels[i].windowFlags);

            if (mPanels[i].closable && !open) {
                mPanels[i].visible  = false;
                mLayoutSettleFrames = std::max(mLayoutSettleFrames, 2u);
            }

            if (shown && mPanels[i].drawCallback) {
                auto* wrapped =
                    mPanels[i]
                        .drawCallback.template target<SharedDrawCallback>();
                std::shared_ptr<std::function<void()>> cb;
                if (wrapped) {
                    cb = wrapped->fn;
                }
                else {
                    cb = std::make_shared<std::function<void()>>(
                        std::move(mPanels[i].drawCallback));
                    mPanels[i].drawCallback = SharedDrawCallback {cb};
                }
                (*cb)();
            }
            ImGui::End();

            if (customPadding) {
                ImGui::PopStyleVar();
            }
        }

        // 5. Embedded 3D viewport widgets
        for (WidgetBase* widget : mWidgets) {
            widget->onHostDrawInImGui();
            if (widget->isViewportFocused()) {
                mFocusedWidget = widget;
            }
        }

        // If a fast mouse move + click onto a dock splitter or window border
        // happened in the same OS poll batch before NewFrame(), ImGui has now
        // activated that splitter/resize/move item: cancel the speculative
        // viewport capture immediately with zero drag delta.
        if (mCapturedWidget) {
            const ImGuiContext* ctx      = imguiContext();
            const ImGuiID       activeId = ImGui::GetActiveID();
            const bool          imguiTookDrag =
                !mCapturedWidget->isViewportVisible() ||
                (ctx && ctx->MovingWindow != nullptr) ||
                (activeId != 0 &&
                 activeId != mCapturedWidget->viewportMoveId());
            if (imguiTookDrag) {
                cancelCapturedWidget();
            }
        }

        // 6. Optional modal/popup overlays
        if (mOverlayCallback) {
            mOverlayCallback();
        }
    }

    void onPostFrame(uint frame) override
    {
        for (WidgetBase* widget : mWidgets) {
            widget->onHostPostFrame(frame);
        }
        if (mLayoutSettleFrames > 0) {
            --mLayoutSettleFrames;
            derived()->update();
        }
    }

    // --- Event routing to embedded 3D widgets ---

    bool onKeyPress(Key::Enum key, const KeyModifiers& modifiers) override
    {
        if (imguiCapturesKeyboard())
            return true;

        if (WidgetBase* target = activeKeyboardWidget()) {
            target->onHostSetModifiers(modifiers);
            target->onHostKeyPress(key);
        }
        return true;
    }

    bool onKeyRelease(Key::Enum key, const KeyModifiers& modifiers) override
    {
        if (imguiCapturesKeyboard())
            return true;

        if (WidgetBase* target = activeKeyboardWidget()) {
            target->onHostSetModifiers(modifiers);
            target->onHostKeyRelease(key);
        }
        return true;
    }

    bool onMouseMove(double x, double y, const KeyModifiers& modifiers) override
    {
        WidgetBase* target =
            mCapturedWidget ? mCapturedWidget : findHoveredWidget(x, y);
        if (target) {
            const Point2d origin = target->viewportOriginPx();
            target->onHostSetModifiers(modifiers);
            target->onHostMouseMove(x - origin.x(), y - origin.y());
        }
        return true;
    }

    bool onMousePress(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers) override
    {
        mLastModifiers = modifiers;
        WidgetBase* target =
            mCapturedWidget ? mCapturedWidget : findHoveredWidget(x, y);
        if (target) {
            const Point2d origin = target->viewportOriginPx();
            const double  localX = x - origin.x();
            const double  localY = y - origin.y();
            if (!mCapturedWidget) {
                mCapturePressLocalPos = {localX, localY};
            }
            mCapturedWidget = target;
            mFocusedWidget  = target;
            mCapturedButtonsMask |= buttonBit(button);

            target->onHostSetModifiers(modifiers);
            target->onHostMousePress(button, localX, localY);
        }
        return true;
    }

    bool onMouseRelease(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers) override
    {
        WidgetBase* target =
            mCapturedWidget ? mCapturedWidget : findHoveredWidget(x, y);
        if (target) {
            const Point2d origin = target->viewportOriginPx();
            target->onHostSetModifiers(modifiers);
            target->onHostMouseRelease(button, x - origin.x(), y - origin.y());
        }
        if (mCapturedWidget) {
            mCapturedButtonsMask &= ~buttonBit(button);
            if (mCapturedButtonsMask == 0) {
                mCapturedWidget = nullptr;
            }
        }
        return true;
    }

    bool onMouseDoubleClick(
        MouseButton::Enum   button,
        double              x,
        double              y,
        const KeyModifiers& modifiers) override
    {
        mLastModifiers = modifiers;
        WidgetBase* target =
            mCapturedWidget ? mCapturedWidget : findHoveredWidget(x, y);
        if (target) {
            const Point2d origin = target->viewportOriginPx();
            const double  localX = x - origin.x();
            const double  localY = y - origin.y();
            if (!mCapturedWidget) {
                mCapturePressLocalPos = {localX, localY};
            }
            mCapturedWidget = target;
            mFocusedWidget  = target;
            mCapturedButtonsMask |= buttonBit(button);

            target->onHostSetModifiers(modifiers);
            target->onHostMouseDoubleClick(button, localX, localY);
        }
        return true;
    }

    bool onMouseScroll(double x, double y, const KeyModifiers& modifiers)
        override
    {
        WidgetBase* target =
            mCapturedWidget ? mCapturedWidget : findHoveredWidget();
        if (target) {
            target->onHostSetModifiers(modifiers);
            target->onHostMouseScroll(x, y);
        }
        return true;
    }

private:
    static uint32_t buttonBit(MouseButton::Enum button)
    {
        const uint idx = static_cast<uint>(button);
        return idx < 32 ? (1u << idx) : 0u;
    }

    bool hasWidgetTitled(const std::string& title) const
    {
        return std::ranges::any_of(mWidgets, [&](const WidgetBase* w) {
            return w->widgetTitle() == title;
        });
    }

    // Synthesizes zero-delta button releases on the captured widget when ImGui
    // claims an ongoing drag (e.g. dock splitter or window move).
    void cancelCapturedWidget()
    {
        if (!mCapturedWidget)
            return;

        WidgetBase*    widget = mCapturedWidget;
        const uint32_t mask   = mCapturedButtonsMask;
        mCapturedWidget       = nullptr;
        mCapturedButtonsMask  = 0;

        widget->onHostSetModifiers(mLastModifiers);
        for (uint i = 0; i < 32; ++i) {
            if (mask & (1u << i)) {
                widget->onHostMouseRelease(
                    static_cast<MouseButton::Enum>(i),
                    mCapturePressLocalPos.x(),
                    mCapturePressLocalPos.y());
            }
        }
    }

    bool isViewportMoveId(ImGuiID id) const
    {
        if (id == 0)
            return false;
        for (const WidgetBase* w : mWidgets) {
            if (w->viewportMoveId() == id)
                return true;
        }
        return false;
    }

    // Returns true when Dear ImGui currently owns keyboard input and key events
    // must not be forwarded to embedded 3D viewports.
    // Note: io.WantCaptureKeyboard cannot be used directly here because in a
    // fullscreen DockSpace with ImGuiConfigFlags_NavEnableKeyboard, any focused
    // docked window (including the 3D viewport itself) sets io.NavActive=true,
    // which forces io.WantCaptureKeyboard=true at all times.
    bool imguiCapturesKeyboard() const
    {
        ImGuiContext* ctx = imguiContext();
        if (!ctx)
            return false;
        ImGui::SetCurrentContext(ctx);

        const ImGuiIO& io = ImGui::GetIO();
        if (io.WantTextInput)
            return true;

        if (ctx->OpenPopupStack.Size > 0)
            return true;

        if (io.NavVisible)
            return true;

        if (ctx->ActiveId != 0 &&
            (ctx->MovingWindow != nullptr ||
             !isViewportMoveId(ctx->ActiveId))) {
            return true;
        }

        return false;
    }

    WidgetBase* findHoveredWidget() const
    {
        for (WidgetBase* w : mWidgets) {
            if (w->isViewportVisible() && w->isViewportHovered())
                return w;
        }
        return nullptr;
    }

    // Two-stage hit test: requires ImGui's z-ordered hover flag (excluding
    // overlapping popups/panels) plus a physical-pixel AABB check to reject
    // fast cursor moves that left the viewport before the next ImGui NewFrame.
    WidgetBase* findHoveredWidget(double x, double y) const
    {
        for (WidgetBase* w : mWidgets) {
            if (!w->isViewportVisible() || !w->isViewportHovered())
                continue;
            const Point2d origin = w->viewportOriginPx();
            const Point2d size   = w->viewportSizePx();
            if (x >= origin.x() && y >= origin.y() &&
                x < origin.x() + size.x() && y < origin.y() + size.y()) {
                return w;
            }
        }
        return nullptr;
    }

    // Keyboard routing fallback: last focused viewport -> any currently
    // focused/hovered viewport -> first visible viewport.
    WidgetBase* activeKeyboardWidget() const
    {
        if (mFocusedWidget && mFocusedWidget->isViewportVisible())
            return mFocusedWidget;
        for (WidgetBase* w : mWidgets) {
            if (w->isViewportVisible() &&
                (w->isViewportFocused() || w->isViewportHovered())) {
                return w;
            }
        }
        for (WidgetBase* w : mWidgets) {
            if (w->isViewportVisible())
                return w;
        }
        return nullptr;
    }

    bool hasEntryInArea(DockArea area) const
    {
        for (const auto& panel : mPanels) {
            if (panel.defaultArea == area)
                return true;
        }
        for (const WidgetBase* widget : mWidgets) {
            if (widget->defaultDockArea() == area)
                return true;
        }
        return false;
    }

    void buildDefaultLayout(ImGuiID dockSpaceId, const ImVec2& dockSpaceSize)
    {
        ImGui::DockBuilderRemoveNode(dockSpaceId);
        ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockSpaceId, dockSpaceSize);

        ImGuiID centerId = dockSpaceId;
        ImGuiID topId    = 0;
        ImGuiID leftId   = 0;
        ImGuiID rightId  = 0;
        ImGuiID bottomId = 0;

        if (hasEntryInArea(DockArea::TOP)) {
            const float topRatio = std::clamp(
                mTopDefaultHeightPx / std::max(1.0f, dockSpaceSize.y),
                0.04f,
                0.20f);
            ImGui::DockBuilderSplitNode(
                centerId, ImGuiDir_Up, topRatio, &topId, &centerId);
            if (ImGuiDockNode* topNode = ImGui::DockBuilderGetNode(topId)) {
                topNode->LocalFlags |= ImGuiDockNodeFlags_AutoHideTabBar;
            }
        }

        if (hasEntryInArea(DockArea::LEFT)) {
            ImGui::DockBuilderSplitNode(
                centerId, ImGuiDir_Left, mLeftSplitRatio, &leftId, &centerId);
        }

        if (hasEntryInArea(DockArea::RIGHT)) {
            ImGui::DockBuilderSplitNode(
                centerId, ImGuiDir_Right, mRightSplitRatio, &rightId, &centerId);
        }

        if (hasEntryInArea(DockArea::BOTTOM)) {
            ImGui::DockBuilderSplitNode(
                centerId, ImGuiDir_Down, mBottomSplitRatio, &bottomId, &centerId);
        }

        if (ImGuiDockNode* centerNode = ImGui::DockBuilderGetNode(centerId)) {
            centerNode->LocalFlags |= ImGuiDockNodeFlags_AutoHideTabBar;
        }

        auto targetNodeFor = [&](DockArea area) -> ImGuiID {
            switch (area) {
            case DockArea::CENTER: return centerId;
            case DockArea::LEFT: return leftId;
            case DockArea::RIGHT: return rightId;
            case DockArea::TOP: return topId;
            case DockArea::BOTTOM: return bottomId;
            case DockArea::FLOATING: return 0;
            }
            return 0;
        };

        for (const auto& panel : mPanels) {
            if (ImGuiID nodeId = targetNodeFor(panel.defaultArea)) {
                ImGui::DockBuilderDockWindow(panel.title.c_str(), nodeId);
            }
        }
        for (const WidgetBase* widget : mWidgets) {
            if (ImGuiID nodeId = targetNodeFor(widget->defaultDockArea())) {
                ImGui::DockBuilderDockWindow(
                    widget->widgetTitle().c_str(), nodeId);
            }
        }

        ImGui::DockBuilderFinish(dockSpaceId);
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_IMGUI_DOCK_DRAWER_H
