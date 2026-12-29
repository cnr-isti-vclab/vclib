// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "opengl2_textures.h"
#include "window_test.h"

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/imgui/imgui_drawer.h>
#include <vclib/opengl2/drawable/draw_objects2.h>
#include <vclib/opengl2/drawable/draw_objects3.h>
#include <vclib/opengl2/gizmos/directional_light_gizmo_opengl2.h>
#include <vclib/opengl2/gizmos/trackball_gizmo_opengl2.h>
#include <vclib/opengl2/shared_context.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/render_app.h>

#include <imgui/imgui.h>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

// written by the viewers when they are closed, read after their destruction
unsigned closes         = 0;
bool     contextCurrent = true; // the context of the window was current

// GLFW errors, e.g. a destroyed window made current
unsigned glfwErrors = 0;

// records the ImGui font texture of a viewer, and its close
template<typename App>
class FontProbe : public vcl::imgui::ImGuiDrawer<App>
{
    using Base = vcl::imgui::ImGuiDrawer<App>;

protected:
    using Base::derived;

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
        contextCurrent &= glfwGetCurrentContext() == derived()->glfwWindow();
        Base::onClose();
    }
};

using Viewer = vcl::RenderApp<vcl::glfw::WindowManager, vcl::Canvas, FontProbe>;

// owns another window, destroyed when this one is closed
template<typename App>
class PreviewOwner : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;
    std::unique_ptr<App> preview;

    void onClose() override { preview.reset(); }
};

// textures with unusual sizes, so that they are not mistaken for other ones
constexpr TextureSize TEST_TEXTURE_SIZE  = {3, 5};
constexpr TextureSize MESH_TEXTURE_SIZE  = {7, 11};
constexpr TextureSize OTHER_TEXTURE_SIZE = {13, 3};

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

// The GLFW windows share their OpenGL resources, also after the windows that
// created them are destroyed; destroyed viewers and meshes release their own
// textures, whatever OpenGL context is current; a destroyed viewer is closed
// with its context current; the window hints set before creating the first
// viewer are kept.
int checkSharedResources(int& argc, char** argv)
{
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
    const GLuint meshTexture = textureOf(*mesh);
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

// A mesh that outlives its application neither deletes the textures of the
// next application, that may have the same names, nor draws them: it uploads
// its own textures again.
int checkSuccessiveApplications(int& argc, char** argv)
{
    using Mesh = vcl::DrawableMesh<vcl::TriMesh>;

    auto app = std::make_unique<vcl::glfw::Application>(argc, argv);
    glfwMakeContextCurrent(app->openGLShareWindow());
    auto destroyed =
        std::make_unique<Mesh>(texturedTriangle(MESH_TEXTURE_SIZE));
    auto drawn = std::make_unique<Mesh>(texturedTriangle(TEST_TEXTURE_SIZE));
    destroyed->draw();
    drawn->draw();
    const GLuint lostTexture = textureOf(*destroyed);
    if (lostTexture == 0) {
        std::cerr << "A drawn mesh did not upload its texture\n";
        return 1;
    }
    app.reset();

    // a texture of the next application with the name of the lost one
    vcl::glfw::Application next(argc, argv);
    glfwMakeContextCurrent(next.openGLShareWindow());
    createTexture(lostTexture, OTHER_TEXTURE_SIZE);
    if (textureSize(lostTexture) != OTHER_TEXTURE_SIZE) {
        std::cerr << "Could not create a texture with a given name\n";
        return 1;
    }

    destroyed.reset();
    if (textureSize(lostTexture) != OTHER_TEXTURE_SIZE) {
        std::cerr << "A mesh destroyed after another application was created "
                     "deleted a texture of that application\n";
        return 1;
    }

    drawn->draw();
    const GLuint drawnTexture = textureOf(*drawn);
    if (textureSize(drawnTexture) != TEST_TEXTURE_SIZE ||
        textureSize(lostTexture) != OTHER_TEXTURE_SIZE) {
        std::cerr << "A mesh drawn with another application did not upload "
                     "its textures again\n";
        return 1;
    }
    drawn.reset();
    if (glIsTexture(drawnTexture)) {
        std::cerr << "A mesh did not release the textures uploaded with "
                     "another application\n";
        return 1;
    }
    glDeleteTextures(1, &lostTexture);
    return 0;
}

// A textured mesh without material indices (per vertex or per face) has no
// material: it is drawn untextured, as with bgfx (it crashed).
int checkTexturesWithoutMaterialIndices(int& argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());
    for (TexCoordsIn texCoords : {TexCoordsIn::VERTICES, TexCoordsIn::WEDGES})
        texturedTriangle(MESH_TEXTURE_SIZE, texCoords, false).draw();
    return 0;
}

