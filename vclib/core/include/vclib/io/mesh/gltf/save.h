// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_GLTF_SAVE_H
#define VCL_IO_MESH_GLTF_SAVE_H

#include <vclib/io/exceptions.h>
#include <vclib/io/file_info.h>
#include <vclib/io/gltf/detail/save_asset.h>
#include <vclib/io/image/save.h>
#include <vclib/io/mesh/settings.h>

#include <vclib/algorithms/mesh.h>

#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <list>
#include <map>
#include <optional>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vcl {

namespace detail {

struct GltfAccessors
{
    std::optional<std::size_t> pos;
    std::optional<std::size_t> col;
    std::optional<std::size_t> norm;
    std::optional<std::size_t> texCoord;
    std::optional<std::size_t> tangent;
};

inline std::pair<std::size_t, std::size_t> allocateInGltfBuffer(
    fastgltf::Asset&   asset,
    std::size_t        size,
    const std::string& bufferName = "")
{
    if (asset.buffers.empty()) {
        fastgltf::Buffer buf;
        buf.byteLength = 0;
        buf.data       = fastgltf::sources::Vector {};
        buf.name       = bufferName;
        asset.buffers.push_back(std::move(buf));
    }
    fastgltf::Buffer& buf = asset.buffers.front();
    auto&             vec = std::get<fastgltf::sources::Vector>(buf.data).bytes;

    std::size_t byteOffset = vec.size();
    std::size_t padding    = (4 - (byteOffset % 4)) % 4;
    byteOffset += padding;

    vec.resize(byteOffset + size);
    buf.byteLength = vec.size();

    return {0, byteOffset};
}

template<typename T = std::byte>
inline T* gltfBufferData(
    fastgltf::Asset& asset,
    std::size_t      bufferIndex,
    std::size_t      byteOffset)
{
    auto& vec =
        std::get<fastgltf::sources::Vector>(asset.buffers[bufferIndex].data)
            .bytes;
    return reinterpret_cast<T*>(vec.data() + byteOffset);
}

inline std::pair<std::size_t, fastgltf::BufferView&> addGltfBufferView(
    fastgltf::Asset&                           asset,
    std::size_t                                bufferIndex,
    std::size_t                                byteOffset,
    std::size_t                                byteLength,
    fastgltf::optional<fastgltf::BufferTarget> target =
        fastgltf::BufferTarget::ArrayBuffer)
{
    asset.bufferViews.emplace_back();
    fastgltf::BufferView& bufView = asset.bufferViews.back();
    std::size_t           index   = asset.bufferViews.size() - 1;
    bufView.bufferIndex           = bufferIndex;
    bufView.byteOffset            = byteOffset;
    bufView.byteLength            = byteLength;
    bufView.target                = target;

    return {index, bufView};
}

inline std::pair<std::size_t, fastgltf::Accessor&> addGltfAccessor(
    fastgltf::Asset&        asset,
    std::size_t             bufferViewIndex,
    std::size_t             count,
    fastgltf::ComponentType componentType,
    fastgltf::AccessorType  type,
    bool                    normalized = false)
{
    asset.accessors.emplace_back();
    fastgltf::Accessor& accessor = asset.accessors.back();
    std::size_t         index    = asset.accessors.size() - 1;
    accessor.bufferViewIndex     = bufferViewIndex;
    accessor.componentType       = componentType;
    accessor.type                = type;
    accessor.count               = count;
    accessor.normalized          = normalized;

    return {index, accessor};
}

inline std::pair<std::size_t, fastgltf::Primitive&> addGltfPrimitive(
    fastgltf::Mesh&         mesh,
    const GltfAccessors&    accessors,
    fastgltf::PrimitiveType mode)
{
    mesh.primitives.emplace_back();
    fastgltf::Primitive& primitive = mesh.primitives.back();
    std::size_t          index     = mesh.primitives.size() - 1;
    primitive.type                 = mode;

    if (accessors.pos.has_value())
        primitive.attributes.push_back({"POSITION", *accessors.pos});

    if (accessors.col.has_value())
        primitive.attributes.push_back({"COLOR_0", *accessors.col});

    if (accessors.norm.has_value())
        primitive.attributes.push_back({"NORMAL", *accessors.norm});

    if (accessors.tangent.has_value())
        primitive.attributes.push_back({"TANGENT", *accessors.tangent});

    // if multiple textures per render pass become supported
    // multiple TEXCOORD must be set (TEXCOORD_1, etc...)
    if (accessors.texCoord.has_value())
        primitive.attributes.push_back({"TEXCOORD_0", *accessors.texCoord});

    return {index, primitive};
}

inline void addGltfIndexedPrimitive(
    fastgltf::Asset&        asset,
    fastgltf::Mesh&         mesh,
    std::size_t             bufferIndex,
    std::size_t             byteOffset,
    std::size_t             byteLength,
    const GltfAccessors&    accessors,
    fastgltf::PrimitiveType mode,
    ushort                  materialIndex = USHORT_NULL)
{
    auto indBufView = addGltfBufferView(
        asset,
        bufferIndex,
        byteOffset,
        byteLength,
        fastgltf::BufferTarget::ElementArrayBuffer);
    auto indAccessor = addGltfAccessor(
        asset,
        indBufView.first,
        byteLength / sizeof(uint),
        fastgltf::ComponentType::UnsignedInt,
        fastgltf::AccessorType::Scalar);
    auto primitive = addGltfPrimitive(mesh, accessors, mode);

    primitive.second.indicesAccessor = indAccessor.first;
    if (materialIndex != USHORT_NULL) {
        primitive.second.materialIndex = materialIndex;
    }
}

inline std::size_t addGltfSampler(
    fastgltf::Asset&         asset,
    const TextureDescriptor& textureDescriptor)
{
    asset.samplers.emplace_back();
    fastgltf::Sampler& sampler = asset.samplers.back();
    std::size_t        index   = asset.samplers.size() - 1;

    if (textureDescriptor.minFilter() !=
        TextureDescriptor::MinificationFilter::NONE) {
        sampler.minFilter = static_cast<fastgltf::Filter>(
            toUnderlying(textureDescriptor.minFilter()));
    }
    if (textureDescriptor.magFilter() !=
        TextureDescriptor::MagnificationFilter::NONE) {
        sampler.magFilter = static_cast<fastgltf::Filter>(
            toUnderlying(textureDescriptor.magFilter()));
    }
    sampler.wrapS =
        static_cast<fastgltf::Wrap>(toUnderlying(textureDescriptor.wrapU()));
    sampler.wrapT =
        static_cast<fastgltf::Wrap>(toUnderlying(textureDescriptor.wrapV()));

    return index;
}

inline std::string ensureGltfImageExtension(const std::string& path)
{
    const std::string ext = toLower(FileInfo::extension(path));
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
        return path;
    }
    return std::filesystem::path(path)
        .replace_extension(".png")
        .generic_string();
}

