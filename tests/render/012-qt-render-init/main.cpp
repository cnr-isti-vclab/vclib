// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/qt/application.h>
#include <vclib/qt/widget_manager.h>
#include <vclib/qt/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/render_app.h>

#include <QElapsedTimer>
#include <QThread>
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include <QOpenGLContext>
#endif

#include <cstdlib>
#include <iostream>

template<typename App>
class InitProbe : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    unsigned inits  = 0;
    unsigned paints = 0;
    bool     valid  = true;

    void onInit(vcl::uint) override
    {
        ++inits;
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        auto* current = QOpenGLContext::currentContext();
        valid &= current && current == this->derived()->context();
#endif
    }

    void onDraw(vcl::uint) override
    {
        valid &= inits > 0;
        ++paints;
    }
};

template<typename Window>
bool showAndWaitForPaint(Window& window)
{
    const unsigned before = window.paints;
    window.show();
    QElapsedTimer timer;
    timer.start();
    while (window.paints == before && timer.elapsed() < 3000) {
        window.update();
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    return window.paints > before && window.valid;
}

template<template<typename> typename Manager>
bool checkInitialization()
{
    using Window = vcl::RenderApp<Manager, vcl::Canvas, InitProbe>;
    Window window("Render initialization", 160, 120);
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    constexpr unsigned expectedAtConstruction = 0;
#else
    constexpr unsigned expectedAtConstruction = 1;
#endif
    if (window.inits != expectedAtConstruction ||
        !showAndWaitForPaint(window) || window.inits != 1)
        return false;

    window.hide();
    QCoreApplication::processEvents();
    if (!showAndWaitForPaint(window))
        return false;
#ifdef VCLIB_RENDER_BACKEND_BGFX
    return window.inits == 1;
#else
    return true;
#endif
}

int main(int argc, char** argv)
{
    if (!std::getenv("VCLIB_RUN_QT_WINDOW_TESTS"))
        return 77;

    vcl::qt::Application app(argc, argv);
    if (!checkInitialization<vcl::qt::WidgetManager>()) {
        std::cerr << "Unexpected render initialization for a Qt widget\n";
        return 1;
    }
    if (!checkInitialization<vcl::qt::WindowManager>()) {
        std::cerr << "Unexpected render initialization for a Qt window\n";
        return 1;
    }
    return 0;
}
