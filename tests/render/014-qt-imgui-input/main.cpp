// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

#include <vclib/imgui/imgui_drawer.h>
#include <vclib/qt/application.h>
#include <vclib/qt/widget_manager.h>
#include <vclib/qt/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/event_drawer.h>
#include <vclib/render/render_app.h>

#include <imgui/imgui.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QThread>

#include <iostream>
#include <set>
#include <string>

// records the ImGui input state seen by the frames of a viewer
template<typename App>
class InputProbe : public vcl::imgui::ImGuiDrawer<App>
{
    using Base = vcl::imgui::ImGuiDrawer<App>;

public:
    using Base::Base;

    ImGuiContext* imguiContext = nullptr;
    unsigned      frames       = 0;
    ImVec2        mousePos;
    bool          ctrl = false;

    std::set<ImGuiKey> keysDown;     // down in the last frame
    std::set<ImGuiKey> keysEverDown; // down in any frame

    void onInit(vcl::uint viewId) override
    {
        Base::onInit(viewId);
        // the window manager may deactivate a viewer after the test sends its
        // input (e.g. on Linux, when it activates the other viewer): ImGui
        // would clear the input
        ImGui::GetIO().ConfigDebugIgnoreFocusLoss = true;
    }

    void onDraw(vcl::uint viewId) override
    {
        // makes the context of the viewer current and starts a frame, which
        // processes the queued input events
        Base::onDraw(viewId);

        const ImGuiIO& io = ImGui::GetIO();
        imguiContext      = ImGui::GetCurrentContext();
        ++frames;
        mousePos = io.MousePos;
        ctrl |= io.KeyCtrl;
        keysDown.clear();
        for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
            if (ImGui::IsKeyDown(ImGuiKey(k)))
                keysDown.insert(ImGuiKey(k));
        }
        keysEverDown.insert(keysDown.begin(), keysDown.end());
    }
};

using Viewer = vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, InputProbe>;

// records the events of the mouse buttons
template<typename App>
class ButtonProbe : public vcl::EventDrawer<App>
{
public:
    using vcl::EventDrawer<App>::EventDrawer;

    bool        painted = false;
    std::string events;

    void onDraw(vcl::uint) override { painted = true; }

    bool onMousePress(
        vcl::MouseButton::Enum,
        double,
        double,
        const vcl::KeyModifiers&) override
    {
        events += "press ";
        return false;
    }

    bool onMouseRelease(
        vcl::MouseButton::Enum,
        double,
        double,
        const vcl::KeyModifiers&) override
    {
        events += "release ";
        return false;
    }

    bool onMouseDoubleClick(
        vcl::MouseButton::Enum,
        double,
        double,
        const vcl::KeyModifiers&) override
    {
        events += "double ";
        return false;
    }
};

// repaints the viewer until the condition holds (or a timeout expires)
template<typename App, typename Condition>
bool waitFor(App& viewer, Condition condition)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 3000) {
        viewer.update();
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    return condition();
}

// native codes of a key, as the Qt platform plugin stores them in the events
struct NativeKey
{
    quint32 scanCode;
    quint32 virtualKey;
};

// the left and right Shift keys, and the right key that Qt reports as
// Qt::Key_Control (Command on macOS)
#if defined(Q_OS_MACOS)
// virtual key codes (kVK_* in HIToolbox/Events.h)
constexpr NativeKey LEFT_SHIFT    = {0, 0x38};
constexpr NativeKey RIGHT_SHIFT   = {0, 0x3C};
constexpr NativeKey RIGHT_CONTROL = {0, 0x36};
#elif defined(Q_OS_WIN)
// scan codes (bit 0x100 set for extended keys) and virtual keys
constexpr NativeKey LEFT_SHIFT    = {0x002A, 0x10};
constexpr NativeKey RIGHT_SHIFT   = {0x0036, 0x10};
constexpr NativeKey RIGHT_CONTROL = {0x011D, 0x11};
#else
// X11 and Wayland: key codes and XKB key symbols
constexpr NativeKey LEFT_SHIFT    = {50, 0xffe1};
constexpr NativeKey RIGHT_SHIFT   = {62, 0xffe2};
constexpr NativeKey RIGHT_CONTROL = {105, 0xffe4};
#endif

