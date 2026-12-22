// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_DRAWABLE_MESH_MESH_RENDER_DATA_H
#define VCL_RENDER_DRAWABLE_MESH_MESH_RENDER_DATA_H

#include "mesh_render_info.h"
#include "mesh_render_settings.h"

#include <vclib/algorithms/mesh.h>
#include <vclib/mesh.h>
#include <vclib/space/complex.h>

namespace vcl {

/**
 * @brief The MeshRenderData class provides a common interface to automatically
 * update the buffers used to render a mesh, with the possibility to update only
 * a subset of the buffers, taking into account different scenarios (e.g.,
 * vertex duplication, polygonal faces triangulation) consistently.
 *
 * The class uses C++23 explicit object parameters ("deducing this") to allow
 * this class to call functions to set the buffers (that are managed by the
 * derived class, since they depend on the rendering backend used) when the
 * user requires to update the mesh data (that may be all the data, or a
 * subset).
 *
 * It also provides a set of protected functions that may be used by the derived
 * class to fill the buffers in a consistent way, managing automatically all the
 * possible scenarios.
 *
 * The derived class should implement all the functions that set the buffers
 * (the `set*(const MeshType& mesh)` member functions listed in this class). If
 * the derived class does not implement one of these functions, the base class
 * will use the default implementation, that does nothing.
 *
 * An example of implementation in a derived class is the following (assuming
 * that `Base` is this class, and `MeshType` is the mesh type that will be used
 * to render the mesh). Here we first fill the vertex positions to a
 * std::vector:
 *
 * @code{.cpp}
 * void setVertexPositionsBuffer(const MeshType& mesh)
 * {
 *     // get the number of vertices (with eventual duplication)
 *     uint nv = Base::numVerts();
 *
 *     std::vector<float> vertexPositions(nv * 3);
 *     // fill the vertex positions
 *     Base::fillVertexPositions(mesh, vertexPositions.data());
 *
 *     // create the gpu vertex buffer using the desired rendering backend,
 *     // (be sure to first delete the previous buffer if it exists) and send
 *     // the data to the gpu
 * }
 * @endcode
 *
 * Refer to the documentation of the functions that set the buffers for more
 * details on how to fill the buffers.
 */
class MeshRenderData
{
public:
    struct TriangleMaterialChunk
    {
        uint   startIndex     = 0; // start index in the triangle index buffer
        uint   indexCount     = 0; // num indices in the triangle index buffer
        ushort vertMaterialId = USHORT_NULL; // material id associated to verts
        ushort faceMaterialId = USHORT_NULL; // material id associated to faces
    };

private:
    using MRI = MeshRenderInfo;

    // Auxiliary data that can be used by the derived class to properly allocate
    // and fill the buffers

    uint mNumVerts       = 0;
    uint mNumTris        = 0;
    uint mNumEdges       = 0;
    uint nWireframeLines = 0;

    // Vector that tells, for each non-duplicated vertex, which wedges it
    // belongs to. Each pair is the face index and the vertex index in the face.
    // It allows to access the wedge texcoords for each non-duplicated vertex
    std::vector<std::pair<uint, uint>> mVertWedgeMap;

    // The list of vertices that has been duplicated (each element of the list
    // is the index of the vertex to duplicate)
    std::list<uint> mVertsToDuplicate;

    // A list that tells, for each duplicated vertex, the list of faces that
    // must be reassigned to the corresponding duplicated vertex.
    // Each duplicated vertex has a list of pairs face/vertex index in the face,
    // that must be/have been reassigned to the duplicated vertex
    std::list<std::list<std::pair<uint, uint>>> mFacesToReassign;

    // data used to manage the mapping beteween the original polygonal faces
    // and the triangle faces

    // map that stores the correspondence between the original polygonal faces
    // and the triangle faces
    TriPolyIndexBiMap mIndexMap;

    // bitset that tells which buffers must be filled (this value has been set
    // at construction time). It may differ from the value passed to the update
    // function, since the user may want to update only a subset of the buffers
    MRI::BuffersBitSet mBuffersToFill = MRI::BUFFERS_ALL;