template<MeshConcept MeshType>
std::vector<std::string> collectUsedGltfTexturePaths(
    const MeshType& m,
    const MeshInfo& meshInfo)
{
    std::vector<std::string> orderedPaths;
    if constexpr (HasFaces<MeshType> && HasMaterials<MeshType>) {
        if (!meshInfo.hasFaces() || m.faceCount() == 0) {
            return orderedPaths;
        }

        bool useFaceMat = false;
        if constexpr (HasFaceMaterialIndex<MeshType>) {
            useFaceMat = meshInfo.hasFaceMaterialIndex() &&
                         m.isFaceMaterialIndexAvailable();
        }
        bool useVertMat = false;
        if constexpr (HasVertexMaterialIndex<MeshType>) {
            useVertMat = !useFaceMat && meshInfo.hasVertexMaterialIndex() &&
                         m.isVertexMaterialIndexAvailable();
        }
        if (!useFaceMat && !useVertMat) {
            return orderedPaths;
        }

        std::vector<bool> usedMaterials(m.materialCount(), false);
        for (const auto& f : m.faces()) {
            ushort matIdx = USHORT_NULL;
            if constexpr (HasFaceMaterialIndex<MeshType>) {
                if (useFaceMat) {
                    matIdx = f.materialIndex();
                }
            }
            if constexpr (HasVertexMaterialIndex<MeshType>) {
                if (useVertMat && f.vertexCount() > 0) {
                    matIdx = f.vertex(0).materialIndex();
                }
            }
            if (matIdx != USHORT_NULL && matIdx < m.materialCount()) {
                usedMaterials[matIdx] = true;
            }
        }

        constexpr uint N_TEXTURE_TYPES =
            toUnderlying(Material::TextureType::COUNT);
        std::set<std::string> seenPaths;
        for (ushort matIdx = 0; matIdx < m.materialCount(); ++matIdx) {
            if (!usedMaterials[matIdx]) {
                continue;
            }
            const Material& mat = m.material(matIdx);
            for (uint i = 0; i < N_TEXTURE_TYPES; ++i) {
                const TextureDescriptor& t = mat.textureDescriptor(i);
                if (!t.isNull() && !m.textureImage(t.path()).isNull() &&
                    seenPaths.insert(t.path()).second) {
                    orderedPaths.push_back(t.path());
                }
            }
        }
    }
    return orderedPaths;
}

inline std::size_t addGltfImage(
    fastgltf::Asset&                          asset,
    const Image&                              image,
    const std::string&                        path,
    const std::filesystem::path&              baseDir,
    bool                                      isBinary,
    bool                                      saveTextureImages,
    const std::map<std::string, std::string>& savedTexturePaths,
    const std::string&                        bufferName)
{
    asset.images.emplace_back();
    fastgltf::Image& tImage = asset.images.back();
    std::size_t      index  = asset.images.size() - 1;

    if (saveTextureImages) {
        if (isBinary) {
            std::vector<std::byte> encoded =
                saveImageToBuffer<std::byte>(image, FileFormat("png"));
            auto alloc =
                allocateInGltfBuffer(asset, encoded.size(), bufferName);
            std::copy(
                encoded.begin(),
                encoded.end(),
                gltfBufferData<std::byte>(asset, alloc.first, alloc.second));
            auto bv = addGltfBufferView(
                asset, alloc.first, alloc.second, encoded.size(), std::nullopt);
            tImage.data = fastgltf::sources::BufferView {
                bv.first, fastgltf::MimeType::PNG};
        }
        else {
            auto              it = savedTexturePaths.find(path);
            const std::string outPath =
                it != savedTexturePaths.end() ?
                    it->second :
                    ensureGltfImageExtension(fallbackTextureFileName(path));
            const std::filesystem::path fullImgPath(
                FileInfo::resolvePath(baseDir.string(), outPath));
            if (fullImgPath.has_parent_path()) {
                std::filesystem::create_directories(fullImgPath.parent_path());
            }
            saveImage(image, fullImgPath.string());
            tImage.data = fastgltf::sources::URI {
                0,
                fastgltf::box<fastgltf::URI>(std::in_place, outPath),
                fastgltf::MimeType::None};
        }
    }
    else {
        tImage.data = fastgltf::sources::URI {
            0,
            fastgltf::box<fastgltf::URI>(std::in_place, path),
            fastgltf::MimeType::None};
    }

    return index;
}

// the filters and wrap modes of a texture: the textures that have the same ones
// share a glTF sampler
using GltfSamplerKey = std::tuple<
    TextureDescriptor::MinificationFilter,
    TextureDescriptor::MagnificationFilter,
    TextureDescriptor::WrapMode,
    TextureDescriptor::WrapMode>;

// a glTF texture is an image (its path) with a sampler
using GltfTextureKey = std::pair<std::string, GltfSamplerKey>;

