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
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

#include <QElapsedTimer>
#include <QThread>
#ifdef VCLIB_RENDER_BACKEND_OPENGL2
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#endif

#include <cstdlib>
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
        valid &= current && current == this->derived()->context();
        if (!current)
            return;
        QOpenGLFunctions* f = current->functions();
        if (texture == 0) {
            const std::vector<unsigned char> pixels(
                TEXTURE_WIDTH * TEXTURE_HEIGHT * 4, 255);
            f->glGenTextures(1, &texture);
            f->glBindTexture(GL_TEXTURE_2D, texture);
            f->glTexImage2D(
                GL_TEXTURE_2D, 0, GL_RGBA, TEXTURE_WIDTH, TEXTURE_HEIGHT, 0,
                GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            f->glBindTexture(GL_TEXTURE_2D, 0);
        }
        else {
            textureValid &= hasTexture(current);
        }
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

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
// Moving a QOpenGLWidget to another top-level window keeps the resources
// created in its context. Without a common share group, Qt would give it a new
// context that does not see them; with it, Qt keeps the context or creates one
// in the same group (running the render initialization again).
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
    if (!showAndWaitForPaint(widget) || !widget.textureValid)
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