    std::vector<TriangleMaterialChunk> mMaterialChunks;

public:
    /**
     * @brief Update the buffers used to render the mesh.
     *
     * @param[in] mesh: the input mesh from which to get the data
     * @param[in] buffersToUpdate: the buffers that must be updated. By default,
     * all the buffers are updated.
     */
    void update(
        this auto&&             self,
        const MeshConcept auto& mesh,
        MRI::BuffersBitSet      buffersToUpdate = MRI::BUFFERS_ALL)
    {
        MRI::BuffersBitSet btu = self.mBuffersToFill & buffersToUpdate;

        // first thing to do
        self.updateAuxiliaryData(mesh, btu);

        // set data for vertices
        self.updateVerticesData(mesh, btu);

        // set data for faces
        self.updateFacesData(mesh, btu);

        // set data for edges
        self.updateEdgesData(mesh, btu);

        // set additional data for mesh
        self.updateMeshAdditionalData(mesh, btu);

        // set data for textures
        self.updateTextureData(mesh, btu);
    }

    /**
     * @brief Returns the number of vertices that will be used to render the
     * mesh.
     *
     * The number of vertices must be used to compute the size of the buffers
     * that will store the vertex data (positions, normals, colors, etc).
     *
     * It can be used along with the functions `fillVertex*` provided by this
     * class. A common workflow is the following:
     *
     * @code{.cpp}
     * uint nv = numVerts();
     * // assuming that the buffer is a vector of floats
     * std::vector<float> vertexPositions(nv * 3);
     * fillVertexPositions(mesh, vertexPositions.data());
     * @endcode
     *
     * @note The returned values may be different from the number of vertices
     * in the input mesh. This is because the mesh may have duplicated vertices
     * (e.g., when the mesh has wedge texture positions).
     *
     * @note Always check the required buffer size before filling the buffers
     * on the `fill*` functions documentation.
     *
     * @return The number of vertices that will be used to render the mesh.
     */
    uint numVerts() const { return mNumVerts; }

    /**
     * @brief Returns the number of triangles that will be used to render the
     * mesh.
     *
     * The number of triangles must be used to compute the size of the buffers
     * that will store the triangles data (indices, normals, colors, etc).
     *
     * It can be used along with the functions `fillTriangle*` provided by this
     * class. A common workflow is the following:
     *
     * @code{.cpp}
     * uint nt = numTris();
     * // assuming that the buffer is a vector of uints
     * std::vector<uint> triIndices(nt * 3);
     * fillTriangleIndices(mesh, triIndices.data());
     * @endcode
     *
     * @note The returned values may be different from the number of faces
     * in the input mesh. This is because the mesh may have polygonal faces
     * that are triangulated.
     *
     * @note Always check the required buffer size before filling the buffers
     * on the `fill*` functions documentation.
     *
     * @return The number of triangles that will be used to render the mesh.
     */
    uint numTris() const { return mNumTris; }

    /**
     * @brief Returns the number of edges that will be used to render the
     * mesh.
     *
     * The number of edges must be used to compute the size of the buffers
     * that will store the edges data (indices, normals, colors, etc).
     *
     * It can be used along with the functions `fillEdge*` provided by this
     * class. A common workflow is the following:
     *
     * @code{.cpp}
     * uint ne = numEdges();
     * // assuming that the buffer is a vector of uints
     * std::vector<uint> edgeIndices(ne * 2);
     * fillEdgeIndices(mesh, edgeIndices.data());
     * @endcode
     *
     * @note Always check the required buffer size before filling the buffers
     * on the `fill*` functions documentation.
     *
     * @return The number of edges that will be used to render the mesh.
     */
    uint numEdges() const { return mNumEdges; }

    /**
     * @brief Returns the map that stores the correspondence between the
     * original polygonal faces and the triangle faces.
     *
     * The map is a bidirectional map that allows to get, for each original
     * polygonal face, the list of triangle faces that correspond to it, and for
     * each triangle face, the original polygonal face it corresponds to.
     *
     * @return The map that stores the correspondence between the original
     * polygonal faces and the triangle faces.
     */
    const TriPolyIndexBiMap& triPolyIndexMap() const { return mIndexMap; }

    /**
     * @brief Returns the number of triangle chunks.
     *
     * Each chunk corresponds to a set of triangles associated that can be
     * rendered with the same material.
     *
     * @return The number of triangle chunks.
     */
    uint triangleChunksNumber() const { return mMaterialChunks.size(); }

    /**
     * @brief Returns the triangle material chunk at the given index.
     *
     * @param[in] chunkIndex: The index of the triangle material chunk to
     * retrieve. Must be less than `triangleChunksNumber()`.
     * @return The triangle material chunk at the given index.
     */
    TriangleMaterialChunk triangleChunk(uint chunkIndex) const
    {
        return mMaterialChunks[chunkIndex];
    }

