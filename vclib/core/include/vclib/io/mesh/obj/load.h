// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_OBJ_LOAD_H
#define VCL_IO_MESH_OBJ_LOAD_H

#include "material.h"

#include <vclib/io/file_info.h>
#include <vclib/io/image/load.h>
#include <vclib/io/mesh/settings.h>
#include <vclib/io/read.h>

#include <vclib/algorithms/mesh.h>
#include <vclib/space/complex.h>
#include <vclib/space/core.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <map>

namespace vcl {

namespace detail {

/**
 * @brief Reads and tokenizes the next line of an obj or mtl file that is not
 * empty and is not a comment, without the comment at its end.
 *
 * A comment starts at any #, except in the lines with the name of a material or
 * of a file: the name is the whole rest of the line, because it may have a #
 * (e.g. `Material #25`).
 *
 * @param[in] stream: the stream to read from.
 * @return the tokens of the line, none if the stream ends before it is found.
 */
inline Tokenizer readNextObjLine(std::istream& stream)
{
    const std::vector<char> separators = {' ', '\t'};

    auto hasNameFn = [](const std::string& header) {
        return header == "newmtl" || header == "usemtl" || header == "mtllib" ||
               header == "bump" || header.starts_with("map_");
    };

    Tokenizer tokens;
    do {
        const std::string line    = readNextNonEmptyLineNoThrow(stream);
        const std::size_t comment = line.find('#');

        tokens = Tokenizer(line, separators);
        if (comment != std::string::npos && !hasNameFn(tokens[0]))
            tokens = Tokenizer(line.substr(0, comment), separators);
    } while (stream && tokens.size() == 0);
    return tokens;
}

inline void loadObjMaterials(
    std::map<std::string, ObjMaterial>& materialMap,
    std::istream&                       stream)
{
    std::string matName;
    ObjMaterial mat;

    auto isNumberFn = [](const std::string& str) {
        char* end = nullptr;
        std::strtod(str.c_str(), &end);
        return end != str.c_str() && *end == '\0';
    };

    // the name of the texture comes after the options, and may have spaces
    auto readTextureNameFn = [&](const Tokenizer& tokens, auto& token) {
        // ignore the options: they have one value, except -mm (two) and -o, -s,
        // -t (from one to three numbers)
        while (token != tokens.end() && token->starts_with('-')) {
            const std::string& option = *token++;

            const bool upTo3 =
                option == "-o" || option == "-s" || option == "-t";
            const uint maxValues = upTo3 ? 3 : (option == "-mm" ? 2 : 1);

            for (uint i = 0; i < maxValues && token != tokens.end(); ++i) {
                if (upTo3 && !isNumberFn(*token))
                    break;
                ++token;
            }
        }
        std::string name = tokens.joinFrom(token);
        // replace backslashes with slashes - windows compatibility
        std::ranges::replace(name, '\\', '/');
        return name;
    };

    do {
        Tokenizer tokens = readNextObjLine(stream);
        if (stream) {
            // counter for texture images, used when mesh has no texture files
            uint                nt     = 0;
            Tokenizer::iterator token  = tokens.begin();
            std::string         header = *token++;
            if (header == "newmtl") {
                if (!matName.empty())
                    materialMap[matName] = mat;
                mat         = ObjMaterial();
                matName     = tokens.joinFrom(token);
                mat.matName = matName;
            }
            if (header == "Ka") {
                if (tokens.size() >= 4) {
                    if (*token != "spectral" && *token != "xyz") {
                        mat.Ka.x() = io::readFloat<float>(token);
                        mat.Ka.y() = io::readFloat<float>(token);
                        mat.Ka.z() = io::readFloat<float>(token);
                    }
                }
            }
            if (header == "Kd") {
                if (tokens.size() >= 4) {
                    if (*token != "spectral" && *token != "xyz") {
                        mat.Kd.x() = io::readFloat<float>(token);
                        mat.Kd.y() = io::readFloat<float>(token);
                        mat.Kd.z() = io::readFloat<float>(token);
                    }
                }
            }
            if (header == "Ks") {
                if (tokens.size() >= 4) {
                    if (*token != "spectral" && *token != "xyz") {
                        mat.Ks.x() = io::readFloat<float>(token);
                        mat.Ks.y() = io::readFloat<float>(token);
                        mat.Ks.z() = io::readFloat<float>(token);
                    }
                }
            }
            if (header == "Ke") {
                if (tokens.size() >= 4) {
                    if (*token != "spectral" && *token != "xyz") {
                        mat.Ke.x() = io::readFloat<float>(token);
                        mat.Ke.y() = io::readFloat<float>(token);
                        mat.Ke.z() = io::readFloat<float>(token);
                    }
                }
            }
            if (header == "d") {
                if ((*token)[0] == '-')
                    token++;
                mat.d = io::readFloat<float>(token);
            }
            if (header == "Tr") {
                if ((*token)[0] == '-')
                    token++;
                mat.d = 1 - io::readFloat<float>(token);
            }
            if (header == "Ns") {
                mat.Ns = io::readFloat<float>(token);
            }
            if (header == "illum") {
                mat.illum = io::readFloat<int>(token);
            }
            if (header == "map_Kd") {
                mat.map_Kd = readTextureNameFn(tokens, token);
            }
            if (header == "map_Ke") {
                mat.map_Ke = readTextureNameFn(tokens, token);
            }
            if (header == "map_bump" || header == "bump") {
                mat.map_bump = readTextureNameFn(tokens, token);
            }
        }
    } while (stream);
    if (!matName.empty())
        materialMap[matName] = mat;
}

template<MeshConcept MeshType>
void loadObjMaterials(
    std::map<std::string, ObjMaterial>& materialMap,
    MeshType&                           mesh,
    std::istream&                       stream,
    MeshInfo&                           loadedInfo,
    const LoadSettings&                 settings,
    const std::string&                  mtlFolder = "")
{
    // the materials defined by this file only
    std::map<std::string, ObjMaterial> fileMaterials;
    loadObjMaterials(fileMaterials, stream);

    for (auto& [matName, mat] : fileMaterials) {
        // the textures are relative to the folder of the material file, while
        // the paths of the mesh are relative to the folder of the obj file
        for (std::string* map : {&mat.map_Kd, &mat.map_Ke, &mat.map_bump})
            *map = FileInfo::resolvePath(mtlFolder, *map);

        auto it = materialMap.find(matName);
        if (it != materialMap.end()) {
            mat.matId = it->second.matId;
            // already loaded: the material file with the name of the obj file
            // is loaded by default, and also when a mtllib names it
            if (mat == it->second)
                continue;
        }
        if constexpr (HasMaterials<MeshType>) {
            loadedInfo.setMaterials();
            Material m = mat.toMaterial();
            mat.matId  = static_cast<ushort>(mesh.materialCount());
            mesh.pushMaterial(m);
        }
        materialMap[matName] = mat;
    }
}

template<MeshConcept MeshType>
void loadObjMaterials(
    std::map<std::string, ObjMaterial>& materialMap,
    MeshType&                           mesh,
    const std::string&                  objFolder,
    const std::string&                  mtllib,
    MeshInfo&                           loadedInfo,
    const LoadSettings&                 settings)
{
    std::ifstream file =
        openInputFileStream(FileInfo::resolvePath(objFolder, mtllib));

    // folder of the material file relative to the one of the obj file, empty
    // if they are the same (also when mtllib is e.g. "./file.mtl")
    const std::string mtlFolder = FileInfo::pathWithoutFileName(
        std::filesystem::path(mtllib).lexically_normal().generic_string());

    loadObjMaterials(materialMap, mesh, file, loadedInfo, settings, mtlFolder);
}

template<MeshConcept MeshType>
void readObjVertex(
    MeshType&            m,
    Tokenizer::iterator& token,
    MeshInfo&            loadedInfo,
    const Tokenizer&     tokens,
    const LoadSettings&  settings)
{
    uint vid = m.addVertex();
    for (uint i = 0; i < 3; ++i) {
        m.vertex(vid).position()[i] = io::readDouble<double>(token);
    }
    if constexpr (HasVertexColor<MeshType>) {
        if (vid == 0) {
            // if the file stores the vertex color in the non-standard way
            // (color values after the positions)
            if (tokens.size() > 6) {
                if (settings.enableOptionalComponents) {
                    enableIfVertexColorOptional(m);
                    loadedInfo.setVertexColor();
                }
                else {
                    if (m.isVertexColorAvailable())
                        loadedInfo.setVertexColor();
                }
            }
        }
        if (loadedInfo.hasVertexColor()) {
            // the file has the nonstandard way to store vertex colors, after
            // the positions...
            if (tokens.size() > 6) {
                m.vertex(vid).color().setRedF(io::readFloat<float>(token));
                m.vertex(vid).color().setGreenF(io::readFloat<float>(token));
                m.vertex(vid).color().setBlueF(io::readFloat<float>(token));
            }
        }
    }
}

template<FaceMeshConcept MeshType>
void readObjFace(
    MeshType&                     m,
    MeshInfo&                     loadedInfo,
    const Tokenizer&              tokens,
    const std::vector<Point3d>&   normals,
    const std::vector<TexCoordd>& wedgeTexCoords,
    const ObjMaterial&            currentMaterial,
    const LoadSettings&           settings)
{
    using FaceType = FaceType<MeshType>;

    std::vector<uint> vids;
    std::vector<uint> wids;
    std::vector<uint> nids;

    loadedInfo.updateMeshType(tokens.size() - 1);

    // actual read - load vertex indices and texcoords indices, if present
    Tokenizer::iterator token = tokens.begin();
    ++token;
    vids.resize(tokens.size() - 1);
    wids.reserve(tokens.size() - 1);
    nids.reserve(tokens.size() - 1);
    for (uint i = 0; i < tokens.size() - 1; ++i) {
        Tokenizer subt(*token, '/', false);
        auto      t = subt.begin();
        vids[i]     = io::readUInt<uint>(t) - 1;
        if (subt.size() > 1) {
            if (!t->empty()) {
                wids.push_back(io::readUInt<uint>(t) - 1);
            }
            if (subt.size() > 2) {
                if (!t->empty()) {
                    nids.push_back(io::readUInt<uint>(t) - 1);
                }
            }
        }
        ++token;
    }

    // add the face
    uint     fid = m.addFace();
    FaceType f   = m.face(fid);

    // check if we need to split the face we read into triangles
    bool splitFace = false;
    // we have a polygonal mesh, no need to split
    if constexpr (FaceType::VERTEX_COUNT < 0) {
        // need to resize to the right number of verts
        f.resizeVertices(tokens.size() - 1);
    }
    else if (FaceType::VERTEX_COUNT != tokens.size() - 1) {
        // we have faces with static sizes (triangles), but we are loading faces
        // with number of verts > 3. Need to split the face we are loading in n
        // faces!
        splitFace = true;
    }

    // create the face in the mesh, for now we manage only vertex indices
    if (!splitFace) { // no need to split face case
        for (uint i = 0; i < vids.size(); ++i) {
            if (vids[i] >= m.vertexCount()) {
                throw MalformedFileException(
                    "Bad vertex index for face " + std::to_string(fid));
            }
            f.setVertex(i, vids[i]);
        }
    }
    else { // split needed
        addTriangleFacesFromPolygon(m, f, vids);
    }

    // material
    if constexpr (HasFaceMaterialIndex<MeshType>) {
        if (currentMaterial.matId != USHORT_NULL &&
            !loadedInfo.hasFaceMaterialIndex()) {
            if (settings.enableOptionalComponents) {
                enableIfFaceMaterialIndexOptional(m);
                loadedInfo.setFaceMaterialIndex();
            }
            else {
                if (m.isFaceMaterialIndexAvailable()) {
                    loadedInfo.setFaceMaterialIndex();
                }
            }
        }
        if (loadedInfo.hasFaceMaterialIndex()) {
            if (!splitFace) {
                f.materialIndex() = currentMaterial.matId;
            }
            else {
                for (uint ff = fid; ff < m.faceCount(); ++ff) {
                    FaceType f        = m.face(ff);
                    f.materialIndex() = currentMaterial.matId;
                }
            }
        }
    }

    // vertex normals
    if constexpr (HasVertexNormal<MeshType>) {
        using NST = typename VertexType<MeshType>::NormalType::ScalarType;
        // first, need to check if I can store vertex normals in the mesh
        if (fid == 0) {
            // if the current face has the right number of normals, we assume
            // that we can load vertex normals
            if (nids.size() == vids.size()) {
                if (settings.enableOptionalComponents) {
                    enableIfVertexNormalOptional(m);
                    loadedInfo.setVertexNormal();
                }
                else {
                    if (m.isVertexNormalAvailable()) {
                        loadedInfo.setVertexNormal();
                    }
                }
            }
        }
        if (loadedInfo.hasVertexNormal()) {
            if (nids.size() == vids.size()) {
                for (uint i = 0; i < nids.size(); ++i) {
                    if (nids[i] >= normals.size()) {
                        throw MalformedFileException(
                            "Bad normal index for face " + std::to_string(fid));
                    }
                    m.vertex(vids[i]).normal() = normals[nids[i]].cast<NST>();
                }
            }
        }
    }

    // wedge texcoords
    if constexpr (HasFaceWedgeTexCoords<MeshType>) {
        using WTCST = TexCoordType<WedgeType<FaceType>>::ScalarType;
        // first, need to check if I can store wedge texcoords in the mesh
        if (fid == 0) {
            // if the current face has the right number of wedge texcoords, we
            // assume that we can load wedge texcoords
            if (wids.size() == vids.size()) {
                if (settings.enableOptionalComponents) {
                    enableIfFaceWedgeTexCoordsOptional(m);
                    loadedInfo.setFaceWedgeTexCoords();
                }
                else {
                    if (m.isFaceWedgeTexCoordsAvailable()) {
                        loadedInfo.setFaceWedgeTexCoords();
                    }
                }
            }
        }
        if (loadedInfo.hasFaceWedgeTexCoords()) {
            if (wids.size() == vids.size()) {
                if (!splitFace) { // there wasn't a triangulation of the face
                    // it is safe to assign each wedge texcoord to its position
                    // in the face
                    for (uint i = 0; i < wids.size(); ++i) {
                        if (wids[i] >= wedgeTexCoords.size()) {
                            throw MalformedFileException(
                                "Bad texcoord index for face " +
                                std::to_string(fid));
                        }
                        f.wedge(i).texCoord() =
                            wedgeTexCoords[wids[i]].cast<WTCST>();
                    }
                }
                else {
                    // take read texcoords and map them in the triangulated
                    // faces for each face of the triangulation of the polygon
                    for (uint ff = fid; ff < m.faceCount(); ++ff) {
                        FaceType f = m.face(ff);
                        // for each vertex of the face
                        for (uint i = 0; i < f.vertexCount(); ++i) {
                            uint vid = f.vertexIndex(i);
                            // find the position of the vertex in the vids array
                            auto it = std::find(vids.begin(), vids.end(), vid);
                            assert(it != vids.end());
                            uint pos = it - vids.begin();
                            // check that the texcoord id is valid
                            if (wids[pos] >= wedgeTexCoords.size()) {
                                throw MalformedFileException(
                                    "Bad texcoord index for face " +
                                    std::to_string(fid));
                            }
                            // set the wedge texcoord in the same position of
                            // the vertex
                            f.wedge(i).texCoord() =
                                wedgeTexCoords[wids[pos]].cast<WTCST>();
                        }
                    }
                }
            }
        }
    }
}

template<EdgeMeshConcept MeshType>
void readObjEdge(
    MeshType&           m,
    MeshInfo&           loadedInfo,
    const Tokenizer&    tokens,
    const ObjMaterial&  currentMaterial,
    const LoadSettings& settings)
{
    // add the edge
    uint eid = m.addEdge();
    auto e   = m.edge(eid);

    // actual read - load vertex indices
    Tokenizer::iterator token = tokens.begin();
    ++token;
    uint vid1 = io::readUInt<uint>(token) - 1;
    uint vid2 = io::readUInt<uint>(token) - 1;
    e.setVertices(vid1, vid2);
}

/**
 * @brief Actual implementation of loading an obj from a stream or a file.
 *
 * @param[in] m: The mesh to fill with the data read from the file.
 * @param[in] inputObjStream: The stream from which to read the obj file.
 * @param[in] inputMtlStreams: A vector of streams from which to read the mtl
 * files. It is used if the list of material files are known before reading the
 * obj file.
 * @param[out] loadedInfo: The info about the loaded mesh.
 * @param[in] filename: The name of the file from which the obj is read. It is
 * used to find the material files if they are not known before reading the obj
 * file.
 * @param[in] ignoreMtlLib: If true, the material files are not loaded when a
 * `mtllib` keyword is read in the obj file. It is used when the material files
 * are known before reading the obj file, and they are passed trough the
 * inputMtlStreams parameter.
 * @param[in] log: The logger to use to log messages.
 * @param[in] settings: settings for loading the file/stream.
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void loadObj(
    MeshType&                         m,
    std::istream&                     inputObjStream,
    const std::vector<std::istream*>& inputMtlStreams,
    MeshInfo&                         loadedInfo,
    const std::string&                filename     = "",
    bool                              ignoreMtlLib = false,
    const LoadSettings&               settings     = LoadSettings(),
    LogType&                          log          = nullLogger)
{
    loadedInfo.clear();

    // save array of normals, that are stored later
    std::vector<Point3d> normals;

    // save array of texcoords, that are stored later (into wedges when loading
    // faces or into vertices as a fallback)
    std::vector<TexCoordd> texCoords;

    // map of materials loaded
    std::map<std::string, detail::ObjMaterial> materialMap;

    // load materials from the material files, if any
    for (auto* stream : inputMtlStreams) {
        detail::loadObjMaterials(materialMap, m, *stream, loadedInfo, settings);
    }

    // the current material, set by 'usemtl'
    detail::ObjMaterial currentMaterial;

    const std::string objFolder = FileInfo::pathWithoutFileName(filename);

    if constexpr (HasMaterials<MeshType>) {
        m.meshBasePath() = objFolder;
    }

    if constexpr (HasName<MeshType>) {
        m.name() = FileInfo::fileNameWithoutExtension(filename);
    }

    inputObjStream.seekg(0, inputObjStream.end);
    std::size_t fsize = inputObjStream.tellg();
    inputObjStream.seekg(0, inputObjStream.beg);
    log.startProgress("Loading OBJ file", fsize);

    // cycle that reads line by line
    do {
        Tokenizer tokens = detail::readNextObjLine(inputObjStream);
        if (inputObjStream) {
            Tokenizer::iterator token  = tokens.begin();
            std::string         header = *token++;
            if (header == "mtllib" && !ignoreMtlLib) { // material file
                // we load the material files if they are not ignored: the line
                // has the name of a file, that may have spaces, or the names
                // of several files
                std::vector<std::string> mtllibs = {tokens.joinFrom(token)};
                if (!std::filesystem::exists(
                        FileInfo::resolvePath(objFolder, mtllibs.front()))) {
                    mtllibs.assign(token, tokens.end());
                }
                for (const std::string& mtllib : mtllibs) {
                    try {
                        detail::loadObjMaterials(
                            materialMap,
                            m,
                            objFolder,
                            mtllib,
                            loadedInfo,
                            settings);
                    }
                    catch (CannotOpenFileException) {
                        log.log(
                            LogType::WARNING_LOG,
                            "Cannot open material file " +
                                FileInfo::resolvePath(objFolder, mtllib));
                    }
                }
            }
            // use a new material - change currentMaterial
            if (header == "usemtl") {
                std::string matname = tokens.joinFrom(token);
                auto        it      = materialMap.find(matname);
                if (it != materialMap.end()) {
                    currentMaterial = it->second;
                }
                else { // material not found - warning
                    log.log(
                        LogType::WARNING_LOG,
                        "Material " + matname + " not found.");
                }
            }
            // read vertex (and for some non-standard obj files, also vertex
            // color)
            if (header == "v") {
                loadedInfo.setVertices();
                loadedInfo.setVertexPosition();
                detail::readObjVertex(m, token, loadedInfo, tokens, settings);
            }
            // read normals and save them in the vector of normasl, we will
            // store them in the mesh later
            if (header == "vn") {
                if constexpr (HasVertexNormal<MeshType>) {
                    Point3d n;
                    for (uint i = 0; i < 3; ++i) {
                        n[i] = io::readDouble<double>(token);
                    }
                    normals.push_back(n);
                }
            }
            // read texcoords and save them in the vector of texcoords, we will
            // store them in the mesh later
            if (header == "vt") {
                if constexpr (
                    HasVertexTexCoord<MeshType> ||
                    HasFaceWedgeTexCoords<MeshType>) {
                    // save the texcoord for later
                    TexCoordd tf;
                    for (uint i = 0; i < 2; ++i) {
                        tf[i] = io::readDouble<double>(token);
                    }
                    texCoords.push_back(tf);
                }
            }
            // read faces and manage:
            // - color
            // - eventual texcoords
            // - possibility to split polygonal face into several triangles
            if (header == "f") {
                loadedInfo.setFaces();
                loadedInfo.setFaceVertexReferences();
                if constexpr (HasFaces<MeshType>) {
                    detail::readObjFace(
                        m,
                        loadedInfo,
                        tokens,
                        normals,
                        texCoords,
                        currentMaterial,
                        settings);
                }
            }
            // read edges and manage their color
            if (header == "l") {
                loadedInfo.setEdges();
                loadedInfo.setEdgeVertexReferences();
                if constexpr (HasEdges<MeshType>) {
                    detail::readObjEdge(
                        m, loadedInfo, tokens, currentMaterial, settings);
                }
            }
            log.progress(inputObjStream.tellg());
        }
    } while (inputObjStream);

    if constexpr (HasVertexNormal<MeshType>) {
        using NormalType = typename VertexType<MeshType>::NormalType;
        using NST        = typename NormalType::ScalarType;
        // if we have not yet set vertex normals, try to set them now
        if (!loadedInfo.hasVertexNormal()) {
            if (normals.size() == m.vertexCount()) {
                if (settings.enableOptionalComponents) {
                    enableIfVertexNormalOptional(m);
                    loadedInfo.setVertexNormal();
                }
                else {
                    if (m.isVertexNormalAvailable())
                        loadedInfo.setVertexNormal();
                }

                if (loadedInfo.hasVertexNormal()) {
                    for (uint i = 0; const auto& n : normals) {
                        m.vertex(i).normal() = n.template cast<NST>();
                        ++i;
                    }
                }
            }
        }
    }

    if constexpr (HasVertexTexCoord<MeshType>) {
        if (!loadedInfo.hasFaceWedgeTexCoords()) {
            if (texCoords.size() == m.vertexCount()) {
                // load texcoords into vertices only if there are no wedge
                if (settings.enableOptionalComponents) {
                    enableIfVertexTexCoordOptional(m);
                    loadedInfo.setVertexTexCoord();
                }
                else {
                    if (m.isVertexTexCoordAvailable())
                        loadedInfo.setVertexTexCoord();
                }
                if (loadedInfo.hasVertexTexCoord()) {
                    using TCT =
                        typename VertexType<MeshType>::TexCoordType::ScalarType;
                    for (uint i = 0; i < m.vertexCount(); ++i) {
                        m.vertex(i).texCoord() =
                            texCoords[i].template cast<TCT>();
                    }
                }

                // material index
                if constexpr (
                    HasMaterials<MeshType> &&
                    HasVertexMaterialIndex<MeshType>) {
                    if (m.materialCount() > 0) {
                        if (settings.enableOptionalComponents) {
                            enableIfVertexMaterialIndexOptional(m);
                            loadedInfo.setVertexMaterialIndex();
                        }
                        else {
                            if (m.isVertexMaterialIndexAvailable())
                                loadedInfo.setVertexMaterialIndex();
                        }
                        if (loadedInfo.hasVertexMaterialIndex()) {
                            for (uint i = 0; i < m.vertexCount(); ++i) {
                                // assign the first material to all vertices
                                m.vertex(i).materialIndex() = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    if constexpr (HasMaterials<MeshType>) {
        if (settings.loadExternalTextureImages()) {
            using enum Material::TextureType;
            loadTextureImages(m, m.meshBasePath(), {BASE_COLOR, EMISSIVE}, log);
        }
    }

    log.endProgress();
}

} // namespace detail

/**
 * @brief Loads from the given input obj stream and puts the content into the
 * mesh m.
 *
 * The function will fill all the components read into the stream that can be
 * filled into the mesh. If the enableOprionalComponents argument is enabled,
 * some eventual optional components of the mesh that were not enabled and that
 * can be loaded from the stream, will be enabled before loading the stream.
 *
 * The info about what elements and components have been loaded from the stream
 * will be stored into the loadedInfo argument.
 *
 * In case of materials used in the obj stream that were not found in the
 * material streams, a warning will be logged in the log argument.
 *
 * @tparam MeshType The type of mesh to load. It must satisfy the MeshConcept.
 * @tparam LogType The type of logger to use. It must satisfy the LoggerConcept.
 *
 * @param[in] m: the mesh to fill
 * @param[in] inputObjStream: the stream to read from
 * @param[in] inputMtlStreams: the streams to read the material from (if any)
 * @param[out] loadedInfo: the info about what elements and components have been
 * loaded from the stream
 * @param[in] settings: settings for loading the file/stream.
 * @param[in] log: the logger to use
 *
 * @ingroup load_mesh
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void loadObj(
    MeshType&                         m,
    std::istream&                     inputObjStream,
    const std::vector<std::istream*>& inputMtlStreams,
    MeshInfo&                         loadedInfo,
    const LoadSettings&               settings = LoadSettings(),
    LogType&                          log      = nullLogger)
{
    detail::loadObj(
        m,
        inputObjStream,
        inputMtlStreams,
        loadedInfo,
        "",
        true,
        settings,
        log);
}

/**
 * @brief Loads from the given input obj file and puts the content into the
 * mesh m.
 *
 * The function will fill all the components read into the file that can be
 * filled into the mesh. If the enableOprionalComponents argument is enabled,
 * some eventual optional components of the mesh that were not enabled and that
 * can be loaded from the stream, will be enabled before loading the stream.
 *
 * The info about what elements and components have been loaded from the stream
 * will be stored into the loadedInfo argument.
 *
 * In case of materials used in the obj file that were not found in the
 * material files, a warning will be logged in the log argument.
 *
 * @tparam MeshType The type of mesh to load. It must satisfy the MeshConcept.
 * @tparam LogType The type of logger to use. It must satisfy the LoggerConcept.
 *
 * @param[in] m: the mesh to fill
 * @param[in] filename: the file to read from
 * @param[out] loadedInfo: the info about what elements and components have been
 * loaded from the file
 * @param[in] settings: settings for loading the file/stream.
 * @param[in] log: the logger to use
 *
 * @ingroup load_mesh
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void loadObj(
    MeshType&           m,
    const std::string&  filename,
    MeshInfo&           loadedInfo,
    const LoadSettings& settings = LoadSettings(),
    LogType&            log      = nullLogger)
{
    std::ifstream file = openInputFileStream(filename);

    // some obj files do not declare the material file name with mtllib, but
    // they assume that material file has the same name of the obj file.
    // Therefore, we first load this file if it exists.
    std::string stdmtlfile = FileInfo::pathWithoutFileName(filename) +
                             FileInfo::fileNameWithoutExtension(filename) +
                             ".mtl";

    std::ifstream              f;
    std::vector<std::istream*> mtlStreams;
    try {
        f = openInputFileStream(stdmtlfile);
        mtlStreams.push_back(&f);
    }
    catch (CannotOpenFileException) {
        // nothing to do, this file was missing, but this was a fallback for
        // some type of files...
    }

    detail::loadObj(
        m, file, mtlStreams, loadedInfo, filename, false, settings, log);
}

} // namespace vcl

#endif // VCL_IO_MESH_OBJ_LOAD_H
