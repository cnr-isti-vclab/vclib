// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "window_test.h"

// include imgui BEFORE glfw (on linux/x11)
#include <vclib/imgui/imgui_dock_drawer.h>

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/render_app.h>

#include <iostream>

using Window = vcl::RenderApp<
    vcl::glfw::WindowManager,
    vcl::Canvas,
    vcl::imgui::ImGuiDockDrawer>;

/**
 * @brief Test that the ImGuiDockDrawer draws its UI only in the ImGui frames,
 * not when the canvas draws the scene content (e.g. for a screenshot).
 */
int main(int argc, char** argv)
{
    if (shouldSkipGlfwWindowTest())
        return WINDOW_TEST_SKIP_CODE;

    vcl::glfw::Application app(argc, argv);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    Window window("Dock", 400, 300);
    window.setIniFilename("");

    unsigned panelDraws = 0;

    vcl::imgui::DockPanel panel;
    panel.title        = "Panel";
    panel.drawCallback = [&] {
        ++panelDraws;
    };
    window.addDockPanel(std::move(panel));

    vcl::Image screenshot;
    window.screenshot(screenshot);

    const unsigned paints = 5;
    for (unsigned i = 0; i < paints; ++i)
        window.paint();

    if (screenshot.isNull()) {
        std::cerr << "The screenshot was not taken\n";
        return 1;
    }
    if (panelDraws != paints) {
        std::cerr << "The panel was drawn " << panelDraws << " times in "
                  << paints << " paints\n";
        return 1;
    }
    return 0;
}
