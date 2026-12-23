// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_VIEWER_WIDGET_H
#define VCL_IMGUI_VIEWER_WIDGET_H

#include <vclib/imgui/widget_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

namespace vcl::imgui {

/**
 * @brief Dockable 3D viewer widget hosted inside an ImGui `DockHost` (such as
 * `vcl::imgui::DockWindowT`), analogous to `vcl::qt::ViewerWidget`.
 *
 * Composes `vcl::imgui::WidgetManager`, `vcl::Canvas`, and `vcl::ViewerDrawer`
 * into an embedded `vcl::RenderApp` that renders into an offscreen target and
 * displays its color attachment inside a dockable ImGui window.
 */
using ViewerWidget =
    vcl::RenderApp<vcl::imgui::WidgetManager, vcl::Canvas, vcl::ViewerDrawer>;

} // namespace vcl::imgui

#endif // VCL_IMGUI_VIEWER_WIDGET_H
