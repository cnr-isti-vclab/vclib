// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCLIB_RENDER_TESTS_COMMON_SHARED_OBJECTS_H
#define VCLIB_RENDER_TESTS_COMMON_SHARED_OBJECTS_H

#include "get_drawable_mesh.h"
#include "test_application.h"

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/drawable/drawable_environment.h>
#endif

#include <optional>
#include <string>

// Render objects shared by all the tests of an executable (see sharedObject()):
// they are built at the first request only. They are shared, so they must not
// be modified: tests that change them must build their own.

/**
 * @brief Returns the shared drawable mesh of the given file: the file is
 * loaded, and the drawable built with its GPU buffers and textures, at the
 * first call only.
 *
 * If a surface option is given (e.g. a surface color mode), it is set in the
 * render settings of the drawable: drawables of the same file with different
 * surface options are different shared objects.
 *
 * Push it into the viewer as it is. Tests that change the drawable must use
 * getDrawableMesh().
 *
 * @param[in] filename: The mesh file, relative to the example meshes path.
 * @param[in] surface: The surface option to set, if any.
 * @return The shared drawable mesh.
 */
template<vcl::MeshConcept MeshType>
std::shared_ptr<vcl::DrawableObject> sharedDrawableMesh(
    const std::string&                          filename,
    std::optional<vcl::MeshRenderInfo::Surface> surface = std::nullopt)
{
    std::string key = filename;
    if (surface)
        key += ":surface" + std::to_string(vcl::toUnderlying(*surface));

    return sharedObject<vcl::DrawableMesh<MeshType>>(key, [&] {
        auto mesh = std::make_shared<vcl::DrawableMesh<MeshType>>(
            getDrawableMesh<MeshType>(filename));
        if (surface) {
            auto settings = mesh->renderSettings();
            settings.setSurface(*surface);
            mesh->setRenderSettings(settings);
        }
        return mesh;
    });
}

#ifdef VCLIB_RENDER_BACKEND_BGFX
/**
 * @brief Returns the shared environment built from the panorama at the given
 * path: the panorama is loaded, and the environment generated on the GPU, at
 * the first call only.
 *
 * Set it in the viewer with setEnvironment().
 *
 * @param[in] panoramaPath: The path of the panorama.
 * @return The shared environment.
 */
inline std::shared_ptr<const vcl::DrawableEnvironment> sharedEnvironment(
    const std::string& panoramaPath)
{
    return sharedObject<vcl::DrawableEnvironment>(panoramaPath, [&] {
        return std::make_shared<vcl::DrawableEnvironment>(
            vcl::Panorama(panoramaPath));
    });
}
#endif // VCLIB_RENDER_BACKEND_BGFX

#endif // VCLIB_RENDER_TESTS_COMMON_SHARED_OBJECTS_H
