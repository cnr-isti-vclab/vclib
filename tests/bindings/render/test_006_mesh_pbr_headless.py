# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

import os
import sys

import pytest

sys.path.insert(
    0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "common")
)
from run_render_test import (
    VCLIB_PANORAMAS_PATH,
    get_drawable_mesh,
    run_render_test,
    vcl,
)

TEST_NAME = "006-mesh-pbr-headless"


@pytest.mark.parametrize(
    "mesh_rel,panorama_name,angle_idx,angle",
    [
        ("DamagedHelmet/DamagedHelmet.gltf", "pisa.hdr", 0, 0.0),
        (
            "DamagedHelmet/DamagedHelmet.gltf",
            "uffizi.exr",
            1,
            3.14159265 / 4.0,
        ),
        ("MetalRoughSpheres/MetalRoughSpheres.gltf", "pisa.hdr", 0, 0.0),
        ("NormalTangentMirrorTest/NormalTangentMirrorTest.gltf", "uffizi.exr", 0, 0.0),
    ],
)
def test_pbr_gt(mesh_rel, panorama_name, angle_idx, angle):
    clean_mesh = mesh_rel.split("/")[0]
    clean_pan = panorama_name.split(".")[0]
    inner_name = f"{clean_mesh}_{clean_pan}_angle{angle_idx}"

    def setup(mv):
        mesh = get_drawable_mesh(f"gltf/{mesh_rel}")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, True)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

        vs = mv.viewer_settings
        vs.render_mode = vcl.RenderMode.PBR
        vs.render_background_panorama = True
        vs.image_based_lighting = True
        vs.panorama_path = os.path.join(VCLIB_PANORAMAS_PATH, panorama_name)
        mv.viewer_settings = vs

    run_render_test(
        TEST_NAME,
        inner_name,
        setup,
        angle_y=angle,
        zoom=-150.0,
        max_diff=10,
        fail_percentage=0.02,
    )
