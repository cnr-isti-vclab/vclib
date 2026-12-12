// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "opengl2_textures.h"

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/imgui/imgui_drawer.h>
#include <vclib/render/canvas.h>
#include <vclib/render/render_app.h>

#include <imgui/imgui.h>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

// written by the viewers when they are closed, read after their destruction
unsigned closes         = 0;
bool     contextCurrent = true; // the context of the window was current

// records the ImGui font texture of a viewer, and its close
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

    void onClose() override
    {
        ++closes;
        contextCurrent &=
            glfwGetCurrentContext() == static_cast<App*>(this)->glfwWindow();
        Base::onClose();
    }
};

using Viewer = vcl::RenderApp<vcl::glfw::WindowManager, vcl::Canvas, FontProbe>;

// textures with unusual sizes, so that they are not mistaken for other ones
constexpr TextureSize TEST_TEXTURE_SIZE = {3, 5};
constexpr TextureSize MESH_TEXTURE_SIZE = {7, 11};

GLuint createTestTexture()
{
    const auto [w, h] = TEST_TEXTURE_SIZE;
    const std::vector<unsigned char> pixels(w * h * 4, 255);
    GLuint                           texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        w,
        h,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

/**
 * @brief Test that the GLFW windows share their OpenGL resources with OpenGL
 * 2, also after the windows that created them are destroyed, that destroyed
 * viewers and meshes release their own textures, whatever OpenGL context is
 * current, that a destroyed viewer is closed with its context current, and
 * that the window hints set before creating the first viewer are kept.
 */
int main(int argc, char** argv)
{
    if (!std::getenv("VCLIB_RUN_GLFW_WINDOW_TESTS")) {
        std::cerr << "Skipped: set VCLIB_RUN_GLFW_WINDOW_TESTS=1\n";
        return 77;
    }

    vcl::glfw::Application app(argc, argv);

    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    auto first = std::make_unique<Viewer>("First", 200, 150);
    if (glfwGetWindowAttrib(first->glfwWindow(), GLFW_DECORATED)) {
        std::cerr << "The window hints set before creating the first viewer "
                     "were discarded\n";
        return 1;
    }
    glfwDefaultWindowHints();
    auto second = std::make_unique<Viewer>("Second", 200, 150);
    first->show();
    second->show();
    glfwPollEvents();
    first->paint();
    second->paint();
    if (first->fontTexture == 0 || second->fontTexture == 0) {
        std::cerr << "The ImGui font textures were not created\n";
        return 1;
    }

    // a texture created in the context of a window is valid in the others
    glfwMakeContextCurrent(first->glfwWindow());
    const GLuint texture = createTestTexture();
    glfwMakeContextCurrent(second->glfwWindow());
    if (textureSize(texture) != TEST_TEXTURE_SIZE) {
        std::cerr << "The GLFW windows do not share their OpenGL resources\n";
        return 1;
    }

    // the texture of a mesh, uploaded when it is drawn, too
    auto mesh = std::make_unique<vcl::DrawableMesh<vcl::TriMesh>>(
        texturedTriangle(MESH_TEXTURE_SIZE));
    glfwMakeContextCurrent(first->glfwWindow());
    mesh->draw();
    const GLuint meshTexture = findTexture(MESH_TEXTURE_SIZE);
    glfwMakeContextCurrent(second->glfwWindow());
    if (meshTexture == 0 || textureSize(meshTexture) != MESH_TEXTURE_SIZE) {
        std::cerr << "The texture of a mesh drawn in a window is not valid in "
                     "the others\n";
        return 1;
    }

    // destroying a viewer while the context of another window is current
    // releases its own font texture, and not the one of the other viewer
    const GLuint firstFont      = first->fontTexture;
    const GLuint secondFont     = second->fontTexture;
    const auto   secondFontSize = textureSize(secondFont);
    first.reset();
    if (closes != 1 || !contextCurrent ||
        glfwGetCurrentContext() != second->glfwWindow()) {
        std::cerr << "A destroyed viewer was not closed once with its context "
                     "current, or the previous context was not restored\n";
        return 1;
    }
    if (glIsTexture(firstFont) || textureSize(secondFont) != secondFontSize) {
        std::cerr << "Destroying a viewer did not release exactly its own "
                     "ImGui textures\n";
        return 1;
    }

    // same, while no context is current
    glfwMakeContextCurrent(nullptr);
    second.reset();
    if (closes != 2 || !contextCurrent || glfwGetCurrentContext()) {
        std::cerr << "A destroyed viewer was not closed once with its context "
                     "current, or the previous context was not restored\n";
        return 1;
    }

    // a mesh destroyed when no window is left releases its textures
    mesh.reset();

    // the resources outlive the windows that used them: a new window sees them
    Viewer third("Third", 200, 150);
    glfwMakeContextCurrent(third.glfwWindow());
    if (glIsTexture(secondFont)) {
        std::cerr << "A viewer destroyed while no OpenGL context was current "
                     "did not release its ImGui textures\n";
        return 1;
    }
    if (glIsTexture(meshTexture)) {
        std::cerr << "A mesh destroyed when no window was left did not release "
                     "its textures\n";
        return 1;
    }
    if (textureSize(texture) != TEST_TEXTURE_SIZE) {
        std::cerr << "OpenGL resources were lost when the windows that used "
                     "them were destroyed\n";
        return 1;
    }
    glDeleteTextures(1, &texture);
    return 0;
}
