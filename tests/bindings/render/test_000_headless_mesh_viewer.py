# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

import os
import sys

import numpy as np

sys.path.insert(
    0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "common")
)
from run_render_test import (
    VCLIB_EXAMPLE_MESHES_PATH,
    VCLIB_PANORAMAS_PATH,
    get_drawable_mesh,
    vcl,
)


def test_headless_viewer_basic_and_multiplier(tmp_path):
    with vcl.HeadlessApplication():
        viewer = vcl.HeadlessMeshViewer("Test Viewer", width=320, height=240)
        assert viewer.width() == 320
        assert viewer.height() == 240

        dm = get_drawable_mesh("bunny.obj")
        idx = viewer.push_drawable_object(dm)
        assert idx == 0
        assert len(viewer) == 1
        assert viewer.drawable_objects_count() == 1
        assert viewer[0].name == dm.name

        viewer.fit_scene()

        out_1x = tmp_path / "shot_1x.png"
        out_2x = tmp_path / "shot_2x.png"
        assert viewer.screenshot(str(out_1x))
        assert viewer.screenshot(str(out_2x), multiplier=2)
        assert out_1x.exists() and out_1x.stat().st_size > 0
        assert out_2x.exists() and out_2x.stat().st_size > 0

        img_1x = vcl.load_image(str(out_1x))
        img_2x = vcl.load_image(str(out_2x))
        assert img_1x.width() == 320 and img_1x.height() == 240
        assert img_2x.width() == 640 and img_2x.height() == 480


def test_headless_viewer_in_memory_and_numpy():
    with vcl.HeadlessApplication():
        viewer = vcl.HeadlessMeshViewer(width=256, height=192)
        viewer.push_drawable_object(get_drawable_mesh("bunny.obj"))
        viewer.fit_scene()

        img = viewer.screenshot()
        assert not img.is_null()
        assert img.width() == 256
        assert img.height() == 192
        assert img.size_in_bytes() == 256 * 192 * 4

        arr = np.asarray(img)
        assert arr.shape == (192, 256, 4)
        assert arr.dtype == np.uint8
        assert not arr.flags.writeable
        assert np.array_equal(arr, img.to_numpy())

        img2 = vcl.Image()
        assert viewer.screenshot(img2)
        assert img.is_almost_equal(img2)


def test_headless_viewer_camera_resize_background_and_light():
    with vcl.HeadlessApplication():
        viewer = vcl.HeadlessMeshViewer(width=200, height=150)
        viewer.push_drawable_object(get_drawable_mesh("bunny.obj"))
        viewer.fit_scene()

        viewer.background_color = vcl.Color(10, 20, 30)
        assert viewer.background_color == vcl.Color(10, 20, 30)

        img_a = viewer.screenshot()
        viewer.trackball_rotate(vcl.Point3(0.0, 1.0, 0.0), float(np.deg2rad(90.0)))
        img_b = viewer.screenshot()
        assert not img_a.is_almost_equal(
            img_b, color_tolerance=5, failed_pixel_tolerance_percentage=0.01
        )

        viewer.reset_camera()
        img_reset = viewer.screenshot()
        assert img_a.is_almost_equal(
            img_reset, color_tolerance=2, failed_pixel_tolerance_percentage=0.005
        )

        viewer.light_direction = vcl.Point3(1.0, 0.0, 0.0)
        assert np.allclose(
            np.asarray(viewer.light().direction()), [1.0, 0.0, 0.0], atol=1e-5
        )
        viewer.reset_directional_light()

        viewer.resize(400, 300)
        assert viewer.width() == 400
        assert viewer.height() == 300
        img_resized = viewer.screenshot()
        assert img_resized.width() == 400 and img_resized.height() == 300


def test_headless_viewer_pbr_and_clear():
    with vcl.HeadlessApplication():
        mesh = vcl.load_tri_mesh(
            f"{VCLIB_EXAMPLE_MESHES_PATH}/gltf/DamagedHelmet/DamagedHelmet.gltf",
            load_texture_images=vcl.TextureLoadingMode.ALL,
        )
        viewer = vcl.HeadlessMeshViewer(width=320, height=240)
        viewer.push_drawable_object(vcl.make_drawable(mesh))
        viewer.fit_scene()

        vs = viewer.viewer_settings
        vs.render_mode = vcl.RenderMode.PBR
        vs.image_based_lighting = True
        vs.render_background_panorama = True
        vs.panorama_path = f"{VCLIB_PANORAMAS_PATH}/pisa.hdr"
        viewer.viewer_settings = vs

        img_pbr = viewer.screenshot()
        assert not img_pbr.is_null()

        viewer.clear_drawable_objects()
        assert len(viewer) == 0
