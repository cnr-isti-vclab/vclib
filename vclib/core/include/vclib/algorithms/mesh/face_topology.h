// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_ALGORITHMS_MESH_FACE_TOPOLOGY_H
#define VCL_ALGORITHMS_MESH_FACE_TOPOLOGY_H

#include <vclib/algorithms/core.h>
#include <vclib/mesh.h>
#include <vclib/space/complex.h>
#include <vclib/space/core.h>

#include <algorithm>
#include <functional>
#include <list>
#include <set>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

namespace vcl {

/**
 * @brief Given a vector of indices of vertices in a mesh representing a
 * polygon, this function adds N triangular faces to the mesh, that are the
 * triangulation of the input polygon. Triangle edges that are internal in the
 * polygon are marked as faux.
 *
 * This function assumes that the first (triangular) face has been already added
 * to the mesh and just needs to be filled with vertex references. This is
 * useful in some cases (e.g. when reading from file and you realize just at
 * some point that you need to manage a polygon). In all the other cases, you
 * should use the function that does not take a face in input, that is:
 *
 * @code{.cpp}
 * uint fid = addTriangleFacesFromPolygon(mesh, polygon);
 * @endcode
 *
 * @throws BadVertexIndexException if there is a vertex index in the polygon
 * that is out of range, or that references a vertex that results deleted.
 *
 * @tparam MeshType: the type of the face that satisfies the FaceMeshConcept.
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in,out] m: the mesh on which add the triangulation of the polygon.
 * @param[in,out] f: the first face of the triangulation, that will be filled.
 * @param[in] polygon: the vertex indices in the mesh representing the polygon.
 */
template<
    FaceMeshConcept MeshType,
    FaceConcept     FaceType,
    typename IndexT = IndexType<MeshType>>
void addTriangleFacesFromPolygon(
    MeshType&                  m,
    FaceType&                  f,
    const std::vector<IndexT>& polygon)
{
    using PositionType = VertexType<MeshType>::PositionType;

    // from the ids, create a polygon of positions
    std::vector<PositionType> polPositions(polygon.size());
    for (uint i = 0; i < polygon.size(); ++i) {
        if (polygon[i] >= m.vertexContainerSize()) {
            throw BadVertexIndexException(
                "Index " + std::to_string(polygon[i]) +
                " is out of range in Vertex Container.");
        }
        if (m.vertex(polygon[i]).deleted()) {
            throw BadVertexIndexException(
                "Vertex " + std::to_string(polygon[i]) + " is deleted.");
        }
        polPositions[i] = m.vertex(polygon[i]).position();
    }

    // compute earcut of the polygons
    std::vector<uint> tris = earCut(polPositions);

    // faux edges management: create a set of unordered edges of the polygon
    // note: we use indices from 0 to polygon.size() because that are the output
    // indices given by the earcut algorithm
    std::set<std::pair<uint, uint>, UnorderedPairComparator<uint>>
        unorderedEdges;
    for (uint i = 0; i < polygon.size(); ++i)
        unorderedEdges.emplace(i, (i + 1) % (uint) polygon.size());

    if constexpr (FaceType::VERTEX_COUNT < 0) {
        f.resizeVertices(3);
    }

    // set the first triangle of the loaded polygon
    for (uint i = 0; i < f.vertexCount(); ++i) {
        f.setVertex(i, polygon[tris[i]]);
    }

    if constexpr (face::HasFaceBitFlags<FaceType>) {
        if (unorderedEdges.find(std::make_pair(tris[0], tris[1])) ==
            unorderedEdges.end())
            f.edgeFaux(0) = true;
        if (unorderedEdges.find(std::make_pair(tris[1], tris[2])) ==
            unorderedEdges.end())
            f.edgeFaux(1) = true;
        if (unorderedEdges.find(std::make_pair(tris[2], tris[0])) ==
            unorderedEdges.end())
            f.edgeFaux(2) = true;
    }

    // remaining triangles, need to create more faces in the mesh
    for (uint i = 3; i < tris.size(); i += 3) {
        auto ff = m.addFace();

        if constexpr (FaceType::VERTEX_COUNT < 0) {
            m.face(ff).resizeVertices(3);
        }

        for (uint j = 0; j < m.face(ff).vertexCount(); ++j) {
            m.face(ff).setVertex(j, polygon[tris[i + j]]);
        }

        if constexpr (face::HasFaceBitFlags<FaceType>) {
            if (unorderedEdges.find(std::make_pair(tris[i], tris[i + 1])) ==
                unorderedEdges.end())
                m.face(ff).edgeFaux(0) = true;
            if (unorderedEdges.find(std::make_pair(tris[i + 1], tris[i + 2])) ==
                unorderedEdges.end())
                m.face(ff).edgeFaux(1) = true;
            if (unorderedEdges.find(std::make_pair(tris[i + 2], tris[i + 0])) ==
                unorderedEdges.end())
                m.face(ff).edgeFaux(2) = true;
        }
    }
}

/**
 * @brief Given a vector of indices of vertices in a mesh representing a polyon,
 * this function adds N triangular faces to the mesh, that are the triangulation
 * of the input polygon. Triangle edges that are internal in the polygon are
 * marked as faux. This function returns the index of the first added triangle.
 *
 * @throws BadVertexIndexException if there is a vertex index in the polygon
 * that is out of range, or that references a vertex that results deleted.
 *
 * @tparam MeshType: the type of the face that satisfies the FaceMeshConcept.
 *
 * @param[in,out] m: the mesh on which add the triangulation of the polygon.
 * @param[in] polygon: the vertex indices in the mesh representing the polygon.
 * @return The index of the first triangle added to the mesh.
 */
template<FaceMeshConcept MeshType, typename IndexT = IndexType<MeshType>>
IndexType<MeshType> addTriangleFacesFromPolygon(
    MeshType&                  m,
    const std::vector<IndexT>& polygon)
{
    auto fid = m.addFace();
    addTriangleFacesFromPolygon(m, m.face(fid), polygon);
    return fid;
}

/**
 * @brief Check if an edge in the given face is manifold.
 *
 * An edge is considered manifold if it is either a boundary edge or if it is
 * shared by exactly two faces.
 *
 * @throws vcl::MissingComponentException If the "AdjacentFaces" component is
 * not available on \p f.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: The face to check.
 * @param[in] edge: The index of the edge to check.
 *
 * @return true if the edge is manifold, false otherwise.
 */
template<FaceConcept FaceType>
bool isFaceManifoldOnEdge(const FaceType& f, uint edge)
    requires comp::HasAdjacentFaces<FaceType>
{
    // Check if the AdjacentFaces component is available for the given face.
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    // Check if the edge is a boundary edge.
    if (f.adjFace(edge) == nullptr) {
        return true;
    }
    else { // Check if the edge is shared by exactly two faces.
        return f.adjFace(edge).indexOfAdjFace(f) != UINT_NULL;
    }
}

/**
 * @brief Check if an edge in the given face is on the border.
 *
 * An edge is considered to be on the border if it is not shared by another
 * face.
 *
 * @throws vcl::MissingComponentException If the "AdjacentFaces" component is
 * not available on \p f.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: The face to check.
 * @param[in] edge: The index of the edge to check.
 *
 * @return true if the edge is on the border, false otherwise.
 */
template<FaceConcept FaceType>
bool isFaceEdgeOnBorder(const FaceType& f, uint edge)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    return f.adjFace(edge) == nullptr;
}

