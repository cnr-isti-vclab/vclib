# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

import os
import sys

COMMON_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.normpath(os.path.join(COMMON_DIR, "../../../.."))
EXAMPLES_BINDINGS_DIR = os.path.join(REPO_ROOT, "examples/bindings")
if EXAMPLES_BINDINGS_DIR not in sys.path:
    sys.path.append(EXAMPLES_BINDINGS_DIR)

import vclib as vcl
from paths import (
    VCLIB_ASSETS_PATH,
    VCLIB_EXAMPLE_MESHES_PATH,
    VCLIB_PANORAMAS_PATH,
    VCLIB_PYTHON_RESULTS_PATH,
)

GROUND_TRUTH_DIR = os.path.join(VCLIB_ASSETS_PATH, "ground_truth")


def get_drawable_mesh(filename, poly=False):
    full_path = os.path.join(VCLIB_EXAMPLE_MESHES_PATH, filename)
    m = vcl.PolyMesh() if poly else vcl.TriMesh()
    info = vcl.load_mesh_with_info(m, full_path)

    if not info.has_face_normal():
        vcl.update_face_normals(m)
    if not info.has_vertex_normal():
        vcl.update_vertex_normals_from_face_normals(m)

    return vcl.make_drawable(m)


def run_render_test(
    test_name,
    inner_test_name,
    setup,
    angle_y=0.0,
    zoom=0.0,
    max_diff=2,
    fail_percentage=0.005,
    post_setup=None,
):
    os.makedirs(VCLIB_PYTHON_RESULTS_PATH, exist_ok=True)

    with vcl.HeadlessApplication():
        mv = vcl.HeadlessMeshViewer("Headless Mesh Viewer", 1920, 1080)
        try:
            setup(mv)

            mv.fit_scene()

            if zoom != 0.0:
                mv.trackball_zoom(zoom)

            if angle_y != 0.0:
                mv.trackball_rotate(vcl.Point3(0.0, 1.0, 0.0), angle_y)

            if post_setup is not None:
                post_setup(mv)

            rendered_image = mv.screenshot()
        finally:
            mv = None

    assert not rendered_image.is_null()

    gt_filename = os.path.join(
        GROUND_TRUTH_DIR, f"{test_name}_{inner_test_name}_gt.png"
    )
    res_filename = os.path.join(
        VCLIB_PYTHON_RESULTS_PATH, f"{test_name}_{inner_test_name}_res.png"
    )

    assert os.path.exists(gt_filename), f"Ground truth image not found: {gt_filename}"

    gt_image = vcl.load_image(gt_filename)
    assert not gt_image.is_null()

    assert rendered_image.width() == gt_image.width()
    assert rendered_image.height() == gt_image.height()
    assert rendered_image.color_space == gt_image.color_space
    assert rendered_image.size_in_bytes() == gt_image.size_in_bytes()

    vcl.save_image(rendered_image, res_filename)

    match = rendered_image.is_almost_equal(gt_image, max_diff, fail_percentage)
    assert match, f"Rendered image differs from ground truth: {gt_filename}"
