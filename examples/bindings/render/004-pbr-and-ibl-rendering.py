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
from paths import (
    VCLIB_EXAMPLE_MESHES_PATH,
    VCLIB_PANORAMAS_PATH,
    VCLIB_PYTHON_RESULTS_PATH,
)


def main():
    print("=== VCLib Render Example 004: PBR and IBL Rendering ===\n")

    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    app = vcl.HeadlessApplication(sys.argv)

    mesh = vcl.load_tri_mesh(
        f"{VCLIB_EXAMPLE_MESHES_PATH}/gltf/DamagedHelmet/DamagedHelmet.gltf",
        load_texture_images=vcl.TextureLoadingMode.ALL,
    )

    viewer = vcl.HeadlessMeshViewer("PBR & IBL Rendering", width=1280, height=720)
    dm = vcl.make_drawable(mesh)
    viewer.push_drawable_object(dm)
    viewer.fit_scene()
    viewer.trackball_rotate(vcl.Point3(0.0, 1.0, 0.0), np.deg2rad(30.0))

    # 1. PBR + Image-Based Lighting with ACES Hill tone mapping
    vs = viewer.viewer_settings
    vs.render_mode = vcl.RenderMode.PBR
    vs.image_based_lighting = True
    vs.render_background_panorama = True
    vs.panorama_path = f"{VCLIB_PANORAMAS_PATH}/pisa.hdr"
    vs.tone_mapping = vcl.ViewerSettings.ToneMapping.ACES_HILL
    vs.exposure = 1.0
    viewer.viewer_settings = vs

    out_pisa = f"{VCLIB_PYTHON_RESULTS_PATH}/004_pbr_pisa_aces.png"
    viewer.screenshot(out_pisa)
    print(f"Saved PBR (Pisa + ACES Hill): {out_pisa}")

    # 2. Switch panorama via set_panorama and use Khronos PBR Neutral tone mapping
    viewer.set_panorama(f"{VCLIB_PANORAMAS_PATH}/uffizi.exr")
    vs = viewer.viewer_settings
    vs.tone_mapping = vcl.ViewerSettings.ToneMapping.KHRONOS_PBR_NEUTRAL
    vs.exposure = 1.3
    viewer.viewer_settings = vs

    out_uffizi = f"{VCLIB_PYTHON_RESULTS_PATH}/004_pbr_uffizi_khronos.png"
    viewer.screenshot(out_uffizi)
    print(f"Saved PBR (Uffizi + Khronos Neutral): {out_uffizi}")

    # 3. Classic mode with programmatic directional light control
    vs = viewer.viewer_settings
    vs.render_mode = vcl.RenderMode.CLASSIC
    vs.render_background_panorama = False
    vs.image_based_lighting = False
    viewer.viewer_settings = vs
    viewer.background_color = vcl.Color(35, 40, 50)

    viewer.light_direction = vcl.Point3(1.0, 0.6, 0.8)
    print(f"Directional light set to: {viewer.light().direction()}")

    out_classic = f"{VCLIB_PYTHON_RESULTS_PATH}/004_classic_custom_light.png"
    viewer.screenshot(out_classic)
    print(f"Saved Classic + custom light: {out_classic}")

    # Rotate directional light and reset back
    viewer.trackball_rotate_light(vcl.Point3(0.0, 1.0, 0.0), np.deg2rad(-90.0))
    out_rot_light = f"{VCLIB_PYTHON_RESULTS_PATH}/004_classic_rotated_light.png"
    viewer.screenshot(out_rot_light)
    print(f"Saved Classic + rotated light: {out_rot_light}")

    viewer.reset_directional_light()

    print("\nExample completed successfully.")
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