/**
 * @brief Returns a boolean value indicating whether the edge flip operation is
 * allowed or not.
 *
 * This function requires AdjacentFaces component, that must be available and
 * computed before calling this function.
 *
 * The function first checks if the specified edge is a boundary edge, in which
 * case the flip operation is not allowed. If the edge is not a boundary edge,
 * the function checks whether the mesh is well-oriented by verifying that the
 * vertices of the edge to be flipped are the same in the adjacent face.
 *
 * Next, the function checks if the flipped edge already exists in the mesh. To
 * do this, the function performs a depth-first search starting from the current
 * face, following the edges that share the opposite vertex to the edge being
 * flipped. The search checks if the vertex on the other end of the flipped edge
 * is already connected to any other face in the mesh. If it is, the flip
 * operation is not allowed.
 *
 * The depth-first search is limited to the faces that share the opposite vertex
 * to the edge being flipped, so it does not perform an exhaustive search of the
 * entire mesh. However, it is sufficient to detect non-manifoldness caused by
 * the flipped edge.
 *
 * @throws vcl::MissingComponentException If the "AdjacentFaces" component is
 * not available on \p f.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: The face that contains the edge to flip.
 * @param[in] edge: The index of the edge to flip.
 *
 * @return true if the edge flip is allowed, false otherwise.
 */
