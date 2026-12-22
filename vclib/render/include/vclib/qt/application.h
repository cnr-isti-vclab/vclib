// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_APPLICATION_H
#define VCL_QT_APPLICATION_H

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/context.h>
#endif

#include <QApplication>
#if defined(Q_OS_MACOS) && defined(VCLIB_RENDER_BACKEND_BGFX)
#include <QColorSpace>
#include <QSurfaceFormat>
#endif

namespace vcl::qt {

namespace detail {

/**
 * @brief Set the QT_QPA_PLATFORM environment variable to "xcb" to ensure that
 * the XCB platform plugin is used on Linux. This is necessary to ensure that
 * the display ID can be retrieved correctly using
 * QNativeInterface::QX11Application.
 *
 * Call this function before creating the QApplication instance in the main
 * function to ensure that the XCB platform plugin is used on Linux.
 *
 * @code{.cpp}
 * int main(int argc, char** argv)
 * {
 *     vcl::qt::initXcb();
 *     QApplication app(argc, argv);
 *     // ...
 *     return app.exec();
 * }
 * @endcode
 */
inline void initXcb()
{
#ifdef Q_OS_LINUX
#ifndef VCLIB_RENDER_WITH_WAYLAND
    qputenv("QT_QPA_PLATFORM", QByteArray("xcb"));
#endif // VCLIB_RENDER_WITH_WAYLAND
#endif // Q_OS_LINUX
}

/**
 * @brief Utility function to create a QApplication instance with the XCB
 * platform plugin initialized. This function calls initXcb() before creating
 * the QApplication instance to ensure that the XCB platform plugin is used on
 * Linux. On macOS with bgfx, it also defaults the surface color space to sRGB
 * unless the application has explicitly selected another color space.
 *
 * This function can be used as a drop-in replacement for the QApplication
 * constructor in the main function.
 *
 * Usage:
 *
 * @code{.cpp}
 * int main(int argc, char** argv)
 * {
 *     QApplication app = vcl::qt::qAppl(argc, argv);
 *     // ...
 *     return app.exec();
 * }
 * @endcode
 *
 * @param argc
 * @param argv
 * @return a QApplication instance.
 */
inline QApplication qAppl(int& argc, char** argv)
{
    initXcb();
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    // Put every Qt OpenGL context in one share group, so that GPU resources
    // (e.g. textures) can be used by several viewers and stay valid when a
    // QOpenGLWidget is moved to another top-level window (without a common
    // group, Qt gives it a new context that does not see them). Must be set
    // before the QApplication is created: applications that create their own
    // QApplication must set it themselves (see ImGuiDrawer::onInit).
    // Not set with bgfx, which does not use Qt OpenGL contexts: Qt would
    // create an unused global share context at startup.
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
#endif
#if defined(Q_OS_MACOS) && defined(VCLIB_RENDER_BACKEND_BGFX)
    // Qt propagates this color space to Metal layers when attaching them and
    // when the window's backing properties change. VCLib outputs encoded sRGB.
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    if (!format.colorSpace().isValid()) {
        format.setColorSpace(QColorSpace::SRgb);
        QSurfaceFormat::setDefaultFormat(format);
    }
#endif
    return QApplication(argc, argv);
}

} // namespace detail

/**
 * @brief Utility function to retrieve the display ID of the current
 * QApplication instance. This function checks whether the system is using X11
 * or Wayland and retrieves the display ID accordingly.
 *
 * This function is specific for Linux systems and returns a pointer to the
 * display ID. If the system is not using X11 or Wayland, or if the display ID
 * cannot be retrieved, it returns nullptr.
 *
 * If this function is called before the QApplication instance is created, it
 * will return nullptr. Make sure to call this function after the QApplication
 * instance is created.
 *
 * @return a pointer to the display ID, or nullptr if the display ID cannot be
 * retrieved.
 */
inline void* getDisplayId()
{
    void* displayId = nullptr;
#ifdef Q_OS_LINUX
    if (qApp) { // if the QApplication instance is created
        // Get the display ID depending on whether the system is using X11 or
        // Wayland
        if (auto x11App =
                qApp->nativeInterface<QNativeInterface::QX11Application>()) {
            displayId = x11App->display();
        }
        else if (
            auto wayApp = qApp->nativeInterface<
                          QNativeInterface::QWaylandApplication>()) {
            displayId = wayApp->display();
        }
    }
#endif
    return displayId;
}

/**
 * @brief Application class for Qt backend.
 *
 * This class encapsulates QApplication and ensures proper initialization and
 * teardown. It correctly shuts down the rendering context (if BGFX is used)
 * during destruction, avoiding crashes caused by late static resource cleanup.
 * Render windows must be destroyed before the application. With bgfx, Qt
 * initializes a hidden default surface, so Qt windows require swap-chain
 * support and cannot attach to a context initialized with another window.
 */
class Application
{
    QApplication mApp;

public:
    Application(int& argc, char** argv) : mApp(detail::qAppl(argc, argv)) {}

    ~Application()
    {
#ifdef VCLIB_RENDER_BACKEND_BGFX
        vcl::Context::shutdown();
#endif
    }

    int exec() { return mApp.exec(); }
};

} // namespace vcl::qt

#endif // VCL_QT_APPLICATION_H