// the colors of the points, lines and triangles drawn by a function, one for
// each of them, read with the feedback mode of OpenGL
struct DrawnColors
{
    std::vector<vcl::Point4f> points, lines, triangles;
};

DrawnColors drawnColors(std::invocable auto&& draw)
{
    std::vector<GLfloat> buffer(1024);
    glFeedbackBuffer(GLsizei(buffer.size()), GL_3D_COLOR, buffer.data());
    glRenderMode(GL_FEEDBACK);
    draw();
    const GLint size = glRenderMode(GL_RENDER);

    DrawnColors drawn;
    // a token, then the position and the color of each vertex
    for (GLint i = 0; i < size;) {
        const auto token    = GLenum(buffer[i++]);
        uint32_t   vertices = 2;
        auto*      colors   = &drawn.lines;
        if (token == GL_POINT_TOKEN) {
            vertices = 1;
            colors   = &drawn.points;
        }
        else if (token == GL_POLYGON_TOKEN) {
            vertices = uint32_t(buffer[i++]);
            colors   = &drawn.triangles;
        }
        colors->emplace_back(
            buffer[i + 3], buffer[i + 4], buffer[i + 5], buffer[i + 6]);
        i += vertices * 7;
    }
    return drawn;
}

DrawnColors drawnColors(vcl::DrawableObject& mesh)
{
    return drawnColors([&] { mesh.draw(); });
}

// A material without a texture is drawn with its base color; the checkerboard
// is only for the textures that cannot be loaded.
int checkMaterialsWithoutTexture(int& argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());

    auto          mesh = texturedTriangle(MESH_TEXTURE_SIZE);
    vcl::Material material;
    mesh.pushMaterial(material);
    material.baseColorTextureDescriptor().path() = "missing.png";
    mesh.pushMaterial(material);
    mesh.draw();

    const std::vector<vcl::uint> names = mesh.textureNames();
    if (names.size() != 3 || textureSize(names[0]) != MESH_TEXTURE_SIZE ||
        names[1] != 0 || textureSize(names[2]) != TextureSize(512, 512)) {
        std::cerr << "Wrong textures for the materials of a mesh with a "
                     "texture, without it, and with a missing one\n";
        return 1;
    }

    const vcl::Color baseColor(255, 128, 0);
    mesh.material(0).baseColorTextureDescriptor() = vcl::TextureDescriptor();
    mesh.material(0).baseColor()                  = baseColor;
    mesh.updateBuffers({vcl::MeshRenderInfo::Buffers::TEXTURES});
    auto settings = mesh.renderSettings();
    settings.setSurface(vcl::MeshRenderInfo::Surface::SHADING_NONE);
    mesh.setRenderSettings(settings);
    const std::vector<vcl::Point4f> drawn = drawnColors(mesh).triangles;
    const vcl::Point4f              expected(
        baseColor.redF(),
        baseColor.greenF(),
        baseColor.blueF(),
        baseColor.alphaF());
    if (drawn.size() != 1 || (drawn[0] - expected).norm() > 0.01f) {
        std::cerr << "A material without a texture was not drawn with its base "
                     "color\n";
        return 1;
    }
    return 0;
}

// The surface is drawn with every shading, SHADING_NONE and SHADING_NORMAL_MAP
// included: drawing it uploads its texture.
int checkShadings(int& argc, char** argv)
{
    using enum vcl::MeshRenderInfo::Surface;

    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());

    for (auto shading :
         {SHADING_NONE, SHADING_FLAT, SHADING_SMOOTH, SHADING_NORMAL_MAP}) {
        auto mesh = texturedTriangle(MESH_TEXTURE_SIZE);
        mesh.enableVertexTangent(); // needed by the normal maps
        mesh.updateBuffers();
        auto settings = mesh.renderSettings();
        if (!settings.setSurface(shading)) {
            std::cerr << "A shading is not available\n";
            return 1;
        }
        mesh.setRenderSettings(settings);
        mesh.draw();
        if (textureSize(textureOf(mesh)) != MESH_TEXTURE_SIZE) {
            std::cerr << "A surface was not drawn with the shading "
                      << vcl::toUnderlying(shading) << '\n';
            return 1;
        }
    }
    return 0;
}