    /**
     * @brief Returns the material index for the given triangle chunk,
     * according to the current render settings.
     *
     * @param[in] mrs: the mesh render settings
     * @param[in] chunkNumber: the triangle chunk number
     * @return the material index for the given triangle chunk
     */
    ushort materialIndex(const MeshRenderSettings& mrs, uint chunkNumber) const
    {
        using enum MeshRenderInfo::Surface;

        if (mrs.isSurface(COLOR_FACE) || mrs.isSurface(COLOR_WEDGE_TEX))
            return mMaterialChunks[chunkNumber].faceMaterialId;
        else
            return mMaterialChunks[chunkNumber].vertMaterialId;
    }

protected:
    MeshRenderData() = default;

    MeshRenderData(MRI::BuffersBitSet buffersToFill) :
            mBuffersToFill(buffersToFill)
    {
    }

    void swap(MeshRenderData& other)
    {
        using std::swap;
        swap(mNumVerts, other.mNumVerts);
        swap(mNumTris, other.mNumTris);
        swap(mNumEdges, other.mNumEdges);
        swap(nWireframeLines, other.nWireframeLines);
        swap(mVertWedgeMap, other.mVertWedgeMap);
        swap(mVertsToDuplicate, other.mVertsToDuplicate);
        swap(mFacesToReassign, other.mFacesToReassign);
        swap(mIndexMap, other.mIndexMap);
        swap(mBuffersToFill, other.mBuffersToFill);
        swap(mMaterialChunks, other.mMaterialChunks);
    }

    /**
     * @brief Returns the number of wireframe lines that will be used to render
     * the mesh.
     *
     * The number of wireframe lines must be used to compute the size of the
     * buffers that will store the wireframe data (indices).
     *
     * It can be used along with the functions `fillWireframe*` provided by this
     * class. A common workflow is the following:
     *
     * @code{.cpp}
     * uint nw = numWireframeLines();
     * // assuming that the buffer is a vector of uints
     * std::vector<uint> wireframeIndices(nw * 2);
     * fillWireframeIndices(mesh, wireframeIndices.data());
     * @endcode
     *
     * @note The returned values may be different from the number of faces * 3
     * in the input mesh. This is because the mesh may have polygonal faces
     * that are triangulated.
     *
     * @note Always check the required buffer size before filling the buffers
     * on the `fill*` functions documentation.
     *
     * @return The number of wireframe lines that will be used to render the
     * mesh.
     */
    uint numWireframeLines() const { return nWireframeLines; }