inline GltfSamplerKey gltfSamplerKey(const TextureDescriptor& textureDescriptor)
{
    return {
        textureDescriptor.minFilter(),
        textureDescriptor.magFilter(),
        textureDescriptor.wrapU(),
        textureDescriptor.wrapV()};
}

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
inline std::optional<std::size_t> addGltfTexture(
    fastgltf::Asset&                              asset,
    const MeshType&                               mesh,
    const TextureDescriptor&                      textureDescriptor,
    std::unordered_map<std::string, std::size_t>& addedImages,
    std::map<GltfSamplerKey, std::size_t>&        addedSamplers,
    const std::filesystem::path&                  baseDir,
    bool                                          isBinary,
    bool                                          saveTextureImages,
    const std::map<std::string, std::string>&     savedTexturePaths,
    const std::string&                            bufferName,
    LogType&                                      log = nullLogger)
{
    if (textureDescriptor.isNull()) {
        log.log(
            LogType::WARNING_LOG,
            "Cannot save empty texture: " + textureDescriptor.path());

        return std::nullopt;
    }

    if (saveTextureImages &&
        mesh.textureImage(textureDescriptor.path()).isNull()) {
        log.log(
            LogType::WARNING_LOG,
            "Cannot save empty image: " + textureDescriptor.path());

        return std::nullopt;
    }

    if (!saveTextureImages && textureDescriptor.embedded()) {
        log.log(
            LogType::WARNING_LOG,
            "Cannot save embedded texture without saveTextureImages enabled: " +
                textureDescriptor.path());

        return std::nullopt;
    }

    asset.textures.emplace_back();
    fastgltf::Texture&   texture    = asset.textures.back();
    std::size_t          index      = asset.textures.size() - 1;
    const GltfSamplerKey samplerKey = gltfSamplerKey(textureDescriptor);

    if (!addedImages.contains(textureDescriptor.path())) {
        addedImages[textureDescriptor.path()] = addGltfImage(
            asset,
            mesh.textureImage(textureDescriptor.path()),
            textureDescriptor.path(),
            baseDir,
            isBinary,
            saveTextureImages,
            savedTexturePaths,
            bufferName);
    }

    if (!addedSamplers.contains(samplerKey)) {
        addedSamplers[samplerKey] = addGltfSampler(asset, textureDescriptor);
    }

    texture.imageIndex   = addedImages[textureDescriptor.path()];
    texture.samplerIndex = addedSamplers[samplerKey];

    return index;
}

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
inline std::pair<std::size_t, fastgltf::Material&> addGltfMaterial(
    fastgltf::Asset&                              asset,
    const MeshType&                               mesh,
    const Material&                               material,
    std::map<GltfTextureKey, std::size_t>&        addedTextures,
    std::unordered_map<std::string, std::size_t>& addedImages,
    std::map<GltfSamplerKey, std::size_t>&        addedSamplers,
    const std::filesystem::path&                  baseDir,
    bool                                          isBinary,
    bool                                          saveTextureImages,
    const std::map<std::string, std::string>&     savedTexturePaths,
    const std::string&                            bufferName,
    LogType&                                      log = nullLogger)
{
    asset.materials.emplace_back();
    fastgltf::Material& tMaterial = asset.materials.back();
    std::size_t         index     = asset.materials.size() - 1;

    tMaterial.name = material.name();

    auto addExtensionUsed = [&](const std::string& extName) {
        if (std::find(
                asset.extensionsUsed.begin(),
                asset.extensionsUsed.end(),
                extName) == asset.extensionsUsed.end()) {
            asset.extensionsUsed.emplace_back(extName);
        }
    };

    auto makeTexInfo = [](std::size_t texIdx) {
        fastgltf::TextureInfo info;
        info.textureIndex = texIdx;
        return info;
    };

    auto ensureClearcoat = [&]() -> fastgltf::MaterialClearcoat& {
        addExtensionUsed("KHR_materials_clearcoat");
        if (!tMaterial.clearcoat.has_value()) {
            tMaterial.clearcoat.emplace();
        }
        return *tMaterial.clearcoat;
    };

    auto ensureAnisotropy = [&]() -> fastgltf::MaterialAnisotropy& {
        addExtensionUsed("KHR_materials_anisotropy");
        if (!tMaterial.anisotropy.has_value()) {
            tMaterial.anisotropy.emplace();
        }
        return *tMaterial.anisotropy;
    };

    auto ensureSpecular = [&]() -> fastgltf::MaterialSpecular& {
        addExtensionUsed("KHR_materials_specular");
        if (!tMaterial.specular.has_value()) {
            tMaterial.specular.emplace();
        }
        return *tMaterial.specular;
    };

    const std::array<Material::TextureType, 11> textureTypes = {
        Material::TextureType::BASE_COLOR,
        Material::TextureType::METALLIC_ROUGHNESS,
        Material::TextureType::NORMAL,
        Material::TextureType::OCCLUSION,
        Material::TextureType::EMISSIVE,
        Material::TextureType::CLEARCOAT,
        Material::TextureType::CLEARCOAT_ROUGHNESS,
        Material::TextureType::CLEARCOAT_NORMAL,
        Material::TextureType::ANISOTROPY,
        Material::TextureType::SPECULAR,
        Material::TextureType::SPECULAR_COLOR};

    // textures
    for (Material::TextureType type : textureTypes) {
        auto textureDescriptor = material.textureDescriptor(toUnderlying(type));
        if (!textureDescriptor.isNull()) {
            const GltfTextureKey textureKey = {
                textureDescriptor.path(), gltfSamplerKey(textureDescriptor)};

            if (!addedTextures.contains(textureKey)) {
                auto textureId = addGltfTexture(
                    asset,
                    mesh,
                    textureDescriptor,
                    addedImages,
                    addedSamplers,
                    baseDir,
                    isBinary,
                    saveTextureImages,
                    savedTexturePaths,
                    bufferName,
                    log);
                if (textureId.has_value()) {
                    addedTextures[textureKey] = *textureId;
                }
            }

            if (addedTextures.contains(textureKey)) {
                std::size_t textureIndex = addedTextures[textureKey];

                switch (type) {
                    using enum Material::TextureType;

                case BASE_COLOR:
                    tMaterial.pbrData.baseColorTexture =
                        makeTexInfo(textureIndex);
                    break;

                case METALLIC_ROUGHNESS:
                    tMaterial.pbrData.metallicRoughnessTexture =
                        makeTexInfo(textureIndex);
                    break;

                case NORMAL: {
                    fastgltf::NormalTextureInfo info;
                    info.textureIndex       = textureIndex;
                    info.scale              = material.normalScale();
                    tMaterial.normalTexture = info;
                    break;
                }

                case OCCLUSION: {
                    fastgltf::OcclusionTextureInfo info;
                    info.textureIndex          = textureIndex;
                    info.strength              = material.occlusionStrength();
                    tMaterial.occlusionTexture = info;
                    break;
                }

                case EMISSIVE:
                    tMaterial.emissiveTexture = makeTexInfo(textureIndex);
                    break;

                case CLEARCOAT:
                    ensureClearcoat().clearcoatTexture =
                        makeTexInfo(textureIndex);
                    break;

                case CLEARCOAT_ROUGHNESS:
                    ensureClearcoat().clearcoatRoughnessTexture =
                        makeTexInfo(textureIndex);
                    break;

                case CLEARCOAT_NORMAL: {
                    fastgltf::NormalTextureInfo info;
                    info.textureIndex = textureIndex;
                    info.scale        = material.clearcoatNormalScale();
                    ensureClearcoat().clearcoatNormalTexture = info;
                    break;
                }

                case ANISOTROPY:
                    ensureAnisotropy().anisotropyTexture =
                        makeTexInfo(textureIndex);
                    break;

                case SPECULAR:
                    ensureSpecular().specularTexture =
                        makeTexInfo(textureIndex);
                    break;

                case SPECULAR_COLOR:
                    ensureSpecular().specularColorTexture =
                        makeTexInfo(textureIndex);
                    break;

                default:
                    log.log(
                        LogType::WARNING_LOG,
                        "Unhandled TextureType: {}",
                        static_cast<int>(type));
                }
            }
        }
    }

    // baseColorFactor
    tMaterial.pbrData.baseColorFactor = fastgltf::math::nvec4(
        material.baseColor().redF(),
        material.baseColor().greenF(),
        material.baseColor().blueF(),
        material.baseColor().alphaF());

    // metallicFactor
    tMaterial.pbrData.metallicFactor = material.metallic();

    // roughnessFactor
    tMaterial.pbrData.roughnessFactor = material.roughness();

    // emissiveFactor
    tMaterial.emissiveFactor = fastgltf::math::nvec3(
        material.emissiveColor().redF(),
        material.emissiveColor().greenF(),
        material.emissiveColor().blueF());

    // doubleSided
    tMaterial.doubleSided = material.doubleSided();

    // alphaMode
    switch (material.alphaMode()) {
        using enum Material::AlphaMode;

    case ALPHA_MASK: tMaterial.alphaMode = fastgltf::AlphaMode::Mask; break;
    case ALPHA_BLEND: tMaterial.alphaMode = fastgltf::AlphaMode::Blend; break;
    case ALPHA_OPAQUE:
        tMaterial.alphaMode = fastgltf::AlphaMode::Opaque; // default value
        break;
    }

    // alphaCutoff
    tMaterial.alphaCutoff = material.alphaCutoff();

    // extensions
    // KHR_materials_emissive_strength
    if (material.emissiveStrength() != 1.0f) {
        tMaterial.emissiveStrength = material.emissiveStrength();
        addExtensionUsed("KHR_materials_emissive_strength");
    }

    // KHR_materials_clearcoat
    if (material.clearcoatFactor() != 0.0f ||
        material.clearcoatRoughness() != 0.0f ||
        tMaterial.clearcoat.has_value()) {
        auto& cc                    = ensureClearcoat();
        cc.clearcoatFactor          = material.clearcoatFactor();
        cc.clearcoatRoughnessFactor = material.clearcoatRoughness();
    }

    // KHR_materials_anisotropy
    if (material.anisotropyStrength() != 0.0f ||
        material.anisotropyRotation() != 0.0f ||
        tMaterial.anisotropy.has_value()) {
        auto& aniso              = ensureAnisotropy();
        aniso.anisotropyStrength = material.anisotropyStrength();
        aniso.anisotropyRotation = material.anisotropyRotation();
    }

    // KHR_materials_specular
    if (material.specularFactor() != 1.0f ||
        material.specularColor() != Point3f(1.0f, 1.0f, 1.0f) ||
        tMaterial.specular.has_value()) {
        auto& spec               = ensureSpecular();
        spec.specularFactor      = material.specularFactor();
        spec.specularColorFactor = fastgltf::math::nvec3(
            material.specularColor().x(),
            material.specularColor().y(),
            material.specularColor().z());
    }

    return {index, tMaterial};
}

