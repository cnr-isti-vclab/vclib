// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/algorithms/mesh/import_export.h>
#include <vclib/bindings/utils.h>

#include <vclib/algorithms/mesh.h>

#include <pybind11/eigen.h>
#include <pybind11/stl.h>

namespace vcl::bind {

namespace {

using RowMatrixX3d = Eigen::Matrix<double, Eigen::Dynamic, 3, Eigen::RowMajor>;
using RowMatrixX2d = Eigen::Matrix<double, Eigen::Dynamic, 2, Eigen::RowMajor>;
using RowMatrixX2i = Eigen::Matrix<int, Eigen::Dynamic, 2, Eigen::RowMajor>;
using RowMatrixX4ui8 =
    Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 4, Eigen::RowMajor>;
using RowMatrixX4i = Eigen::Matrix<int, Eigen::Dynamic, 4, Eigen::RowMajor>;
using RowMatrixX4d = Eigen::Matrix<double, Eigen::Dynamic, 4, Eigen::RowMajor>;
using RowMatrixXi =
    Eigen::Matrix<int, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
using RowMatrixXd =
    Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;

template<typename RowMajorMat, typename Fn>
void withContiguousMatrix(
    const pybind11::EigenDRef<const RowMajorMat>& mat,
    Fn&&                                          fn)
{
    if (mat.rows() == 0 ||
        (mat.innerStride() == 1 &&
         (mat.rows() == 1 || mat.outerStride() == mat.cols()))) {
        fn(mat.data(),
           static_cast<std::size_t>(mat.rows()),
           static_cast<std::size_t>(mat.cols()),
           MatrixStorageType::ROW_MAJOR);
    }
    else if (
        mat.outerStride() == 1 &&
        (mat.cols() == 1 || mat.innerStride() == mat.rows())) {
        fn(mat.data(),
           static_cast<std::size_t>(mat.rows()),
           static_cast<std::size_t>(mat.cols()),
           MatrixStorageType::COLUMN_MAJOR);
    }
    else {
        RowMajorMat tmp = mat;
        fn(tmp.data(),
           static_cast<std::size_t>(tmp.rows()),
           static_cast<std::size_t>(tmp.cols()),
           MatrixStorageType::ROW_MAJOR);
    }
}

template<MeshConcept MeshType>
void importVertexPositions(
    MeshType&                                      mesh,
    const pybind11::EigenDRef<const RowMatrixX3d>& vertices,
    bool                                           clearBeforeSet)
{
    if (vertices.cols() != 3) {
        throw WrongSizeException("The input vertex matrix must have 3 columns");
    }

    withContiguousMatrix(
        vertices,
        [&](const auto*       data,
            std::size_t       rows,
            std::size_t,
            MatrixStorageType stg) {
            vcl::vertexPositionsFromBuffer(
                mesh,
                data,
                static_cast<IndexType<MeshType>>(rows),
                clearBeforeSet,
                stg);
        });
}

template<FaceMeshConcept MeshType>
void importFaceIndices(
    MeshType&                                     mesh,
    const pybind11::EigenDRef<const RowMatrixXi>& faces,
    bool                                          clearBeforeSet)
{
    withContiguousMatrix(
        faces,
        [&](const auto*       data,
            std::size_t       rows,
            std::size_t       cols,
            MatrixStorageType stg) {
            vcl::faceIndicesFromBuffer(
                mesh,
                data,
                static_cast<IndexType<MeshType>>(rows),
                static_cast<uint>(cols),
                clearBeforeSet,
                stg);
        });
}

template<EdgeMeshConcept MeshType>
void importEdgeIndices(
    MeshType&                                      mesh,
    const pybind11::EigenDRef<const RowMatrixX2i>& edges,
    bool                                           clearBeforeSet)
{
    if (edges.cols() != 2) {
        throw WrongSizeException("The input edge matrix must have 2 columns");
    }

    withContiguousMatrix(
        edges,
        [&](const auto*       data,
            std::size_t       rows,
            std::size_t,
            MatrixStorageType stg) {
            vcl::edgeIndicesFromBuffer(
                mesh,
                data,
                static_cast<IndexType<MeshType>>(rows),
                clearBeforeSet,
                stg);
        });
}

template<ElemId ELEM_ID, MeshConcept MeshType>
void importElementNormals(
    MeshType&                                      mesh,
    const pybind11::EigenDRef<const RowMatrixX3d>& normals)
{
    if (normals.cols() != 3) {
        throw WrongSizeException(
            "The input " + elementEnumString<ELEM_ID>() +
            " normal matrix must have 3 columns");
    }

    if (static_cast<std::size_t>(normals.rows()) !=
        mesh.template count<ELEM_ID>()) {
        throw WrongSizeException(
            "The input normal matrix must have the same number of rows as the "
            "number of " +
            elementEnumString<ELEM_ID>() + " elements in the mesh");
    }

    withContiguousMatrix(
        normals,
        [&](const auto* data, std::size_t, std::size_t, MatrixStorageType stg) {
            vcl::elementNormalsFromBuffer<ELEM_ID>(mesh, data, stg);
        });
}

template<ElemId ELEM_ID, MeshConcept MeshType, typename RowMajorColorMat>
void importElementColors(
    MeshType&                                          mesh,
    const pybind11::EigenDRef<const RowMajorColorMat>& colors)
{
    using MatrixScalar = typename RowMajorColorMat::Scalar;

    Color::Representation repr = std::integral<MatrixScalar> ?
                                     Color::Representation::INT_0_255 :
                                     Color::Representation::FLOAT_0_1;

    if (static_cast<std::size_t>(colors.rows()) !=
        mesh.template count<ELEM_ID>()) {
        throw WrongSizeException(
            "The input colors matrix must have the same number of rows as the "
            "number of " +
            elementEnumString<ELEM_ID>() + " elements in the mesh");
    }

    withContiguousMatrix(
        colors,
        [&](const auto*       data,
            std::size_t,
            std::size_t       cols,
            MatrixStorageType stg) {
            vcl::elementColorsFromBuffer<ELEM_ID>(
                mesh, data, static_cast<uint>(cols), stg, repr);
        });
}

template<MeshConcept MeshType>
void importVertexTexCoords(
    MeshType&                                      mesh,
    const pybind11::EigenDRef<const RowMatrixX2d>& vertexTexCoords)
{
    if (vertexTexCoords.cols() != 2) {
        throw WrongSizeException(
            "The input vertex texcoords matrix must have 2 columns");
    }

    if (static_cast<std::size_t>(vertexTexCoords.rows()) !=
        mesh.vertexCount()) {
        throw WrongSizeException(
            "The input vertex texcoords must have the same number of rows as "
            "the number of vertices in the mesh");
    }

    withContiguousMatrix(
        vertexTexCoords,
        [&](const auto* data, std::size_t, std::size_t, MatrixStorageType stg) {
            vcl::vertexTexCoordsFromBuffer(mesh, data, stg);
        });
}

template<FaceMeshConcept MeshType>
void importFaceWedgeTexCoords(
    MeshType&                                     mesh,
    const pybind11::EigenDRef<const RowMatrixXd>& faceWedgeTexCoords)
{
    if (static_cast<std::size_t>(faceWedgeTexCoords.rows()) !=
        mesh.faceCount()) {
        throw WrongSizeException(
            "The input face wedge texcoords must have the same number of rows "
            "as the number of faces in the mesh");
    }

    withContiguousMatrix(
        faceWedgeTexCoords,
        [&](const auto*       data,
            std::size_t,
            std::size_t       cols,
            MatrixStorageType stg) {
            vcl::faceWedgeTexCoordsFromBuffer(
                mesh,
                data,
                static_cast<IndexType<MeshType>>(cols / 2),
                stg);
        });
}

template<MeshConcept MeshType>
void importMeshFromMatrices(
    MeshType&                                      mesh,
    const pybind11::EigenDRef<const RowMatrixX3d>& vertices,
    const pybind11::EigenDRef<const RowMatrixXi>&  faces,
    const pybind11::EigenDRef<const RowMatrixX2i>& edges)
{
    mesh.clear();
    mesh.disableAllOptionalComponents();

    importVertexPositions(mesh, vertices, true);

    if constexpr (HasFaces<MeshType>) {
        if (faces.rows() > 0) {
            importFaceIndices(mesh, faces, true);
        }
    }

    if constexpr (HasEdges<MeshType>) {
        if (edges.rows() > 0) {
            importEdgeIndices(mesh, edges, true);
        }
    }
}

} // namespace

template<typename T>
concept FaceEdgeMeshConcept = FaceMeshConcept<T> && EdgeMeshConcept<T>;

void initImportExportAlgorithms(pybind11::module& m)
{
    namespace py = pybind11;
    using namespace py::literals;

    auto fAllMeshes = []<MeshConcept MeshType>(
                          pybind11::module& m, MeshType = MeshType()) {
        // export_matrix.h

        m.def(
            "vertex_positions_matrix",
            [](const MeshType& m) {
                return vcl::vertexPositionsMatrix<RowMatrixX3d>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_selection_array",
            [](const MeshType& m) {
                return vcl::vertexSelectionVector<Eigen::VectorXi>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_selection_list",
            [](const MeshType& m) {
                return vcl::vertexSelectionVector<std::vector<int>>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_normals_matrix",
            [](const MeshType& m) {
                return vcl::vertexNormalsMatrix<RowMatrixX3d>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_colors_matrix",
            [](const MeshType& m) {
                return vcl::vertexColorsMatrix<RowMatrixX4ui8>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_colors_array",
            [](const MeshType& m, Color::Format colorFormat) {
                return vcl::vertexColorsVector<Eigen::VectorXi>(m, colorFormat);
            },
            "mesh"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "vertex_colors_list",
            [](const MeshType& m, Color::Format colorFormat) {
                return vcl::vertexColorsVector<std::vector<uint>>(
                    m, colorFormat);
            },
            "mesh"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "vertex_quality_array",
            [](const MeshType& m) {
                return vcl::vertexQualityVector<Eigen::VectorXd>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_quality_list",
            [](const MeshType& m) {
                return vcl::vertexQualityVector<std::vector<double>>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_tex_coords_matrix",
            [](const MeshType& m) {
                return vcl::vertexTexCoordsMatrix<RowMatrixX2d>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_material_indices_array",
            [](const MeshType& m) {
                return vcl::vertexMaterialIndicesVector<Eigen::VectorXi>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_material_indices_list",
            [](const MeshType& m) {
                return vcl::vertexMaterialIndicesVector<std::vector<uint>>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_adjacent_vertices_matrix",
            [](const MeshType& m) {
                return vcl::vertexAdjacentVerticesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        // import_matrix.h

        m.def(
            camelCaseToSnakeCase(meshTypeName<MeshType>() + "_from_matrices")
                .c_str(),
            [](const py::EigenDRef<const RowMatrixX3d>& V,
               const py::EigenDRef<const RowMatrixXi>&  F,
               const py::EigenDRef<const RowMatrixX2i>& E) {
                MeshType mesh;
                importMeshFromMatrices(mesh, V, F, E);
                return mesh;
            },
            "vertices"_a,
            "faces"_a = RowMatrixXi(),
            "edges"_a = RowMatrixX2i());

        m.def(
            "mesh_from_matrices",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX3d>& V,
               const py::EigenDRef<const RowMatrixXi>&  F,
               const py::EigenDRef<const RowMatrixX2i>& E) {
                importMeshFromMatrices(mesh, V, F, E);
            },
            "mesh"_a,
            "vertices"_a,
            "faces"_a = RowMatrixXi(),
            "edges"_a = RowMatrixX2i());

        m.def(
            "vertex_positions_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX3d>& vertexPositions,
               bool                                     clearBeforeSet) {
                importVertexPositions(mesh, vertexPositions, clearBeforeSet);
            },
            "mesh"_a,
            "vertex_positions"_a,
            "clear_before_set"_a = true);

        m.def(
            "vertex_selection_from_array",
            [](MeshType&                                  mesh,
               const py::EigenDRef<const Eigen::VectorXi>& vertexSelection) {
                return vcl::vertexSelectionFromRange(mesh, vertexSelection);
            },
            "mesh"_a,
            "vertex_selection"_a);

        m.def(
            "vertex_selection_from_list",
            [](MeshType& mesh, const std::vector<int>& vertexSelection) {
                return vcl::vertexSelectionFromRange(mesh, vertexSelection);
            },
            "mesh"_a,
            "vertex_selection"_a);

        m.def(
            "vertex_normals_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX3d>& vertexNormals) {
                importElementNormals<ElemId::VERTEX>(mesh, vertexNormals);
            },
            "mesh"_a,
            "vertex_normals"_a);

        m.def(
            "vertex_colors_from_matrix",
            [](MeshType&                                  mesh,
               const py::EigenDRef<const RowMatrixX4ui8>& vertexColors) {
                importElementColors<ElemId::VERTEX>(mesh, vertexColors);
            },
            "mesh"_a,
            "vertex_colors"_a);

        m.def(
            "vertex_colors_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX4i>& vertexColors) {
                importElementColors<ElemId::VERTEX>(mesh, vertexColors);
            },
            "mesh"_a,
            "vertex_colors"_a);

        m.def(
            "vertex_colors_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX4d>& vertexColors) {
                importElementColors<ElemId::VERTEX>(mesh, vertexColors);
            },
            "mesh"_a,
            "vertex_colors"_a);

        m.def(
            "vertex_colors_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>& vertexColors,
               Color::Format                               colorFormat) {
                return vcl::vertexColorsFromRange(
                    mesh, vertexColors, colorFormat);
            },
            "mesh"_a,
            "vertex_colors"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "vertex_colors_from_list",
            [](MeshType&               mesh,
               const std::vector<int>& vertexColors,
               Color::Format           colorFormat) {
                return vcl::vertexColorsFromRange(
                    mesh, vertexColors, colorFormat);
            },
            "mesh"_a,
            "vertex_colors"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "vertex_quality_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXd>& vertexQuality) {
                return vcl::vertexQualityFromRange(mesh, vertexQuality);
            },
            "mesh"_a,
            "vertex_quality"_a);

        m.def(
            "vertex_quality_from_list",
            [](MeshType& mesh, const std::vector<double>& vertexQuality) {
                return vcl::vertexQualityFromRange(mesh, vertexQuality);
            },
            "mesh"_a,
            "vertex_quality"_a);

        m.def(
            "vertex_tex_coords_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX2d>& vertexTexCoords) {
                importVertexTexCoords(mesh, vertexTexCoords);
            },
            "mesh"_a,
            "vertex_tex_coords"_a);

        m.def(
            "vertex_material_indices_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>&
                   vertexMaterialIndices) {
                return vcl::vertexMaterialIndicesFromRange(
                    mesh, vertexMaterialIndices);
            },
            "mesh"_a,
            "vertex_material_indices"_a);

        m.def(
            "vertex_material_indices_from_list",
            [](MeshType& mesh, const std::vector<int>& vertexMaterialIndices) {
                return vcl::vertexMaterialIndicesFromRange(
                    mesh, vertexMaterialIndices);
            },
            "mesh"_a,
            "vertex_material_indices"_a);
    };

    defForAllMeshTypes(m, fAllMeshes);

    auto fFaceMeshes = []<FaceMeshConcept MeshType>(
                           pybind11::module& m, MeshType = MeshType()) {
        // export_matrix.h

        m.def(
            "face_sizes_array",
            [](const MeshType& m) {
                return vcl::faceSizesVector<Eigen::VectorXi>(m);
            },
            "mesh"_a);

        m.def(
            "face_sizes_list",
            [](const MeshType& m) {
                return vcl::faceSizesVector<std::vector<uint>>(m);
            },
            "mesh"_a);

        m.def(
            "face_vertex_indices_matrix",
            [](const MeshType& m) {
                return vcl::faceVertexIndicesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        m.def(
            "triangulated_face_vertex_indices_matrix",
            [](const MeshType& m) {
                return vcl::triangulatedFaceVertexIndicesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        m.def(
            "triangulated_face_vertex_indices_matrix_with_index_map",
            [](const MeshType& m) {
                return vcl::triangulatedFaceVertexIndicesMatrixWithIndexMap<
                    RowMatrixXi>(m);
            },
            "mesh"_a);

        m.def(
            "face_selection_array",
            [](const MeshType& m) {
                return vcl::faceSelectionVector<Eigen::VectorXi>(m);
            },
            "mesh"_a);

        m.def(
            "face_selection_list",
            [](const MeshType& m) {
                return vcl::faceSelectionVector<std::vector<int>>(m);
            },
            "mesh"_a);

        m.def(
            "face_normals_matrix",
            [](const MeshType& m) {
                return vcl::faceNormalsMatrix<RowMatrixX3d>(m);
            },
            "mesh"_a);

        m.def(
            "face_colors_matrix",
            [](const MeshType& m) {
                return vcl::faceColorsMatrix<RowMatrixX4ui8>(m);
            },
            "mesh"_a);

        m.def(
            "face_colors_array",
            [](const MeshType& m, Color::Format colorFormat) {
                return vcl::faceColorsVector<Eigen::VectorXi>(m, colorFormat);
            },
            "mesh"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "face_colors_list",
            [](const MeshType& m, Color::Format colorFormat) {
                return vcl::faceColorsVector<std::vector<uint>>(m, colorFormat);
            },
            "mesh"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "face_quality_array",
            [](const MeshType& m) {
                return vcl::faceQualityVector<Eigen::VectorXd>(m);
            },
            "mesh"_a);

        m.def(
            "face_quality_list",
            [](const MeshType& m) {
                return vcl::faceQualityVector<std::vector<double>>(m);
            },
            "mesh"_a);

        m.def(
            "face_wedge_tex_coords_matrix",
            [](const MeshType& m) {
                return vcl::faceWedgeTexCoordsMatrix<RowMatrixXd>(m);
            },
            "mesh"_a);

        m.def(
            "face_material_indices_array",
            [](const MeshType& m) {
                return vcl::faceMaterialIndicesVector<Eigen::VectorXi>(m);
            },
            "mesh"_a);

        m.def(
            "face_material_indices_list",
            [](const MeshType& m) {
                return vcl::faceMaterialIndicesVector<std::vector<uint>>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_adjacent_faces_matrix",
            [](const MeshType& m) {
                return vcl::vertexAdjacentFacesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        m.def(
            "face_adjacent_faces_matrix",
            [](const MeshType& m) {
                return vcl::faceAdjacentFacesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        // import_matrix.h

        m.def(
            "face_indices_from_matrix",
            [](MeshType&                               mesh,
               const py::EigenDRef<const RowMatrixXi>& faces,
               bool                                    clearBeforeSet) {
                importFaceIndices(mesh, faces, clearBeforeSet);
            },
            "mesh"_a,
            "faces"_a,
            "clear_before_set"_a = true);

        m.def(
            "face_selection_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>& faceSelection) {
                return vcl::faceSelectionFromRange(mesh, faceSelection);
            },
            "mesh"_a,
            "face_selection"_a);

        m.def(
            "face_selection_from_list",
            [](MeshType& mesh, const std::vector<int>& faceSelection) {
                return vcl::faceSelectionFromRange(mesh, faceSelection);
            },
            "mesh"_a,
            "face_selection"_a);

        m.def(
            "face_normals_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX3d>& faceNormals) {
                importElementNormals<ElemId::FACE>(mesh, faceNormals);
            },
            "mesh"_a,
            "face_normals"_a);

        m.def(
            "face_colors_from_matrix",
            [](MeshType&                                  mesh,
               const py::EigenDRef<const RowMatrixX4ui8>& faceColors) {
                importElementColors<ElemId::FACE>(mesh, faceColors);
            },
            "mesh"_a,
            "face_colors"_a);

        m.def(
            "face_colors_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX4i>& faceColors) {
                importElementColors<ElemId::FACE>(mesh, faceColors);
            },
            "mesh"_a,
            "face_colors"_a);

        m.def(
            "face_colors_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX4d>& faceColors) {
                importElementColors<ElemId::FACE>(mesh, faceColors);
            },
            "mesh"_a,
            "face_colors"_a);

        m.def(
            "face_colors_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>& faceColors,
               Color::Format                               colorFormat) {
                return vcl::faceColorsFromRange(mesh, faceColors, colorFormat);
            },
            "mesh"_a,
            "face_colors"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "face_colors_from_list",
            [](MeshType&               mesh,
               const std::vector<int>& faceColors,
               Color::Format           colorFormat) {
                return vcl::faceColorsFromRange(mesh, faceColors, colorFormat);
            },
            "mesh"_a,
            "face_colors"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "face_quality_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXd>& faceQuality) {
                return vcl::faceQualityFromRange(mesh, faceQuality);
            },
            "mesh"_a,
            "face_quality"_a);

        m.def(
            "face_quality_from_list",
            [](MeshType& mesh, const std::vector<double>& faceQuality) {
                return vcl::faceQualityFromRange(mesh, faceQuality);
            },
            "mesh"_a,
            "face_quality"_a);

        m.def(
            "face_wedge_tex_coords_from_matrix",
            [](MeshType&                               mesh,
               const py::EigenDRef<const RowMatrixXd>& faceWedgeTexCoords) {
                importFaceWedgeTexCoords(mesh, faceWedgeTexCoords);
            },
            "mesh"_a,
            "face_wedge_tex_coords"_a);

        m.def(
            "face_material_indices_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>&
                   faceMaterialIndices) {
                return vcl::faceMaterialIndicesFromRange(
                    mesh, faceMaterialIndices);
            },
            "mesh"_a,
            "face_material_indices"_a);

        m.def(
            "face_material_indices_from_list",
            [](MeshType& mesh, const std::vector<int>& faceMaterialIndices) {
                return vcl::faceMaterialIndicesFromRange(
                    mesh, faceMaterialIndices);
            },
            "mesh"_a,
            "face_material_indices"_a);
    };

    defForAllMeshTypes(m, fFaceMeshes);

    auto fEdgeMeshes = []<EdgeMeshConcept MeshType>(
                           pybind11::module& m, MeshType = MeshType()) {
        // export_matrix.h

        m.def(
            "edge_vertex_indices_matrix",
            [](const MeshType& m) {
                return vcl::edgeVertexIndicesMatrix<RowMatrixX2i>(m);
            },
            "mesh"_a);

        m.def(
            "edge_selection_array",
            [](const MeshType& m) {
                return vcl::edgeSelectionVector<Eigen::VectorXi>(m);
            },
            "mesh"_a);

        m.def(
            "edge_selection_list",
            [](const MeshType& m) {
                return vcl::edgeSelectionVector<std::vector<int>>(m);
            },
            "mesh"_a);

        m.def(
            "edge_colors_matrix",
            [](const MeshType& m) {
                return vcl::edgeColorsMatrix<RowMatrixX4ui8>(m);
            },
            "mesh"_a);

        m.def(
            "edge_colors_array",
            [](const MeshType& m, Color::Format colorFormat) {
                return vcl::edgeColorsVector<Eigen::VectorXi>(m, colorFormat);
            },
            "mesh"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "edge_colors_list",
            [](const MeshType& m, Color::Format colorFormat) {
                return vcl::edgeColorsVector<std::vector<uint>>(m, colorFormat);
            },
            "mesh"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "edge_quality_array",
            [](const MeshType& m) {
                return vcl::edgeQualityVector<Eigen::VectorXd>(m);
            },
            "mesh"_a);

        m.def(
            "edge_quality_list",
            [](const MeshType& m) {
                return vcl::edgeQualityVector<std::vector<double>>(m);
            },
            "mesh"_a);

        m.def(
            "vertex_adjacent_edges_matrix",
            [](const MeshType& m) {
                return vcl::vertexAdjacentEdgesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        m.def(
            "edge_adjacent_edges_matrix",
            [](const MeshType& m) {
                return vcl::edgeAdjacentEdgesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        // import_matrix.h

        m.def(
            "edge_indices_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX2i>& edges,
               bool                                     clearBeforeSet) {
                importEdgeIndices(mesh, edges, clearBeforeSet);
            },
            "mesh"_a,
            "edges"_a,
            "clear_before_set"_a = true);

        m.def(
            "edge_selection_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>& edgeSelection) {
                return vcl::edgeSelectionFromRange(mesh, edgeSelection);
            },
            "mesh"_a,
            "edge_selection"_a);

        m.def(
            "edge_selection_from_list",
            [](MeshType& mesh, const std::vector<int>& edgeSelection) {
                return vcl::edgeSelectionFromRange(mesh, edgeSelection);
            },
            "mesh"_a,
            "edge_selection"_a);

        m.def(
            "edge_normals_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX3d>& edgeNormals) {
                importElementNormals<ElemId::EDGE>(mesh, edgeNormals);
            },
            "mesh"_a,
            "edge_normals"_a);

        m.def(
            "edge_colors_from_matrix",
            [](MeshType&                                  mesh,
               const py::EigenDRef<const RowMatrixX4ui8>& edgeColors) {
                importElementColors<ElemId::EDGE>(mesh, edgeColors);
            },
            "mesh"_a,
            "edge_colors"_a);

        m.def(
            "edge_colors_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX4i>& edgeColors) {
                importElementColors<ElemId::EDGE>(mesh, edgeColors);
            },
            "mesh"_a,
            "edge_colors"_a);

        m.def(
            "edge_colors_from_matrix",
            [](MeshType&                                mesh,
               const py::EigenDRef<const RowMatrixX4d>& edgeColors) {
                importElementColors<ElemId::EDGE>(mesh, edgeColors);
            },
            "mesh"_a,
            "edge_colors"_a);

        m.def(
            "edge_colors_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXi>& edgeColors,
               Color::Format                               colorFormat) {
                return vcl::edgeColorsFromRange(mesh, edgeColors, colorFormat);
            },
            "mesh"_a,
            "edge_colors"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "edge_colors_from_list",
            [](MeshType&               mesh,
               const std::vector<int>& edgeColors,
               Color::Format           colorFormat) {
                return vcl::edgeColorsFromRange(mesh, edgeColors, colorFormat);
            },
            "mesh"_a,
            "edge_colors"_a,
            "color_format"_a = Color::Format::RGBA);

        m.def(
            "edge_quality_from_array",
            [](MeshType&                                   mesh,
               const py::EigenDRef<const Eigen::VectorXd>& edgeQuality) {
                return vcl::edgeQualityFromRange(mesh, edgeQuality);
            },
            "mesh"_a,
            "edge_quality"_a);

        m.def(
            "edge_quality_from_list",
            [](MeshType& mesh, const std::vector<double>& edgeQuality) {
                return vcl::edgeQualityFromRange(mesh, edgeQuality);
            },
            "mesh"_a,
            "edge_quality"_a);
    };

    defForAllMeshTypes(m, fEdgeMeshes);

    auto fFaceEdgeMeshes = []<FaceEdgeMeshConcept MeshType>(
                               pybind11::module& m, MeshType = MeshType()) {
        m.def(
            "face_adjacent_edges_matrix",
            [](const MeshType& m) {
                return vcl::faceAdjacentEdgesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);

        m.def(
            "edge_adjacent_faces_matrix",
            [](const MeshType& m) {
                return vcl::edgeAdjacentFacesMatrix<RowMatrixXi>(m);
            },
            "mesh"_a);
    };

    defForAllMeshTypes(m, fFaceEdgeMeshes);
}

} // namespace vcl::bind