// a mesh with a single face
template<vcl::FaceMeshConcept MeshType>
vcl::DrawableMesh<MeshType> faceMesh(const std::vector<vcl::Point3d>& points)
{
    MeshType               mesh;
    std::vector<vcl::uint> ids;
    for (const vcl::Point3d& p : points)
        ids.push_back(mesh.addVertex(p));
    mesh.addFace(ids);
    vcl::updateFaceNormals(mesh);
    vcl::updateVertexNormalsFromFaceNormals(mesh);
    return vcl::DrawableMesh<MeshType>(mesh);
}

// The points, the surface and the wireframe are drawn once, whichever of them
// are visible, and each one is lit only if it has a shading.
int checkPrimitives(int& argc, char** argv)
{
    using MRI = vcl::MeshRenderInfo;

    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());

    // the light is behind the triangle: what is lit is black
    const GLfloat black[] = {0, 0, 0, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, black);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);

    auto mesh = faceMesh<vcl::TriMesh>({
        {0, 0, 0},
        {0, 1, 0},
        {1, 0, 0}
    });

    // each primitive has as many colors as expected, all black only if it is
    // lit
    auto check = [](const char*                      primitive,
                    const std::vector<vcl::Point4f>& colors,
                    std::size_t                      expectedCount,
                    bool                             lit) {
        bool ok = colors.size() == expectedCount;
        for (const vcl::Point4f& c : colors)
            ok &= (c.x() + c.y() + c.z() == 0) == lit;
        if (!ok) {
            std::cerr << "The " << primitive << " are not drawn once and "
                      << (lit ? "lit" : "unlit") << '\n';
        }
        return ok;
    };

    bool ok = true;
    for (unsigned visible = 1; visible < 8; ++visible) {
        const bool points    = visible & 1;
        const bool surface   = visible & 2;
        const bool wireframe = visible & 4;
        for (bool lit : {false, true}) {
            auto settings = mesh.renderSettings();
            settings.setPoints(MRI::Points::VISIBLE, points);
            settings.setSurface(MRI::Surface::VISIBLE, surface);
            settings.setWireframe(MRI::Wireframe::VISIBLE, wireframe);
            settings.setPoints(
                lit ? MRI::Points::SHADING_VERT : MRI::Points::SHADING_NONE);
            settings.setSurface(
                lit ? MRI::Surface::SHADING_SMOOTH :
                      MRI::Surface::SHADING_NONE);
            settings.setWireframe(
                lit ? MRI::Wireframe::SHADING_VERT :
                      MRI::Wireframe::SHADING_NONE);
            settings.setWireframeUserColor(vcl::Color::White);
            mesh.setRenderSettings(settings);

            const DrawnColors drawn = drawnColors(mesh);
            ok &= check("points", drawn.points, points ? 3 : 0, lit);
            ok &= check("triangles", drawn.triangles, surface ? 1 : 0, lit);
            ok &= check("lines", drawn.lines, wireframe ? 3 : 0, lit);
        }
    }
    return ok ? 0 : 1;
}

// The wireframe has the edges of the polygons, and not the ones of the
// triangles that their surface is made of; it can have the colors of the
// vertices.
int checkWireframe(int& argc, char** argv)
{
    using MRI = vcl::MeshRenderInfo;

    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());

    auto mesh = faceMesh<vcl::PolyMesh>({
        {0,  0,  0},
        {.5, 0,  0},
        {.5, .5, 0},
        {0,  .5, 0}
    });
    mesh.enableVertexColor();
    for (auto v : mesh.vertices())
        v.color() = vcl::Color::Green;
    mesh.updateBuffers();

    auto settings = mesh.renderSettings();
    settings.setSurface(MRI::Surface::VISIBLE, false);
    settings.setWireframe(MRI::Wireframe::VISIBLE);
    settings.setWireframe(MRI::Wireframe::SHADING_NONE);
    settings.setWireframe(MRI::Wireframe::COLOR_VERTEX);
    mesh.setRenderSettings(settings);

    bool              ok    = true;
    const DrawnColors drawn = drawnColors(mesh);
    if (drawn.lines.size() != 4) {
        std::cerr << "The wireframe of a quad has " << drawn.lines.size()
                  << " lines\n";
        ok = false;
    }
    const auto isGreen = [](const vcl::Point4f& c) {
        return c == vcl::Point4f(0, 1, 0, 1);
    };
    if (!std::ranges::all_of(drawn.lines, isGreen)) {
        std::cerr << "The wireframe does not have the colors of the vertices\n";
        ok = false;
    }
    return ok ? 0 : 1;
}