template<FaceConcept FaceType>
bool checkFlipEdge(const FaceType& f, uint edge)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    if (f.vertexCount() > 3)
        return false;

    if (isFaceEdgeOnBorder(f, edge))
        return false;

    auto v0 = f.vertex(edge);
    auto v1 = f.vertexMod(edge + 1);

    auto of = f.adjFace(edge);
    uint oe = of.indexOfAdjFace(f);
    assert(oe != UINT_NULL);

    // check if the vertices of the edge are the same
    // e.g. the mesh has to be well oriented
    if (of.vertex(oe) != v1 || of.vertexMod(oe + 1) != v0)
        return false;

    // check if the flipped edge is already present in the mesh
    // f_v2 and of_v2 are the vertices of the new edge
    auto f_v2  = f.vertexMod(edge + 2);
    auto of_v2 = of.vertexMod(oe + 2);

    MeshPos pos(f, f_v2);
    MeshPos startPos = pos;
    // loop in the one ring of f_v2
    do {
        pos.nextEdgeAdjacentToV();
        if (pos.adjVertex() == of_v2)
            return false;
    } while (pos != startPos);

    return true;
}

/**
 * @brief Returns the number of adjacent faces to the given edge of the face f.
 *
 * If the given edge is manifold, the returned number will be 1 (if the edge is
 * on border - just one face) or 2 (two adjacent faces on the edge). If the edge
 * is non manifold, the number of faces adjacent to the given face will be
 * counted.
 *
 * This function requires AdjacentFaces component, that must be available and
 * computed before calling this function.
 *
 * @throws vcl::MissingComponentException If the "AdjacentFaces" component is
 * not available on \p f.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: the face containing the edge
 * @param[in] edge: the index of the edge of the face
 * @return the number of adjacent faces to the given edge of the face \p f
 */
template<FaceConcept FaceType>
uint edgeAdjacentFaceCount(const FaceType& f, uint edge)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    EdgeAdjFaceIterator<FaceType, true> begin(f, edge), end;
    uint                                cnt = 0;
    for (auto it = begin; it != end; ++it) {
        ++cnt;
    }

    return cnt;
}

/**
 * @brief Returns the number of edges that are on border (no adjacent faces) on
 * the given face.
 *
 * This function requires AdjacentFaces component, that must be available and
 * computed before calling this function.
 *
 * @throws vcl::MissingComponentException if the "AdjacentFaces" component is
 * not available on \p f.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: The face to check for border edges.
 * @return The number of edges on the border of the face.
 */
template<FaceConcept FaceType>
uint faceOnBorderEdgeCount(const FaceType& f)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    uint cnt = 0;
    for (uint i = 0; i < f.vertexCount(); ++i)
        if (isFaceEdgeOnBorder(f, i))
            cnt++;

    return cnt;
}

/**
 * * @brief Compute the signed dihedral angle between the normals of the given
 * face and its adjacent face on the edge \p e.
 *
 * The angle between the normal is signed according to the concavity/convexity
 * of the dihedral angle: negative if the edge shared between the two faces is
 * concave, positive otherwise. The surface it is assumend to be oriented. It
 * simply use the projection of  the opposite vertex onto the plane of the other
 * one. It does not assume anything on face normals.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f The face for which to compute the dihedral angle on an edge.
 * @param[in] e The index of the edge shared between the two faces.
 * @return The signed dihedral angle between the normals of the given face and
 * its adjacent face on the edge e.
 * @throws vcl::MissingComponentException If the "AdjacentFaces" component is
 * not available on \p f.
 */
