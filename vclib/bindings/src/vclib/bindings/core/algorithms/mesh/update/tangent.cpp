// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/algorithms/mesh/update.h>
#include <vclib/bindings/utils.h>

#include <vclib/algorithms/mesh/update/tangent.h>

namespace vcl::bind::detail {

void initUpdateTangentAlgorithms(pybind11::module& m)
{
    namespace py = pybind11;
    using namespace py::literals;

    auto fTangentMeshes = []<MeshConcept MeshType>(
                              pybind11::module& m, MeshType = MeshType())
        requires HasVertexTangent<MeshType>
    {
        m.def(
            "clear_vertex_tangents",
            [](MeshType& m, AbstractLogger& log) {
                return vcl::clearVertexTangents(m, log);
            },
            "mesh"_a,
            "log"_a = py::cast(&vcl::nullLogger));
    };

    defForAllMeshTypes(m, fTangentMeshes);

    auto fFaceTangentMeshes = []<FaceMeshConcept MeshType>(
                                  pybind11::module& m, MeshType = MeshType())
        requires HasVertexTangent<MeshType>
    {
        m.def(
            "update_vertex_tangents_mikktspace",
            [](MeshType&       m,
               bool            splitVertices = true,
               AbstractLogger& log           = vcl::nullLogger) {
                return vcl::updateVertexTangentsMikkTSpace(
                    m, splitVertices, log);
            },
            "mesh"_a,
            "split_vertices"_a = true,
            "log"_a            = py::cast(&vcl::nullLogger));

        m.def(
            "update_vertex_tangents",
            [](MeshType&       m,
               bool            splitVertices = true,
               AbstractLogger& log           = vcl::nullLogger) {
                return vcl::updateVertexTangents(m, splitVertices, log);
            },
            "mesh"_a,
            "split_vertices"_a = true,
            "log"_a            = py::cast(&vcl::nullLogger));
    };

    defForAllMeshTypes(m, fFaceTangentMeshes);
}

} // namespace vcl::bind::detail
