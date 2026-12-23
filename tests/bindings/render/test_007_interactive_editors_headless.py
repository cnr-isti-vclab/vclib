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

TEST_NAME = "007-interactive-editors-headless"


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


def test_vertex_selection():
    mesh_holder = {}

    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        settings = mesh.render_settings
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        mesh.render_settings = settings
        mesh_holder["mesh"] = mesh
        mv.push_drawable_object(mesh)

    def post_setup(mv):
        mv.push_default_editors()
        mv.simulate_key_press(vcl.Key.V)
        mv.simulate_mouse_press(vcl.MouseButton.LEFT, 628, 911)
        mv.simulate_mouse_move(1285, 634)
        mv.simulate_mouse_release(vcl.MouseButton.LEFT, 1285, 634)
        mv.show()

        mesh = mesh_holder["mesh"]
        selected_vertices = sum(1 for v in mesh.vertices() if v.selected())
        assert selected_vertices > 0

    run_render_test(
        TEST_NAME,
        "vertex_selection",
        setup,
        angle_y=0.0,
        zoom=0.0,
        max_diff=2,
        fail_percentage=0.005,
        post_setup=post_setup,
    )


def test_face_selection():
    mesh_holder = {}

    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mesh_holder["mesh"] = mesh
        mv.push_drawable_object(mesh)

    def post_setup(mv):
        mv.push_default_editors()
        mv.simulate_key_press(vcl.Key.F)
        mv.simulate_mouse_press(vcl.MouseButton.LEFT, 1046, 384)
        mv.simulate_mouse_move(1219, 621)
        mv.simulate_mouse_release(vcl.MouseButton.LEFT, 1219, 621)
        mv.show()

        mesh = mesh_holder["mesh"]
        selected_faces = sum(1 for f in mesh.faces() if f.selected())
        assert selected_faces > 0

    run_render_test(
        TEST_NAME,
        "face_selection",
        setup,
        angle_y=0.0,
        zoom=0.0,
        max_diff=2,
        fail_percentage=0.005,
        post_setup=post_setup,
    )

# TODO: missing visible face selection
# need to implement bindings for SelectionEditorSettings.onlyVisible