template<FaceConcept FaceType>
auto faceDihedralAngleOnEdge(const FaceType& f, uint e)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    /*
     *     v0 ___________ vf1
     *       |\          |
     *       | e\     f1 |
     *       |    \e1    |
     *       |f     \    |
     *       |        \  |
     *       |__________\|
     *    vf0             v1
     */

    assert(f.adjFace(e) != nullptr);
    auto f1 = f.adjFace(e);

    uint e1 = f1.indexOfAdjFace(f);
    assert(e1 != UINT_NULL);

    auto vf0 = f.vertexMod((int) e - 1);
    auto vf1 = f1.vertexMod((int) e1 - 1);

    auto n0 = faceNormal(f);
    auto n1 = faceNormal(f1);

    auto off0 = n0 * vf0.position();
    auto off1 = n1 * vf1.position();

    auto dist01 = off0 - n0 * vf1.position();
    auto dist10 = off1 - n1 * vf0.position();

    auto sign = std::abs(dist01) > std::abs(dist10) ? dist01 : dist10;

    auto angleRad = n0.angle(n1);
    return sign > 0 ? angleRad : -angleRad;
}

/**
 * @brief Detaches the face \p f on the given edge, which consists on updating
 * adjacent faces such that any face that was linking the face \p f won't link
 * it anymore. It manages also non-manifold edges.
 *
 * If the given pair face-edge is on border, nothing is done.
 * If the given pair face-edge is a normal manifold edge, this operation will
 * set nullptr as adjacent face of f (making edge a border) and vice versa on
 * the adjacent face. If the given pair face-edge is a non-manifold edge, the
 * function will "remove" the current face from the ring of faces incident on
 * the edge. The given face f will have the given edge set as a border
 * (nullptr).
 *
 * This function is designed to work with faces that have an available
 * "AdjacentFaces" component. If the component is not available, a
 * MissingComponentException is thrown.
 *
 * @throws vcl::MissingComponentException If the "AdjacentFaces" component is
 * not available on \p f.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: The face to detach on the given edge.
 * @param[in] edge: The index of the edge to detach the face from.
 */
template<FaceConcept FaceType>
void detachAdjacentFacesOnEdge(FaceType f, uint edge)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    FaceType nextFace = f.adjFace(edge);

    // if nextFace == nullptr there is nothing to do
    // the face is already detached on the edge
    if (nextFace != nullptr) {
        FaceType                      prevFace;
        EdgeAdjFaceIterator<FaceType> begin(f, edge), end;
        for (auto it = begin; it != end; ++it) {
            prevFace = *it;
        }

        if (nextFace == prevFace) { // manifold case
            uint en = nextFace.indexOfAdjFace(f);
            assert(en != UINT_NULL);
            nextFace.setAdjFace(en, FaceType::NULL_INDEX);
        }
        else { // non manifold case
            // the prev face does not have to point to f anymore, but to
            // nextFace
            uint pn = prevFace.indexOfAdjFace(f);
            assert(pn != UINT_NULL);
            prevFace.setAdjFace(pn, nextFace);
        }
        f.setAdjFace(edge, FaceType::NULL_INDEX);
    }
}

/**
 * @brief Detaches the given face from all its adjacent vertices and adjacent
 * faces.
 *
 * The detachFace function detaches the given face from all its adjacent
 * vertices and adjacent faces. This means that every vertex and face will no
 * longer link to the face \p f as an adjacent face, and \p f will no longer
 * have any adjacent faces (all their values are set to nullptr). The vertices
 * of the face \p f are unchanged.
 *
 * This function is designed to work with faces that have an available "Adjacent
 * Faces" component. If the component is not available, a
 * MissingComponentException is thrown.
 *
 * @throws MissingComponentException if the adjacent faces component is not
 * available on the face.
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 *
 * @param[in] f: The face to detach from its vertices and adjacent faces.
 */
