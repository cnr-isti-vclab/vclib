// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_WIDGET_MANAGER_H
#define VCL_IMGUI_WIDGET_MANAGER_H

#include "dock_host.h"

#include <vclib/render/concepts/render_app.h>
#include <vclib/render/window_managers.h>
#include <vclib/space/core/point.h>

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx_imgui/imgui_impl_bgfx.h>

#include <bgfx/bgfx.h>
#endif

#include <cmath>
#include <cstdint>
#include <string>

namespace vcl::imgui {

/**
 * @brief WindowManager implementation that embeds a RenderApp inside a
 * dockable Dear ImGui window hosted by a DockHost (e.g. DockWindowT).
 *
 * This is the ImGui counterpart of vcl::qt::WidgetManager: the hosted
 * RenderApp renders into an offscreen framebuffer (`winId() == nullptr`,
 * `OWNS_FRAME == false`) and displays its color attachment via ImGui::Image().
 * All viewport coordinates, resizes, and input events delivered to the canvas
 * and drawers are automatically translated to local physical framebuffer pixels
 * `[0, vw) x [0, vh)`.
 *
 * @note Construct the DockHost before any RenderApp<imgui::WidgetManager, ...>
 * that registers with it, so the host outlives its embedded widgets.
 */
template<typename DerivedRenderApp>
class WidgetManager : public WidgetBase
{
    DockHost* mHost = nullptr;

    std::string mTitle = "Viewport";
    DockArea    mDefaultDockArea = DockArea::CENTER;

    uint mLogicalWidth  = 0;
    uint mLogicalHeight = 0;
    uint mPixelWidth    = 0;
    uint mPixelHeight   = 0;

    Point2d mViewportOriginPx = {0.0, 0.0};
    Point2d mViewportSizePx   = {0.0, 0.0};

    bool mRenderInitialized = false;
    bool mOpen              = true;
    bool mVisible           = false;
    bool mClosable          = false;
    bool    mHovered      = false;
    bool    mFocused      = false;
    ImGuiID mWindowMoveId = 0;

    ImGuiWindowFlags mExtraWindowFlags = ImGuiWindowFlags_None;

public:
    /**
     * @brief Parent type required by `WindowManagerConcept`. Points to the
     * non-template `DockHost` managing this embedded widget.
     */
    using ParentType = DockHost;

    /**
     * @brief Identifier for the embedded ImGui widget window manager.
     */
    static const uint WINDOW_MANAGER_ID = WindowManagerId::IMGUI_WIDGET;

    // Initialization runs when the host's rendering context is ready (either
    // from onHostInit() or lazily on the first ImGui frame).
    static constexpr bool DEFER_RENDER_INIT = true;

    // The host owns and submits the backend frame (e.g. bgfx::frame()).
    static constexpr bool OWNS_FRAME = false;

    /**
     * @brief Constructs an embedded widget with default title and size.
     *
     * @param[in] parent: Host `DockHost` with which to register (may be null).
     */
    WidgetManager(ParentType* parent = nullptr) :
            WidgetManager("Viewport", 1024, 768, parent)
    {
    }

    /**
     * @brief Constructs an embedded widget and registers it with @p parent.
     *
     * @param[in] windowTitle: ImGui window title / docking identifier.
     * @param[in] width: Initial logical width (updated from ImGui layout each
     * frame).
     * @param[in] height: Initial logical height (updated from ImGui layout each
     * frame).
     * @param[in] parent: Host `DockHost` that outlives this widget.
     */
    WidgetManager(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768,
        ParentType*        parent = nullptr) :
            mHost(parent), mTitle(windowTitle), mLogicalWidth(width),
            mLogicalHeight(height)
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");

        if (mHost) {
            // Do not call onHostInit() here: Canvas and Drawers are constructed
            // after this WindowManager base class.
            mHost->registerWidget(this);
        }
    }

    ~WidgetManager() override
    {
        if (mHost) {
            mHost->unregisterWidget(this);
        }
    }

    WidgetManager(const WidgetManager&)            = delete;
    WidgetManager& operator=(const WidgetManager&) = delete;
    WidgetManager(WidgetManager&&)                 = delete;
    WidgetManager& operator=(WidgetManager&&)      = delete;

    // --- WindowManagerConcept interface ---

    const std::string& windowTitle() const { return mTitle; }

    void setWindowTitle(const std::string& title) { mTitle = title; }

    uint width() const { return mLogicalWidth; }

    uint height() const { return mLogicalHeight; }

    bool isMinimized() const
    {
        return !mVisible || mPixelWidth == 0 || mPixelHeight == 0 ||
               (mHost && mHost->isHostMinimized());
    }