// The edges of a mesh are drawn with each color, and lit only with a shading.
int checkEdges(int& argc, char** argv)
{
    using enum vcl::MeshRenderInfo::Edges;

    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());

    // the light is behind the edges: what is lit is black
    const GLfloat black[] = {0, 0, 0, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, black);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);

    vcl::EdgeMesh edges;
    edges.enableVertexColor();
    edges.enableEdgeColor();
    edges.enableEdgeNormal();
    edges.addVertices(
        vcl::Point3d(0, 0, 0), vcl::Point3d(.5, 0, 0), vcl::Point3d(.5, .5, 0));
    edges.addEdge(0, 1);
    edges.addEdge(1, 2);
    edges.color() = vcl::Color::Magenta;
    for (auto v : edges.vertices()) {
        v.color()  = vcl::Color::Green;
        v.normal() = vcl::Point3d(0, 0, -1);
    }
    for (auto e : edges.edges()) {
        e.color()  = vcl::Color::Blue;
        e.normal() = vcl::Point3d(0, 0, -1);
    }
    vcl::DrawableMesh<vcl::EdgeMesh> mesh(edges);

    bool ok    = true;
    auto check = [&](auto shading, auto color, const vcl::Color& expected) {
        auto settings = mesh.renderSettings();
        settings.setPoints(vcl::MeshRenderInfo::Points::VISIBLE, false);
        ok &= settings.setEdges(VISIBLE);
        ok &= settings.setEdges(shading);
        ok &= settings.setEdges(color);
        settings.setEdgesUserColor(vcl::Color::Red);
        mesh.setRenderSettings(settings);

        const auto         lines = drawnColors(mesh).lines;
        const vcl::Point4f c(
            expected.redF(), expected.greenF(), expected.blueF(), 1);
        if (lines.size() != 2 || lines[0] != c || lines[1] != c) {
            std::cerr << "Wrong edges with the shading " << int(shading)
                      << " and the color " << int(color) << '\n';
            ok = false;
        }
    };
    check(SHADING_NONE, COLOR_USER, vcl::Color::Red);
    check(SHADING_NONE, COLOR_MESH, vcl::Color::Magenta);
    check(SHADING_NONE, COLOR_VERTEX, vcl::Color::Green);
    check(SHADING_NONE, COLOR_EDGE, vcl::Color::Blue);
    check(SHADING_SMOOTH, COLOR_USER, vcl::Color::Black);
    check(SHADING_FLAT, COLOR_VERTEX, vcl::Color::Black);
    return ok ? 0 : 1;
}