template<FaceConcept FaceType>
void detachFace(FaceType f) requires comp::HasAdjacentFaces<FaceType>
{
    if (!f.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    using VertexType = vcl::VertexType<FaceType>;

    for (uint e = 0; e < f.vertexCount(); ++e) {
        detachAdjacentFacesOnEdge(f, e);

        // if the vertices have adjacent faces
        if constexpr (comp::HasAdjacentFaces<VertexType>) {
            if (f.vertex(e).isAdjacentFacesAvailable()) {
                VertexType v    = f.vertex(e);
                uint       vpos = v.indexOfAdjFace(f);
                if (vpos != UINT_NULL) {  // may happen if vertex adj faces are
                                          // not initialized / updated
                    v.eraseAdjFace(vpos); // the vertex v has not anymore the
                                          // adjacent face f
                }
            }
        }
    }
}

/**
 * @brief Given the face @p seed, the function returns the vector of faces that
 * are reachable from @p seed through a path of adjacent faces, using a
 * depth-first search approach.
 *
 * Each visited face is tested by @p faceSelector at most once. The returned
 * vector preserves the mutability/constness of @p FaceType (e.g., passing a
 * mutable face returns mutable face proxies, while passing a const face returns
 * const face proxies).
 *
 * @tparam FaceType: the type of the face that satisfies the FaceConcept.
 * @param[in] seed: the face from which to start the search.
 * @param[in] faceSelector: a function that takes a face and returns true if the
 * face is part of the patch, false otherwise.
 *
 * @return The vector of faces that are reachable from @p seed through a path of
 * adjacent faces.
 */
template<FaceConcept FaceType>
std::vector<FaceType> floodFacePatch(FaceType seed, auto&& faceSelector)
    requires comp::HasAdjacentFaces<FaceType>
{
    if (!seed.isAdjacentFacesAvailable()) {
        throw MissingComponentException(
            "Face has no Adjacent Faces component.");
    }

    using IndexType = typename FaceType::IndexType;

    std::vector<FaceType>         faces;
    std::unordered_set<IndexType> visited;
    std::vector<FaceType>         stackFaces;

    if (!seed || !faceSelector(seed))
        return faces;

    visited.insert(seed.index());
    faces.push_back(seed);
    stackFaces.push_back(seed);

    while (!stackFaces.empty()) {
        FaceType fi = stackFaces.back();
        stackFaces.pop_back();

        for (FaceType adjacent : fi.adjFaces()) {
            if (adjacent && visited.insert(adjacent.index()).second) {
                if (faceSelector(adjacent)) {
                    faces.push_back(adjacent);
                    stackFaces.push_back(adjacent);
                }
            }
        }
    }

    return faces;
}

/**
 * @brief Computes which vertices of a mesh must be duplicated so that the face
 * wedges sharing a vertex have compatible attributes.
 *
 * For each face wedge `(f, w)`, the function queries the attribute of the
 * wedge with @p wedgeAttrGetter `(f.index(), w)`. The wedges of each vertex are
 * grouped: a wedge joins the first group whose first attribute is compatible
 * with its own (according to @p isCompatible), otherwise it starts a new
 * group. The largest group keeps the vertex, so that the fewest wedges are
 * reassigned, and each other group needs a duplicate of the vertex.
 *
 * The mesh is not modified: the result can be applied to the mesh with
 * duplicateVertices(), or used to export the mesh with duplicated vertices
 * (e.g. with appendDuplicateVertexPositionsToBuffer()).
 *
 * Null vertex references are ignored.
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam WedgeAttrGetter: Callable `attr(IndexType<MeshType> faceIdx, uint
 * wedgeIdx)` returning the attribute of a face wedge.
 * @tparam CompatibilityPred: Callable `bool(const Attr&, const Attr&)`
 * returning `true` if two wedge attributes can share the same vertex (e.g.
 * `std::equal_to<>()`). It does not need to be transitive: a wedge is compared
 * only with the first attribute of each group.
 *
 * @param[in] mesh: The input mesh.
 * @param[in] wedgeAttrGetter: Returns the attribute of a face wedge.
 * @param[in] isCompatible: Tells whether two attributes can share a vertex.
 * @param[out] vertWedgeMap: For each vertex, the pair face/wedge index of the
 * first wedge of the group that keeps the vertex (it allows to read the
 * attribute of the vertex); `{NULL_INDEX, UINT_NULL}` for unreferenced
 * vertices.
 * @param[out] vertsToDuplicate: For each vertex to add, the index of the vertex
 * that it duplicates.
 * @param[out] facesToReassign: For each vertex to add, the list of pairs
 * face/wedge index that must reference it.
 * @return The number of vertices to add.
 *
 * @ingroup algorithms_mesh
 */
template<
    FaceMeshConcept MeshType,
    typename WedgeAttrGetter,
    typename CompatibilityPred,
    typename VertWedgeMap,
    typename VertsToDuplicate,
    typename FacesToReassign>
IndexType<MeshType> verticesToDuplicateByWedgeAttribute(
    const MeshType&     mesh,
    WedgeAttrGetter&&   wedgeAttrGetter,
    CompatibilityPred&& isCompatible,
    VertWedgeMap&       vertWedgeMap,
    VertsToDuplicate&   vertsToDuplicate,
    FacesToReassign&    facesToReassign)
{
    using IdxType  = IndexType<MeshType>;
    using AttrType = std::remove_cvref_t<
        std::invoke_result_t<WedgeAttrGetter&, IdxType, uint>>;

    // wedges of a vertex that can share it: the attribute of the first wedge,
    // which the next wedges are compared with, and the pairs face/wedge index
    struct WedgeGroup
    {
        AttrType                            attr;
        std::list<std::pair<IdxType, uint>> wedges;
    };

    std::vector<std::vector<WedgeGroup>> groups(mesh.vertexContainerSize());

    for (const auto& f : mesh.faces()) {
        for (uint w = 0; w < f.vertexCount(); ++w) {
            const IdxType vi = f.vertexIndex(w);
            if (vi == MeshType::NULL_INDEX)
                continue;

            AttrType attr    = wedgeAttrGetter(f.index(), w);
            auto&    vGroups = groups[vi];
            auto     it      = std::find_if(
                vGroups.begin(), vGroups.end(), [&](const WedgeGroup& g) {
                    return isCompatible(g.attr, attr);
                });
            if (it == vGroups.end()) {
                vGroups.push_back({std::move(attr), {}});
                it = vGroups.end() - 1;
            }
            it->wedges.emplace_back(f.index(), w);
        }
    }

    vertWedgeMap.resize(mesh.vertexContainerSize());
    vertsToDuplicate.clear();
    facesToReassign.clear();

    IdxType count = 0;
    for (IdxType vi = 0; auto& vGroups : groups) {
        if (vGroups.empty()) { // unreferenced vertex
            vertWedgeMap[vi] = {MeshType::NULL_INDEX, UINT_NULL};
        }
        else {
            // the largest group keeps the vertex
            auto keep = std::max_element(
                vGroups.begin(),
                vGroups.end(),
                [](const WedgeGroup& a, const WedgeGroup& b) {
                    return a.wedges.size() < b.wedges.size();
                });
            vertWedgeMap[vi] = keep->wedges.front();
            for (auto it = vGroups.begin(); it != vGroups.end(); ++it) {
                if (it != keep) {
                    vertsToDuplicate.push_back(vi);
                    facesToReassign.push_back(std::move(it->wedges));
                    ++count;
                }
            }
        }
        ++vi;
    }
    return count;
}

/**
 * @brief This function counts the number of vertices that must be duplicated in
 * a mesh to have a unique texcoord per vertex, by checking the texcoords of the
 * wedges of the mesh faces.
 *
 * Two wedges can share a vertex if they have the same texcoord and their faces
 * have the same material index (if the mesh has per-face material indices). It
 * is verticesToDuplicateByWedgeAttribute() with this attribute and equality as
 * the compatibility predicate: see that function for the meaning of the
 * outputs.
 *
 * @param[in] mesh: The input mesh. It must satisfy the FaceMeshConcept and must
 * have per-face wedge texcoords.
 * @param[out] vertWedgeMap: A vector that tells, for each vertex, the pair
 * face/wedge index in the face that must be kept for the vertex (it allows to
 * index the texcoords of the vertex).
 * @param[out] vertsToDuplicate: a list of vertices that must be duplicated
 * (each element of the list is the index of the vertex to duplicate).
 * @param[out] facesToReassign: a list of lists of pairs face/wedge index in the
 * face that must be reassigned to the duplicated vertices (each list of pairs
 * is the list of faces that must be reassigned to the corresponding duplicated
 * vertex). The list contains a list for each vertex to duplicate.
 * @return The number of vertices that must be duplicated.
 *
 * @ingroup algorithms_mesh
 */
template<
    FaceMeshConcept MeshType,
    typename VertWedgeMap,
    typename VertsToDuplicate,
    typename FacesToReassign>
auto verticesToDuplicateByWedgeTexCoordsCount(
    const MeshType&   mesh,
    VertWedgeMap&     vertWedgeMap,
    VertsToDuplicate& vertsToDuplicate,
    FacesToReassign&  facesToReassign)
{
    using WedgeTexCoordType = TexCoordType<WedgeType<FaceType<MeshType>>>;

    vcl::requireFaceWedgeTexCoords(mesh);

    bool hasMaterials = false;
    if constexpr (HasFaceMaterialIndex<MeshType>) {
        hasMaterials = mesh.isFaceMaterialIndexAvailable();
    }

    // the texcoord of the wedge and the material index of its face
    auto wedgeTexCoordAndMaterial = [&](IndexType<MeshType> fi, uint wi) {
        const auto& f      = mesh.face(fi);
        uint        matIdx = 0;
        if constexpr (HasFaceMaterialIndex<MeshType>) {
            if (hasMaterials) {
                matIdx = f.materialIndex();
            }
        }
        return std::pair<WedgeTexCoordType, uint>(
            f.wedge(wi).texCoord(), matIdx);
    };

    return verticesToDuplicateByWedgeAttribute(
        mesh,
        wedgeTexCoordAndMaterial,
        std::equal_to<>(),
        vertWedgeMap,
        vertsToDuplicate,
        facesToReassign);
}

template<FaceMeshConcept MeshType>
auto verticesToDuplicateByWedgeTexCoordsCount(const MeshType& mesh)
{
    using IndexType = typename MeshType::IndexType;
    std::vector<std::pair<IndexType, uint>>          vertWedgeMap;
    std::list<IndexType>                             vertsToDuplicate;
    std::list<std::list<std::pair<IndexType, uint>>> facesToReassign;
    return verticesToDuplicateByWedgeTexCoordsCount(
        mesh, vertWedgeMap, vertsToDuplicate, facesToReassign);
}

/**
 * @brief Adds to the mesh the vertices to duplicate computed by
 * verticesToDuplicateByWedgeAttribute(), and makes the given face wedges
 * reference them.
 *
 * The k-th added vertex is a copy of the vertex `vertsToDuplicate[k]` (all its
 * components except the references, see `importFrom()`), and each pair
 * face/wedge index of `facesToReassign[k]` is set to reference it. The vertices
 * are added at the end of the vertex container, in the order of
 * @p vertsToDuplicate.
 *
 * Vertex and face adjacencies (if present) are not updated.
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 *
 * @param[in,out] mesh: The mesh to which the vertices are added.
 * @param[in] vertsToDuplicate: For each vertex to add, the index of the vertex
 * that it duplicates.
 * @param[in] facesToReassign: For each vertex to add, the list of pairs
 * face/wedge index that must reference it.
 *
 * @ingroup algorithms_mesh
 */
template<
    FaceMeshConcept MeshType,
    typename VertsToDuplicate,
    typename FacesToReassign>
void duplicateVertices(
    MeshType&               mesh,
    const VertsToDuplicate& vertsToDuplicate,
    const FacesToReassign&  facesToReassign)
{
    using IdxType = IndexType<MeshType>;

    assert(vertsToDuplicate.size() == facesToReassign.size());
    if (vertsToDuplicate.empty())
        return;

    IdxType vi    = mesh.addVertices(vertsToDuplicate.size());
    auto    faces = facesToReassign.begin();
    for (IdxType orig : vertsToDuplicate) {
        mesh.vertex(vi).importFrom(mesh.vertex(orig), false);
        for (const auto& [fi, wi] : *faces)
            mesh.face(fi).setVertex(wi, vi);
        ++faces;
        ++vi;
    }
}

/**
 * @brief Splits the vertices of a mesh whose face wedges have incompatible
 * attributes, and assigns the attribute to each (original or added) vertex.
 *
 * The vertices to duplicate are computed by
 * verticesToDuplicateByWedgeAttribute(), which tells how the wedges of a
 * vertex are grouped and which group keeps the vertex, and they are added by
 * duplicateVertices(). Each referenced vertex and each added vertex gets, with
 * @p assignToVertex, the attribute of the first wedge of its group.
 *
 * Unreferenced vertices are left untouched, and vertex and face adjacencies
 * (if present) are not updated.
 *
 * @tparam MeshType: The type of the mesh. Must satisfy FaceMeshConcept.
 * @tparam WedgeAttrGetter: Callable `attr(IndexType<MeshType> faceIdx, uint
 * wedgeIdx)` returning the attribute of a face wedge.
 * @tparam CompatibilityPred: Callable `bool(const Attr&, const Attr&)`
 * returning `true` if two wedge attributes can share the same vertex.
 * @tparam VertexAssigner: Callable `void(VertexProxy, const Attr&)` assigning
 * the attribute to a vertex.
 *
 * @param[in,out] mesh: The mesh whose vertices may be split.
 * @param[in] wedgeAttrGetter: Returns the attribute of a face wedge.
 * @param[in] isCompatible: Tells whether two attributes can share a vertex.
 * @param[in] assignToVertex: Writes the attribute to a vertex.
 * @return The number of added vertices.
 *
 * @ingroup algorithms_mesh
 */
template<
    FaceMeshConcept MeshType,
    typename WedgeAttrGetter,
    typename CompatibilityPred,
    typename VertexAssigner>
IndexType<MeshType> splitVerticesByWedgeAttribute(
    MeshType&           mesh,
    WedgeAttrGetter&&   wedgeAttrGetter,
    CompatibilityPred&& isCompatible,
    VertexAssigner&&    assignToVertex)
{
    using IdxType  = IndexType<MeshType>;
    using AttrType = std::remove_cvref_t<
        std::invoke_result_t<WedgeAttrGetter&, IdxType, uint>>;

    std::vector<std::pair<IdxType, uint>>          vertWedgeMap;
    std::list<IdxType>                             vertsToDuplicate;
    std::list<std::list<std::pair<IdxType, uint>>> facesToReassign;

    const IdxType count = verticesToDuplicateByWedgeAttribute(
        mesh,
        wedgeAttrGetter,
        isCompatible,
        vertWedgeMap,
        vertsToDuplicate,
        facesToReassign);

    // read the attributes of the vertices to add before modifying the mesh
    std::vector<AttrType> addedAttrs;
    addedAttrs.reserve(count);
    for (const auto& wedges : facesToReassign) {
        const auto& [fi, wi] = wedges.front();
        addedAttrs.push_back(wedgeAttrGetter(fi, wi));
    }

    for (IdxType vi = 0; const auto& [fi, wi] : vertWedgeMap) {
        if (fi != MeshType::NULL_INDEX)
            assignToVertex(mesh.vertex(vi), wedgeAttrGetter(fi, wi));
        ++vi;
    }

    const IdxType firstAdded = mesh.vertexContainerSize();
    duplicateVertices(mesh, vertsToDuplicate, facesToReassign);
    for (IdxType vi = firstAdded; const AttrType& attr : addedAttrs) {
        assignToVertex(mesh.vertex(vi), attr);
        ++vi;
    }

    return count;
}

} // namespace vcl

#endif // VCL_ALGORITHMS_MESH_FACE_TOPOLOGY_H
