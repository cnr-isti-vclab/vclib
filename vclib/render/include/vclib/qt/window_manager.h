// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_WINDOW_MANAGER_H
#define VCL_QT_WINDOW_MANAGER_H

#include "detail/window_manager_native.h"
#include "input.h"
#include "utils.h"

#include <vclib/render/concepts/render_app.h>
#include <vclib/render/window_managers.h>

#include <vclib/space/core.h>

#include <QAbstractEventDispatcher>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QWindow>

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include "detail/context_restorer.h"

#include <QOpenGLWindow>
#endif

namespace vcl::qt {

template<typename DerivedRenderApp>
class WindowManager :
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        public QOpenGLWindow
#else
        public QWindow
#endif
{
public:
    using ParentType = QWindow;

    static const uint WINDOW_MANAGER_ID = WindowManagerId::QT_WINDOW;

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    static constexpr bool DEFER_RENDER_INIT = true; // Qt calls initializeGL().
#else
    static constexpr bool DEFER_RENDER_INIT = false;
#endif

    explicit WindowManager(QWindow* parent = nullptr) :
            WindowManager("", 1024, 768, parent)
    {
    }

    explicit WindowManager(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768,
        QWindow*           parent = nullptr) :
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
            QOpenGLWindow(QOpenGLWindow::NoPartialUpdate, parent)
#else
            QWindow(parent)
#endif
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");
#ifdef VCLIB_RENDER_BACKEND_BGFX
        detail::WindowManagerNative::initBgfxContext();
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        QSurfaceFormat fmt = format();
        if (fmt.depthBufferSize() <= 0) {
            fmt.setDepthBufferSize(24);
            setFormat(fmt);
        }
#endif
        setGeometry(100, 100, width, height);
        setWindowTitle(windowTitle);
#ifdef VCLIB_RENDER_BACKEND_BGFX
        // The canvas is constructed with the native window: create it here,
        // with its final geometry, so that winId() does not create it while
        // the RenderApp is constructing the canvas.
        QWindow::create();
        mConstructed = true;
#endif
    }

    ~WindowManager() override = default;

    bool isMinimized() const
    {
        return QWindow::visibility() == QWindow::Minimized;
    }

    std::string windowTitle() const { return title().toStdString(); }

    void setWindowTitle(const std::string& title)
    {
        setTitle(QString::fromStdString(title));
    }

    /**
     * @brief Enables or disables continuous (as-fast-as-possible) redrawing.
     *
     * When enabled, the window hooks into the Qt event loop's idle notification
     * (`QAbstractEventDispatcher::aboutToBlock`) to schedule a repaint every
     * time the event loop would otherwise block waiting for events. This
     * produces a render loop equivalent to GLFW's unconditional draw-every-
     * iteration loop, making the window suitable for benchmarking.
     *
     * When disabled (the default), painting only happens in response to
     * explicit `update()` calls triggered by input events or application
     * logic.
     *
     * @note With OpenGL2, enabling it also disables the vertical sync
     * (`swapInterval = 0`), so that the driver does not cap the frame rate
     * to the screen refresh rate, but only if it is called before the window
     * is shown: the format of a created window does not change. With bgfx,
     * the vertical sync follows the reset flags of vcl::Context
     * (`BGFX_RESET_VSYNC` by default, see Context::setResetFlags()).
     *
     * @param[in] enabled: if true, enable continuous redraw; if false,
     *            disconnect the idle hook and restore event-driven behaviour.
     */
    void setContinuousRedraw(bool enabled)
    {
        if (enabled) {
#if defined(VCLIB_RENDER_BACKEND_OPENGL2)
            // Disable vsync so the driver does not cap frame rate
            QSurfaceFormat fmt = format();
            fmt.setSwapInterval(0);
            setFormat(fmt);
#endif
            if (!mContinuousRedrawConn) {
                mContinuousRedrawConn = connect(
                    QAbstractEventDispatcher::instance(),
                    &QAbstractEventDispatcher::aboutToBlock,
                    this,
                    [this]() { update(); });
            }
        }
        else {
            if (mContinuousRedrawConn) {
                disconnect(mContinuousRedrawConn);
                mContinuousRedrawConn = QMetaObject::Connection {};
            }
        }
    }

    Point2f dpiScale() const
    {
        auto* screen = this->screen();
        return Point2f(
            screen ? screen->devicePixelRatio() : 1.0,
            screen ? screen->devicePixelRatio() : 1.0);
    }

