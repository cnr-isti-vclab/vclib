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

namespace vcl::bind {

struct ApplicationState;

/**
 * @brief Returns the current ApplicationState if an Application instance is
 * active, or nullptr otherwise.
 */
std::shared_ptr<ApplicationState> currentApplicationState();

/**
 * @brief Initializes the Application and HeadlessApplication Python bindings.
 * @param[in,out] m: The pybind11 module where the bindings will be registered.
 */
void initApplication(pybind11::module& m);

} // namespace vcl::bind

#endif // VCL_BINDINGS_RENDER_APPLICATION_H
