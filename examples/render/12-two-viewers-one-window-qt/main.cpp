// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "../12-two-viewers-one-window-common/split_drawer.h"

#include <vclib/qt/application.h>
#include <vclib/qt/widget_manager.h>

int main(int argc, char** argv)
{
    auto app = vcl::qt::Application(argc, argv);

    using SplitWidget =
        vcl::RenderApp<vcl::qt::WidgetManager, vcl::Canvas, SplitDrawer>;

    SplitWidget widget("Two viewers in a Qt widget");

    // the viewer under the mouse receives the events: the widget must know
    // where the mouse is also when no button is pressed
    widget.setMouseTracking(true);

    addMeshes(widget);

    widget.show();

    return app.exec();
}