// presses and releases a key on the viewer while the ImGui context of
// another viewer is current, and checks which ImGui key was down
bool checkKey(
    Viewer&               viewer,
    Viewer&               other,
    Qt::Key               key,
    Qt::KeyboardModifiers modifiers,
    NativeKey             native,
    ImGuiKey              expected,
    ImGuiKey              unexpected)
{
    viewer.keysEverDown.clear();
    ImGui::SetCurrentContext(other.imguiContext);
    QKeyEvent press(
        QEvent::KeyPress,
        key,
        modifiers,
        native.scanCode,
        native.virtualKey,
        0);
    QCoreApplication::sendEvent(&viewer, &press);
    const bool down =
        waitFor(viewer, [&] { return viewer.keysDown.contains(expected); });

    ImGui::SetCurrentContext(other.imguiContext);
    QKeyEvent release(
        QEvent::KeyRelease,
        key,
        Qt::NoModifier,
        native.scanCode,
        native.virtualKey,
        0);
    QCoreApplication::sendEvent(&viewer, &release);
    const bool released =
        waitFor(viewer, [&] { return !viewer.keysDown.contains(expected); });

    return down && released && !viewer.keysEverDown.contains(unexpected);
}

#ifdef Q_OS_MACOS
// Qt sends the events of a modifier key only when the modifier changes: when
// the left Shift is pressed, then the right one, and the left one is released,
// then the right one, Qt sends only a press with the code of the left key and
// a release with the code of the right key. The events store the modifiers
// before them.
bool checkOverlappingShiftKeys(Viewer& viewer)
{
    QKeyEvent press(
        QEvent::KeyPress,
        Qt::Key_Shift,
        Qt::NoModifier,
        LEFT_SHIFT.scanCode,
        LEFT_SHIFT.virtualKey,
        0);
    QCoreApplication::sendEvent(&viewer, &press);
    const bool down = waitFor(
        viewer, [&] { return viewer.keysDown.contains(ImGuiKey_LeftShift); });

    QKeyEvent release(
        QEvent::KeyRelease,
        Qt::Key_Shift,
        Qt::ShiftModifier,
        RIGHT_SHIFT.scanCode,
        RIGHT_SHIFT.virtualKey,
        0);
    QCoreApplication::sendEvent(&viewer, &release);
    const bool released = waitFor(viewer, [&] {
        return !viewer.keysDown.contains(ImGuiKey_LeftShift) &&
               !viewer.keysDown.contains(ImGuiKey_RightShift);
    });
    return down && released;
}
#endif

// As with GLFW, the second click of a double click is only a double click: with
// a press too, the drawers would receive more presses than releases.
template<template<typename> typename WindowManagerT>
bool checkDoubleClick()
{
    vcl::RenderApp<WindowManagerT, vcl::Canvas, ButtonProbe> app(
        "Double click", 200, 150);
    app.show();
    if (!waitFor(app, [&] { return app.painted; }))
        return false;

    auto send = [&](QEvent::Type type, Qt::MouseButtons buttons) {
        const QPointF pos(12, 34);
        QMouseEvent   event(
            type, pos, pos, Qt::LeftButton, buttons, Qt::NoModifier);
        QCoreApplication::sendEvent(&app, &event);
    };
    send(QEvent::MouseButtonPress, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, Qt::NoButton);
    send(QEvent::MouseButtonDblClick, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, Qt::NoButton);

    return app.events == "press release double release ";
}

/**
 * @brief Test that the input events of a Qt viewer reach its own ImGui context
 * when the context of another viewer is current, and that ImGui sees the
 * keyboard modifiers and tells the left modifier keys from the right ones,
 * also when both Shift keys are down on macOS. Also test that a double click is
 * not also a press, in a Qt widget and in a Qt window.
 */
