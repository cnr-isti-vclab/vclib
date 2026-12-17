// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "opengl2_textures.h"
#include "window_test.h"

#include <vclib/imgui/imgui_drawer.h>
#include <vclib/opengl2/shared_context.h>
#include <vclib/qt/application.h>
#include <vclib/qt/widget_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/render_app.h>

#include <imgui/imgui.h>

#ifdef VCLIB_WITH_GLFW
#include <GLFW/glfw3.h>
#endif

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QThread>

#include <iostream>
#include <memory>
#include <stdexcept>

// records the ImGui font texture of a viewer
template<typename App>
class FontProbe : public vcl::imgui::ImGuiDrawer<App>
{
    using Base = vcl::imgui::ImGuiDrawer<App>;

public:
    using Base::Base;

    GLuint fontTexture = 0;

    void onPostDraw() override
    {
        // renders the frame, which uploads the font texture
        Base::onPostDraw();
        fontTexture = GLuint(ImGui::GetIO().Fonts->TexRef.GetTexID());
    }
};

using Viewer = vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, FontProbe>;

// textures with unusual sizes, so that they are not mistaken for other ones
constexpr TextureSize TEST_TEXTURE_SIZE  = {3, 5};
constexpr TextureSize MESH_TEXTURE_SIZE  = {7, 11};
constexpr TextureSize OTHER_TEXTURE_SIZE = {13, 3};

// repaints the viewer until the condition holds (or a timeout expires)
template<typename Condition>
bool waitFor(Viewer& viewer, Condition condition)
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

void releaseCurrentContext()
{
    if (QOpenGLContext* context = QOpenGLContext::currentContext())
        context->doneCurrent();
}

// Destroyed Qt viewers and meshes release their own textures, whatever OpenGL
// context is current, and the teardown of a Qt viewer does not use GLFW.
int checkSharedResources(int& argc, char** argv)
{
    vcl::qt::Application app(argc, argv);

    auto first  = std::make_unique<Viewer>("First", 200, 150);
    auto second = std::make_unique<Viewer>("Second", 200, 150);
    first->show();
    second->show();
    if (!waitFor(*first, [&] { return first->fontTexture != 0; }) ||
        !waitFor(*second, [&] { return second->fontTexture != 0; })) {
        std::cerr << "The ImGui font textures were not created\n";
        return 1;
    }

    // the textures of meshes drawn in a viewer are valid in the others
    auto mesh = std::make_unique<vcl::DrawableMesh<vcl::TriMesh>>(
        texturedTriangle(MESH_TEXTURE_SIZE));
    auto otherMesh = std::make_unique<vcl::DrawableMesh<vcl::TriMesh>>(
        texturedTriangle(OTHER_TEXTURE_SIZE));
    first->makeCurrent();
    mesh->draw();
    otherMesh->draw();
    const GLuint meshTexture  = textureOf(*mesh);
    const GLuint otherTexture = textureOf(*otherMesh);
    second->makeCurrent();
    if (meshTexture == 0 || otherTexture == 0 ||
        textureSize(meshTexture) != MESH_TEXTURE_SIZE ||
        textureSize(otherTexture) != OTHER_TEXTURE_SIZE) {
        std::cerr << "The textures of a mesh drawn in a viewer are not valid "
                     "in the others\n";
        return 1;
    }

    // destroying a viewer while no context is current releases its own font
    // texture, and not the one of the other viewer
    const GLuint firstFont      = first->fontTexture;
    const GLuint secondFont     = second->fontTexture;
    const auto   secondFontSize = textureSize(secondFont);
    releaseCurrentContext();
    first.reset();
    second->makeCurrent();
    if (glIsTexture(firstFont) || textureSize(secondFont) != secondFontSize) {
        std::cerr << "A viewer destroyed while no OpenGL context was current "
                     "did not release exactly its own ImGui textures\n";
        return 1;
    }

    // a mesh releases its textures when it is destroyed while the context of
    // a viewer is current, or none
    otherMesh.reset();
    releaseCurrentContext();
    mesh.reset();
    second->makeCurrent();
    const bool released = !glIsTexture(meshTexture) &&
                          !glIsTexture(otherTexture) &&
                          textureSize(secondFont) == secondFontSize;
    second->doneCurrent();
    if (!released) {
        std::cerr << "A destroyed mesh did not release exactly its own "
                     "textures\n";
        return 1;
    }

#ifdef VCLIB_WITH_GLFW
    // GLFW is not initialized in a Qt application
    if (glfwGetError(nullptr) != GLFW_NO_ERROR) {
        std::cerr << "The teardown of a Qt viewer called GLFW\n";
        return 1;
    }
#endif
    return 0;
}

// calls fn with a context of the share group of the application current
template<typename Fn>
auto inSharedContext(Fn fn)
{
    decltype(fn()) result {};
    vcl::runInSharedOpenGLContext([&] { result = fn(); });
    return result;
}