// Drawing a mesh, or calling the functions that draw single objects, does not
// change the OpenGL settings, used by what is drawn next (e.g. the width of the
// lines of the trackball).
int checkRestoredSettings(int& argc, char** argv)
{
    using MRI = vcl::MeshRenderInfo;

    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());

    // values that are changed while drawing
    glShadeModel(GL_FLAT);
    glColor4f(.25f, .5f, .75f, 1);
    glEnable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    auto mesh     = faceMesh<vcl::TriMesh>({
        {0, 0, 0},
        {1, 0, 0},
        {0, 1, 0}
    });
    auto settings = mesh.renderSettings();
    settings.setPoints(MRI::Points::VISIBLE);
    settings.setPoints(MRI::Points::SHADING_NONE);
    settings.setPointsWidth(5);
    settings.setWireframe(MRI::Wireframe::VISIBLE);
    settings.setWireframe(MRI::Wireframe::SHADING_NONE);
    settings.setWireframeWidth(4);
    mesh.setRenderSettings(settings);

    const vcl::Color   c = vcl::Color::Red;
    const vcl::Point2d a2(0, 0), b2(.5, 0), c2(.5, .5), d2(0, .5);
    const vcl::Point3d a3(0, 0, 0), b3(.5, 0, 0), c3(.5, .5, 0), d3(0, .5, 0);

    const std::pair<const char*, std::function<void()>> draws[] = {
        {"a mesh",        [&] { mesh.draw(); }                               },
        {"a 2D point",    [&] { vcl::drawPoint2(a2, c); }                    },
        {"a 2D line",     [&] { vcl::drawLine2(a2, b2, c); }                 },
        {"a 2D quad",     [&] { vcl::drawQuad2(a2, b2, c2, d2, c); }         },
        {"a 2D triangle", [&] { vcl::drawTriangle2(a2, b2, c2, c, 3, true); }},
        {"a 3D point",    [&] { vcl::drawPoint3(a3, c); }                    },
        {"a sphere",      [&] { vcl::drawSphere(a3, .5f, c); }               },
        {"a cylinder",    [&] { vcl::drawCylinder(a3, b3, .5, .5, c); }      },
        {"a 3D line",     [&] { vcl::drawLine3(a3, b3, c); }                 },
        {"a dashed line", [&] { vcl::drawDashedLine3(a3, b3, c); }           },
        {"a 3D triangle", [&] { vcl::drawTriangle(a3, b3, c3, c, 3, true); } },
        {"a 3D quad",     [&] { vcl::drawQuad3(a3, b3, c3, d3); }            }
    };

    const std::pair<GLenum, const char*> names[] = {
        {GL_LINE_WIDTH,            "line width"                },
        {GL_LINE_STIPPLE_PATTERN,  "line pattern"              },
        {GL_POINT_SIZE,            "point size"                },
        {GL_POINT_SMOOTH,          "point shape"               },
        {GL_POLYGON_MODE,          "polygon mode"              },
        {GL_CURRENT_COLOR,         "color"                     },
        {GL_LIGHTING,              "lighting"                  },
        {GL_SHADE_MODEL,           "shade model"               },
        {GL_DEPTH_FUNC,            "depth test"                },
        {GL_POLYGON_OFFSET_FILL,   "polygon offset"            },
        {GL_POLYGON_OFFSET_FACTOR, "size of the polygon offset"}
    };
    auto values = [&] {
        std::vector<vcl::Point4f> values;
        for (const auto& [name, _] : names)
            glGetFloatv(name, values.emplace_back(0, 0, 0, 0).data());
        return values;
    };

    bool ok = true;
    for (bool lit : {true, false}) {
        if (lit)
            glEnable(GL_LIGHTING);
        else
            glDisable(GL_LIGHTING);

        const auto before = values();
        for (const auto& [object, draw] : draws) {
            glPushAttrib(GL_ALL_ATTRIB_BITS);
            draw();
            const auto after = values();
            glPopAttrib();
            for (std::size_t i = 0; i < before.size(); ++i) {
                if (before[i] != after[i]) {
                    std::cerr << "Drawing " << object << " changes the "
                              << names[i].second << '\n';
                    ok = false;
                }
            }
            if (glGetError() != GL_NO_ERROR) {
                std::cerr << "Drawing " << object << " is an OpenGL error\n";
                ok = false;
            }
        }
    }
    return ok ? 0 : 1;
}

// The filled triangles and quads have the color passed to the functions that
// draw them, also without their border.
int checkFilledObjects(int& argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);
    glfwMakeContextCurrent(app.openGLShareWindow());
    glColor3f(1, 1, 1);

    const vcl::Color   c = vcl::Color::Red;
    const vcl::Point2d a2(0, 0), b2(.5, 0), c2(.5, .5), d2(0, .5);
    const vcl::Point3d a3(0, 0, 0), b3(.5, 0, 0), c3(.5, .5, 0);

    bool ok = true;
    for (int width : {0, 3}) {
        const DrawnColors drawn = drawnColors([&] {
            vcl::drawTriangle2(a2, b2, c2, c, width, true);
            vcl::drawTriangle(a3, b3, c3, c, width, true);
            vcl::drawQuad2(a2, b2, c2, d2, c, 3, true);
        });

        const vcl::Point4f color(c.redF(), c.greenF(), c.blueF(), 1);
        if (drawn.triangles.size() != 4 ||
            std::ranges::count(drawn.triangles, color) != 4) {
            std::cerr << "Wrong color of the filled objects with a border of "
                      << width << " pixels\n";
            ok = false;
        }
    }
    return ok ? 0 : 1;
}