    Point2f dpiScale() const
    {
        return mHost ? mHost->hostDpiScale() : Point2f(1.0f, 1.0f);
    }

    void* winId() const { return nullptr; }

    static void* displayId() { return nullptr; }

    static vcl::NativeWindowHandleType handleType()
    {
        return vcl::NativeWindowHandleType::DEFAULT;
    }

    void update()
    {
        if (mHost) {
            mHost->requestHostUpdate();
        }
    }

    void setContinuousRedraw(bool enabled)
    {
        if (mHost) {
            mHost->setHostContinuousRedraw(enabled);
        }
    }

    void runInRenderContext(auto&& fn)
    {
        if (mHost) {
            mHost->runInHostRenderContext(
                [&fn]() { std::forward<decltype(fn)>(fn)(); });
        }
        else {
            std::forward<decltype(fn)>(fn)();
        }
    }

    // --- ImGui dockable widget configuration ---

    /// Sets the initial dock region used when building or resetting the layout.
    void setDefaultDockArea(DockArea area) { mDefaultDockArea = area; }

    /// Returns the configured initial dock region.
    DockArea defaultDockArea() const override { return mDefaultDockArea; }

    /// Controls whether the viewport's ImGui tab/window displays a close ('X')
    /// button.
    void setClosable(bool closable) { mClosable = closable; }

    /// Returns true if the viewport can be closed by the user.
    bool isClosable() const { return mClosable; }

    /**
     * @brief Opens or closes a closable viewport and requests settle frames on
     * event-driven hosts.
     */
    void setOpen(bool open)
    {
        mOpen = open;
        if (mHost) {
            mHost->requestLayoutSettle(2);
        }
    }

    /// Returns true if the viewport is currently open.
    bool isOpen() const { return mOpen; }

    /// Sets extra `ImGuiWindowFlags` appended when opening the viewport window.
    void setExtraWindowFlags(ImGuiWindowFlags flags)
    {
        mExtraWindowFlags = flags;
    }

    // --- WidgetBase implementation (called by ImGuiDockDrawer / DockHost) ---

    const std::string& widgetTitle() const override { return mTitle; }

    void setWidgetTitle(const std::string& title) override { mTitle = title; }

    void onHostInit() override
    {
        if (!mRenderInitialized) {
            mRenderInitialized = true;
            DerivedRenderApp::WM::init(derived());
        }
    }

    void onHostClose() override { DerivedRenderApp::WM::close(derived()); }