// A mesh that outlives its Qt application neither deletes the textures of the
// next application, that may have the same names, nor draws them: it uploads
// its own textures again.
int checkSuccessiveApplications(int& argc, char** argv)
{
    using Mesh = vcl::DrawableMesh<vcl::TriMesh>;

    auto app = std::make_unique<vcl::qt::Application>(argc, argv);
    auto destroyed =
        std::make_unique<Mesh>(texturedTriangle(MESH_TEXTURE_SIZE));
    auto drawn = std::make_unique<Mesh>(texturedTriangle(TEST_TEXTURE_SIZE));
    const GLuint lostTexture = inSharedContext([&] {
        destroyed->draw();
        drawn->draw();
        return textureOf(*destroyed);
    });
    if (lostTexture == 0) {
        std::cerr << "A drawn mesh did not upload its texture\n";
        return 1;
    }
    app.reset();

    // a texture of the next application with the name of the lost one
    vcl::qt::Application next(argc, argv);
    if (inSharedContext([&] {
            createTexture(lostTexture, OTHER_TEXTURE_SIZE);
            return textureSize(lostTexture);
        }) != OTHER_TEXTURE_SIZE) {
        std::cerr << "Could not create a texture with a given name\n";
        return 1;
    }

    destroyed.reset();
    if (inSharedContext([&] { return textureSize(lostTexture); }) !=
        OTHER_TEXTURE_SIZE) {
        std::cerr << "A mesh destroyed after another application was created "
                     "deleted a texture of that application\n";
        return 1;
    }

    GLuint      drawnTexture = 0;
    TextureSize drawnSize, otherSize;
    vcl::runInSharedOpenGLContext([&] {
        drawn->draw();
        drawnTexture = textureOf(*drawn);
        drawnSize    = textureSize(drawnTexture);
        otherSize    = textureSize(lostTexture);
    });
    if (drawnSize != TEST_TEXTURE_SIZE || otherSize != OTHER_TEXTURE_SIZE) {
        std::cerr << "A mesh drawn with another application did not upload "
                     "its textures again\n";
        return 1;
    }
    drawn.reset();
    if (inSharedContext([&] { return glIsTexture(drawnTexture); })) {
        std::cerr << "A mesh did not release the textures uploaded with "
                     "another application\n";
        return 1;
    }
    vcl::runInSharedOpenGLContext([&] { glDeleteTextures(1, &lostTexture); });
    return 0;
}

// A function that throws in the shared context, after making another context
// current, leaves the previous context current, whether it runs in the previous
// context or in a temporary one. A previous context that the function
// destroys, or whose surface it destroys, is not made current again.
int checkThrowingFunction(int& argc, char** argv)
{
    vcl::qt::Application app(argc, argv);
    QOpenGLContext*      global = QOpenGLContext::globalShareContext();
    if (!global) {
        std::cerr << "The Qt application has no global share context\n";
        return 1;
    }

    // a context that does not share with the application: the function runs
    // in a temporary context
    QOffscreenSurface surface;
    surface.setFormat(global->format());
    surface.create();
    QOpenGLContext unrelated;
    unrelated.setFormat(global->format());
    if (!unrelated.create() || QOpenGLContext::areSharing(&unrelated, global)) {
        std::cerr << "Could not create a context that does not share with the "
                     "application\n";
        return 1;
    }

    // a context that shares with the application: the function runs in it
    QOpenGLContext sharing;
    sharing.setFormat(global->format());
    sharing.setShareContext(global);
    if (!sharing.create() || !QOpenGLContext::areSharing(&sharing, global)) {
        std::cerr << "Could not create a context that shares with the "
                     "application\n";
        return 1;
    }

    QOpenGLContext* const previousContexts[] = {&unrelated, &sharing, nullptr};
    for (QOpenGLContext* previous : previousContexts) {
        if (previous)
            previous->makeCurrent(&surface);
        else
            releaseCurrentContext();
        QOpenGLContext* other = previous == &unrelated ? &sharing : &unrelated;
        try {
            vcl::runInSharedOpenGLContext([&] {
                other->makeCurrent(&surface);
                throw std::runtime_error("shared context");
            });
        }
        catch (const std::runtime_error&) {
        }
        if (QOpenGLContext::currentContext() != previous) {
            std::cerr << "A function that threw in the shared context did not "
                         "restore the previous context\n";
            return 1;
        }
    }

    for (bool destroySurface : {false, true}) {
        auto previous        = std::make_unique<QOpenGLContext>();
        auto previousSurface = std::make_unique<QOffscreenSurface>();
        previous->setFormat(global->format());
        previousSurface->setFormat(global->format());
        previousSurface->create();
        if (!previous->create() ||
            !previous->makeCurrent(previousSurface.get())) {
            std::cerr << "Could not create a context\n";
            return 1;
        }
        vcl::runInSharedOpenGLContext([&] {
            if (destroySurface)
                previousSurface.reset();
            else
                previous.reset();
        });
        if (QOpenGLContext::currentContext()) {
            std::cerr << "The shared context restored a destroyed context or "
                         "surface\n";
            return 1;
        }
    }
    return 0;
}

/**
 * @brief Test the OpenGL 2 resources of the Qt viewers, the ones of meshes
 * that outlive their application, and that a function that throws in the
 * shared context restores the previous context, unless it was destroyed.
 */
int main(int argc, char** argv)
{
    if (shouldSkipQtWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    if (int result = checkSharedResources(argc, argv))
        return result;
    if (int result = checkSuccessiveApplications(argc, argv))
        return result;
    return checkThrowingFunction(argc, argv);
}
