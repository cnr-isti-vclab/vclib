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

TEST_NAME = "003-points-headless"


@pytest.mark.parametrize(
    "inner_name,mode",
    [
        ("shading_none", vcl.MeshRenderInfo.Points.SHADING_NONE),
        ("shading_vert", vcl.MeshRenderInfo.Points.SHADING_VERT),
        ("shape_pixel", vcl.MeshRenderInfo.Points.SHAPE_PIXEL),
        ("shape_circle", vcl.MeshRenderInfo.Points.SHAPE_CIRCLE),
    ],
)
def test_points_modes_gt(inner_name, mode):
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_points(mode)
        settings.set_point_width(4.0)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, inner_name, setup, zoom=-150.0)


def test_points_color_user_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_point_user_color(vcl.Color(vcl.Color.RED))
        settings.set_points(vcl.MeshRenderInfo.Points.COLOR_USER)
        settings.set_point_width(4.0)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_user", setup, zoom=-150.0)


def test_points_color_mesh_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mesh.set_color(vcl.Color(vcl.Color.BLUE))
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_points(vcl.MeshRenderInfo.Points.COLOR_MESH)
        settings.set_point_user_color(vcl.Color(vcl.Color.GREEN))
        settings.set_point_width(4.0)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_mesh", setup, zoom=-150.0)


def test_points_color_vertex_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mesh.enable_vertex_color()
        mesh.update_render_settings_capabilities()
        colors = [
            vcl.Color(vcl.Color.RED),
            vcl.Color(vcl.Color.GREEN),
            vcl.Color(vcl.Color.BLUE),
        ]
        for v in mesh.vertices():
            v.set_color(colors[v.index() % 3])
        mesh.update_buffers([vcl.MeshRenderInfo.Buffers.VERT_COLORS])

        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_points(vcl.MeshRenderInfo.Points.COLOR_VERTEX)
        settings.set_point_width(4.0)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_vertex", setup, zoom=-150.0)


def test_points_selection_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mesh.update_render_settings_capabilities()
        for v in mesh.vertices():
            if v.index() % 5 == 0:
                v.set_selected(True)
        mesh.update_buffers()

        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_points(vcl.MeshRenderInfo.Points.SELECTION)
        settings.set_point_width(4.0)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "selection", setup, zoom=-150.0)


def test_points_depth_offset_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, True)
        settings.set_surface(vcl.MeshRenderInfo.Surface.SHADING_SMOOTH)
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, True)
        settings.set_point_width(4.0)
        settings.set_point_user_color(vcl.Color(vcl.Color.RED))
        settings.set_points(vcl.MeshRenderInfo.Points.COLOR_USER)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "depth_offset", setup, zoom=-150.0)
