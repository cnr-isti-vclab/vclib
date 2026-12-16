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


def main():
    print("=== VCLib Render Example 000: Headless Basic Screenshot ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    # Shut down the render context cleanly when app goes out of scope
    app = vcl.HeadlessApplication(sys.argv)

    # Load a mesh and compute vertex/face normals for shading
    mesh = vcl.load_tri_mesh(f"{VCLIB_EXAMPLE_MESHES_PATH}/bunny.obj")
    vcl.update_vertex_and_face_normals(mesh)

    # Create a HeadlessMeshViewer (renders off-screen without requiring a display server)
    viewer = vcl.HeadlessMeshViewer("Basic Headless Screenshot", width=1280, height=720)

    # Convert the mesh into a drawable object and add it to the scene
    dm = vcl.make_drawable(mesh)
    viewer.push_drawable_object(dm)
    viewer.fit_scene()

    # 1. Save screenshot directly to a PNG file (1x resolution)
    out_1x = f"{VCLIB_PYTHON_RESULTS_PATH}/000_headless_bunny.png"
    ok = viewer.screenshot(out_1x)
    print(f"Saved 1x screenshot ({viewer.width()}x{viewer.height()}): {out_1x} (ok={ok})")

    # 2. Save a supersampled screenshot using multiplier=2 (2560x1440)
    out_2x = f"{VCLIB_PYTHON_RESULTS_PATH}/000_headless_bunny_2x.png"
    ok_2x = viewer.screenshot(out_2x, multiplier=2)
    print(f"Saved 2x screenshot: {out_2x} (ok={ok_2x})")

    # 3. Capture screenshot in memory as vcl.Image and view it as a NumPy array
    img = viewer.screenshot()
    arr = np.asarray(img)
    print(
        f"In-memory screenshot: {img.width()}x{img.height()}, "
        f"null={img.is_null()}, numpy shape={arr.shape}, dtype={arr.dtype}"
    )

    # Save the in-memory image using vcl.save_image
    out_mem = f"{VCLIB_PYTHON_RESULTS_PATH}/000_headless_bunny_from_image.png"
    vcl.save_image(img, out_mem)
    print(f"Saved in-memory Image to: {out_mem}")

    # 4. Capture into a pre-allocated vcl.Image after resizing the canvas
    viewer.resize(640, 480)
    img_resized = vcl.Image()
    viewer.screenshot(img_resized)
    print(f"Resized screenshot: {img_resized.width()}x{img_resized.height()}")

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
