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
from run_render_test import get_drawable_mesh, run_render_test, vcl

TEST_NAME = "007-info-editor-headless"


@pytest.mark.parametrize(
    "inner_name,mesh_rel,poly,angle_y",
    [
        ("face_info", "bunny_simplified.obj", False, 0.0),
        ("poly_info", "spot/spot_quadrangulated.obj", True, 1.57079632679),
    ],
)
def test_info_editor(inner_name, mesh_rel, poly, angle_y):
    def setup(mv):
        mesh = get_drawable_mesh(mesh_rel, poly=poly)
        mv.push_drawable_object(mesh)

    def post_setup(mv):
        mv.push_default_editors()
        mv.simulate_key_press(vcl.Key.I)
        mv.simulate_mouse_press(
            vcl.MouseButton.LEFT, mv.width() / 2.0, mv.height() / 2.0
        )

    run_render_test(
        TEST_NAME,
        inner_name,
        setup,
        angle_y=angle_y,
        zoom=-150.0,
        max_diff=2,
        fail_percentage=0.005,
        post_setup=post_setup,
    )
