// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/opengl2/shared_context.h>

#include <atomic>

#ifdef VCLIB_WITH_GLFW
#include <vclib/glfw/application.h>
#endif

#ifdef VCLIB_WITH_QT
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QThread>
#endif

namespace vcl {

namespace {

std::atomic<unsigned int> sGeneration {1};

#ifdef VCLIB_WITH_GLFW
// makes the context that was current at its construction current again at its
// destruction, also when an exception is thrown
class GlfwContextRestorer
{
    GLFWwindow* mPrevious = glfwGetCurrentContext();

public:
    GlfwContextRestorer() = default;

    GlfwContextRestorer(const GlfwContextRestorer&)            = delete;
    GlfwContextRestorer& operator=(const GlfwContextRestorer&) = delete;

    ~GlfwContextRestorer() { glfwMakeContextCurrent(mPrevious); }
};

bool callWithGlfwSharedContext(const std::function<void()>& fn)
{
    glfw::Application* app = glfw::Application::instance();
    if (!app)
        return false;

    GlfwContextRestorer restorer;
    glfwMakeContextCurrent(app->openGLShareWindow());
    fn();
    return true;
}
#endif

#ifdef VCLIB_WITH_QT
// makes the context that was current at its construction current again at its
// destruction, also when an exception is thrown, after releasing the given
// temporary context
class QtContextRestorer
{
    QOpenGLContext* mTemporary;
    QOpenGLContext* mPrevious  = QOpenGLContext::currentContext();
    QSurface* mPreviousSurface = mPrevious ? mPrevious->surface() : nullptr;

public:
    explicit QtContextRestorer(QOpenGLContext* temporary) :
            mTemporary(temporary)
    {
    }

    QtContextRestorer(const QtContextRestorer&)            = delete;
    QtContextRestorer& operator=(const QtContextRestorer&) = delete;

    ~QtContextRestorer()
    {
        if (QOpenGLContext::currentContext() == mTemporary)
            mTemporary->doneCurrent();
        if (mPrevious && mPreviousSurface)
            mPrevious->makeCurrent(mPreviousSurface);
    }
};

bool callWithQtSharedContext(const std::function<void()>& fn)
{
    auto* app = qobject_cast<QGuiApplication*>(QCoreApplication::instance());
    if (!app || QThread::currentThread() != app->thread())
        return false;

    // Qt creates the global share context only if Qt::AA_ShareOpenGLContexts
    // is set before the application
    QOpenGLContext* global = QOpenGLContext::globalShareContext();
    if (!global)
        return false;

    QOpenGLContext* previous = QOpenGLContext::currentContext();
    if (previous && QOpenGLContext::areSharing(previous, global)) {
        fn();
        return true;
    }

    // the global share context must not be made current: use a temporary
    // context that shares with it
    QOffscreenSurface surface;
    surface.setFormat(global->format());
    surface.create();
    QOpenGLContext context;
    context.setFormat(global->format());
    context.setShareContext(global);
    // destroyed before the context
    QtContextRestorer restorer(&context);
    if (!context.create() || !context.makeCurrent(&surface))
        return false;

    fn();
    return true;
}
#endif

#ifdef VCLIB_WITH_QT
// The share group of the Qt contexts lives as long as the QGuiApplication: the
// generation changes when the application is destroyed.
void watchQtApplication()
{
    // the watched application, accessed only from its thread
    static QGuiApplication* watched = nullptr;

    // a QCoreApplication has no OpenGL contexts
    auto* app = qobject_cast<QGuiApplication*>(QCoreApplication::instance());
    if (!app || app == watched || QThread::currentThread() != app->thread())
        return;

    watched = app;
    QObject::connect(app, &QObject::destroyed, [] {
        watched = nullptr;
        detail::sharedOpenGLContextDestroyed();
    });
}
#endif

} // namespace

bool callWithSharedOpenGLContext(const std::function<void()>& fn)
{
#ifdef VCLIB_WITH_GLFW
    if (callWithGlfwSharedContext(fn))
        return true;
#endif
#ifdef VCLIB_WITH_QT
    if (callWithQtSharedContext(fn))
        return true;
#endif
    return false;
}

unsigned int sharedOpenGLContextGeneration()
{
#ifdef VCLIB_WITH_QT
    watchQtApplication();
#endif
    return sGeneration.load();
}

namespace detail {

void sharedOpenGLContextDestroyed()
{
    ++sGeneration;
}

} // namespace detail

} // namespace vcl