int main(int argc, char** argv)
{
    if (shouldSkipQtWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    vcl::qt::Application app(argc, argv);

    if (!checkDoubleClick<vcl::qt::WidgetManager>()) {
        std::cerr << "Wrong events for a double click in a widget\n";
        return 1;
    }
    if (!checkDoubleClick<vcl::qt::WindowManager>()) {
        std::cerr << "Wrong events for a double click in a window\n";
        return 1;
    }

    Viewer first("First", 200, 150);
    Viewer second("Second", 200, 150);
    first.show();
    second.show();
    if (!waitFor(first, [&] { return first.frames > 0; }) ||
        !waitFor(second, [&] { return second.frames > 0; })) {
        std::cerr << "The viewers were not painted\n";
        return 1;
    }

    // the ImGui context of the second viewer is current when the events of the
    // first one arrive (e.g. because the second viewer has just been painted)
    ImGui::SetCurrentContext(second.imguiContext);
    QMouseEvent move(
        QEvent::MouseMove,
        QPointF(12, 34),
        QPointF(12, 34),
        Qt::NoButton,
        Qt::NoButton,
        Qt::NoModifier);
    QCoreApplication::sendEvent(&first, &move);

    // Ctrl+A (Cmd+A on macOS): ImGui reports the shortcut modifier in
    // io.KeyCtrl on every platform
    ImGui::SetCurrentContext(second.imguiContext);
    QKeyEvent press(QEvent::KeyPress, Qt::Key_A, Qt::ControlModifier);
    QCoreApplication::sendEvent(&first, &press);

    const bool moved = waitFor(first, [&] {
        return first.mousePos.x == 12 && first.mousePos.y == 34;
    });
    const bool pressed =
        waitFor(first, [&] { return first.keysEverDown.contains(ImGuiKey_A); });

    QKeyEvent release(QEvent::KeyRelease, Qt::Key_A, Qt::NoModifier);
    QCoreApplication::sendEvent(&first, &release);

    if (!moved || !pressed) {
        std::cerr << "Input events of a viewer were lost while the ImGui "
                     "context of another viewer was current\n";
        return 1;
    }
    if (!first.ctrl) {
        std::cerr << "ImGui did not see the Control modifier\n";
        return 1;
    }

    if (!checkKey(
            first,
            second,
            Qt::Key_Return,
            Qt::NoModifier,
            {},
            ImGuiKey_Enter,
            ImGuiKey_KeypadEnter) ||
        !checkKey(
            first,
            second,
            Qt::Key_Enter,
            Qt::KeypadModifier,
            {},
            ImGuiKey_KeypadEnter,
            ImGuiKey_Enter)) {
        std::cerr << "ImGui did not distinguish Return from keypad Enter\n";
        return 1;
    }

    // on macOS the right Command key is ImGui's right Ctrl (ImGui swaps Cmd
    // and Ctrl)
    if (!checkKey(
            first,
            second,
            Qt::Key_Shift,
            Qt::ShiftModifier,
            LEFT_SHIFT,
            ImGuiKey_LeftShift,
            ImGuiKey_RightShift) ||
        !checkKey(
            first,
            second,
            Qt::Key_Shift,
            Qt::ShiftModifier,
            RIGHT_SHIFT,
            ImGuiKey_RightShift,
            ImGuiKey_LeftShift) ||
        !checkKey(
            first,
            second,
            Qt::Key_Control,
            Qt::ControlModifier,
            RIGHT_CONTROL,
            ImGuiKey_RightCtrl,
            ImGuiKey_LeftCtrl)) {
        std::cerr << "ImGui did not tell the left modifier keys from the "
                     "right ones\n";
        return 1;
    }

#ifdef Q_OS_MACOS
    if (!checkOverlappingShiftKeys(first)) {
        std::cerr << "A Shift key stayed down after both Shift keys were "
                     "released\n";
        return 1;
    }
#endif
    return 0;
}