// The lines of the gizmos do not depend on the width set by what was drawn
// before them.
int checkGizmoLines(int& argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);
    Viewer                 viewer("Gizmos", 200, 150);
    viewer.show();
    glfwPollEvents();
    glfwMakeContextCurrent(viewer.glfwWindow());
    int width = 0, height = 0;
    glfwGetFramebufferSize(viewer.glfwWindow(), &width, &height);
    glViewport(0, 0, width, height);
    glClearColor(0, 0, 0, 1);

    auto draw = [&](vcl::AbstractGizmo& gizmo, float lineWidth) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glLineWidth(lineWidth);
        gizmo.draw(0);
        std::vector<uint32_t> pixels(width * height);
        glReadPixels(
            0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        return pixels;
    };

    vcl::TrackballGizmoOpenGL2        trackball;
    vcl::DirectionalLightGizmoOpenGL2 light;

    // its lines are along the view direction
    vcl::Matrix44f rotation = vcl::Matrix44f::Identity();
    vcl::setTransformMatrixRotationDeg(rotation, vcl::Point3f(0, 1, 0), 90.f);
    light.updateRotation(rotation);

    const std::pair<vcl::AbstractGizmo*, const char*> gizmos[] = {
        {&trackball, "trackball"},
        {&light,     "light"    }
    };

    bool ok = true;
    for (const auto& [gizmo, name] : gizmos) {
        gizmo->setVisibility(true);
        const auto pixels = draw(*gizmo, 1);
        if (std::ranges::count(pixels, pixels[0]) == width * height) {
            std::cerr << "The " << name << " gizmo is not drawn\n";
            ok = false;
        }
        if (draw(*gizmo, 6) != pixels) {
            std::cerr << "The lines of the " << name
                      << " gizmo have the width set before them\n";
            ok = false;
        }
    }
    return ok ? 0 : 1;
}

// The points and the wireframe are not hidden by the surface they lie on, that
// is moved back only as much as needed.
int checkDepths(int& argc, char** argv)
{
    using MRI = vcl::MeshRenderInfo;

    vcl::glfw::Application app(argc, argv);
    Viewer                 viewer("Depths", 200, 150);
    viewer.show();
    glfwPollEvents();
    glfwMakeContextCurrent(viewer.glfwWindow());
    int width = 0, height = 0;
    glfwGetFramebufferSize(viewer.glfwWindow(), &width, &height);
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);

    struct Frame
    {
        std::ptrdiff_t points, lines; // number of pixels
        float          depth;         // of the center
    };

    auto draw = [&](auto& mesh, bool points, bool surface, bool wireframe) {
        const vcl::Color pointColor = vcl::Color::Yellow;
        const vcl::Color lineColor  = vcl::Color::Red;

        auto settings = mesh.renderSettings();
        settings.setPoints(MRI::Points::VISIBLE, points);
        settings.setPoints(MRI::Points::SHADING_NONE);
        settings.setPointsUserColor(pointColor);
        settings.setPointsWidth(10);
        settings.setSurface(MRI::Surface::VISIBLE, surface);
        settings.setWireframe(MRI::Wireframe::VISIBLE, wireframe);
        settings.setWireframe(MRI::Wireframe::SHADING_NONE);
        settings.setWireframeUserColor(lineColor);
        mesh.setRenderSettings(settings);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        mesh.draw();

        std::vector<uint32_t> pixels(width * height);
        glReadPixels(
            0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        Frame frame;
        frame.points = std::ranges::count(pixels, pointColor.abgr());
        frame.lines  = std::ranges::count(pixels, lineColor.abgr());
        glReadPixels(
            width / 2,
            height / 2,
            1,
            1,
            GL_DEPTH_COMPONENT,
            GL_FLOAT,
            &frame.depth);
        return frame;
    };

    bool ok = true;

    // the depth changes along the triangle
    auto       tilted = faceMesh<vcl::TriMesh>({
        {-.5, -.5, -.5},
        {.5,  -.5, .5 },
        {0,   .5,  0  }
    });
    const auto points = draw(tilted, true, false, false).points;
    const auto lines  = draw(tilted, false, false, true).lines;
    if (points == 0 || lines == 0) {
        std::cerr << "The points or the wireframe are not drawn\n";
        ok = false;
    }
    if (draw(tilted, true, true, false).points != points) {
        std::cerr << "The surface hides its points\n";
        ok = false;
    }
    if (draw(tilted, false, true, true).lines != lines) {
        std::cerr << "The surface hides its wireframe\n";
        ok = false;
    }

    auto        flat  = faceMesh<vcl::TriMesh>({
        {-.5, -.5, 0},
        {.5,  -.5, 0},
        {0,   .5,  0}
    });
    const float depth = draw(flat, false, true, false).depth;
    if (std::abs(draw(flat, true, true, true).depth - depth) > 1e-5f) {
        std::cerr << "The surface is moved back more than needed\n";
        ok = false;
    }
    return ok ? 0 : 1;
}

