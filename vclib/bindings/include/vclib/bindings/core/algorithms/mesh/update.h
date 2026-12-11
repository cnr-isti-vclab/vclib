// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BINDINGS_CORE_ALGORITHMS_MESH_UPDATE_H
#define VCL_BINDINGS_CORE_ALGORITHMS_MESH_UPDATE_H

#include <pybind11/pybind11.h>

namespace vcl::bind {

namespace detail {

void initUpdateColorAlgorithms(pybind11::module& m);
void initUpdateCurvatureQualityAlgorithms(pybind11::module& m);
void initUpdateNormalAlgorithms(pybind11::module& m);
void initUpdateSelectionTopologyBorderAlgorithms(pybind11::module& m);
void initUpdateTangentAlgorithms(pybind11::module& m);
void initUpdateTransformBoundingBoxAlgorithms(pybind11::module& m);

} // namespace detail

void initUpdateAlgorithms(pybind11::module& m);

} // namespace vcl::bind

#endif // VCL_BINDINGS_CORE_ALGORITHMS_MESH_UPDATE_H
