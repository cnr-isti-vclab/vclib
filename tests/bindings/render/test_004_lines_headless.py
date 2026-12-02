# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

import os
import sys

import numpy as np
import pytest

sys.path.insert(
    0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "common")
)
from run_render_test import run_render_test, vcl

TEST_NAME = "004-lines-headless"


def get_drawable_edge_mesh():
    ico = vcl.create_icosahedron_tri_mesh()
    vcl.update_face_normals(ico)
    vcl.update_vertex_normals_from_face_normals(ico)

    ico.enable_face_adjacent_faces()
    vcl.update_face_adjacent_faces(ico)

    vcl.select_crease_face_edges(ico, float(-np.deg2rad(1.0)), float(np.deg2rad(1.0)))

    em = vcl.face_edge_selection_mesh_filter(ico)
    em.enable_vertex_color()
    em.enable_edge_color()

    v_colors = [
        vcl.Color(vcl.Color.RED),
        vcl.Color(vcl.Color.GREEN),
        vcl.Color(vcl.Color.BLUE),
    ]
    for v in em.vertices():
        v.set_color(v_colors[v.index() % 3])

    e_colors = [
        vcl.Color(vcl.Color.YELLOW),
        vcl.Color(vcl.Color.CYAN),
        vcl.Color(vcl.Color.MAGENTA),
    ]
    for e in em.edges():
        e.set_color(e_colors[e.index() % 3])

    em.set_color(vcl.Color(vcl.Color.MAGENTA))
    return vcl.make_drawable(em)


@pytest.mark.parametrize(
    "inner_name,shading",
    [
        ("shading_none", vcl.MeshRenderInfo.Edges.SHADING_NONE),
        ("shading_smooth", vcl.MeshRenderInfo.Edges.SHADING_SMOOTH),
    ],
)
def test_lines_shading_modes_gt(inner_name, shading):
    def setup(mv):
        mesh = get_drawable_edge_mesh()
        settings = mesh.render_settings
        settings.set_edges(vcl.MeshRenderInfo.Edges.VISIBLE, True)
        settings.set_edges(shading)
        settings.set_edges_width(4)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, inner_name, setup, zoom=-150.0)


def test_lines_color_user_gt():
    def setup(mv):
        mesh = get_drawable_edge_mesh()
        settings = mesh.render_settings
        settings.set_edges(vcl.MeshRenderInfo.Edges.VISIBLE, True)
        settings.set_edges_user_color(vcl.Color(vcl.Color.DARK_YELLOW))
        settings.set_edges(vcl.MeshRenderInfo.Edges.COLOR_USER)
        settings.set_edges_width(4)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_user", setup, zoom=-150.0)


def test_lines_color_mesh_gt():
    def setup(mv):
        mesh = get_drawable_edge_mesh()
        settings = mesh.render_settings
        settings.set_edges(vcl.MeshRenderInfo.Edges.VISIBLE, True)
        settings.set_edges(vcl.MeshRenderInfo.Edges.COLOR_MESH)
        settings.set_edges_user_color(vcl.Color(vcl.Color.GREEN))
        settings.set_edges_width(4)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "color_mesh", setup, zoom=-150.0)


@pytest.mark.parametrize(
    "inner_name,color_mode",
    [
        ("color_vertex", vcl.MeshRenderInfo.Edges.COLOR_VERTEX),
        ("color_edge", vcl.MeshRenderInfo.Edges.COLOR_EDGE),
    ],
)
def test_lines_color_modes_gt(inner_name, color_mode):
    def setup(mv):
        mesh = get_drawable_edge_mesh()
        settings = mesh.render_settings
        settings.set_edges(vcl.MeshRenderInfo.Edges.VISIBLE, True)
        settings.set_edges(color_mode)
        settings.set_edges_width(4)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, inner_name, setup, zoom=-150.0)


def test_lines_edge_selection_gt():
    def setup(mv):
        mesh = get_drawable_edge_mesh()
        mesh.update_render_settings_capabilities()
        for e in mesh.edges():
            if e.index() % 2 == 0:
                e.set_selected(True)
        mesh.update_buffers([vcl.MeshRenderInfo.Buffers.EDGE_SELECTION])

        settings = mesh.render_settings
        settings.set_points(vcl.MeshRenderInfo.Points.VISIBLE, False)
        settings.set_edges(vcl.MeshRenderInfo.Edges.VISIBLE, True)
        settings.set_edges(vcl.MeshRenderInfo.Edges.COLOR_USER)
        settings.set_edges(vcl.MeshRenderInfo.Edges.SELECTION)
        settings.set_edges_width(4)
        mesh.render_settings = settings
        mv.push_drawable_object(mesh)

    run_render_test(TEST_NAME, "edge_selection", setup, zoom=-150.0)
