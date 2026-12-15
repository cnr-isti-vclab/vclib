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
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

#include <QElapsedTimer>
#include <QThread>
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#endif

#include <iostream>
#include <utility>
#include <vector>

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
// Returns the size of a texture in the current context, {0, 0} if there is no
// texture with that name.
std::pair<GLint, GLint> textureSize(QOpenGLContext* context, GLuint texture)
{
    typedef void(QOPENGLF_APIENTRYP GetTexLevelParameteriv)(
        GLenum, GLint, GLenum, GLint*);
    auto getParameter = reinterpret_cast<GetTexLevelParameteriv>(
        context->getProcAddress("glGetTexLevelParameteriv"));
    QOpenGLFunctions* f = context->functions();

    GLint width = 0, height = 0;
    if (getParameter && f->glIsTexture(texture)) {
        f->glBindTexture(GL_TEXTURE_2D, texture);
        getParameter(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        getParameter(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        f->glBindTexture(GL_TEXTURE_2D, 0);
    }
    return {width, height};
}
#endif

// written by the probes when they are closed, read after their destruction
struct CloseRecord
{
    unsigned closes         = 0;
    bool     contextCurrent = true; // the context of the window was current
};

CloseRecord closeRecord;

// Makes no OpenGL context current: closing a window must make its own context
// current.
void releaseCurrentContext()
{
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    if (QOpenGLContext* current = QOpenGLContext::currentContext())
        current->doneCurrent();
#endif
}

template<typename App>
class InitProbe : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    unsigned inits  = 0;
    unsigned paints = 0;
    bool     valid  = true;

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    // texture created in the first context, checked in the following ones.
    // Its size is unusual, so that it is not mistaken for a texture that Qt
    // creates in a new context with the same name.
    static constexpr GLsizei TEXTURE_WIDTH  = 3;
    static constexpr GLsizei TEXTURE_HEIGHT = 5;

    GLuint texture      = 0;
    bool   textureValid = true;

    bool hasTexture(QOpenGLContext* context) const
    {
        return textureSize(context, texture) ==
               std::pair<GLint, GLint>(TEXTURE_WIDTH, TEXTURE_HEIGHT);
    }
#endif

    void onInit(vcl::uint) override
    {
        ++inits;
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        auto* current = QOpenGLContext::currentContext();
        valid &= current && current == static_cast<App*>(this)->context();
        if (!current)
            return;
        QOpenGLFunctions*                f = current->functions();
        const std::vector<unsigned char> pixels(
            TEXTURE_WIDTH * TEXTURE_HEIGHT * 4, 255);
        f->glGenTextures(1, &texture);
        f->glBindTexture(GL_TEXTURE_2D, texture);
        f->glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA,
            TEXTURE_WIDTH,
            TEXTURE_HEIGHT,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            pixels.data());
        f->glBindTexture(GL_TEXTURE_2D, 0);
#endif
    }

    void onDraw(vcl::uint) override
    {
        valid &= inits == 1;
        ++paints;
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        // the texture is valid in the context of every frame
        auto* current = QOpenGLContext::currentContext();
        valid &= current && current == static_cast<App*>(this)->context();
        if (current && texture != 0)
            textureValid &= hasTexture(current);
#endif
    }

    void onClose() override
    {
        ++closeRecord.closes;
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
        closeRecord.contextCurrent &= QOpenGLContext::currentContext() ==
                                      static_cast<App*>(this)->context();
#endif
    }
};

