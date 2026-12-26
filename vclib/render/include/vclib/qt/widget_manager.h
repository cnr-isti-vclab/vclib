// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_QT_WIDGET_MANAGER_H
#define VCL_QT_WIDGET_MANAGER_H

#include "detail/window_manager_native.h"
#include "input.h"

#include <vclib/render/concepts/render_app.h>
#include <vclib/render/window_managers.h>

#include <vclib/space/core.h>

#if defined(VCLIB_RENDER_BACKEND_BGFX)
#include <QWidget>
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
#include "detail/context_restorer.h"

#include <QOpenGLWidget>
#endif

#include <QAbstractEventDispatcher>
#include <QGuiApplication>
#include <QMetaObject>
#include <QMouseEvent>
#include <QThread>

namespace vcl::qt {

template<typename DerivedRenderApp>
class WidgetManager :
#if defined(VCLIB_RENDER_BACKEND_BGFX)
        public QWidget
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        public QOpenGLWidget
#endif
{
#if defined(VCLIB_RENDER_BACKEND_BGFX)
    using Base = QWidget;
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
    using Base = QOpenGLWidget;
#endif

public:
    /**
     * @brief The ParentType is the type of the parent class. It is used to
     * initialize the base class (if any). In the qt::WidgetManager, the parent
     * class is the QWidget class.
     */
    using ParentType = QWidget;

    /**
     * @brief The WINDOW_MANAGER_ID is the ID of the window manager. It is used
     * to identify the window manager implementation (if necessary) by the
     * DerivedRenderApp class.
     */
    static const uint WINDOW_MANAGER_ID = WindowManagerId::QT_WIDGET;

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    static constexpr bool DEFER_RENDER_INIT = true; // Qt calls initializeGL().
#else
    static constexpr bool DEFER_RENDER_INIT = false;
#endif

    static constexpr bool OWNS_FRAME = true;

    WidgetManager(QWidget* parent = nullptr) : Base(parent) { construct(); }

    explicit WidgetManager(
        const std::string& windowTitle,
        uint               width  = 1024,
        uint               height = 768,
        QWidget*           parent = nullptr) : Base(parent)
    {
        setGeometry(100, 100, width, height);
        setWindowTitle(windowTitle);
        construct();
    }

    ~WidgetManager() = default;

    std::string windowTitle() const
    {
        return QWidget::windowTitle().toStdString();
    }

    void setWindowTitle(const std::string& title)
    {
        QWidget::setWindowTitle(QString::fromStdString(title));
    }

    Point2f dpiScale() const { return Point2f(pixelRatio(), pixelRatio()); }

    static void* displayId()
    {
        return detail::WindowManagerNative::displayId();
    }

    static vcl::NativeWindowHandleType handleType()
    {
        return detail::WindowManagerNative::handleType();
    }

    // Calls fn with the rendering context of the widget current when applicable
    // (OpenGL), then restores the previous one.
    void runInRenderContext(auto&& fn)
    {
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        detail::ContextRestorer restorer;
        makeCurrent();
#endif
        fn();
    }

    QPaintEngine* paintEngine() const override { return nullptr; }

    using Base::update;

    void update()
    {
        if (QThread::currentThread() == this->thread()) {
            Base::update();
        }
        else {
            QMetaObject::invokeMethod(
                this, [this]() { Base::update(); }, Qt::QueuedConnection);
        }
    }

    /**
     * @brief Enables or disables continuous (as-fast-as-possible) redrawing.
     *
     * When enabled, the widget hooks into the Qt event loop's idle notification
     * (`QAbstractEventDispatcher::aboutToBlock`) to schedule a repaint every
     * time the event loop would otherwise block waiting for events. This
     * produces a render loop equivalent to GLFW's unconditional draw-every-
     * iteration loop, making the widget suitable for benchmarking.
     *
     * When disabled (the default), painting only happens in response to
     * explicit `update()` calls triggered by input events or application
     * logic.
     *
     * @note The frame rate stays capped by the vertical sync. With bgfx, it
     * follows the reset flags of vcl::Context (`BGFX_RESET_VSYNC` by
     * default, see Context::setResetFlags()). With OpenGL2, Qt composes the
     * widget into its top-level window, which keeps its own vertical sync.
     *
     * @param[in] enabled: if true, enable continuous redraw; if false,
     *            disconnect the idle hook and restore event-driven behaviour.
     */
    void setContinuousRedraw(bool enabled)
    {
        if (enabled) {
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

protected:
#ifdef Q_OS_MACOS
    // TODO: eventually choose if checking for pixel ratio every update

    // current pixel ratio
    // values > 0 are used to detect changes in pixel ratio
    double mCurrentPixelRatio = -1.0;

    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::DevicePixelRatioChange) {
            // save current ratio
            mCurrentPixelRatio = pixelRatio();
            // send update event
            this->update();
        }

        if (event->type() == QEvent::UpdateRequest) {
            if (mCurrentPixelRatio > 0 && mCurrentPixelRatio != pixelRatio()) {
                const double ratio = pixelRatio();

                // reset current ratio
                mCurrentPixelRatio = -1.0;

                // send resize event
                QResizeEvent resizeEvent(size(), size());
                auto         app = qobject_cast<QGuiApplication*>(
                    QCoreApplication::instance());
                app->sendEvent(this, &resizeEvent);
            }
        }
        return Base::event(event);
    }
#endif

#if defined(VCLIB_RENDER_BACKEND_BGFX)
    void resizeEvent(QResizeEvent* event) override
    {
        Base::resizeEvent(event);
        if (mConstructed) {
            DerivedRenderApp::WM::resize(
                derived(), width() * pixelRatio(), height() * pixelRatio());
        }
    }
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
    void resizeGL(int w, int h) override
    {
        Base::resizeGL(w, h);
        DerivedRenderApp::WM::resize(
            derived(), w * pixelRatio(), h * pixelRatio());
    }
#endif

    void showEvent(QShowEvent* event) override
    {
        Base::showEvent(event);
        DerivedRenderApp::WM::surfaceShown(derived());
    }

    void hideEvent(QHideEvent* event) override
    {
        DerivedRenderApp::WM::surfaceHidden(derived());
        Base::hideEvent(event);
    }

#if defined(VCLIB_RENDER_BACKEND_OPENGL2)
    void initializeGL() override { DerivedRenderApp::WM::init(derived()); }
#endif

    void keyPressEvent(QKeyEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::keyPress(
            derived(),
            vcl::qt::fromQt((Qt::Key) event->key(), event->modifiers()));
        Base::keyPressEvent(event);
        update();
    }

    void keyReleaseEvent(QKeyEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::keyRelease(
            derived(),
            vcl::qt::fromQt((Qt::Key) event->key(), event->modifiers()));
        Base::keyReleaseEvent(event);
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mouseMove(
            derived(),
            event->pos().x() * pixelRatio(),
            event->pos().y() * pixelRatio());
        Base::mouseMoveEvent(event);
        update();
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mousePress(
            derived(),
            vcl::qt::fromQt(event->button()),
            event->pos().x() * pixelRatio(),
            event->pos().y() * pixelRatio());
        Base::mousePressEvent(event);
        update();
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mouseRelease(
            derived(),
            vcl::qt::fromQt(event->button()),
            event->pos().x() * pixelRatio(),
            event->pos().y() * pixelRatio());
        Base::mouseReleaseEvent(event);
        update();
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        DerivedRenderApp::WM::mouseDoubleClick(
            derived(),
            vcl::qt::fromQt(event->button()),
            event->pos().x() * pixelRatio(),
            event->pos().y() * pixelRatio());
        Base::mouseDoubleClickEvent(event);
        update();
    }

    void wheelEvent(QWheelEvent* event) override
    {
        DerivedRenderApp::WM::setModifiers(
            derived(), vcl::qt::fromQt(event->modifiers()));

        // FIXME: this is not correct, define a proper equivalence
        if (!event->pixelDelta().isNull())
            DerivedRenderApp::WM::mouseScroll(
                derived(), event->pixelDelta().x(), event->pixelDelta().y());
        else
            DerivedRenderApp::WM::mouseScroll(
                derived(), event->angleDelta().x(), event->angleDelta().y());

        Base::wheelEvent(event);
        update();
    }

    double pixelRatio() const
    {
        auto* screen = this->screen();
        return double(screen ? screen->devicePixelRatio() : 1.0);
    }

private:
    // Connection handle for the continuous-redraw idle hook.
    // A default-constructed QMetaObject::Connection is falsy (not connected).
    QMetaObject::Connection mContinuousRedrawConn;

#ifdef VCLIB_RENDER_BACKEND_BGFX
    // False while the constructor creates the native window. The creation may
    // send a resize (e.g. on macOS, when the window lands on another screen),
    // which must not reach the RenderApp: its canvas is constructed after the
    // window manager, and receives the size of the window at its construction.
    bool mConstructed = false;
#endif

    // The part of the construction shared by the constructors, after the
    // geometry and the title of the widget are set.
    void construct()
    {
        static_assert(
            RenderAppConcept<DerivedRenderApp>,
            "The DerivedRenderApp must satisfy the RenderAppConcept.");
        setFocusPolicy(Qt::StrongFocus);
#if defined(VCLIB_RENDER_BACKEND_BGFX)
        setAttribute(
            Qt::WA_PaintOnScreen); // do not remove - needed on macos and x
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
        detail::WindowManagerNative::initBgfxContext();
        // The canvas is constructed with the native window: create it here,
        // with its final geometry, so that winId() does not create it while
        // the RenderApp is constructing the canvas.
        winId();
        mConstructed = true;
#endif
    }

#if defined(VCLIB_RENDER_BACKEND_BGFX)
    void paintEvent(QPaintEvent* event) override
    {
        DerivedRenderApp::WM::paint(derived());
        QWidget::paintEvent(event);
    }
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
    void paintGL() override { DerivedRenderApp::WM::paint(derived()); }
#endif

    auto* derived() { return static_cast<DerivedRenderApp*>(this); }

    const auto* derived() const
    {
        return static_cast<const DerivedRenderApp*>(this);
    }
};

} // namespace vcl::qt

#endif // VCL_QT_WIDGET_MANAGER_H
