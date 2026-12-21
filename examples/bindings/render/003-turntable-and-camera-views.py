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


def build_transform(scale=1.0, translation=(0.0, 0.0, 0.0)):
    mat = np.eye(4, dtype=np.float64)
    mat[0, 0] = scale
    mat[1, 1] = scale
    mat[2, 2] = scale
    mat[:3, 3] = translation
    return mat


def main():
    print("=== VCLib Render Example 003: Turntable and Camera Views ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    app = vcl.HeadlessApplication(sys.argv)

    bimba = vcl.load_tri_mesh(f"{VCLIB_EXAMPLE_MESHES_PATH}/bimba.obj")
    vcl.update_vertex_and_face_normals(bimba)

    spot = vcl.load_tri_mesh(
        f"{VCLIB_EXAMPLE_MESHES_PATH}/spot/spot_triangulated.obj",
        load_texture_images=vcl.TextureLoadingMode.ALL,
    )
    vcl.update_vertex_and_face_normals(spot)

    viewer = vcl.HeadlessMeshViewer("Turntable & Camera", width=1024, height=768)

    dm_bimba = vcl.make_drawable(bimba)
    dm_spot = vcl.make_drawable(spot)

    # Normalize spot scale to roughly match bimba and place them side-by-side
    bb_bimba = vcl.bounding_box(bimba)
    bb_spot = vcl.bounding_box(spot)
    scale_spot = bb_bimba.diagonal() / max(bb_spot.diagonal(), 1e-6)
    offset = bb_bimba.size().x() * 0.75

    dm_bimba.set_transform_matrix(build_transform(1.0, (-offset, 0.0, 0.0)))
    dm_spot.set_transform_matrix(build_transform(scale_spot, (offset, 0.0, 0.0)))
    dm_bimba.update_buffers([vcl.MeshRenderInfo.Buffers.MESH_ADDITIONAL_DATA])
    dm_spot.update_buffers([vcl.MeshRenderInfo.Buffers.MESH_ADDITIONAL_DATA])

    viewer.push_drawable_objects([dm_bimba, dm_spot])
    viewer.fit_scene()

    # Save and reload camera view using VCLib camera I/O
    cam_file = f"{VCLIB_PYTHON_RESULTS_PATH}/003_camera.gltf"
    vcl.save_camera(viewer.camera, cam_file)
    restored_cam = vcl.load_camera(cam_file)
    viewer.camera = restored_cam
    print(f"Saved and restored camera from: {cam_file}")

    # 1. Turntable: 6 frames rotated by 60 degrees around the Y axis
    n_frames = 6
    angle_step = np.deg2rad(360.0 / n_frames)
    y_axis = vcl.Point3(0.0, 1.0, 0.0)

    for i in range(n_frames):
        out_path = f"{VCLIB_PYTHON_RESULTS_PATH}/003_turntable_{i:02d}.png"
        viewer.screenshot(out_path)
        print(f"Saved turntable frame {i}: {out_path}")
        viewer.trackball_rotate(y_axis, angle_step)

    # 2. Switch to an explicit orthographic camera view
    viewer.reset_camera()
    cam = viewer.camera
    cam.set_projection_mode(vcl.Camera.ProjectionMode.ORTHO)
    cam.set_vertical_height(bb_bimba.diagonal() * 1.4)
    viewer.camera = cam
    viewer.trackball_rotate(vcl.Point3(1.0, 0.0, 0.0), np.deg2rad(35.0))
    viewer.trackball_rotate(vcl.Point3(0.0, 1.0, 0.0), np.deg2rad(-25.0))

    ortho_path = f"{VCLIB_PYTHON_RESULTS_PATH}/003_ortho_view.png"
    viewer.screenshot(ortho_path)
    print(f"Saved orthographic camera screenshot: {ortho_path}")

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