template<typename Window>
bool waitForPaint(Window& window, unsigned before)
{
    QElapsedTimer timer;
    timer.start();
    while (window.paints == before && timer.elapsed() < 3000) {
        window.update();
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    return window.paints > before && window.valid;
}

template<typename Window>
bool showAndWaitForPaint(Window& window)
{
    const unsigned before = window.paints;
    window.show();
    return waitForPaint(window, before);
}

template<typename Window>
bool initializedOnce(Window& window)
{
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    constexpr unsigned expectedAtConstruction = 0;
#else
    constexpr unsigned expectedAtConstruction = 1;
#endif
    if (window.inits != expectedAtConstruction ||
        !showAndWaitForPaint(window) || window.inits != 1)
        return false;

    // A repaint driven only by update(), without hide/show or resize.
    QCoreApplication::processEvents();
    if (!waitForPaint(window, window.paints) || window.inits != 1)
        return false;

    window.hide();
    QCoreApplication::processEvents();
    return showAndWaitForPaint(window) && window.inits == 1;
}

// The render initialization runs once, and the close runs once, when the
// window is destroyed, with the context of the window current (also when no
// context was current before).
template<template<typename> typename Manager>
bool checkInitialization()
{
    using Window = vcl::RenderApp<Manager, vcl::Canvas, InitProbe>;

    closeRecord = {};
    bool initialized;
    {
        Window window("Render initialization", 160, 120);
        initialized = initializedOnce(window);
        releaseCurrentContext();
    }
    if (!initialized)
        return false;
    if (closeRecord.closes != 1 || !closeRecord.contextCurrent) {
        std::cerr << "The drawers were not closed once, with the context of "
                     "the window current\n";
        return false;
    }

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    // a window never shown is never initialized, then never closed
    closeRecord = {};
    {
        Window window("Render initialization", 160, 120);
    }
    if (closeRecord.closes != 0) {
        std::cerr << "A window never initialized was closed\n";
        return false;
    }
#endif
    return true;
}

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
// Moving a QOpenGLWidget to another top-level window keeps the resources
// created in its context. Without a common share group, Qt would give it a new
// context that does not see them; with it, Qt keeps the context or creates one
// in the same group. The render initialization does not run again.
bool checkReparenting()
{
    using Widget =
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, InitProbe>;

    QWidget other; // declared first: it must outlive its child
    other.resize(200, 160);

    Widget widget("Render initialization", 160, 120);
    if (!showAndWaitForPaint(widget) || widget.inits != 1 ||
        widget.texture == 0)
        return false;

    widget.setParent(&other);
    other.show();
    if (!showAndWaitForPaint(widget) || !widget.textureValid ||
        widget.inits != 1)
        return false;

    widget.makeCurrent();
    const bool kept = widget.hasTexture(widget.context());
    widget.doneCurrent();
    return kept;
}

// records the OpenGL state set by the viewer drawer for its content
template<typename App>
class StateProbe : public vcl::ViewerDrawer<App>
{
    using Base = vcl::ViewerDrawer<App>;

public:
    using Base::Base;

    unsigned paints = 0;
    bool     valid  = true;
    bool     lit    = false;

    void onDrawContent(vcl::uint viewId) override
    {
        Base::onDrawContent(viewId);
        ++paints;
        lit = glIsEnabled(GL_LIGHTING) && glIsEnabled(GL_DEPTH_TEST);
    }
};

// The viewer sets its OpenGL state at each frame: a new context that Qt gives
// to the widget gets it as well.
bool checkStateAtEachFrame()
{
    using Viewer =
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, StateProbe>;

    Viewer viewer("Render initialization", 160, 120);
    if (!showAndWaitForPaint(viewer) || !viewer.lit)
        return false;

    // as in a new context
    viewer.makeCurrent();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    viewer.doneCurrent();
    viewer.lit = false;

    return showAndWaitForPaint(viewer) && viewer.lit;
}
#endif

int main(int argc, char** argv)
{
    if (shouldSkipQtWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    vcl::qt::Application app(argc, argv);
    if (!checkInitialization<vcl::qt::WidgetManager>()) {
        std::cerr << "Unexpected render initialization for a Qt widget\n";
        return 1;
    }
    if (!checkInitialization<vcl::qt::WindowManager>()) {
        std::cerr << "Unexpected render initialization for a Qt window\n";
        return 1;
    }
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    if (!checkReparenting()) {
        std::cerr << "GL resources lost when a Qt widget changed window\n";
        return 1;
    }
    if (!checkStateAtEachFrame()) {
        std::cerr << "The OpenGL state of the viewer is not set at each "
                     "frame\n";
        return 1;
    }
#endif
    return 0;
}
