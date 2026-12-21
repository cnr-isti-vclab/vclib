# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

# This example assumes that vclib is installed and available in the PYTHONPATH.

import vclib as vcl

import numpy as np
import os
import sys

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from paths import VCLIB_EXAMPLE_MESHES_PATH, VCLIB_PYTHON_RESULTS_PATH


def render_spot_modes(viewer):
    spot = vcl.load_poly_mesh(
        f"{VCLIB_EXAMPLE_MESHES_PATH}/spot/spot_quadrangulated.obj",
        load_texture_images=vcl.TextureLoadingMode.ALL,
    )
    vcl.update_vertex_and_face_normals(spot)

    dm = vcl.make_drawable(spot)
    viewer.clear_drawable_objects()
    viewer.push_drawable_object(dm)
    viewer.fit_scene()
    viewer.trackball_rotate(vcl.Point3(0.0, 1.0, 0.0), np.deg2rad(-35.0))

    # 1. Textured smooth shading
    rs = dm.render_settings
    rs.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, True)
    rs.set_surface(vcl.MeshRenderInfo.Surface.SHADING_SMOOTH)
    rs.set_surface(vcl.MeshRenderInfo.Surface.COLOR_WEDGE_TEX)
    rs.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, False)
    dm.render_settings = rs

    out_tex = f"{VCLIB_PYTHON_RESULTS_PATH}/002_mode_spot_textured.png"
    viewer.screenshot(out_tex)
    print(f"Saved: {out_tex}")

    # 2. Flat shading + user surface color + magenta wireframe overlay
    rs = dm.render_settings
    rs.set_surface(vcl.MeshRenderInfo.Surface.SHADING_FLAT)
    rs.set_surface(vcl.MeshRenderInfo.Surface.COLOR_USER)
    rs.set_surface_user_color(0.75, 0.82, 0.90, 1.0)
    rs.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, True)
    rs.set_wireframe_width(2)
    rs.set_wireframe_user_color(1.0, 0.0, 0.7, 1.0)
    dm.render_settings = rs

    out_wf = f"{VCLIB_PYTHON_RESULTS_PATH}/002_mode_spot_flat_wireframe.png"
    viewer.screenshot(out_wf)
    print(f"Saved: {out_wf}")


def render_bimba_modes(viewer):
    bimba = vcl.load_tri_mesh(f"{VCLIB_EXAMPLE_MESHES_PATH}/bimba.obj")
    vcl.update_vertex_and_face_normals(bimba)

    # Add per-vertex height color and face selection
    bimba.enable_vertex_color()
    bb = vcl.bounding_box(bimba)
    y_min = bb.min().y()
    y_span = max(bb.size().y(), 1e-6)
    for v in bimba.vertices():
        t = (v.position().y() - y_min) / y_span
        r = int(np.clip(255.0 * t, 0, 255))
        g = int(np.clip(255.0 * (1.0 - abs(2.0 * t - 1.0)), 0, 255))
        b = int(np.clip(255.0 * (1.0 - t), 0, 255))
        v.set_color(vcl.Color(r, g, b))

    for f in bimba.faces():
        if f.index() % 5 == 0:
            f.set_selected(True)

    dm = vcl.make_drawable(bimba)
    dm.update_render_settings_capabilities()
    dm.update_buffers()

    viewer.clear_drawable_objects()
    viewer.push_drawable_object(dm)
    viewer.fit_scene()

    # 3. Point cloud rendering with spherical splats colored per vertex
    rs = dm.render_settings
    rs.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
    rs.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
    rs.set_points(vcl.MeshRenderInfo.Points.SHAPE_SPHERE)
    rs.set_points(vcl.MeshRenderInfo.Points.SHADING_VERT)
    rs.set_points(vcl.MeshRenderInfo.Points.COLOR_VERTEX)
    rs.set_point_width(5.0)
    dm.render_settings = rs

    out_pts = f"{VCLIB_PYTHON_RESULTS_PATH}/002_mode_bimba_points.png"
    viewer.screenshot(out_pts)
    print(f"Saved: {out_pts}")

    # 4. Highlighted face selection over smooth surface
    rs = dm.render_settings
    rs.set_points(vcl.MeshRenderInfo.Points.VISIBLE, False)
    rs.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, True)
    rs.set_surface(vcl.MeshRenderInfo.Surface.SHADING_SMOOTH)
    rs.set_surface(vcl.MeshRenderInfo.Surface.COLOR_USER)
    rs.set_surface_user_color(0.75, 0.75, 0.78, 1.0)
    rs.set_surface(vcl.MeshRenderInfo.Surface.SELECTION, True)
    rs.set_surface_selection_color(1.0, 0.25, 0.1, 0.75)
    dm.render_settings = rs

    out_sel = f"{VCLIB_PYTHON_RESULTS_PATH}/002_mode_bimba_selection.png"
    viewer.screenshot(out_sel)
    print(f"Saved: {out_sel}")


def main():
    print("=== VCLib Render Example 002: Render Settings and Visualization Modes ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    app = vcl.HeadlessApplication(sys.argv)

    viewer = vcl.HeadlessMeshViewer("Render Modes", width=1024, height=768)
    viewer.background_color = vcl.Color(42, 46, 56)

    render_spot_modes(viewer)
    render_bimba_modes(viewer)

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