    void onHostDrawInImGui() override
    {
        // Lazy initialization handles widgets constructed after the host's
        // onInit() already ran (e.g. GLFW or Qt+bgfx where DEFER_RENDER_INIT
        // is false).
        if (!mRenderInitialized) {
            mRenderInitialized = true;
            DerivedRenderApp::WM::init(derived());
        }

        if (mClosable && !mOpen) {
            mVisible = false;
            mHovered = false;
            mFocused = false;
            return;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

        const ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
            mExtraWindowFlags;

        const bool wasOpen = mOpen;
        bool*      pOpen   = mClosable ? &mOpen : nullptr;
        const bool shown   = ImGui::Begin(mTitle.c_str(), pOpen, flags);

        if (wasOpen && !mOpen && mHost) {
            mHost->requestLayoutSettle(2);
        }

        mVisible = shown && (!mClosable || mOpen);
        mHovered = false;
        mFocused = false;

        if (mVisible) {
            const ImGuiIO&       io       = ImGui::GetIO();
            const ImGuiViewport* viewport = ImGui::GetMainViewport();

            const ImVec2 cursorPos = ImGui::GetCursorScreenPos();
            const ImVec2 avail     = ImGui::GetContentRegionAvail();

            // Convert ImGui logical content rect to physical framebuffer pixels
            // to match the offscreen render target and host mouse coordinates.
            const float scaleX = io.DisplayFramebufferScale.x > 0.0f ?
                                     io.DisplayFramebufferScale.x :
                                     1.0f;
            const float scaleY = io.DisplayFramebufferScale.y > 0.0f ?
                                     io.DisplayFramebufferScale.y :
                                     1.0f;

            const uint pxW = avail.x > 1.0f ?
                                 static_cast<uint>(std::lround(avail.x * scaleX)) :
                                 0u;
            const uint pxH = avail.y > 1.0f ?
                                 static_cast<uint>(std::lround(avail.y * scaleY)) :
                                 0u;

            mLogicalWidth  = avail.x > 0.0f ?
                                 static_cast<uint>(std::lround(avail.x)) :
                                 0u;
            mLogicalHeight = avail.y > 0.0f ?
                                 static_cast<uint>(std::lround(avail.y)) :
                                 0u;

            mViewportOriginPx = {
                double(cursorPos.x - viewport->Pos.x) * double(scaleX),
                double(cursorPos.y - viewport->Pos.y) * double(scaleY)};
            mViewportSizePx = {double(pxW), double(pxH)};

            if (pxW > 0 && pxH > 0) {
                if (pxW != mPixelWidth || pxH != mPixelHeight) {
                    mPixelWidth  = pxW;
                    mPixelHeight = pxH;
                    DerivedRenderApp::WM::resize(derived(), pxW, pxH);
                }

                // Render the 3D scene into the offscreen target before
                // referencing its color texture in ImGui::Image().
                DerivedRenderApp::WM::paint(derived());

                drawCanvasTexture(avail);

                if (const ImGuiWindow* win = ImGui::GetCurrentWindow()) {
                    mWindowMoveId = win->MoveId;
                }

                // Checking hover on the image item while ensuring no ImGui
                // interactive item (e.g. dock splitter within border padding,
                // resize handle, tab, or popup) is hovered or active prevents
                // viewport drags from starting when interacting with dock UI.
                mHovered = ImGui::IsItemHovered() &&
                           !ImGui::IsAnyItemHovered() &&
                           !ImGui::IsAnyItemActive();
                mFocused = ImGui::IsWindowFocused();
            }
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void onHostPostFrame(uint frame) override
    {
        DerivedRenderApp::WM::postFrame(derived(), frame);
    }

    bool isViewportHovered() const override { return mHovered; }

    bool isViewportFocused() const override { return mFocused; }

    bool isViewportVisible() const override { return mVisible; }

    ImGuiID viewportMoveId() const override { return mWindowMoveId; }

    Point2d viewportOriginPx() const override { return mViewportOriginPx; }

    Point2d viewportSizePx() const override { return mViewportSizePx; }

    void onHostSetModifiers(const KeyModifiers& modifiers) override
    {
        DerivedRenderApp::WM::setModifiers(derived(), modifiers);
    }

    void onHostKeyPress(Key::Enum key) override
    {
        DerivedRenderApp::WM::keyPress(derived(), key);
    }

    void onHostKeyRelease(Key::Enum key) override
    {
        DerivedRenderApp::WM::keyRelease(derived(), key);
    }

    void onHostMouseMove(double x, double y) override
    {
        DerivedRenderApp::WM::mouseMove(derived(), x, y);
    }

    void onHostMousePress(
        MouseButton::Enum button,
        double            x,
        double            y) override
    {
        DerivedRenderApp::WM::mousePress(derived(), button, x, y);
    }

    void onHostMouseRelease(
        MouseButton::Enum button,
        double            x,
        double            y) override
    {
        DerivedRenderApp::WM::mouseRelease(derived(), button, x, y);
    }

    void onHostMouseDoubleClick(
        MouseButton::Enum button,
        double            x,
        double            y) override
    {
        DerivedRenderApp::WM::mouseDoubleClick(derived(), button, x, y);
    }

    void onHostMouseScroll(double x, double y) override
    {
        DerivedRenderApp::WM::mouseScroll(derived(), x, y);
    }

private:
    void drawCanvasTexture(const ImVec2& avail) const
    {
#ifdef VCLIB_RENDER_BACKEND_BGFX
        const bgfx::TextureHandle tex =
            DerivedRenderApp::WM::canvasColorTexture(derived());
        if (bgfx::isValid(tex)) {
            const bool   originBottomLeft = bgfx::getCaps()->originBottomLeft;
            const ImVec2 uv0 =
                originBottomLeft ? ImVec2(0.0f, 1.0f) : ImVec2(0.0f, 0.0f);
            const ImVec2 uv1 =
                originBottomLeft ? ImVec2(1.0f, 0.0f) : ImVec2(1.0f, 1.0f);
            // IMGUI_FLAGS_NONE copies the 3D render target opaquely without
            // blending against the ImGui window background.
            ImGui::Image(tex, IMGUI_FLAGS_NONE, 0, avail, uv0, uv1);
        }
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        const uint tex = DerivedRenderApp::WM::canvasColorTexture(derived());
        if (tex != 0) {
            // Flip V coordinates because OpenGL textures have bottom-left
            // origin while ImGui expects top-left.
            ImGui::Image(
                static_cast<ImTextureID>(static_cast<uintptr_t>(tex)),
                avail,
                ImVec2(0.0f, 1.0f),
                ImVec2(1.0f, 0.0f));
        }
#endif
    }

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_WIDGET_MANAGER_H
