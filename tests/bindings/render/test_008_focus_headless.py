# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

import os
import sys

sys.path.insert(
    0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "common")
)
from run_render_test import get_drawable_mesh, run_render_test, vcl

TEST_NAME = "008-focus-headless"


def test_double_click_focus():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mv.push_drawable_object(mesh)

    def post_setup(mv):
        mv.simulate_mouse_press(vcl.MouseButton.LEFT, 791, 651)
        mv.simulate_mouse_move(1172, 668)
        mv.simulate_mouse_release(vcl.MouseButton.LEFT, 1172, 668)
        mv.simulate_mouse_double_click(vcl.MouseButton.LEFT, 903, 411)
        mv.simulate_mouse_scroll(0, -240)

    run_render_test(
        TEST_NAME,
        "double_click_focus",
        setup,
        post_setup=post_setup,
    )