// A function that throws in the shared context leaves the previous context
// current.
int checkThrowingFunction(int& argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);
    Viewer                 viewer("Throwing", 200, 150);

    GLFWwindow* const previousContexts[] = {
        viewer.glfwWindow(), app.openGLShareWindow(), nullptr};
    for (GLFWwindow* previous : previousContexts) {
        glfwMakeContextCurrent(previous);
        try {
            vcl::runInSharedOpenGLContext(
                [] { throw std::runtime_error("shared context"); });
        }
        catch (const std::runtime_error&) {
        }
        if (glfwGetCurrentContext() != previous) {
            std::cerr << "A function that threw in the shared context did not "
                         "restore the previous context\n";
            return 1;
        }
    }
    return 0;
}

// A previous context whose window was destroyed meanwhile (by a close, or by
// the function called in the shared context) is not made current again, nor is
// the context of a window that is not a VCLib one: no context is left current.
int checkDestroyedPreviousContext(int& argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);
    glfwSetErrorCallback([](int error, const char* description) {
        ++glfwErrors;
        std::cerr << "GLFW error " << error << ": " << description << '\n';
    });
    using Window =
        vcl::RenderApp<vcl::glfw::WindowManager, vcl::Canvas, PreviewOwner>;
    auto owner     = std::make_unique<Window>();
    owner->preview = std::make_unique<Window>();
    glfwMakeContextCurrent(owner->preview->glfwWindow());
    owner.reset();
    if (glfwErrors || glfwGetCurrentContext()) {
        std::cerr << "Closing the owner restored its destroyed preview\n";
        return 1;
    }

    auto viewer = std::make_unique<Window>();
    glfwMakeContextCurrent(viewer->glfwWindow());
    try {
        vcl::runInSharedOpenGLContext([&] {
            viewer.reset();
            // GLFW may reuse the old window address for the replacement.
            viewer = std::make_unique<Window>();
            throw std::runtime_error("shared context");
        });
        return 1;
    }
    catch (const std::runtime_error&) {
        if (!viewer || glfwErrors || glfwGetCurrentContext()) {
            std::cerr << "Unwinding restored a destroyed GLFW context\n";
            return 1;
        }
    }

    GLFWwindow* external =
        glfwCreateWindow(64, 64, "External", nullptr, nullptr);
    if (!external)
        return 1;
    glfwMakeContextCurrent(external);
    vcl::runInSharedOpenGLContext([&] { glfwDestroyWindow(external); });
    if (glfwErrors || glfwGetCurrentContext()) {
        std::cerr << "Restored an untracked GLFW context\n";
        return 1;
    }
    return 0;
}

/**
 * @brief Test the OpenGL 2 resources shared by the GLFW windows, the ones of
 * meshes that outlive their application, and that a function that throws in
 * the shared context restores the previous context, unless it was destroyed.
 */
int main(int argc, char** argv)
{
    if (shouldSkipGlfwWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    if (int result = checkSharedResources(argc, argv))
        return result;
    if (int result = checkSuccessiveApplications(argc, argv))
        return result;
    if (int result = checkTexturesWithoutMaterialIndices(argc, argv))
        return result;
    if (int result = checkMaterialsWithoutTexture(argc, argv))
        return result;
    if (int result = checkShadings(argc, argv))
        return result;
    if (int result = checkPrimitives(argc, argv))
        return result;
    if (int result = checkWireframe(argc, argv))
        return result;
    if (int result = checkEdges(argc, argv))
        return result;
    if (int result = checkRestoredSettings(argc, argv))
        return result;
    if (int result = checkFilledObjects(argc, argv))
        return result;
    if (int result = checkGizmoLines(argc, argv))
        return result;
    if (int result = checkDepths(argc, argv))
        return result;
    if (int result = checkThrowingFunction(argc, argv))
        return result;
    return checkDestroyedPreviousContext(argc, argv);
}
