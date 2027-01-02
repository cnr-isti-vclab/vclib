// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "../12-two-viewers-one-window-common/split_drawer.h"

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>

int main(int argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);

    using SplitWindow =
        vcl::RenderApp<vcl::glfw::WindowManager, vcl::Canvas, SplitDrawer>;

    SplitWindow window("Two viewers in a GLFW window");

    addMeshes(window);

    window.show();

    return app.exec();
}
