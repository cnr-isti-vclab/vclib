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
 * current, then makes the previously current context (if any) current again,
 * also when the function throws. A previous context destroyed in the meantime
 * is not made current again, nor, with GLFW, the context of a window not
 * created by VCLib: the calling thread is then left without a current context.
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
 *
 * @note The resources created with another application, destroyed since, must
 * not be released here: the share group of the current application may have
 * given their names to its own resources. See sharedOpenGLContextGeneration().
 */
bool callWithSharedOpenGLContext(const std::function<void()>& fn);

/**
 * @brief Returns the generation of the share group of the OpenGL contexts of
 * the application. It changes each time an application (vcl::glfw::Application
 * or a QGuiApplication) is destroyed, together with its share group and the
 * resources in it.
 *
 * The objects that own OpenGL resources store it when they create them. If it
 * has changed, the resources are gone: their names may belong to resources of
 * the current application, so the objects must neither use nor delete them,
 * and create them again if needed.
 *
 * It must be called from the thread of the application.
 */
unsigned int sharedOpenGLContextGeneration();

namespace detail {

// Called when the share group of the application is destroyed: by
// vcl::glfw::Application, and when the watched QGuiApplication is destroyed.
void sharedOpenGLContextDestroyed();

} // namespace detail

} // namespace vcl

#endif // VCL_OPENGL2_SHARED_CONTEXT_H
