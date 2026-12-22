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


def make_translation_matrix(tx, ty, tz):
    mat = np.eye(4, dtype=np.float64)
    mat[:3, 3] = [tx, ty, tz]
    return mat


def prepare_processed_meshes():
    original = vcl.load_tri_mesh(f"{VCLIB_EXAMPLE_MESHES_PATH}/bunny.obj")
    original.set_name("Original")
    vcl.update_vertex_and_face_normals(original)

    # 1. Taubin smoothing
    smoothed = vcl.TriMesh(original)
    smoothed.set_name("Taubin Smoothed")
    vcl.taubin_smoothing(smoothed, 30, 0.5, -0.53, False)
    vcl.update_vertex_and_face_normals(smoothed)

    # 2. Mean curvature mapped to per-vertex color
    curvature = vcl.TriMesh(original)
    curvature.set_name("Mean Curvature")
    curvature.enable_vertex_adjacent_faces()
    curvature.enable_face_adjacent_faces()
    curvature.enable_vertex_principal_curvature()
    curvature.enable_vertex_color()
    curvature.enable_vertex_quality()

    vcl.update_face_adjacent_faces(curvature)
    vcl.update_vertex_adjacent_faces(curvature)
    vcl.update_vertex_principal_curvature(
        curvature, algorithm=vcl.PrincipalCurvatureAlgorithm.TAUBIN95
    )
    vcl.set_vertex_quality_from_principal_curvature_mean(curvature)
    hist = vcl.vertex_quality_histogram(curvature)
    vcl.set_vertex_color_from_quality(
        curvature,
        vcl.Color.ColorMap.RED_BLUE,
        hist.value_at_percentile(0.1),
        hist.value_at_percentile(0.9),
    )

    return original, smoothed, curvature


def main():
    print("=== VCLib Render Example 001: Mesh Processing and Comparison ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    app = vcl.HeadlessApplication(sys.argv)

    original, smoothed, curvature = prepare_processed_meshes()

    viewer = vcl.HeadlessMeshViewer("Mesh Processing Comparison", width=1600, height=700)
    viewer.background_color = vcl.Color(245, 245, 248)

    dm_orig = vcl.make_drawable(original)
    dm_smooth = vcl.make_drawable(smoothed)
    dm_curv = vcl.make_drawable(curvature)

    # Show per-vertex colors on the curvature mesh
    curv_settings = dm_curv.render_settings
    curv_settings.set_surface(vcl.MeshRenderInfo.Surface.COLOR_VERTEX)
    dm_curv.render_settings = curv_settings

    # Position the three meshes side-by-side along X using transform matrices
    bb = vcl.bounding_box(original)
    spacing = bb.size().x() * 1.15

    dm_orig.set_transform_matrix(make_translation_matrix(-spacing, 0.0, 0.0))
    dm_smooth.set_transform_matrix(make_translation_matrix(0.0, 0.0, 0.0))
    dm_curv.set_transform_matrix(make_translation_matrix(spacing, 0.0, 0.0))

    for dm in (dm_orig, dm_smooth, dm_curv):
        dm.update_buffers([vcl.MeshRenderInfo.Buffers.MESH_ADDITIONAL_DATA])

    viewer.push_drawable_objects([dm_orig, dm_smooth, dm_curv])
    viewer.fit_scene()

    side_by_side_path = f"{VCLIB_PYTHON_RESULTS_PATH}/001_processing_side_by_side.png"
    viewer.screenshot(side_by_side_path)
    print(f"Saved side-by-side comparison: {side_by_side_path}")

    # Sequential single-mesh screenshots sharing the exact same camera viewpoint
    viewer.resize(900, 900)
    identity = np.eye(4, dtype=np.float64)
    for dm in (dm_orig, dm_smooth, dm_curv):
        dm.set_transform_matrix(identity)
        dm.update_buffers([vcl.MeshRenderInfo.Buffers.MESH_ADDITIONAL_DATA])

    viewer.clear_drawable_objects()
    viewer.push_drawable_object(dm_orig)
    viewer.fit_scene()
    shared_camera = viewer.camera

    for tag, dm in [
        ("original", dm_orig),
        ("smoothed", dm_smooth),
        ("curvature", dm_curv),
    ]:
        viewer.clear_drawable_objects()
        viewer.push_drawable_object(dm)
        viewer.camera = shared_camera
        out_path = f"{VCLIB_PYTHON_RESULTS_PATH}/001_processing_{tag}.png"
        viewer.screenshot(out_path)
        print(f"Saved individual screenshot ({tag}): {out_path}")

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