    static void* displayId()
    {
        return detail::WindowManagerNative::displayId();
    }

    static vcl::NativeWindowHandleType handleType()
    {
        return detail::WindowManagerNative::handleType();
    }

    void* windowPtr() { return reinterpret_cast<void*>(winId()); }

    void update()
    {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        QOpenGLWindow::update();
#else
        QWindow::requestUpdate();
#endif
    }

    // Calls fn with the rendering context of the window current when applicable
    // (OpenGL), then restores the previous one.
    void runInRenderContext(auto&& fn)
    {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        detail::ContextRestorer restorer;
        makeCurrent();
#endif
        fn();
    }

protected:
    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::Hide) {
            DerivedRenderApp::WM::surfaceHidden(derived());
        }
        else if (event->type() == QEvent::Show) {
            DerivedRenderApp::WM::surfaceShown(derived());
        }
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        return QOpenGLWindow::event(event);
#else
        if (event->type() == QEvent::UpdateRequest) {
            DerivedRenderApp::WM::paint(derived());
            return true;
        }
        return QWindow::event(event);
#endif
    }

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    void initializeGL() override { DerivedRenderApp::WM::init(derived()); }

    void resizeGL(int w, int h) override
    {
        QOpenGLWindow::resizeGL(w, h);
        DerivedRenderApp::WM::resize(
            derived(), w * dpiScale().x(), h * dpiScale().y());
    }
#else
    void resizeEvent(QResizeEvent* event) override
    {
        if (mConstructed) {
            DerivedRenderApp::WM::resize(
                derived(), width() * dpiScale().x(), height() * dpiScale().y());
        }
        QWindow::resizeEvent(event);
        update();
    }

    void exposeEvent(QExposeEvent* event) override
    {
        QWindow::exposeEvent(event);
        update();
    }
#endif

    void keyPressEvent(QKeyEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::keyPress(
            derived(),
            vcl::qt::fromQt((Qt::Key) event->key(), event->modifiers()));
        QWindow::keyPressEvent(event);
        update();
    }

    void keyReleaseEvent(QKeyEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::keyRelease(
            derived(),
            vcl::qt::fromQt((Qt::Key) event->key(), event->modifiers()));
        QWindow::keyReleaseEvent(event);
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mouseMove(
            derived(),
            event->pos().x() * dpiScale().x(),
            event->pos().y() * dpiScale().y());
        QWindow::mouseMoveEvent(event);
        update();
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mousePress(
            derived(),
            vcl::qt::fromQt(event->button()),
            event->pos().x() * dpiScale().x(),
            event->pos().y() * dpiScale().y());
        QWindow::mousePressEvent(event);
        update();
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mouseRelease(
            derived(),
            vcl::qt::fromQt(event->button()),
            event->pos().x() * dpiScale().x(),
            event->pos().y() * dpiScale().y());
        QWindow::mouseReleaseEvent(event);
        update();
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mouseDoubleClick(
            derived(),
            vcl::qt::fromQt(event->button()),
            event->pos().x() * dpiScale().x(),
            event->pos().y() * dpiScale().y());
        QWindow::mouseDoubleClickEvent(event);
        update();
    }

    void wheelEvent(QWheelEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        if (!event->pixelDelta().isNull())
            DerivedRenderApp::WM::mouseScroll(
                derived(), event->pixelDelta().x(), event->pixelDelta().y());
        else
            DerivedRenderApp::WM::mouseScroll(
                derived(), event->angleDelta().x(), event->angleDelta().y());

        QWindow::wheelEvent(event);
        update();
    }

private:
    QMetaObject::Connection mContinuousRedrawConn;

#ifdef VCLIB_RENDER_BACKEND_BGFX
    // False while the constructor creates the native window. The creation may
    // send a resize (e.g. on macOS, when the window lands on another screen),
    // which must not reach the RenderApp: its canvas is constructed after the
    // window manager, and receives the size of the window at its construction.
    bool mConstructed = false;
#endif

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    void paintGL() override { DerivedRenderApp::WM::paint(derived()); }
#else
    void paintEvent(QPaintEvent* event) override
    {
        DerivedRenderApp::WM::paint(derived());
        QWindow::paintEvent(event);
    }
#endif

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl::qt

#endif // VCL_QT_WINDOW_MANAGER_H
