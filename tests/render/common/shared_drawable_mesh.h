// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCLIB_RENDER_TESTS_COMMON_SHARED_DRAWABLE_MESH_H
#define VCLIB_RENDER_TESTS_COMMON_SHARED_DRAWABLE_MESH_H

#include "get_drawable_mesh.h"
#include "test_application.h"

#include <typeinfo>

/**
 * @brief Returns the drawable mesh of the given file shared by all the tests of
 * the executable: the file is loaded, and the drawable built with its GPU
 * buffers and textures, at the first call only.
 *
 * Push it into the viewer as it is: it is shared, so it must not be modified.
 * Tests that change the drawable must use getDrawableMesh().
 *
 * @param[in] filename: The mesh file, relative to the example meshes path.
 * @return The shared drawable mesh.
 */
template<vcl::MeshConcept MeshType>
std::shared_ptr<vcl::DrawableObject> sharedDrawableMesh(
    const std::string& filename)
{
    // the drawable keeps GPU resources, which need the shared application
    testApplication();

    const std::string key = std::string(typeid(MeshType).name()) + filename;

    auto& drawables = detail::sSharedDrawableObjects;
    auto  it        = drawables.find(key);
    if (it == drawables.end()) {
        auto drawable = std::make_shared<vcl::DrawableMesh<MeshType>>(
            getDrawableMesh<MeshType>(filename));
        it = drawables.emplace(key, std::move(drawable)).first;
    }
    return it->second;
}

#endif // VCLIB_RENDER_TESTS_COMMON_SHARED_DRAWABLE_MESH_H
