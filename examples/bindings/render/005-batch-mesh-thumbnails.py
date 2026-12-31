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


MESH_FILES = [
    "bunny.obj",
    "bimba.obj",
    "greek_helmet.obj",
    "spot/spot_triangulated.obj",
    "rhombicosidodecahedron.obj",
]


def apply_canonical_view(viewer, view_name):
    viewer.reset_camera()
    if view_name == "front":
        return
    if view_name == "iso":
        viewer.trackball_rotate(vcl.Point3(0.0, 1.0, 0.0), np.deg2rad(35.0))
        viewer.trackball_rotate(vcl.Point3(1.0, 0.0, 0.0), np.deg2rad(20.0))
    elif view_name == "top":
        viewer.trackball_rotate(vcl.Point3(1.0, 0.0, 0.0), np.deg2rad(90.0))


def main():
    print("=== VCLib Render Example 005: Batch Mesh Thumbnails ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    app = vcl.HeadlessApplication(sys.argv)

    viewer = vcl.HeadlessMeshViewer("Batch Thumbnails", width=512, height=512)
    viewer.background_color = vcl.Color(240, 242, 245)

    views = ["front", "iso", "top"]

    for rel_path in MESH_FILES:
        full_path = os.path.join(VCLIB_EXAMPLE_MESHES_PATH, rel_path)
        stem = os.path.splitext(os.path.basename(rel_path))[0]

        mesh = vcl.load_poly_mesh(
            full_path,
            load_texture_images=vcl.TextureLoadingMode.ALL,
        )
        vcl.update_vertex_and_face_normals(mesh)

        dm = vcl.make_drawable(mesh)
        viewer.clear_drawable_objects()
        viewer.push_drawable_object(dm)
        viewer.fit_scene()

        print(
            f"Processing {rel_path}: "
            f"{mesh.vertex_count()} vertices, {mesh.face_count()} faces"
        )

        for view in views:
            apply_canonical_view(viewer, view)
            out_path = f"{VCLIB_PYTHON_RESULTS_PATH}/005_batch_{stem}_{view}.png"
            viewer.screenshot(out_path)
            print(f"  Saved {view}: {out_path}")

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
