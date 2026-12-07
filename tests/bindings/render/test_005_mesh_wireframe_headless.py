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

TEST_NAME = "005-mesh-wireframe-headless"


def add_per_vertex_color(mesh):
    mesh.enable_vertex_color()
    colors = [
        vcl.Color(vcl.Color.RED),
        vcl.Color(vcl.Color.GREEN),
        vcl.Color(vcl.Color.BLUE),
    ]
    for v in mesh.vertices():
        v.set_color(colors[v.index() % 3])
    mesh.update_buffers()


@pytest.mark.parametrize(
    "inner_name,shading",
    [
        ("shading_none", vcl.MeshRenderInfo.Wireframe.SHADING_NONE),
        ("shading_vert", vcl.MeshRenderInfo.Wireframe.SHADING_VERT),
    ],
)
def test_wireframe_shading_modes_gt(inner_name, shading):
    def setup(mv):
        mesh = get_drawable_mesh("bunny_simplified.obj")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, True)
        settings.set_wireframe(shading)
        settings.set_wireframe_user_color(vcl.Color(vcl.Color.GREEN))
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.COLOR_USER)
        settings.set_wireframe_width(3)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, inner_name, setup, zoom=-150.0)


def test_wireframe_color_user_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bunny_simplified.obj")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, True)
        settings.set_wireframe_user_color(vcl.Color(vcl.Color.RED))
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.COLOR_USER)
        settings.set_wireframe_width(3)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_user", setup, zoom=-150.0)


def test_wireframe_color_mesh_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bunny_simplified.obj")
        mesh.set_color(vcl.Color(vcl.Color.BLUE))
        mesh.update_buffers([vcl.MeshRenderInfo.Buffers.MESH_ADDITIONAL_DATA])
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, True)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.COLOR_MESH)
        settings.set_wireframe_user_color(vcl.Color(vcl.Color.GREEN))
        settings.set_wireframe_width(3)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_mesh", setup, zoom=-150.0)


def test_wireframe_color_vertex_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bunny_simplified.obj")
        add_per_vertex_color(mesh)
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, False)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, True)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.COLOR_VERTEX)
        settings.set_wireframe_width(3)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_vertex", setup, zoom=-150.0)


def test_wireframe_depth_offset_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bunny_simplified.obj")
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.VISIBLE, True)
        settings.set_surface(vcl.MeshRenderInfo.Surface.COLOR_USER)
        settings.set_surface(vcl.MeshRenderInfo.Surface.SHADING_SMOOTH)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE, True)
        settings.set_wireframe_width(3)
        settings.set_wireframe_user_color(vcl.Color(vcl.Color.RED))
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.COLOR_USER)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "depth_offset", setup, zoom=-150.0)
