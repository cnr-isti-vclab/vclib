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

TEST_NAME = "002-mesh-surface-headless"


@pytest.mark.parametrize(
    "inner_name,surface_mode,filename",
    [
        ("shading_none", vcl.MeshRenderInfo.Surface.SHADING_NONE, "bimba.obj"),
        ("shading_flat", vcl.MeshRenderInfo.Surface.SHADING_FLAT, "bimba.obj"),
        ("shading_smooth", vcl.MeshRenderInfo.Surface.SHADING_SMOOTH, "bimba.obj"),
        (
            "shading_normal_map",
            vcl.MeshRenderInfo.Surface.SHADING_NORMAL_MAP,
            "gltf/NormalTangentMirrorTest/NormalTangentMirrorTest.gltf",
        ),
        (
            "color_vertex_texcoord",
            vcl.MeshRenderInfo.Surface.COLOR_VERTEX_TEX,
            "gltf/DamagedHelmet/DamagedHelmet.gltf",
        ),
        (
            "color_wedge_texcoord",
            vcl.MeshRenderInfo.Surface.COLOR_WEDGE_TEX,
            "spot/spot_triangulated.obj",
        ),
    ],
)
def test_surface_modes_gt(inner_name, surface_mode, filename):
    def setup(mv):
        mesh = get_drawable_mesh(filename)
        settings = mesh.render_settings
        settings.set_surface(surface_mode)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    kwargs = (
        {"max_diff": 4, "fail_percentage": 0.01}
        if inner_name == "shading_normal_map"
        else {}
    )
    run_render_test(TEST_NAME, inner_name, setup, **kwargs)


def test_surface_color_user_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        settings = mesh.render_settings
        settings.set_surface_user_color(vcl.Color(vcl.Color.RED))
        settings.set_surface(vcl.MeshRenderInfo.Surface.COLOR_USER)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_user", setup)


def test_surface_color_mesh_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mesh.set_color(vcl.Color(vcl.Color.BLUE))
        mesh.update_buffers([vcl.MeshRenderInfo.Buffers.MESH_ADDITIONAL_DATA])
        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.COLOR_MESH)
        settings.set_surface_user_color(vcl.Color(vcl.Color.GREEN))
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_mesh", setup)


def test_surface_color_vertex_gt():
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
        settings.set_surface(vcl.MeshRenderInfo.Surface.COLOR_VERTEX)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_vertex", setup)


def test_surface_color_face_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bunny_simplified.obj")
        mesh.enable_face_color()
        mesh.update_render_settings_capabilities()
        colors = [
            vcl.Color(vcl.Color.CYAN),
            vcl.Color(vcl.Color.MAGENTA),
            vcl.Color(vcl.Color.YELLOW),
        ]
        for f in mesh.faces():
            f.set_color(colors[f.index() % 3])
        mesh.update_buffers([vcl.MeshRenderInfo.Buffers.TRI_COLORS])

        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.COLOR_FACE)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_face", setup)


def test_surface_selection_gt():
    def setup(mv):
        mesh = get_drawable_mesh("bimba.obj")
        mesh.update_render_settings_capabilities()
        for f in mesh.faces():
            if f.index() % 5 == 0:
                f.set_selected(True)
        mesh.update_buffers()

        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.SELECTION)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "surface_selection", setup)


def test_polygon_selection_gt():
    def setup(mv):
        mesh = get_drawable_mesh("spot/spot_quadrangulated.obj", poly=True)
        mesh.update_render_settings_capabilities()
        for f in mesh.faces():
            if f.index() % 3 == 0:
                f.set_selected(True)
        mesh.update_buffers()

        settings = mesh.render_settings
        settings.set_surface(vcl.MeshRenderInfo.Surface.SELECTION)
        settings.set_wireframe(vcl.MeshRenderInfo.Wireframe.VISIBLE)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "polygon_selection", setup, angle_y=1.57079632679)