template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void addMeshToFastgltfAsset(
    const MeshType&                           m,
    fastgltf::Asset&                          asset,
    MeshInfo                                  meshInfo,
    const std::filesystem::path&              baseDir,
    bool                                      isBinary,
    bool                                      saveTextureImages,
    const std::map<std::string, std::string>& savedTexturePaths,
    const std::string&                        bufferName,
    [[maybe_unused]] LogType&                 log = nullLogger)
{
    using IndexType = MeshType::IndexType;

    // mesh
    asset.meshes.emplace_back();
    fastgltf::Mesh& mesh  = asset.meshes.back();
    std::size_t     meshI = asset.meshes.size() - 1;

    // vertices accessors
    GltfAccessors accessors;

    bool exportWedgeTexCoord = false;
    if constexpr (HasFaceWedgeTexCoords<MeshType>) {
        if (meshInfo.hasFaceWedgeTexCoords()) {
            exportWedgeTexCoord = true;
        }
    }

    bool exportVertexTexCoord = false;
    if constexpr (HasVertexTexCoord<MeshType>) {
        if (meshInfo.hasVertexTexCoord() && !exportWedgeTexCoord) {
            exportVertexTexCoord = true;
        }
    }

    std::vector<std::pair<IndexType, uint>>          vertWedgeMap;
    std::list<IndexType>                             vertsToDuplicate;
    std::list<std::list<std::pair<IndexType, uint>>> facesToReassign;
    IndexType                                        nV = 0;

    if constexpr (HasFaceWedgeTexCoords<MeshType>) {
        if (exportWedgeTexCoord) {
            nV = verticesToDuplicateByWedgeTexCoordsCount(
                m, vertWedgeMap, vertsToDuplicate, facesToReassign);
        }
    }

    IndexType totalVertices = m.vertexCount() + nV;

    // vertices position buffer, buffer view and accessor
    auto posAlloc = allocateInGltfBuffer(
        asset, 3 * totalVertices * sizeof(float), bufferName);
    float* fd = gltfBufferData<float>(asset, posAlloc.first, posAlloc.second);
    vertexPositionsToBuffer(m, fd);
    if (exportWedgeTexCoord) {
        appendDuplicateVertexPositionsToBuffer(m, vertsToDuplicate, fd);
    }

    auto posBufView = addGltfBufferView(
        asset,
        posAlloc.first,
        posAlloc.second,
        3 * totalVertices * sizeof(float));
    auto posAccessor = addGltfAccessor(
        asset,
        posBufView.first,
        totalVertices,
        fastgltf::ComponentType::Float,
        fastgltf::AccessorType::Vec3);

    Box3d bBox;
    if constexpr (HasBoundingBox<MeshType>) {
        bBox = m.boundingBox().template cast<double>();
    }
    if (bBox.isNull()) {
        bBox = boundingBox(m).template cast<double>();
    }

    if (!bBox.isNull() && totalVertices > 0) {
        posAccessor.second.updateBoundsToInclude(
            fastgltf::math::dvec3(
                bBox.min().x(), bBox.min().y(), bBox.min().z()));
        posAccessor.second.updateBoundsToInclude(
            fastgltf::math::dvec3(
                bBox.max().x(), bBox.max().y(), bBox.max().z()));
    }

    if constexpr (HasName<MeshType>) {
        if (!m.name().empty())
            mesh.name = m.name();
    }

    accessors.pos = posAccessor.first;

    if constexpr (HasVertexColor<MeshType>) {
        if (meshInfo.hasVertexColor()) {
            auto colAlloc =
                allocateInGltfBuffer(asset, 4 * totalVertices, bufferName);
            uint* ud =
                gltfBufferData<uint>(asset, colAlloc.first, colAlloc.second);
            vertexColorsToBuffer(m, ud, vcl::Color::Format::ABGR);
            if (exportWedgeTexCoord) {
                appendDuplicateVertexColorsToBuffer(
                    m, vertsToDuplicate, ud, vcl::Color::Format::ABGR);
            }

            auto colBufView = addGltfBufferView(
                asset, colAlloc.first, colAlloc.second, 4 * totalVertices);
            auto colAccessor = addGltfAccessor(
                asset,
                colBufView.first,
                totalVertices,
                fastgltf::ComponentType::UnsignedByte,
                fastgltf::AccessorType::Vec4,
                true); // glTF requires normalized set to true for integer
                       // colors

            accessors.col = colAccessor.first;
        }
    }
    if constexpr (HasVertexNormal<MeshType>) {
        if (meshInfo.hasVertexNormal()) {
            auto normAlloc = allocateInGltfBuffer(
                asset, 3 * totalVertices * sizeof(float), bufferName);
            fd =
                gltfBufferData<float>(asset, normAlloc.first, normAlloc.second);
            vertexNormalsToBuffer(m, fd, true);
            if (exportWedgeTexCoord) {
                appendDuplicateVertexNormalsToBuffer(
                    m, vertsToDuplicate, fd, true);
            }

            auto normBufView = addGltfBufferView(
                asset,
                normAlloc.first,
                normAlloc.second,
                3 * totalVertices * sizeof(float));
            auto normAccessor = addGltfAccessor(
                asset,
                normBufView.first,
                totalVertices,
                fastgltf::ComponentType::Float,
                fastgltf::AccessorType::Vec3);

            accessors.norm = normAccessor.first;
        }
    }
    if (exportWedgeTexCoord || exportVertexTexCoord) {
        auto texCoordAlloc = allocateInGltfBuffer(
            asset, 2 * totalVertices * sizeof(float), bufferName);
        fd = gltfBufferData<float>(
            asset, texCoordAlloc.first, texCoordAlloc.second);

        if (exportWedgeTexCoord) {
            if constexpr (HasFaceWedgeTexCoords<MeshType>) {
                wedgeTexCoordsAsDuplicatedVertexTexCoordsToBuffer(
                    m, vertWedgeMap, facesToReassign, fd);
            }
        }
        else if (exportVertexTexCoord) {
            vertexTexCoordsToBuffer(m, fd);
        }

        // flip V coords
        for (unsigned int i = 1; i < totalVertices * 2; i += 2)
            fd[i] = 1 - fd[i];

        auto texCoordBufView = addGltfBufferView(
            asset,
            texCoordAlloc.first,
            texCoordAlloc.second,
            2 * totalVertices * sizeof(float));
        auto texCoordAccessor = addGltfAccessor(
            asset,
            texCoordBufView.first,
            totalVertices,
            fastgltf::ComponentType::Float,
            fastgltf::AccessorType::Vec2);

        accessors.texCoord = texCoordAccessor.first;
    }
    if constexpr (HasVertexTangent<MeshType>) {
        if (meshInfo.hasVertexTangent()) {
            auto tangentAlloc = allocateInGltfBuffer(
                asset, 4 * totalVertices * sizeof(float), bufferName);
            fd = gltfBufferData<float>(
                asset, tangentAlloc.first, tangentAlloc.second);
            vertexTangentsToBuffer(m, fd, true);
            if (exportWedgeTexCoord) {
                appendDuplicateVertexTangentsToBuffer(
                    m, vertsToDuplicate, fd, true);
            }

            auto tangentBufView = addGltfBufferView(
                asset,
                tangentAlloc.first,
                tangentAlloc.second,
                4 * totalVertices * sizeof(float));
            auto tangentAccessor = addGltfAccessor(
                asset,
                tangentBufView.first,
                totalVertices,
                fastgltf::ComponentType::Float,
                fastgltf::AccessorType::Vec4);

            accessors.tangent = tangentAccessor.first;
        }
    }

    // primitives

    // faces
    if constexpr (HasFaces<MeshType>) {
        if (meshInfo.hasFaces() && m.faceCount() > 0) {
            bool saveWithoutMaterial = false;

            bool exportMaterials      = false;
            bool usePerFaceMaterial   = false;
            bool usePerVertexMaterial = false;

            if constexpr (HasFaceMaterialIndex<MeshType>) {
                if (meshInfo.hasFaceMaterialIndex()) {
                    exportMaterials    = true;
                    usePerFaceMaterial = true;
                }
            }

            if constexpr (HasVertexMaterialIndex<MeshType>) {
                if (meshInfo.hasVertexMaterialIndex() && !usePerFaceMaterial) {
                    exportMaterials      = true;
                    usePerVertexMaterial = true;
                }
            }

            if (exportMaterials) {
                // faces are sorted per material index and saved into an
                // index buffer for each material chunk, a primitive is
                // created with relative accessor and buffer view into the
                // index buffer; materials are saved into the asset

                using FaceType = ConstFaceType<MeshType>;

                bool hasFaceMat = false;
                if constexpr (HasFaceMaterialIndex<MeshType>) {
                    hasFaceMat =
                        usePerFaceMaterial && m.isFaceMaterialIndexAvailable();
                }
                bool hasVertMat = false;
                if constexpr (HasVertexMaterialIndex<MeshType>) {
                    hasVertMat = usePerVertexMaterial &&
                                 m.isVertexMaterialIndexAvailable();
                }

                auto faceMatId = [&]([[maybe_unused]] FaceType f) -> ushort {
                    if constexpr (HasFaceMaterialIndex<MeshType>) {
                        if (hasFaceMat) {
                            return f.materialIndex();
                        }
                    }
                    if constexpr (HasVertexMaterialIndex<MeshType>) {
                        if (hasVertMat) {
                            return f.vertex(0).materialIndex();
                        }
                    }
                    return USHORT_NULL;
                };

                bool   isSorted = true;
                bool   allSame  = true;
                bool   hasFirst = false;
                ushort prevMat  = USHORT_NULL;

                for (const auto& f : m.faces()) {
                    ushort curMat = faceMatId(f);
                    if (!hasFirst) {
                        prevMat  = curMat;
                        hasFirst = true;
                    }
                    else if (curMat != prevMat) {
                        allSame = false;
                        if (curMat < prevMat) {
                            isSorted = false;
                            break;
                        }
                        prevMat = curMat;
                    }
                }

                const std::size_t nTrisEst = triangulatedFaceCount(m);
                auto              indAlloc = allocateInGltfBuffer(
                    asset, 3 * nTrisEst * sizeof(uint), bufferName);
                uint* ud = gltfBufferData<uint>(
                    asset, indAlloc.first, indAlloc.second);

                std::size_t       actualTris = nTrisEst;
                TriPolyIndexBiMap indexMap;

                if (allSame && !exportWedgeTexCoord &&
                    TriangleMeshConcept<MeshType>) {
                    triangulatedFaceVertexIndicesToBuffer(
                        m, ud, detail::indexMap, MatrixStorageType::ROW_MAJOR);
                }
                else {
                    triangulatedFaceVertexIndicesToBuffer(
                        m, ud, indexMap, MatrixStorageType::ROW_MAJOR);
                    actualTris = indexMap.triangleCount();

                    if (exportWedgeTexCoord) {
                        replaceTriangulatedFaceVertexIndicesByVertexDuplicationToBuffer(
                            m, vertsToDuplicate, facesToReassign, indexMap, ud);
                    }
                }

                std::unordered_map<ushort, ushort>    modelMaterialIndices;
                std::map<GltfTextureKey, std::size_t> addedTextures;
                std::unordered_map<std::string, std::size_t> addedImages;
                std::map<GltfSamplerKey, std::size_t>        addedSamplers;

                auto getOrAddModelMaterial =
                    [&](ushort materialIndex) -> ushort {
                    if constexpr (HasMaterials<MeshType>) {
                        if (materialIndex != USHORT_NULL &&
                            materialIndex < m.materialCount()) {
                            // the material is added to the asset if not already
                            // present
                            if (!modelMaterialIndices.contains(materialIndex)) {
                                auto material = addGltfMaterial(
                                    asset,
                                    m,
                                    m.material(materialIndex),
                                    addedTextures,
                                    addedImages,
                                    addedSamplers,
                                    baseDir,
                                    isBinary,
                                    saveTextureImages,
                                    savedTexturePaths,
                                    bufferName,
                                    log);
                                modelMaterialIndices[materialIndex] =
                                    static_cast<ushort>(material.first);
                            }

                            return modelMaterialIndices.at(materialIndex);
                        }
                    }
                    return USHORT_NULL;
                };

                if (allSame) {
                    if (actualTris > 0) {
                        ushort modelMaterialIndex =
                            getOrAddModelMaterial(prevMat);
                        addGltfIndexedPrimitive(
                            asset,
                            mesh,
                            indAlloc.first,
                            indAlloc.second,
                            actualTris * 3 * sizeof(uint),
                            accessors,
                            fastgltf::PrimitiveType::Triangles,
                            modelMaterialIndex);
                    }
                }
                else {
                    if (!isSorted) {
                        // comparator of faces ordering by material index
                        auto faceComp = [&](FaceType f1, FaceType f2) {
                            ushort id1 = faceMatId(f1);
                            ushort id2 = faceMatId(f2);
                            if (id1 != id2) { // do not return true if equal
                                return id1 < id2;
                            }
                            // sort by face index to have a stable sorting
                            return f1.index() < f2.index();
                        };

                        // permute the triangulated face vertex indices
                        // according to the face sorting by material ID
                        permuteFaceVertexIndicesByFunctionToBuffer(
                            m, ud, faceComp, indexMap);
                    }

                    ushort      lastMaterialIndex  = USHORT_NULL;
                    std::size_t chunkByteOffset    = indAlloc.second;
                    std::size_t chunkLength        = 0;
                    ushort      modelMaterialIndex = USHORT_NULL;

                    auto flushChunk = [&]() {
                        // buffer view, accessor and primitive
                        if (chunkLength > 0) {
                            addGltfIndexedPrimitive(
                                asset,
                                mesh,
                                indAlloc.first,
                                chunkByteOffset,
                                chunkLength,
                                accessors,
                                fastgltf::PrimitiveType::Triangles,
                                modelMaterialIndex);
                        }
                    };

                    for (std::size_t t = 0; t < indexMap.triangleCount();) {
                        std::size_t polyIdx = indexMap.polygon(t);
                        std::size_t nTris   = indexMap.triangleCount(polyIdx);
                        ushort      materialIndex = faceMatId(m.face(polyIdx));

                        std::size_t faceChunkLength = nTris * 3 * sizeof(uint);

                        // Check if the material changed to start a new
                        // primitive chunk
                        if (materialIndex == lastMaterialIndex) {
                            chunkLength += faceChunkLength;
                        }
                        else {
                            // Material changed: end previous chunk
                            flushChunk();

                            modelMaterialIndex =
                                getOrAddModelMaterial(materialIndex);

                            // start new chunk
                            chunkByteOffset += chunkLength;
                            chunkLength       = faceChunkLength;
                            lastMaterialIndex = materialIndex;
                        }

                        t += nTris;
                    }

                    // add last chunk
                    flushChunk();
                }
            }
            else {
                saveWithoutMaterial = true;
            }

            if (saveWithoutMaterial) {
                // indices buffer, buffer view and accessor
                const std::size_t nTrisEst = triangulatedFaceCount(m);
                auto              indAlloc = allocateInGltfBuffer(
                    asset, 3 * nTrisEst * sizeof(uint), bufferName);
                uint* ud = gltfBufferData<uint>(
                    asset, indAlloc.first, indAlloc.second);

                std::size_t actualTris = nTrisEst;

                if (!exportWedgeTexCoord && TriangleMeshConcept<MeshType>) {
                    triangulatedFaceVertexIndicesToBuffer(
                        m, ud, detail::indexMap, MatrixStorageType::ROW_MAJOR);
                }
                else {
                    TriPolyIndexBiMap indexMap;
                    triangulatedFaceVertexIndicesToBuffer(
                        m, ud, indexMap, MatrixStorageType::ROW_MAJOR);
                    actualTris = indexMap.triangleCount();

                    if (exportWedgeTexCoord) {
                        replaceTriangulatedFaceVertexIndicesByVertexDuplicationToBuffer(
                            m, vertsToDuplicate, facesToReassign, indexMap, ud);
                    }
                }

                if (actualTris > 0) {
                    addGltfIndexedPrimitive(
                        asset,
                        mesh,
                        indAlloc.first,
                        indAlloc.second,
                        actualTris * 3 * sizeof(uint),
                        accessors,
                        fastgltf::PrimitiveType::Triangles);
                }
            }
        }
    }

    // edges
    if constexpr (EdgeMeshConcept<MeshType>) {
        if (meshInfo.hasEdges() && m.edgeCount() > 0) {
            // indices buffer, buffer view and accessor
            auto indAlloc = allocateInGltfBuffer(
                asset, 2 * m.edgeCount() * sizeof(uint), bufferName);
            uint* ud =
                gltfBufferData<uint>(asset, indAlloc.first, indAlloc.second);
            edgeVertexIndicesToBuffer(m, ud);

            addGltfIndexedPrimitive(
                asset,
                mesh,
                indAlloc.first,
                indAlloc.second,
                2 * m.edgeCount() * sizeof(uint),
                accessors,
                fastgltf::PrimitiveType::Lines);
        }
    }

    // points
    if (mesh.primitives.empty()) {
        // since no primitives were added, the mesh has neither faces nor edges
        addGltfPrimitive(mesh, accessors, fastgltf::PrimitiveType::Points);
    }

    // node
    fastgltf::Node node;
    node.meshIndex = meshI;

    if constexpr (HasTransformMatrix<MeshType>) {
        if (!m.transformMatrix().isIdentity()) {
            fastgltf::math::nmat4x4 mat;
            for (uint c = 0; c < 4; ++c) {
                for (uint r = 0; r < 4; ++r) {
                    mat.col(c)[r] =
                        static_cast<fastgltf::num>(m.transformMatrix()(r, c));
                }
            }
            node.transform = mat;
        }
    }

    asset.nodes.push_back(std::move(node));
    std::size_t nodeI = asset.nodes.size() - 1;

    // scene
    asset.scenes.back().nodeIndices.push_back(nodeI);
}