    // utility functions to fill the buffers

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex positions of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numVerts() * 3`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexPositions(const MeshConcept auto& mesh, auto* buffer)
    {
        vertexPositionsToBuffer(mesh, buffer);
        appendDuplicateVertexPositionsToBuffer(mesh, mVertsToDuplicate, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex quad indices of the mesh (6 indices per vertex, 2 triangles
     * per quad).
     *
     * The buffer must be preallocated with the correct size: `numVerts() * 6`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexQuadIndices(const MeshConcept auto& mesh, auto* buffer)
    {
        vertexQuadIndicesToBuffer(mesh, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex normals of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numVerts() * 3`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexNormals(const MeshConcept auto& mesh, auto* buffer)
    {
        vertexNormalsToBuffer(mesh, buffer);
        appendDuplicateVertexNormalsToBuffer(mesh, mVertsToDuplicate, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex colors of the mesh (each color is packed in a single uint).
     *
     * The buffer must be preallocated with the correct size: `numVerts()`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexColors(
        const MeshConcept auto& mesh,
        auto*                   buffer,
        Color::Format           fmt)
    {
        vertexColorsToBuffer(mesh, buffer, fmt);
        appendDuplicateVertexColorsToBuffer(
            mesh, mVertsToDuplicate, buffer, fmt);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex texcoords of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numVerts() * 2`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexTexCoords(const MeshConcept auto& mesh, auto* buffer)
    {
        vertexTexCoordsToBuffer(mesh, buffer);
        appendDuplicateVertexTexCoordsToBuffer(mesh, mVertsToDuplicate, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex tangent of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numVerts() * 3`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexTangents(const MeshConcept auto& mesh, auto* buffer)
    {
        vertexTangentsToBuffer(mesh, buffer);
        appendDuplicateVertexTangentsToBuffer(mesh, mVertsToDuplicate, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the wedge texcoors of the mesh.
     *
     * Although the wedge texcoords are associated to the faces in the vclib
     * meshes, for rendering purposes it is useful to have them associated to
     * the vertices (that must be duplicated accordingly, and only when
     * necessary).
     *
     * The buffer must be preallocated with the correct size: `numVerts() * 2`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillWedgeTexCoords(const FaceMeshConcept auto& mesh, auto* buffer)
    {
        wedgeTexCoordsAsDuplicatedVertexTexCoordsToBuffer(
            mesh, mVertWedgeMap, mFacesToReassign, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the triangle indices of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numTris() * 3`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillTriangleIndices(const FaceMeshConcept auto& mesh, auto* buffer)
    {
        using MeshType = std::decay_t<decltype(mesh)>;
        using FaceType = ConstFaceType<MeshType>;

        triangulatedFaceVertexIndicesToBuffer(
            mesh, buffer, mIndexMap, MatrixStorageType::ROW_MAJOR, mNumTris);
        // Update mNumTris to the actual triangle count produced by earCut.
        // For degenerate faces, earCut may produce fewer than vertexCount()-2
        // triangles, making the pre-triangulation estimate from
        // triangulatedFaceCount() too large.
        mNumTris = mIndexMap.triangleCount();
        replaceTriangulatedFaceVertexIndicesByVertexDuplicationToBuffer(
            mesh, mVertsToDuplicate, mFacesToReassign, mIndexMap, buffer);

        if (mNumTris == 0) {
            mMaterialChunks.clear();
            return;
        }

        bool hasVertMat = false;
        if constexpr (HasVertexMaterialIndex<MeshType>) {
            hasVertMat = mesh.isVertexMaterialIndexAvailable();
        }
        bool hasFaceMat = false;
        if constexpr (HasFaceMaterialIndex<MeshType>) {
            hasFaceMat = mesh.isFaceMaterialIndexAvailable();
        }

        if (!hasVertMat && !hasFaceMat) {
            mMaterialChunks.clear();
            mMaterialChunks.push_back({0, mNumTris, USHORT_NULL, USHORT_NULL});
            return;
        }

        auto faceMatIds = [&]([[maybe_unused]] FaceType f) {
            ushort vMatId = USHORT_NULL;
            if constexpr (HasVertexMaterialIndex<MeshType>) {
                if (hasVertMat) {
                    vMatId = f.vertex(0).materialIndex();
                }
            }
            ushort fMatId = USHORT_NULL;
            if constexpr (HasFaceMaterialIndex<MeshType>) {
                if (hasFaceMat) {
                    fMatId = f.materialIndex();
                }
            }
            return std::pair<ushort, ushort>(vMatId, fMatId);
        };

        bool                      isSorted = true;
        bool                      allSame  = true;
        bool                      hasFirst = false;
        std::pair<ushort, ushort> prevIds  = {USHORT_NULL, USHORT_NULL};

        for (const auto& f : mesh.faces()) {
            auto curIds = faceMatIds(f);
            if (!hasFirst) {
                prevIds  = curIds;
                hasFirst = true;
            }
            else if (curIds != prevIds) {
                allSame = false;
                if (curIds < prevIds) {
                    isSorted = false;
                    break;
                }
                prevIds = curIds;
            }
        }

        if (allSame) {
            mMaterialChunks.clear();
            mMaterialChunks.push_back(
                {0, mNumTris, prevIds.first, prevIds.second});
            return;
        }

        if (!isSorted) {
            // comparator of faces
            // ordering first by per-vertex material index (if available),
            // then by per-face material index (if available)
            auto faceComp = [&](FaceType f1, FaceType f2) {
                auto ids1 = faceMatIds(f1);
                auto ids2 = faceMatIds(f2);
                if (ids1 != ids2) {
                    return ids1 < ids2;
                }

                // if both per-vertex and per-face material indices are equal,
                // sort by face index to have a stable sorting
                return f1.index() < f2.index();
            };

            // permute the triangulated face vertex indices according to the
            // face sorting by material ID (the function also edits the index
            // map from polygonal faces (which still refers to the mesh ones) to
            // the triangulated faces (which refers to the sorted triangles))
            permuteFaceVertexIndicesByFunctionToBuffer(
                mesh, buffer, faceComp, mIndexMap);
        }

        fillChunks(mesh);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the triangle normals of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numTris() * 3`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillTriangleNormals(const FaceMeshConcept auto& mesh, auto* buffer)
    {
        triangulatedFaceNormalsToBuffer(mesh, buffer, mIndexMap);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the triangle colors of the mesh (each color is packed in a single uint).
     *
     * The buffer must be preallocated with the correct size: `numTris()`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillTriangleColors(
        const FaceMeshConcept auto& mesh,
        auto*                       buffer,
        Color::Format               fmt)
    {
        triangulatedFaceColorsToBuffer(mesh, buffer, mIndexMap, fmt);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the vertex material indices of the mesh.
     *
     * Although the materials are associated to the vertices, for rendering
     * purposes the index of each vertex material is associated to the triangles
     * (that must be triangulated accordingly).
     *
     * The buffer must be preallocated with the correct size: `numTris()`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillVertexMaterialIndices(
        const FaceMeshConcept auto& mesh,
        auto*                       buffer)
    {
        vertexMaterialIndicesAsTriangulatedFaceMaterialIndicesToBuffer(
            mesh, buffer, mIndexMap);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the wedge texture indices of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numTris()`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillFaceMaterialIndices(const FaceMeshConcept auto& mesh, auto* buffer)
    {
        triangulatedFaceMaterialIndicesToBuffer(mesh, buffer, mIndexMap);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the edge indices of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numEdges() * 2`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillEdgeIndices(const EdgeMeshConcept auto& mesh, auto* buffer)
    {
        edgeVertexIndicesToBuffer(mesh, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the edge normals of the mesh.
     *
     * The buffer must be preallocated with the correct size: `numEdges() * 3`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillEdgeNormals(const EdgeMeshConcept auto& mesh, auto* buffer)
    {
        edgeNormalsToBuffer(mesh, buffer);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the edge colors of the mesh (each color is packed in a single uint).
     *
     * The buffer must be preallocated with the correct size: `numEdges()`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillEdgeColors(
        const EdgeMeshConcept auto& mesh,
        auto*                       buffer,
        Color::Format               fmt)
    {
        edgeColorsToBuffer(mesh, buffer, fmt);
    }

    /**
     * @brief Given the mesh and a pointer to a buffer, fills the buffer with
     * the wireframe indices of the mesh.
     *
     * The buffer must be preallocated with the correct size:
     * `numWireframeLines()`.
     *
     * @param[in] mesh: the input mesh
     * @param[out] buffer: the buffer to fill
     */
    void fillWireframeIndices(const FaceMeshConcept auto& mesh, auto* buffer)
    {
        wireframeVertexIndicesToBuffer(mesh, buffer);
    }

    // functions that must be may implemented by the derived classes to set
    // the buffers:

    /**
     * @brief Function that sets the content of vertex positions buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * positions using the `numVerts() * 3` and `fillVertexPositions()`
     * functions, and then send the data to the GPU using the rendering backend.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexPositionsBuffer([[maybe_unused]] const MeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of vertex selection buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * selection using the `numVerts()` and `fillVertexSelection()` functions,
     * and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-vertex
     * selection since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexSelectionBuffer([[maybe_unused]] const MeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of vertex normals buffer and sends
     * the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * normals using the `numVerts() * 3` and `fillVertexNormals()` functions,
     * and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-vertex normals
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexNormalsBuffer([[maybe_unused]] const MeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of vertex colors buffer and sends
     * the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * colors using the `numVerts()` and `fillVertexColors()` functions, and
     * then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-vertex colors
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexColorsBuffer([[maybe_unused]] const MeshConcept auto& mesh) {}

    /**
     * @brief Function that sets the content of vertex texture coordinates
     * buffer and sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * texcoords using the `numVerts() * 2` and `fillVertexTexCoords()`
     * functions, and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-vertex
     * texcoords since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexTexCoordsBuffer([[maybe_unused]] const MeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of vertex tangent buffer and sends
     * the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * tangent using the `numVerts() * 3` and `fillVertexTangents()` functions,
     * and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-vertex
     * tangent since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexTangentsBuffer([[maybe_unused]] const MeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of wedge texture coordinates buffer
     * and sends the data to the GPU.
     *
     * Although the wedge texcoords are associated to the faces in the vclib
     * meshes, for rendering purposes it is useful to have them associated to
     * the vertices (that must be duplicated accordingly, and only when
     * necessary).
     *
     * The function should allocate and fill a cpu buffer to store the wedge
     * texcoords using the `numVerts() * 2` and `fillWedgeTexCoords()`
     * functions, and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-face wedge
     * texcoords since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setWedgeTexCoordsBuffer([[maybe_unused]] const MeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of triangle indices buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the triangle
     * indices using the `numTris() * 3` and `fillTriangleIndices()` functions,
     * and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide faces since the
     * function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setTriangleIndicesBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of triangle selection buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the triangle
     * selection using the `numTris()` and `fillTriangleSelection()` functions,
     * and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-face selection
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setTriangleSelectionBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of triangle normals buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the triangle
     * normals using the `numTris() * 3` and `fillTriangleNormals()` functions,
     * and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-face normals
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setTriangleNormalsBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of triangle colors buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the triangle
     * colors using the `numTris()` and `fillTriangleColors()` functions, and
     * then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-face colors
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setTriangleColorsBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of vertex material indices buffer
     * and sends the data to the GPU.
     *
     * Although the materials are associated to the vertices, for rendering
     * purposes the index of each material is associated to the triangles
     * (that must be triangulated accordingly).
     *
     * The function should allocate and fill a cpu buffer to store the vertex
     * material indices using the `numTris()` and `fillVertexMaterialIndices()`
     * functions, and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-vertex
     * material indices since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setVertexMaterialIndicesBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of face material indices buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the face
     * material indices using the `numTris()` and `fillFaceMaterialIndices()`
     * functions, and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-face material
     * indices since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setFaceMaterialIndicesBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of wireframe indices buffer and
     * sends the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the wireframe
     * indices using the `numWireframeLines() * 2` and `fillWireframeIndices()`
     * functions, and then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide faces since the
     * function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setWireframeIndicesBuffer(
        [[maybe_unused]] const FaceMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of edge indices buffer and sends
     * the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the edge
     * indices using the `numEdges() * 2` and `fillEdgeIndices()` functions, and
     * then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide edges since the
     * function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setEdgeIndicesBuffer([[maybe_unused]] const EdgeMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of edge normals buffer and sends
     * the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the edge
     * normals using the `numEdges() * 3` and `fillEdgeNormals()` functions, and
     * then send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-edge normals
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setEdgeNormalsBuffer([[maybe_unused]] const EdgeMeshConcept auto& mesh)
    {
    }

    /**
     * @brief Function that sets the content of edge colors buffer and sends
     * the data to the GPU.
     *
     * The function should allocate and fill a cpu buffer to store the edge
     * colors using the `numEdges()` and `fillEdgeColors()` functions, and then
     * send the data to the GPU using the rendering backend.
     *
     * There is no need to check whether the Mesh can provide per-edge colors
     * since the function is called only if the mesh has them.
     *
     * See the @ref MeshRenderData class documentation for an example of
     * implementation.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setEdgeColorsBuffer([[maybe_unused]] const EdgeMeshConcept auto& mesh)
    {
    }

    void setEdgeSelectionBuffer(const EdgeMeshConcept auto&) {}

    /**
     * @brief Function that sets the textures from the mesh and sends the data
     * to the GPU.
     *
     * The function should take the texture image from the mesh (loading them if
     * they are not available in the mesh) and send them to the GPU using the
     * rendering backend.
     *
     * There is no need to check whether the Mesh can provide materials, since
     * the function is called only if the mesh has them.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setTextures([[maybe_unused]] const MeshConcept auto& mesh) {}

    /**
     * @brief Function that sets the mesh additional data from the mesh.
     *
     * The function should set the additional data of the mesh (e.g., mesh
     * color, transform) and prepare them to be bound to the shader program.
     *
     * @param[in] mesh: the input mesh from which to get the data
     */
    void setMeshAdditionalData([[maybe_unused]] const MeshConcept auto& mesh) {}

private:
    template<MeshConcept MeshType>
    void updateAuxiliaryData(
        const MeshType&               mesh,
        MeshRenderInfo::BuffersBitSet btu)
    {
        using enum MRI::Buffers;

        if (btu[toUnderlying(VERTICES)] || btu[toUnderlying(WEDGE_TEXCOORDS)] ||
            btu[toUnderlying(TRIANGLES)]) {
            mVertWedgeMap.clear();
            mVertsToDuplicate.clear();
            mFacesToReassign.clear();

            if constexpr (HasFaceWedgeTexCoords<MeshType>) {
                if (mesh.isFaceWedgeTexCoordsAvailable()) {
                    verticesToDuplicateByWedgeTexCoordsCount(
                        mesh,
                        mVertWedgeMap,
                        mVertsToDuplicate,
                        mFacesToReassign);
                }
            }

            mNumVerts = mesh.vertexCount() + mVertsToDuplicate.size();
        }

        if constexpr (HasFaces<MeshType>) {
            if (btu[toUnderlying(TRIANGLES)])
                mNumTris = triangulatedFaceCount(mesh);
            if (btu[toUnderlying(WIREFRAME)])
                nWireframeLines = faceVertexReferencesCount(mesh);
        }

        if constexpr (HasEdges<MeshType>) {
            if (btu[toUnderlying(EDGES)])
                mNumEdges = mesh.edgeCount();
        }
    }

    template<MeshConcept MeshType>
    void updateVerticesData(
        this auto&&                   self,
        const MeshType&               mesh,
        MeshRenderInfo::BuffersBitSet btu)
    {
        using enum MRI::Buffers;

        if (btu[toUnderlying(VERTICES)]) {
            // vertex buffer (positions)
            self.setVertexPositionsBuffer(mesh);
        }

        if (btu[toUnderlying(VERTICES)] || btu[toUnderlying(VERT_SELECTION)]) {
            self.setVertexSelectionBuffer(mesh);
        }

        if constexpr (HasVertexNormal<MeshType>) {
            if (mesh.isVertexNormalAvailable()) {
                if (btu[toUnderlying(VERT_NORMALS)]) {
                    // vertex buffer (normals)
                    self.setVertexNormalsBuffer(mesh);
                }
            }
        }

        if constexpr (HasVertexColor<MeshType>) {
            if (mesh.isVertexColorAvailable()) {
                if (btu[toUnderlying(VERT_COLORS)]) {
                    // vertex buffer (colors)
                    self.setVertexColorsBuffer(mesh);
                }
            }
        }

        if constexpr (HasVertexTexCoord<MeshType>) {
            if (mesh.isVertexTexCoordAvailable()) {
                if (btu[toUnderlying(VERT_TEXCOORDS)]) {
                    // vertex buffer (UVs)
                    self.setVertexTexCoordsBuffer(mesh);
                }
            }
        }

        if constexpr (HasVertexTangent<MeshType>) {
            if (mesh.isVertexTangentAvailable()) {
                if (btu[toUnderlying(VERT_TANGENT)]) {
                    // vertex buffer (tangent)
                    self.setVertexTangentsBuffer(mesh);
                }
            }
        }
    }

    template<MeshConcept MeshType>
    void updateFacesData(
        this auto&&                   self,
        const MeshType&               mesh,
        MeshRenderInfo::BuffersBitSet btu)
    {
        using enum MRI::Buffers;

        if constexpr (HasFaces<MeshType>) {
            if (btu[toUnderlying(TRIANGLES)]) {
                // triangle index buffer
                self.setTriangleIndicesBuffer(mesh);
            }

            if (btu[toUnderlying(TRIANGLES)] ||
                btu[toUnderlying(FACE_SELECTION)]) {
                self.setTriangleSelectionBuffer(mesh);
            }

            if constexpr (HasFaceWedgeTexCoords<MeshType>) {
                if (mesh.isFaceWedgeTexCoordsAvailable()) {
                    if (btu[toUnderlying(WEDGE_TEXCOORDS)]) {
                        // vertex wedges buffer (duplicated vertices)
                        self.setWedgeTexCoordsBuffer(mesh);
                    }
                }
            }

            if constexpr (HasFaceNormal<MeshType>) {
                if (mesh.isFaceNormalAvailable()) {
                    if (btu[toUnderlying(TRI_NORMALS)]) {
                        // triangle normal buffer
                        self.setTriangleNormalsBuffer(mesh);
                    }
                }
            }

            if constexpr (HasFaceColor<MeshType>) {
                if (mesh.isFaceColorAvailable()) {
                    if (btu[toUnderlying(TRI_COLORS)]) {
                        // triangle color buffer
                        self.setTriangleColorsBuffer(mesh);
                    }
                }
            }

            // material indices are stored per face (each face has its own
            // material index)
            if constexpr (HasVertexMaterialIndex<MeshType>) {
                if (mesh.isVertexMaterialIndexAvailable()) {
                    if (btu[toUnderlying(VERT_TEXCOORDS)]) {
                        // triangle vertex material indices buffer
                        self.setVertexMaterialIndicesBuffer(mesh);
                    }
                }
            }

            if constexpr (HasFaceMaterialIndex<MeshType>) {
                if (mesh.isFaceMaterialIndexAvailable()) {
                    if (btu[toUnderlying(WEDGE_TEXCOORDS)]) {
                        // triangle material indices buffer
                        self.setFaceMaterialIndicesBuffer(mesh);
                    }
                }
            }

            if (btu[toUnderlying(WIREFRAME)]) {
                // wireframe index buffer
                self.setWireframeIndicesBuffer(mesh);
            }
        }
    }

    template<MeshConcept MeshType>
    void updateEdgesData(
        this auto&&                   self,
        const MeshType&               mesh,
        MeshRenderInfo::BuffersBitSet btu)
    {
        using enum MRI::Buffers;

        if constexpr (HasEdges<MeshType>) {
            if (btu[toUnderlying(EDGES)]) {
                // edge index buffer
                self.setEdgeIndicesBuffer(mesh);
            }
            if (btu[toUnderlying(EDGE_SELECTION)]) {
                self.setEdgeSelectionBuffer(mesh);
            }

            if constexpr (HasEdgeNormal<MeshType>) {
                if (mesh.isEdgeNormalAvailable()) {
                    if (btu[toUnderlying(EDGE_NORMALS)]) {
                        // edge normal buffer
                        self.setEdgeNormalsBuffer(mesh);
                    }
                }
            }

            if constexpr (HasEdgeColor<MeshType>) {
                if (mesh.isEdgeColorAvailable()) {
                    if (btu[toUnderlying(EDGE_COLORS)]) {
                        // edge color buffer
                        self.setEdgeColorsBuffer(mesh);
                    }
                }
            }
        }
    }

    void updateMeshAdditionalData(
        this auto&&                   self,
        const MeshConcept auto&       mesh,
        MeshRenderInfo::BuffersBitSet btu)
    {
        using enum MRI::Buffers;

        if (btu[toUnderlying(MESH_ADDITIONAL_DATA)]) {
            // mesh additional data
            self.setMeshAdditionalData(mesh);
        }
    }

    template<MeshConcept MeshType>
    void updateTextureData(
        this auto&&                   self,
        const MeshType&               mesh,
        MeshRenderInfo::BuffersBitSet btu)
    {
        using enum MRI::Buffers;

        if constexpr (HasMaterials<MeshType>) {
            if (btu[toUnderlying(TEXTURES)]) {
                // textures
                self.setTextures(mesh);
            }
        }
    }

    void fillChunks(const FaceMeshConcept auto& mesh)
    {
        using MeshType = std::decay_t<decltype(mesh)>;

        mMaterialChunks.clear();
        if (mIndexMap.triangleCount() == 0)
            return;

        bool hasVertMat = false;
        if constexpr (HasVertexMaterialIndex<MeshType>) {
            hasVertMat = mesh.isVertexMaterialIndexAvailable();
        }
        bool hasFaceMat = false;
        if constexpr (HasFaceMaterialIndex<MeshType>) {
            hasFaceMat = mesh.isFaceMaterialIndexAvailable();
        }

        uint first = 0;
        uint n     = 0;

        ushort currentVertMatID = USHORT_NULL;
        ushort currentFaceMatID = USHORT_NULL;

        for (uint i = 0; i < mIndexMap.triangleCount(); ++i) {
            uint fIndex = mIndexMap.polygon(i);

            ushort vMatId = USHORT_NULL;
            if constexpr (HasVertexMaterialIndex<MeshType>) {
                if (hasVertMat) {
                    vMatId = mesh.face(fIndex).vertex(0).materialIndex();
                }
            }

            ushort fMatId = USHORT_NULL;
            if constexpr (HasFaceMaterialIndex<MeshType>) {
                if (hasFaceMat) {
                    fMatId = mesh.face(fIndex).materialIndex();
                }
            }

            if (i == 0) {
                currentVertMatID = vMatId;
                currentFaceMatID = fMatId;
            }
            else if (vMatId != currentVertMatID || fMatId != currentFaceMatID) {
                mMaterialChunks.push_back(
                    {first, n, currentVertMatID, currentFaceMatID});
                first += n;
                n                = 0;
                currentVertMatID = vMatId;
                currentFaceMatID = fMatId;
            }

            n++;
        }

        if (n > 0) {
            mMaterialChunks.push_back(
                {first, n, currentVertMatID, currentFaceMatID});
        }
    }
};

} // namespace vcl

#endif // VCL_RENDER_DRAWABLE_MESH_MESH_RENDER_DATA_H
