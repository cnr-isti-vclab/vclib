# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

# This example assumes that vclib is installed and available in the PYTHONPATH.

import vclib as vcl
import os
import sys

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from paths import VCLIB_EXAMPLE_MESHES_PATH, VCLIB_PYTHON_RESULTS_PATH

# This example demonstrates how to work with textures and texture coordinates:
# 1. Loading meshes with vertex texture coordinates
# 2. Loading meshes with wedge texture coordinates
# 3. Accessing and manipulating texture coordinates
# 4. Working with texture images and paths
# 5. Enabling texture coordinate components dynamically


def mesh_texture_and_texcoords():
    print("=== VCLib - Texture and TexCoords Example ===\n")

    # Example 1: Load mesh with vertex texture coordinates
    print("1. Loading mesh with vertex texture coordinates...")
    mesh_vertex_texcoords = vcl.TriMesh()

    # note: by default (EMBEDDED_ONLY), external texture images are not loaded
    # when loading a mesh: only the texture paths will be available.
    # To load external texture images too, set 'load_texture_images' to
    # vcl.TextureLoadingMode.ALL.
    # example of loading also the textures shown below (wedges)
    vcl.load_mesh(mesh_vertex_texcoords, f"{VCLIB_EXAMPLE_MESHES_PATH}/bunny_verttexcoords.ply")

    print(f"   Loaded {mesh_vertex_texcoords.vertex_count()} vertices, "
          f"{mesh_vertex_texcoords.face_count()} faces")

    # Check if mesh has vertex texture coordinates
    if mesh_vertex_texcoords.is_vertex_tex_coord_available():
        print("   - Mesh has vertex texture coordinates")

        # Access first few vertex texture coordinates
        print("   First 3 vertex texture coordinates:")
        for i in range(min(3, mesh_vertex_texcoords.vertex_count())):
            tex_coord = mesh_vertex_texcoords.vertex(i).tex_coord()
            print(f"     Vertex {i}: ({tex_coord.u()}, {tex_coord.v()})")
            if mesh_vertex_texcoords.is_vertex_material_index_available():
                print(f"        material_id {mesh_vertex_texcoords.vertex(i).material_index()}")
    else:
        print("   - Mesh does not have vertex texture coordinates")

    # Example 2: Load mesh with wedge texture coordinates
    print("\n2. Loading mesh with wedge texture coordinates...")
    mesh_wedge_texcoords = vcl.TriMesh()

    vcl.load_mesh(
        mesh_wedge_texcoords,
        f"{VCLIB_EXAMPLE_MESHES_PATH}/bunny_textured.ply",
        load_texture_images=vcl.TextureLoadingMode.ALL,
    )

    print(f"   Loaded {mesh_wedge_texcoords.vertex_count()} vertices, "
          f"{mesh_wedge_texcoords.face_count()} faces")

    # Check if mesh has wedge texture coordinates
    if mesh_wedge_texcoords.is_face_wedge_tex_coords_available():
        print("   - Mesh has wedge texture coordinates")

        # Access first few face wedge texture coordinates
        print("   First face wedge texture coordinates:")
        if mesh_wedge_texcoords.face_count() > 0:
            face = mesh_wedge_texcoords.face(0)
            if mesh_wedge_texcoords.is_face_material_index_available():
                print(f"     material_id: {face.material_index()}")
            for i in range(face.vertex_count()):
                tex_coord = face.wedge(i).tex_coord()
                print(f"     Wedge {i}: ({tex_coord.u()}, {tex_coord.v()})")

            # Iteration over wedges
            print("   Iterating through face.wedges():")
            for w in face.wedges():
                tc = w.tex_coord()
                print(f"     Corner {w.index()} (vertex {w.vertex_index()}): ({tc.u()}, {tc.v()})")

    else:
        print("   - Mesh does not have wedge texture coordinates")

    # Example 3: Working with materials and texture images
    print("\n3. Working with materials and texture images...")
    print(f"   - Mesh has {mesh_wedge_texcoords.material_count()} materials")

    for i in range(mesh_wedge_texcoords.material_count()):
        # access to the base_color texture descriptor
        texture = mesh_wedge_texcoords.material(i).base_color_texture_descriptor()
        print(f"     Base Color Texture {i}: {texture.path()}")
        # the images embedded in the mesh file (e.g. in a glb) have no file on
        # disk: their path is a name that starts with a prefix
        print(f"       Embedded (path starts with '{vcl.TextureDescriptor.EMBEDDED_PREFIX}'): "
              f"{texture.embedded()}")
        # if the images are not loaded, they will be empty
        # (width and height will be 0)
        image = mesh_wedge_texcoords.texture_image(texture.path())
        print(f"       Size: {image.width()}x{image.height()}")

    # Example 4: Creating mesh with texture coordinates
    print("\n4. Creating mesh with texture coordinates...")
    custom_mesh = vcl.TriMesh()
    custom_mesh.set_name("Custom Textured Mesh")

    # Enable texture coordinate components
    custom_mesh.enable_vertex_tex_coord()
    custom_mesh.enable_face_wedge_tex_coords()

    # Add vertices with texture coordinates
    custom_mesh.add_vertices(4)
    custom_mesh.vertex(0).set_position([0.0, 0.0, 0.0])
    custom_mesh.vertex(0).set_tex_coord([0.0, 0.0])
    custom_mesh.vertex(1).set_position([1.0, 0.0, 0.0])
    custom_mesh.vertex(1).set_tex_coord([1.0, 0.0])
    custom_mesh.vertex(2).set_position([1.0, 1.0, 0.0])
    custom_mesh.vertex(2).set_tex_coord([1.0, 1.0])
    custom_mesh.vertex(3).set_position([0.0, 1.0, 0.0])
    custom_mesh.vertex(3).set_tex_coord([0.0, 1.0])

    # Add faces with wedge texture coordinates
    custom_mesh.add_faces(2)
    custom_mesh.face(0).set_vertices([0, 1, 2])
    custom_mesh.face(0).wedge(0).set_tex_coord([0.0, 0.0])
    custom_mesh.face(0).wedge(1).set_tex_coord([1.0, 0.0])
    custom_mesh.face(0).wedge(2).set_tex_coord([1.0, 1.0])

    custom_mesh.face(1).set_vertices([0, 2, 3])
    custom_mesh.face(1).wedge(0).set_tex_coord([0.0, 0.0])
    custom_mesh.face(1).wedge(1).set_tex_coord([1.0, 1.0])
    custom_mesh.face(1).wedge(2).set_tex_coord([0.0, 1.0])

    # Add material from the previously loaded mesh
    custom_mesh.push_material(mesh_wedge_texcoords.material(0))

    # change the path of the texture to a custom one (will be relative to the
    # mesh file path when saving)
    custom_mesh.material(0).base_color_texture_descriptor().set_path("custom_texture_path.png")  # just an example path

    # add also the image of the texture to the mesh
    image = mesh_wedge_texcoords.texture_image(
        mesh_wedge_texcoords.material(0).base_color_texture_descriptor().path()
    )
    custom_mesh.push_texture_image("custom_texture_path.png", image)

    print(f"   Created custom mesh with {custom_mesh.vertex_count()} vertices "
          f"and {custom_mesh.face_count()} faces")
    print(f"   - Has vertex texture coordinates: {custom_mesh.is_vertex_tex_coord_available()}")
    print(f"   - Has wedge texture coordinates: {custom_mesh.is_face_wedge_tex_coords_available()}")

    # Example 5: Iterating through texture coordinates using views
    print("\n5. Iterating through texture coordinates...")
    if mesh_vertex_texcoords.is_vertex_tex_coord_available():
        print("   Vertex texture coordinates range:")
        min_tex_coord = vcl.Point2(float('inf'), float('inf'))
        max_tex_coord = vcl.Point2(float('-inf'), float('-inf'))

        # Iterate through vertices to find min/max texture coordinates
        for vertex in mesh_vertex_texcoords.vertices():
            tc = vertex.tex_coord()
            min_tex_coord = vcl.Point2(
                min(min_tex_coord.x(), tc.u()),
                min(min_tex_coord.y(), tc.v())
            )
            max_tex_coord = vcl.Point2(
                max(max_tex_coord.x(), tc.u()),
                max(max_tex_coord.y(), tc.v())
            )

        print(f"     Min: ({min_tex_coord.x()}, {min_tex_coord.y()})")
        print(f"     Max: ({max_tex_coord.x()}, {max_tex_coord.y()})")

    print("\n=== Example completed ===")
    return custom_mesh


def main():
    try:
        custom_mesh = mesh_texture_and_texcoords()

        # Save the created meshes
        print("\n=== Saving Meshes ===")

        vcl.save_mesh(custom_mesh, f"{VCLIB_PYTHON_RESULTS_PATH}/011_custom_textured.ply", save_texture_images = True)

        print(f"\nAll files have been saved to: {VCLIB_PYTHON_RESULTS_PATH}\n")

    except Exception as e:
        print(f"Error in main: {e}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    exit(main())
