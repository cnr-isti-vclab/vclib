// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_CONCEPTS_DRAWABLE_OBJECT_H
#define VCL_RENDER_CONCEPTS_DRAWABLE_OBJECT_H

#include <vclib/render/settings/draw_object_settings.h>
#include <vclib/space/core.h>

namespace vcl {

/**
 * @brief The DrawableObjectConcept is satisfied by the objects that the viewers
 * can draw (e.g. vcl::DrawableMesh).
 *
 * A drawable object owns its GPU resources, independently of the viewers: it
 * can be drawn by several viewers, and destroyed before or after them.
 *
 * Its lifetime with respect to the application (e.g. vcl::glfw::Application):
 * - With bgfx, it can be destroyed after the application, but not after
 *   another application has been created: bgfx reuses handle values, so it
 *   would release resources of the new application (see
 *   vcl::Context::shutdown()). It cannot be drawn by the viewers of another
 *   application.
 * - With OpenGL 2, it can be destroyed at any time, and drawn by the viewers of
 *   another application: it deletes its resources only while the share group
 *   that created them exists, and creates them again in a new one (see
 *   vcl::sharedOpenGLContextGeneration()).
 *
 * The same holds for the viewers, that own GPU resources as well.
 */
template<typename T>
concept DrawableObjectConcept =
    requires (T&& obj, uint u, DrawObjectSettings s) {
        { obj.boundingBox() } -> Box3Concept;
        { obj.isVisible() } -> std::same_as<bool>;
        { obj.name() } -> std::convertible_to<std::string>;
        { obj.info() } -> std::convertible_to<std::string>;

        // non const requirements
        requires IsConst<T> || requires {
            { obj.setVisibility(bool()) } -> std::same_as<void>;
            { obj.draw(s) } -> std::same_as<void>;
            { obj.name() } -> std::same_as<std::string&>;
            { obj.info() } -> std::same_as<std::string&>;
        };
    };

} // namespace vcl

#endif // VCL_RENDER_CONCEPTS_DRAWABLE_OBJECT_H
