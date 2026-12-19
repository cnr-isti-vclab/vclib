// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

#include <vclib/qt/application.h>
#include <vclib/qt/widget_manager.h>
#include <vclib/qt/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/render_app.h>

#ifdef VCLIB_WITH_IMGUI
#include <vclib/imgui/imgui_drawer.h>
#endif

#include <QApplication>
#include <QCoreApplication>
#include <QPlatformSurfaceEvent>
#include <QThread>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

template<typename App>
class PaintCounter : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;
    unsigned paints = 0;

    void onDraw(vcl::uint) override { ++paints; }
};

// Sends a resize to a window, or to the widget it belongs to, while its native
// window is created, as macOS does when the new window lands on another
// screen: the window manager must not forward it before the RenderApp is
// constructed.
class ResizeOnSurfaceCreated : public QObject
{
public:
    bool eventFilter(QObject* object, QEvent* event) override
    {
        auto* window = qobject_cast<QWindow*>(object);
        if (window && event->type() == QEvent::PlatformSurface &&
            static_cast<QPlatformSurfaceEvent*>(event)->surfaceEventType() ==
                QPlatformSurfaceEvent::SurfaceCreated) {
            QResizeEvent resize(window->size(), window->size());
            QCoreApplication::sendEvent(widgetOf(window), &resize);
        }
        return false;
    }

private:
    static QObject* widgetOf(QWindow* window)
    {
        for (QWidget* widget : QApplication::allWidgets()) {
            if (widget->windowHandle() == window)
                return widget;
        }
        return window;
    }
};

void repaint(QWidget& widget)
{
    widget.repaint();
}

void repaint(QWindow& window)
{
    QEvent event(QEvent::UpdateRequest);
    QCoreApplication::sendEvent(&window, &event);
}

template<typename Window>
bool waitForPaint(Window& window)
{
    const unsigned before = window.paints;
    for (int i = 0; i < 100; ++i) {
        QCoreApplication::processEvents();
        repaint(window);
        if (window.paints > before)
            return true;
        QThread::msleep(10);
    }
    return false;
}

template<template<typename> typename Manager>
bool testWindowOrder(bool firstDestroyedFirst, bool closeBeforeDestroy)
{
    using Window = vcl::RenderApp<Manager, vcl::Canvas, PaintCounter>;
    auto first   = std::make_unique<Window>("First", 400, 300);
    auto second  = std::make_unique<Window>("Second", 400, 300);
    first->show();
    second->show();
    QCoreApplication::processEvents();
    repaint(*first);
    repaint(*second);
    if (!bgfx::isValid(first->frameBuffer()) ||
        !bgfx::isValid(second->frameBuffer())) {
        std::cerr << "A window does not have its own swap chain\n";
        return false;
    }

    auto& closed   = firstDestroyedFirst ? first : second;
    auto& survivor = firstDestroyedFirst ? second : first;
    if (closeBeforeDestroy)
        closed->close();
    closed.reset();
    survivor->close();
    QCoreApplication::processEvents();
    survivor->show();
    if (!waitForPaint(*survivor)) {
        std::cerr << "The surviving window was not painted\n";
        return false;
    }
    survivor.reset();
    return true;
}

bool testForeignDefaultWindow()
{
    QWindow window;
    window.create();
    vcl::Context::init(
        reinterpret_cast<void*>(window.winId()),
        vcl::qt::detail::WindowManagerNative::displayId(),
        vcl::qt::detail::WindowManagerNative::handleType());
    bool rejected = false;
    try {
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas> other;
    }
    catch (const std::runtime_error& error) {
        rejected =
            std::string(error.what())
                .find("Qt windows require a bgfx context") != std::string::npos;
    }
    vcl::Context::shutdown();
    if (!rejected)
        std::cerr << "A foreign default window was not rejected\n";
    return rejected;
}

bool testParentDestruction()
{
    using Window =
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, PaintCounter>;
    auto  survivor = std::make_unique<Window>("Survivor", 400, 300);
    auto  parent   = std::make_unique<QWidget>();
    auto* child    = new Window("Child", 400, 300, parent.get());
    survivor->show();
    parent->show();
    child->show();
    QCoreApplication::processEvents();
    repaint(*survivor);
    repaint(*child);
    parent->hide();
    parent->show();
    QCoreApplication::processEvents();
    repaint(*child);
    parent.reset();

    if (!waitForPaint(*survivor)) {
        std::cerr << "The survivor was not painted after parent destruction\n";
        return false;
    }
    return true;
}

