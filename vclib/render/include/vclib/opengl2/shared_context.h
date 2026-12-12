// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_OPENGL2_SHARED_CONTEXT_H
#define VCL_OPENGL2_SHARED_CONTEXT_H

#include <functional>

namespace vcl {

/**
 * @brief Calls the given function with an OpenGL context of the application
 * current, then makes the previously current context (if any) current again.
 *
 * All the OpenGL contexts of the windows of an application share their
 * objects (textures, buffers...): vcl::glfw::Application shares the context of
 * a hidden window with every GLFW window, and vcl::qt::Application sets
 * Qt::AA_ShareOpenGLContexts. The objects that own OpenGL resources use this
 * function to release them, whatever context is current when they are
 * destroyed (the context of another window, or none).
 *
 * The context is the one of vcl::glfw::Application, if there is one, otherwise
 * a context sharing with the global share context of Qt.
 *
 * @param[in] fn: the function to call.
 * @return false, without calling the function, if there is no such context:
 * no application, or a QApplication created without
 * Qt::AA_ShareOpenGLContexts. The resources are then released with the
 * contexts that own them.
 */
bool callWithSharedOpenGLContext(const std::function<void()>& fn);

} // namespace vcl

#endif // VCL_OPENGL2_SHARED_CONTEXT_H