inline bool isBinaryGltfFile(
    const std::string&  filename,
    const SaveSettings& settings)
{
    const std::string ext = toLower(FileInfo::extension(filename));
    return (ext == ".glb") ? true : (ext == ".gltf") ? false : settings.binary;
}

} // namespace detail

/**
 * @brief Saves a range of meshes to a file with the given filename.
 *
 * @note Currently, this function has several limitations:
 *  1) only a single set of texture coordinates is exported (TEXCOORD_0).
 *     Per-wedge texture coordinates have priority over per-vertex ones.
 *  2) output primitives are organized by per-face or per-vertex material
 *     indices (per-face has priority). If per-vertex material indices are used,
 *     a face will arbitrarily inherit the material of its first vertex.
 *  3) even if different meshes were to share the same data, it would be
 *     duplicated. Each mesh is exported without consideration to the other
 *     meshes' data
 *
 * @tparam Meshes The range of meshes to save. It must satisfy the RangeOfMeshes
 * concept.
 * @tparam LogType The type of logger to use. It must satisfy the LoggerConcept.
 *
 * @param[in] meshes: The range of meshes to save.
 * @param[in] filename: The filename of the file where to save the meshes.
 * @param[in] settings: Settings for saving the file.
 * @param[in, out] log: The logger object to use for logging messages during
 * saving.
 */