bool testDeleteOnClose()
{
    using Window =
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, PaintCounter>;
    Window           survivor("Survivor", 400, 300);
    QPointer<Window> closed = new Window("Delete on close", 400, 300);
    closed->setAttribute(Qt::WA_DeleteOnClose);
    survivor.show();
    closed->show();
    QCoreApplication::processEvents();
    repaint(survivor);
    repaint(*closed);
    closed->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    if (closed) {
        std::cerr << "The closed window was not deleted\n";
        return false;
    }

    if (!waitForPaint(survivor)) {
        std::cerr << "The survivor was not painted after window deletion\n";
        return false;
    }
    return true;
}

#ifdef VCLIB_WITH_IMGUI
template<typename App>
class ContextCheckDrawer : public vcl::imgui::ImGuiDrawer<App>
{
public:
    using vcl::imgui::ImGuiDrawer<App>::ImGuiDrawer;
    ImGuiContext* context = nullptr;
    unsigned      paints  = 0;

    void onDraw(uint viewId) override
    {
        vcl::imgui::ImGuiDrawer<App>::onDraw(viewId);
        // the drawer must have made its own context current
        context = ImGui::GetCurrentContext();
        ++paints;
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::Begin("Test");
        ImGui::Text("Hello");
        ImGui::End();
    }
};

bool testTwoImGuiWindows()
{
    using Window =
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, ContextCheckDrawer>;
    auto first  = std::make_unique<Window>("First", 400, 300);
    auto second = std::make_unique<Window>("Second", 400, 300);
    first->show();
    second->show();
    if (!waitForPaint(*first) || !waitForPaint(*second) ||
        !waitForPaint(*first)) {
        std::cerr << "An ImGui window was not painted\n";
        return false;
    }
    if (!first->context || first->context == second->context) {
        std::cerr << "ImGui windows do not have separate contexts\n";
        return false;
    }
    // shutting down one backend must not break the other one
    first->close();
    first.reset();
    if (!waitForPaint(*second) || !waitForPaint(*second)) {
        std::cerr << "The surviving ImGui window was not painted\n";
        return false;
    }
    return true;
}

void testImGuiWindow()
{
    using Window = vcl::
        RenderApp<vcl::qt::WidgetManager, vcl::Canvas, vcl::imgui::ImGuiDrawer>;
    Window window("ImGui", 400, 300);
    ImGui::GetIO().IniFilename = nullptr;
    window.show();
    QCoreApplication::processEvents();
    repaint(window);
    window.close();
    window.show();
    QCoreApplication::processEvents();
    repaint(window);
}
#endif

int main(int argc, char** argv)
{
    if (shouldSkipQtWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    vcl::qt::Application   app(argc, argv);
    ResizeOnSurfaceCreated resizeOnSurfaceCreated;
    QCoreApplication::instance()->installEventFilter(&resizeOnSurfaceCreated);
    const bool foreign = testForeignDefaultWindow();
    const bool widgets =
        testWindowOrder<vcl::qt::WidgetManager>(true, true) &&
        testWindowOrder<vcl::qt::WidgetManager>(true, false) &&
        testWindowOrder<vcl::qt::WidgetManager>(false, true) &&
        testWindowOrder<vcl::qt::WidgetManager>(false, false) &&
        testParentDestruction() && testDeleteOnClose();
#ifdef VCLIB_WITH_IMGUI
    testImGuiWindow();
    const bool imgui = testTwoImGuiWindows();
#else
    const bool imgui = true;
#endif
    vcl::Context::shutdown();
    const bool windows = testWindowOrder<vcl::qt::WindowManager>(true, true) &&
                         testWindowOrder<vcl::qt::WindowManager>(true, false) &&
                         testWindowOrder<vcl::qt::WindowManager>(false, true) &&
                         testWindowOrder<vcl::qt::WindowManager>(false, false);
    return foreign && widgets && imgui && windows ? 0 : 1;
}
