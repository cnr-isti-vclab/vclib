// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"
#include "run_render_test.h"

static const std::string TEST_NAME = "008-focus-headless";

TEST_CASE("Focus Rendering")
{
    SECTION("double_click_focus")
    {
        runRenderTest(
            TEST_NAME,
            "double_click_focus",
            [](vcl::HeadlessMeshViewer& mv) {
                auto mesh = getDrawableMesh<vcl::TriMesh>("bimba.obj");
                mv.pushDrawableObject(std::move(mesh));
            },
            0.0f,
            0.0f,
            2,
            0.005f,
            [](vcl::HeadlessMeshViewer& mv) {
                mv.simulateMousePress(vcl::MouseButton::Enum::LEFT, 791, 651);
                mv.simulateMouseMove(1172, 668);
                mv.simulateMouseRelease(
                    vcl::MouseButton::Enum::LEFT, 1172, 668);
                mv.simulateMouseDoubleClick(
                    vcl::MouseButton::Enum::LEFT, 903, 411);
                mv.simulateMouseScroll(0, -240);
            });
    }
}