template<RangeOfMeshes Meshes, LoggerConcept LogType = NullLogger>
void saveGltf(
    Meshes&&            meshes,
    const std::string&  filename,
    const SaveSettings& settings = SaveSettings(),
    LogType&            log      = nullLogger)
{
    fastgltf::Asset asset    = detail::initFastGltfAsset();
    const bool      isBinary = detail::isBinaryGltfFile(filename, settings);
    const std::filesystem::path baseDir =
        std::filesystem::path(filename).parent_path();
    const std::string bufferName = FileInfo::fileNameWithoutExtension(filename);

    if constexpr (std::ranges::forward_range<Meshes>) {
        std::vector<MeshInfo>                 meshInfos;
        std::vector<std::vector<std::string>> meshTexturePaths;
        for (const auto& mesh : meshes) {
            MeshInfo meshInfo(mesh);
            // make sure that the given info contains only components that are
            // actually available in the mesh. meshInfo will contain the
            // intersection between the components that the user wants to save
            // and the components that are available in the mesh.
            if (!settings.info.isEmpty())
                meshInfo = settings.info.intersect(meshInfo);
            if (settings.saveTextureImages && !isBinary) {
                meshTexturePaths.push_back(
                    detail::collectUsedGltfTexturePaths(mesh, meshInfo));
            }
            meshInfos.push_back(std::move(meshInfo));
        }

        std::vector<std::map<std::string, std::string>> savedTexturePaths(
            meshInfos.size());
        if (settings.saveTextureImages && !isBinary) {
            std::set<std::string> usedPathsLower;
            for (std::size_t i = 0; i < meshTexturePaths.size(); ++i) {
                detail::assignSafeRelativeTexturePaths(
                    meshTexturePaths[i],
                    savedTexturePaths[i],
                    usedPathsLower,
                    detail::ensureGltfImageExtension);
            }
            for (std::size_t i = 0; i < meshTexturePaths.size(); ++i) {
                detail::assignFallbackTexturePaths(
                    meshTexturePaths[i],
                    savedTexturePaths[i],
                    usedPathsLower,
                    detail::ensureGltfImageExtension);
            }
        }

        std::size_t idx = 0;
        for (const auto& mesh : meshes) {
            detail::addMeshToFastgltfAsset(
                mesh,
                asset,
                meshInfos[idx],
                baseDir,
                isBinary,
                settings.saveTextureImages,
                savedTexturePaths[idx],
                bufferName,
                log);
            ++idx;
        }
    }
    else {
        std::set<std::string> usedPathsLower;
        for (const auto& mesh : meshes) {
            MeshInfo meshInfo(mesh);
            if (!settings.info.isEmpty())
                meshInfo = settings.info.intersect(meshInfo);

            std::map<std::string, std::string> savedTexturePaths;
            if (settings.saveTextureImages && !isBinary) {
                const auto usedPaths =
                    detail::collectUsedGltfTexturePaths(mesh, meshInfo);
                detail::assignSafeRelativeTexturePaths(
                    usedPaths,
                    savedTexturePaths,
                    usedPathsLower,
                    detail::ensureGltfImageExtension);
                detail::assignFallbackTexturePaths(
                    usedPaths,
                    savedTexturePaths,
                    usedPathsLower,
                    detail::ensureGltfImageExtension);
            }

            detail::addMeshToFastgltfAsset(
                mesh,
                asset,
                meshInfo,
                baseDir,
                isBinary,
                settings.saveTextureImages,
                savedTexturePaths,
                bufferName,
                log);
        }
    }

    detail::writeFastGltfAsset(asset, filename, isBinary);
}

