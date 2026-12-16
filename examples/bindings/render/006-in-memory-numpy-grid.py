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


def compose_grid_2x2(frames, border=4, border_color=(255, 255, 255, 255)):
    h, w, c = frames[0].shape
    grid_h = h * 2 + border
    grid_w = w * 2 + border
    grid = np.empty((grid_h, grid_w, c), dtype=np.uint8)
    grid[:, :] = border_color

    grid[0:h, 0:w] = frames[0]
    grid[0:h, w + border : grid_w] = frames[1]
    grid[h + border : grid_h, 0:w] = frames[2]
    grid[h + border : grid_h, w + border : grid_w] = frames[3]
    return grid


def main():
    print("=== VCLib Render Example 006: In-Memory NumPy Grid ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    app = vcl.HeadlessApplication(sys.argv)

    mesh = vcl.load_tri_mesh(f"{VCLIB_EXAMPLE_MESHES_PATH}/bunny.obj")
    vcl.update_vertex_and_face_normals(mesh)

    viewer = vcl.HeadlessMeshViewer("In-Memory Smoothing Steps", width=480, height=360)
    viewer.background_color = vcl.Color(235, 238, 244)

    dm0 = vcl.make_drawable(mesh)
    viewer.push_drawable_object(dm0)
    viewer.fit_scene()
    shared_camera = viewer.camera

    target_steps = [0, 5, 20, 60]
    current_iters = 0
    frames = []

    for total_iters in target_steps:
        delta = total_iters - current_iters
        if delta > 0:
            vcl.laplacian_smoothing(mesh, delta, False, False)
            vcl.update_vertex_and_face_normals(mesh)
            current_iters = total_iters

        dm = vcl.make_drawable(mesh)
        viewer.clear_drawable_objects()
        viewer.push_drawable_object(dm)
        viewer.camera = shared_camera

        # Capture directly into memory and convert to a NumPy RGBA array
        img = viewer.screenshot()
        arr = np.asarray(img).copy()
        frames.append(arr)
        print(
            f"Captured step {total_iters:2d} in memory: "
            f"shape={arr.shape}, mean_rgb={arr[..., :3].mean():.2f}"
        )

    diff = np.abs(frames[-1].astype(np.int32) - frames[0].astype(np.int32)).mean()
    print(f"\nMean pixel difference between 0 and 60 iterations: {diff:.2f}")

    grid = compose_grid_2x2(frames)
    out_grid = f"{VCLIB_PYTHON_RESULTS_PATH}/006_smoothing_grid.png"

    try:
        from PIL import Image as PilImage

        PilImage.fromarray(grid, mode="RGBA").save(out_grid)
        print(f"Saved 2x2 comparison grid ({grid.shape[1]}x{grid.shape[0]}): {out_grid}")
    except ImportError:
        print("Pillow not installed; skipping grid PNG export (NumPy composition succeeded).")

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
