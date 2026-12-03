// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BINDINGS_RENDER_APPLICATION_H
#define VCL_BINDINGS_RENDER_APPLICATION_H

#include <pybind11/pybind11.h>

#include <memory>
#include <utility>

namespace vcl::bind {

struct RenderContextState;

/**
 * @brief Acquires a shared lifetime token for the render context (and active
 * Application, if any).
 *
 * Python-bound objects owning GPU/bgfx resources should capture this token in
 * their deleter (e.g. via @ref makeContextBoundShared) so that the rendering
 * context and Application always outlive every GPU resource regardless of
 * Python's garbage-collection or module teardown order.
 */
std::shared_ptr<RenderContextState> acquireRenderContextState();

/**
 * @brief Returns the current RenderContextState if an Application instance is
 * active, or nullptr otherwise.
 */
std::shared_ptr<RenderContextState> currentApplicationContextState();

/**
 * @brief Releases the module-level headless context lease (called on Python
 * interpreter shutdown).
 *
 * Does not shut down the context directly if Python objects still hold a
 * reference to the RenderContextState; shutdown occurs automatically when the
 * last such object is destroyed.
 */
void releaseModuleContextLease();

/**
 * @brief Constructs a shared_ptr<T> whose deleter keeps the RenderContextState
 * alive until T has been destroyed.
 */
template<typename T, typename... Args>
std::shared_ptr<T> makeContextBoundShared(Args&&... args)
{
    auto state = acquireRenderContextState();
    return std::shared_ptr<T>(
        new T(std::forward<Args>(args)...),
        [state = std::move(state)](T* ptr) { delete ptr; });
}

/**
 * @brief Initializes the Application Python bindings.
 * @param[in,out] m: The pybind11 module where the bindings will be registered.
 */
void initApplication(pybind11::module& m);

} // namespace vcl::bind

#endif // VCL_BINDINGS_RENDER_APPLICATION_H