/**
 * @brief Saves a mesh to a file with the given filename.
 *
 * @note Currently, this function has several limitations:
 *  1) only a single set of texture coordinates is exported (TEXCOORD_0).
 *     Per-wedge texture coordinates have priority over per-vertex ones.
 *  2) output primitives are organized by per-face or per-vertex material
 *     indices (per-face has priority). If per-vertex material indices are used,
 *     a face will arbitrarily inherit the material of its first vertex.
 *  3) even if different meshes were to share the same data, it would be
 *     duplicated. Each mesh is exported without consideration to the other
 *     meshes' data
 *
 * @tparam MeshType The type of mesh to save. It must satisfy the MeshConcept.
 * @tparam LogType The type of logger to use. It must satisfy the LoggerConcept.
 *
 * @param[in] m: The mesh object to save.
 * @param[in] filename: The filename of the file where to save the mesh data.
 * @param[in] settings: Settings for saving the file.
 * @param[in, out] log: The logger object to use for logging messages during
 * saving.
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void saveGltf(
    const MeshType&     m,
    const std::string&  filename,
    const SaveSettings& settings = SaveSettings(),
    LogType&            log      = nullLogger)
{
    saveGltf(std::span<const MeshType, 1>(&m, 1), filename, settings, log);
}

} // namespace vcl

#endif // VCL_IO_MESH_GLTF_SAVE_H
