// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/glfw/application.h>
#include <vclib/glfw/window_manager.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/render_app.h>

#include <algorithm>

/**
 * @brief A viewer that draws in the largest square that fits in the window, at
 * its center: the trackball is always at the center of the window.
 *
 * What is outside the square is black: two bands on the sides if the window is
 * wide, or on the top and the bottom if it is tall.
 */
template<typename DerivedRenderApp>
class SquareViewerDrawer : public vcl::ViewerDrawer<DerivedRenderApp>
{
    using Base = vcl::ViewerDrawer<DerivedRenderApp>;

public:
    using Base::Base;

    // The first size of the window: onResize is called only if it changes.
    void onInit(vcl::uint viewId) override
    {
        Base::onInit(viewId);
        setSquareViewport();
    }

    // The size received is the one of the viewport, not of the window.
    void onResize(vcl::uint width, vcl::uint height) override
    {
        Base::onResize(width, height);
        setSquareViewport();
    }

private:
    void setSquareViewport()
    {
        using DRW = DerivedRenderApp::DRW;

        // the canvas is the whole window
        const vcl::Point2<vcl::uint> window = DRW::canvasSize(Base::derived());
        const vcl::uint              side   = std::min(window.x(), window.y());

        // it is used from the next paint
        DRW::setCanvasViewport(
            Base::derived(),
            vcl::CanvasViewport {
                (window.x() - side) / 2, (window.y() - side) / 2, side, side});
    }
};

using SquareViewer =
    vcl::RenderApp<vcl::glfw::WindowManager, vcl::Canvas, SquareViewerDrawer>;

int main(int argc, char** argv)
{
    vcl::glfw::Application app(argc, argv);

    SquareViewer viewer("Square Viewer GLFW");

    viewer.pushDrawableObject(getDrawableMesh<vcl::TriMesh>());

    viewer.fitScene();

    viewer.show();

    return app.exec();
}
