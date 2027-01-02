// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_GLTF_DETAIL_LOAD_MESH_H
#define VCL_IO_MESH_GLTF_DETAIL_LOAD_MESH_H

#include <vclib/io/image/load.h>
#include <vclib/io/mesh/settings.h>

#include <vclib/algorithms/mesh.h>
#include <vclib/mesh.h>
#include <vclib/space/complex.h>
#include <vclib/space/core.h>

#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace vcl::detail {

enum class GltfAttrType {
    POSITION,
    NORMAL,
    COLOR_0,
    TEXCOORD_0,
    TANGENT,
    TRI_INDICES,
    LINE_INDICES,
};
inline const std::array<std::string, 5>
    GLTF_ATTR_STR {"POSITION", "NORMAL", "COLOR_0", "TEXCOORD_0", "TANGENT"};

using GltfPrimitiveAttributeKey = std::map<std::string, std::size_t>;

struct GltfVertexBufferKey
{
    GltfPrimitiveAttributeKey  attributes;
    std::optional<std::size_t> materialIndex;

    auto operator<=>(const GltfVertexBufferKey&) const = default;
};

template<typename Scalar, std::size_t N>
using FastGltfVec = fastgltf::math::
    vec<std::conditional_t<std::is_same_v<Scalar, double>, double, float>, N>;

inline GltfPrimitiveAttributeKey gltfPrimitiveAttributeKey(
    const fastgltf::Primitive& p)
{
    GltfPrimitiveAttributeKey key;
    for (const auto& attr : p.attributes) {
        key.emplace(attr.name, attr.accessorIndex);
    }
    return key;
}

inline std::pair<const void*, std::size_t> getGltfDataSourceBytes(
    const fastgltf::DataSource& data)
{
    return std::visit(
        [](const auto& arg) -> std::pair<const void*, std::size_t> {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (
                std::is_same_v<T, fastgltf::sources::Array> ||
                std::is_same_v<T, fastgltf::sources::Vector> ||
                std::is_same_v<T, fastgltf::sources::ByteView>) {
                return {arg.bytes.data(), arg.bytes.size()};
            }
            return {nullptr, 0};
        },
        data);
}

/**
 * @brief Returns the path of the image of a glTF texture, and decodes the image
 * if it is embedded in the file and `loadEmbeddedImage` is true.
 *
 * An external image is not loaded here: the mesh loader loads it from its path
 * with loadTextureImages(), when the LoadSettings ask for it.
 *
 * @param[in] loadEmbeddedImage: If true, decodes embedded images (data URIs and
 * buffer views). If false, only records the texture path.
 * @param[out] uri: the path of the image, or `embedded:texture_<textureId>` for
 * an embedded image.
 * @return the decoded embedded image, or a null image.
 */
inline Image loadGltfTextureImage(
    const fastgltf::Asset& asset,
    const fastgltf::Image& img,
    std::size_t            textureId,
    bool                   loadEmbeddedImage,
    std::string&           uri)
{
    Image timg;
    uri.clear();

    std::visit(
        [&](const auto& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, fastgltf::sources::URI>) {
                // external image: only its path; loadTextureImages() loads it
                // when the LoadSettings ask for it
                uri = arg.uri->fspath().generic_string();
            }
            else if constexpr (std::is_same_v<
                                   T,
                                   fastgltf::sources::BufferView>) {
                if (loadEmbeddedImage &&
                    arg.bufferViewIndex < asset.bufferViews.size()) {
                    const fastgltf::BufferView& bv =
                        asset.bufferViews[arg.bufferViewIndex];
                    if (bv.bufferIndex < asset.buffers.size()) {
                        const auto [ptr, size] = getGltfDataSourceBytes(
                            asset.buffers[bv.bufferIndex].data);
                        if (ptr != nullptr &&
                            bv.byteOffset + bv.byteLength <= size) {
                            timg = loadImage(
                                static_cast<const std::byte*>(ptr) +
                                    bv.byteOffset,
                                bv.byteLength);
                        }
                    }
                }
            }
            else if constexpr (
                std::is_same_v<T, fastgltf::sources::Array> ||
                std::is_same_v<T, fastgltf::sources::Vector> ||
                std::is_same_v<T, fastgltf::sources::ByteView>) {
                if (loadEmbeddedImage) {
                    timg = loadImage(arg.bytes.data(), arg.bytes.size());
                }
            }
        },
        img.data);

    if (uri.empty()) {
        uri = std::string(TextureDescriptor::EMBEDDED_PREFIX) + "texture_" +
              std::to_string(textureId);
    }

    return timg;
}

template<MeshConcept MeshType>
ushort loadGltfPrimitiveMaterial(
    MeshType&                  m,
    MeshInfo&                  info,
    const fastgltf::Asset&     asset,
    const fastgltf::Primitive& p,
    const LoadSettings&        settings)
{
    ushort idx = USHORT_NULL;

    if (p.materialIndex.has_value() &&
        *p.materialIndex < asset.materials.size()) {
        vcl::Color          baseColor, emissiveColor;
        Material::AlphaMode alphaMode;
        double metallic, roughness, alphaCutoff, normalScale, occlusionStrength;
        bool   doubleSided;

        using OptTexId = std::optional<std::size_t>;
        OptTexId baseColorTextureId, metallicRoughnessTextureId,
            normalTextureId, occlusionTextureId, emissiveTextureId;

        // extensions data
        double   clearcoatFactor      = 0.0;
        double   clearcoatRoughness   = 0.0;
        double   clearcoatNormalScale = 1.0;
        OptTexId clearcoatTextureId;
        OptTexId clearcoatRoughnessTextureId;
        OptTexId clearcoatNormalTextureId;
        double   specularFactor = 1.0;
        Point3f  specularColor  = Point3f(1.0f, 1.0f, 1.0f);
        OptTexId specularTextureId;
        OptTexId specularColorTextureId;
        double   emissiveStrength   = 1.0;
        double   anisotropyStrength = 0.0;
        double   anisotropyRotation = 0.0;
        OptTexId anisotropyTextureId;

        const fastgltf::Material& mat = asset.materials[*p.materialIndex];

        std::string matName = mat.name;

        auto getTexIndex = [](const auto& texOpt) -> OptTexId {
            if (texOpt.has_value()) {
                return texOpt->textureIndex;
            }
            return std::nullopt;
        };

        // baseColorFactor
        for (uint i = 0; i < 4; ++i) {
            baseColor[i] =
                static_cast<uint8_t>(mat.pbrData.baseColorFactor[i] * 255.0);
        }

        // baseColorTexture
        baseColorTextureId = getTexIndex(mat.pbrData.baseColorTexture);

        // metallicFactor & roughnessFactor
        metallic  = mat.pbrData.metallicFactor;
        roughness = mat.pbrData.roughnessFactor;

        metallicRoughnessTextureId =
            getTexIndex(mat.pbrData.metallicRoughnessTexture);

        // emissiveFactor
        for (uint i = 0; i < 3; ++i) {
            emissiveColor[i] =
                static_cast<uint8_t>(mat.emissiveFactor[i] * 255.0);
        }

        // emissiveTexture
        emissiveTextureId = getTexIndex(mat.emissiveTexture);

        // normalTexture
        normalTextureId = getTexIndex(mat.normalTexture);
        normalScale =
            mat.normalTexture.has_value() ? mat.normalTexture->scale : 1.0;

        // occlusionTexture
        occlusionTextureId = getTexIndex(mat.occlusionTexture);
        occlusionStrength  = mat.occlusionTexture.has_value() ?
                                 mat.occlusionTexture->strength :
                                 1.0;

        // doubleSided
        doubleSided = mat.doubleSided;

        // alphaMode
        switch (mat.alphaMode) {
        case fastgltf::AlphaMode::Mask:
            alphaMode = Material::AlphaMode::ALPHA_MASK;
            break;
        case fastgltf::AlphaMode::Blend:
            alphaMode = Material::AlphaMode::ALPHA_BLEND;
            break;
        case fastgltf::AlphaMode::Opaque:
        default: alphaMode = Material::AlphaMode::ALPHA_OPAQUE; break;
        }

        // alphaCutoff
        alphaCutoff = mat.alphaCutoff;

        // extensions

        // KHR_materials_anisotropy
        if (mat.anisotropy.has_value()) {
            anisotropyStrength = std::clamp(
                static_cast<double>(mat.anisotropy->anisotropyStrength),
                0.0,
                1.0);
            anisotropyRotation = mat.anisotropy->anisotropyRotation;
            anisotropyTextureId =
                getTexIndex(mat.anisotropy->anisotropyTexture);
        }

        // KHR_materials_clearcoat
        if (mat.clearcoat.has_value()) {
            clearcoatFactor    = mat.clearcoat->clearcoatFactor;
            clearcoatRoughness = mat.clearcoat->clearcoatRoughnessFactor;
            clearcoatTextureId = getTexIndex(mat.clearcoat->clearcoatTexture);
            clearcoatRoughnessTextureId =
                getTexIndex(mat.clearcoat->clearcoatRoughnessTexture);
            clearcoatNormalTextureId =
                getTexIndex(mat.clearcoat->clearcoatNormalTexture);
            if (mat.clearcoat->clearcoatNormalTexture.has_value()) {
                clearcoatNormalScale =
                    mat.clearcoat->clearcoatNormalTexture->scale;
            }
        }

        // KHR_materials_emissive_strength
        emissiveStrength = mat.emissiveStrength;

        // KHR_materials_specular
        if (mat.specular.has_value()) {
            specularFactor = mat.specular->specularFactor;
            specularColor  = Point3f(
                mat.specular->specularColorFactor[0],
                mat.specular->specularColorFactor[1],
                mat.specular->specularColorFactor[2]);
            specularTextureId = getTexIndex(mat.specular->specularTexture);
            specularColorTextureId =
                getTexIndex(mat.specular->specularColorTexture);
        }

        // function to load a texture in a material
        auto loadTextureInMaterial = [&](Material&             vclMat,
                                         OptTexId              textureIdOpt,
                                         Material::TextureType type) {
            if (!textureIdOpt.has_value() ||
                *textureIdOpt >= asset.textures.size()) {
                return;
            }
            std::size_t              textureId = *textureIdOpt;
            const fastgltf::Texture& tex       = asset.textures[textureId];
            if (!tex.imageIndex.has_value() ||
                *tex.imageIndex >= asset.images.size()) {
                return;
            }
            const fastgltf::Image& img = asset.images[*tex.imageIndex];

            std::string uri;
            Image       timg = loadGltfTextureImage(
                asset,
                img,
                textureId,
                settings.loadEmbeddedTextureImages(),
                uri);

            vcl::TextureDescriptor& texture = vclMat.textureDescriptor(type);
            texture.path()                  = uri;

            // set sampler parameters
            if (tex.samplerIndex.has_value() &&
                *tex.samplerIndex < asset.samplers.size()) {
                const fastgltf::Sampler& sampler =
                    asset.samplers[*tex.samplerIndex];
                if (sampler.minFilter.has_value()) {
                    texture.minFilter() =
                        static_cast<TextureDescriptor::MinificationFilter>(
                            toUnderlying(*sampler.minFilter));
                }
                if (sampler.magFilter.has_value()) {
                    texture.magFilter() =
                        static_cast<TextureDescriptor::MagnificationFilter>(
                            toUnderlying(*sampler.magFilter));
                }
                texture.wrapU() = static_cast<TextureDescriptor::WrapMode>(
                    toUnderlying(sampler.wrapS));
                texture.wrapV() = static_cast<TextureDescriptor::WrapMode>(
                    toUnderlying(sampler.wrapT));
            }

            if (!timg.isNull()) {
                timg.colorSpace() = Material::textureTypeToColorSpace(type);
                m.pushTextureImage(uri, std::move(timg));
            }
        };

        /* Put the data in the mesh */

        if constexpr (HasMaterials<MeshType>) {
            Material vclMat;
            vclMat.name()                 = matName;
            vclMat.baseColor()            = baseColor;
            vclMat.metallic()             = metallic;
            vclMat.roughness()            = roughness;
            vclMat.emissiveColor()        = emissiveColor;
            vclMat.alphaMode()            = alphaMode;
            vclMat.alphaCutoff()          = alphaCutoff;
            vclMat.doubleSided()          = doubleSided;
            vclMat.normalScale()          = normalScale;
            vclMat.occlusionStrength()    = occlusionStrength;
            vclMat.specularFactor()       = specularFactor;
            vclMat.specularColor()        = specularColor;
            vclMat.emissiveStrength()     = emissiveStrength;
            vclMat.clearcoatFactor()      = clearcoatFactor;
            vclMat.clearcoatRoughness()   = clearcoatRoughness;
            vclMat.clearcoatNormalScale() = clearcoatNormalScale;
            vclMat.anisotropyStrength()   = anisotropyStrength;
            vclMat.anisotropyRotation()   = anisotropyRotation;

            const std::array<std::pair<OptTexId, Material::TextureType>, 11>
                textureSlots = {
                    {
                     {baseColorTextureId, Material::TextureType::BASE_COLOR},
                     {metallicRoughnessTextureId,
                         Material::TextureType::METALLIC_ROUGHNESS},
                     {normalTextureId, Material::TextureType::NORMAL},
                     {occlusionTextureId, Material::TextureType::OCCLUSION},
                     {emissiveTextureId, Material::TextureType::EMISSIVE},
                     {anisotropyTextureId,
                         Material::TextureType::ANISOTROPY},
                     {clearcoatTextureId, Material::TextureType::CLEARCOAT},
                     {clearcoatRoughnessTextureId,
                         Material::TextureType::CLEARCOAT_ROUGHNESS},
                     {clearcoatNormalTextureId,
                         Material::TextureType::CLEARCOAT_NORMAL},
                     {specularTextureId, Material::TextureType::SPECULAR},
                     {specularColorTextureId,
                         Material::TextureType::SPECULAR_COLOR},
                     }
            };
            for (const auto& [texId, texType] : textureSlots) {
                loadTextureInMaterial(vclMat, texId, texType);
            }

            m.pushMaterial(vclMat);
            info.setMaterials();
            idx = static_cast<ushort>(
                m.materialCount() - 1); // index of the added material
            if constexpr (HasColor<MeshType>) {
                // set mesh color to white when materials are used
                m.color() = Color::White;
            }
        }
        else if constexpr (HasColor<MeshType>) {
            // base color is set to the mesh color only if the mesh has no
            // materials
            m.color() = baseColor;
        }
    }

    return idx;
}

template<MeshConcept MeshType, typename Scalar>
bool populateGltfTriangles(
    MeshType&     m,
    uint          firstVertex,
    const Scalar* triArray,
    uint          triCount)
{
    using IndexType = IndexType<MeshType>;
    if constexpr (HasFaces<MeshType>) {
        if (triArray != nullptr) {
            IndexType fi = m.addFaces(triCount);
            for (uint i = 0; i < triCount * 3; i += 3, ++fi) {
                auto f = m.face(fi);
                if constexpr (HasPolygons<MeshType>) {
                    f.resizeVertices(3);
                }
                for (int j = 0; j < 3; ++j) {
                    f.setVertex(j, firstVertex + triArray[i + j]);
                }
            }
        }
        else {
            triCount     = (m.vertexCount() - firstVertex) / 3;
            IndexType fi = m.addFaces(triCount);
            for (uint i = 0; i < triCount * 3; i += 3, ++fi) {
                auto f = m.face(fi);
                if constexpr (HasPolygons<MeshType>) {
                    f.resizeVertices(3);
                }
                for (uint j = 0; j < 3; ++j) {
                    f.setVertex(j, firstVertex + i + j);
                }
            }
        }
        return true;
    }
    else {
        return false;
    }
}

template<MeshConcept MeshType, typename Scalar>
bool populateGltfLines(
    MeshType&     m,
    uint          firstVertex,
    const Scalar* lineArray,
    uint          lineCount)
{
    using IndexType = IndexType<MeshType>;
    if constexpr (HasEdges<MeshType>) {
        if (lineArray != nullptr) {
            IndexType ei = m.addEdges(lineCount);
            for (uint i = 0; i < lineCount * 2; i += 2, ++ei) {
                auto e = m.edge(ei);
                e.setVertices(
                    firstVertex + lineArray[i], firstVertex + lineArray[i + 1]);
            }
        }
        else {
            lineCount    = (m.vertexCount() - firstVertex) / 2;
            IndexType ei = m.addEdges(lineCount);
            for (uint i = 0; i < lineCount * 2; i += 2, ++ei) {
                auto e = m.edge(ei);
                e.setVertices(firstVertex + i, firstVertex + i + 1);
            }
        }
        return true;
    }
    else {
        return false;
    }
}

/**
 * @brief Loads the attribute `attr` from the primitive `p` contained in
 * `asset`.
 *
 * If `attr` is `POSITION` and the primitive does not contain it, throws
 * `std::runtime_error`.
 *
 * @return true if the attribute has been loaded into the mesh.
 */
template<MeshConcept MeshType>
bool loadGltfAttribute(
    MeshType&                  m,
    uint                       startingVertex,
    bool                       enableOptionalComponents,
    const fastgltf::Asset&     asset,
    const fastgltf::Primitive& p,
    GltfAttrType               attr)
{
    using enum GltfAttrType;

    if (attr == TRI_INDICES) {
        if (p.type != fastgltf::PrimitiveType::Triangles) {
            return false;
        }
        if constexpr (HasFaces<MeshType>) {
            using IndexType = IndexType<MeshType>;
            if (p.indicesAccessor.has_value() &&
                *p.indicesAccessor < asset.accessors.size()) {
                const fastgltf::Accessor& accessor =
                    asset.accessors[*p.indicesAccessor];
                const uint triCount = static_cast<uint>(accessor.count / 3);
                const IndexType firstFace = m.addFaces(triCount);
                fastgltf::iterateAccessorWithIndex<std::uint32_t>(
                    asset,
                    accessor,
                    [&](std::uint32_t vertexIndex, std::size_t idx) {
                        auto f = m.face(firstFace + idx / 3);
                        if constexpr (HasPolygons<MeshType>) {
                            if (idx % 3 == 0) {
                                f.resizeVertices(3);
                            }
                        }
                        f.setVertex(idx % 3, startingVertex + vertexIndex);
                    });
                return true;
            }
            return populateGltfTriangles<MeshType, uint>(
                m, startingVertex, nullptr, 0);
        }
        return false;
    }

    if (attr == LINE_INDICES) {
        if (p.type != fastgltf::PrimitiveType::Lines) {
            return false;
        }
        if constexpr (HasEdges<MeshType>) {
            using IndexType = IndexType<MeshType>;
            if (p.indicesAccessor.has_value() &&
                *p.indicesAccessor < asset.accessors.size()) {
                const fastgltf::Accessor& accessor =
                    asset.accessors[*p.indicesAccessor];
                const uint lineCount = static_cast<uint>(accessor.count / 2);
                const IndexType firstEdge  = m.addEdges(lineCount);
                std::uint32_t   prevVertex = 0;
                fastgltf::iterateAccessorWithIndex<std::uint32_t>(
                    asset,
                    accessor,
                    [&](std::uint32_t vertexIndex, std::size_t idx) {
                        if (idx % 2 == 0) {
                            prevVertex = vertexIndex;
                        }
                        else {
                            m.edge(firstEdge + idx / 2)
                                .setVertices(
                                    startingVertex + prevVertex,
                                    startingVertex + vertexIndex);
                        }
                    });
                return true;
            }
            return populateGltfLines<MeshType, uint>(
                m, startingVertex, nullptr, 0);
        }
        return false;
    }

    auto attrIt = p.findAttribute(GLTF_ATTR_STR[toUnderlying(attr)]);
    if (attrIt == p.attributes.end() ||
        attrIt->accessorIndex >= asset.accessors.size()) {
        if (attr == POSITION) {
            throw std::runtime_error("File has not 'Position' attribute");
        }
        return false;
    }

    const fastgltf::Accessor& accessor = asset.accessors[attrIt->accessorIndex];

    switch (attr) {
    case POSITION: {
        using PosType = PositionType<MeshType>;
        using Scalar  = typename PosType::ScalarType;
        using Vec3    = FastGltfVec<Scalar, 3>;

        uint base = m.addVertices(static_cast<uint>(accessor.count));
        fastgltf::iterateAccessorWithIndex<Vec3>(
            asset, accessor, [&](const Vec3& pos, std::size_t idx) {
                m.vertex(base + idx).position() =
                    PosType(pos[0], pos[1], pos[2]);
            });
        return true;
    }
    case NORMAL: {
        if constexpr (HasVertexNormal<MeshType>) {
            using NormalType = typename VertexType<MeshType>::NormalType;
            using Scalar     = typename NormalType::ScalarType;
            using Vec3       = FastGltfVec<Scalar, 3>;

            if (enableOptionalComponents) {
                enableIfVertexNormalOptional(m);
            }
            if (m.isVertexNormalAvailable()) {
                fastgltf::iterateAccessorWithIndex<Vec3>(
                    asset, accessor, [&](const Vec3& norm, std::size_t idx) {
                        m.vertex(startingVertex + idx).normal() =
                            NormalType(norm[0], norm[1], norm[2]);
                    });
                return true;
            }
        }
        return false;
    }
    case COLOR_0: {
        if constexpr (HasVertexColor<MeshType>) {
            if (enableOptionalComponents) {
                enableIfVertexColorOptional(m);
            }
            if (m.isVertexColorAvailable()) {
                const float scale =
                    (accessor.componentType == fastgltf::ComponentType::Float ||
                     accessor.normalized) ?
                        255.0f :
                        1.0f;
                auto toU8 = [scale](float val) {
                    return static_cast<uint8_t>(
                        std::clamp(std::lround(val * scale), 0L, 255L));
                };
                if (accessor.type == fastgltf::AccessorType::Vec3) {
                    fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
                        asset,
                        accessor,
                        [&](const fastgltf::math::fvec3& col, std::size_t idx) {
                            m.vertex(startingVertex + idx).color() = vcl::Color(
                                toU8(col[0]), toU8(col[1]), toU8(col[2]), 255);
                        });
                    return true;
                }
                else if (accessor.type == fastgltf::AccessorType::Vec4) {
                    fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
                        asset,
                        accessor,
                        [&](const fastgltf::math::fvec4& col, std::size_t idx) {
                            m.vertex(startingVertex + idx).color() = vcl::Color(
                                toU8(col[0]),
                                toU8(col[1]),
                                toU8(col[2]),
                                toU8(col[3]));
                        });
                    return true;
                }
            }
        }
        return false;
    }
    case TEXCOORD_0: {
        if constexpr (HasVertexTexCoord<MeshType>) {
            using TexCoordType = typename VertexType<MeshType>::TexCoordType;
            using Scalar       = typename TexCoordType::ScalarType;
            using Vec2         = FastGltfVec<Scalar, 2>;

            if (enableOptionalComponents) {
                enableIfVertexTexCoordOptional(m);
            }
            if (m.isVertexTexCoordAvailable()) {
                fastgltf::iterateAccessorWithIndex<Vec2>(
                    asset, accessor, [&](const Vec2& tc, std::size_t idx) {
                        m.vertex(startingVertex + idx).texCoord() =
                            TexCoordType(tc[0], Scalar(1) - tc[1]);
                    });
                return true;
            }
        }
        return false;
    }
    case TANGENT: {
        if constexpr (HasVertexTangent<MeshType>) {
            using TangentType = typename VertexType<MeshType>::TangentType;
            using Scalar      = typename TangentType::ScalarType;
            using Vec4        = FastGltfVec<Scalar, 4>;

            if (enableOptionalComponents) {
                enableIfVertexTangentOptional(m);
            }
            if (m.isVertexTangentAvailable()) {
                fastgltf::iterateAccessorWithIndex<Vec4>(
                    asset, accessor, [&](const Vec4& tang, std::size_t idx) {
                        m.vertex(startingVertex + idx).tangent() =
                            TangentType(tang[0], tang[1], tang[2]);
                        m.vertex(startingVertex + idx).tangentRightHanded() =
                            (tang[3] >= 0);
                    });
                return true;
            }
        }
        return false;
    }
    default: return false;
    }
}

template<MeshConcept MeshType>
void loadGltfVertexAttributes(
    MeshType&                  m,
    MeshInfo&                  info,
    uint                       firstVertex,
    const fastgltf::Asset&     asset,
    const fastgltf::Primitive& p,
    const LoadSettings&        settings)
{
    auto loadAttr = [&](GltfAttrType attr) {
        return loadGltfAttribute(
            m, firstVertex, settings.enableOptionalComponents, asset, p, attr);
    };

    // load vertex position attribute
    loadAttr(GltfAttrType::POSITION);
    info.setVertices();

    if (loadAttr(GltfAttrType::NORMAL))
        info.setVertexNormal();

    if (loadAttr(GltfAttrType::COLOR_0))
        info.setVertexColor();

    if (loadAttr(GltfAttrType::TEXCOORD_0))
        info.setVertexTexCoord();

    if (loadAttr(GltfAttrType::TANGENT))
        info.setVertexTangent();
}

template<MeshConcept MeshType>
void assignGltfPrimitiveMaterial(
    MeshType&           m,
    MeshInfo&           info,
    ushort              materialId,
    bool                useFaceMaterial,
    bool                loadedTriangles,
    uint                firstFace,
    bool                loadedEdges,
    uint                firstEdge,
    uint                firstVertex,
    uint                vertexCount,
    const LoadSettings& settings)
{
    if (materialId == USHORT_NULL) {
        return;
    }

    if (useFaceMaterial) {
        if constexpr (HasFaces<MeshType> && HasFaceMaterialIndex<MeshType>) {
            if (!loadedTriangles) {
                return;
            }
            if (settings.enableOptionalComponents) {
                enableIfFaceMaterialIndexOptional(m);
            }
            if (m.isFaceMaterialIndexAvailable()) {
                for (uint f = firstFace; f < m.faceCount(); ++f) {
                    m.face(f).materialIndex() = materialId;
                }
                info.setFaceMaterialIndex();
            }
        }
        return;
    }

    if constexpr (HasVertexMaterialIndex<MeshType>) {
        if (settings.enableOptionalComponents) {
            enableIfVertexMaterialIndexOptional(m);
        }
        if (!m.isVertexMaterialIndexAvailable()) {
            return;
        }
        if (loadedTriangles) {
            if constexpr (HasFaces<MeshType>) {
                for (uint f = firstFace; f < m.faceCount(); ++f) {
                    for (auto v : m.face(f).vertices()) {
                        v.materialIndex() = materialId;
                    }
                }
            }
        }
        else if (loadedEdges) {
            if constexpr (HasEdges<MeshType>) {
                for (uint e = firstEdge; e < m.edgeCount(); ++e) {
                    m.edge(e).vertex(0).materialIndex() = materialId;
                    m.edge(e).vertex(1).materialIndex() = materialId;
                }
            }
        }
        else {
            for (uint v = firstVertex; v < firstVertex + vertexCount; ++v) {
                m.vertex(v).materialIndex() = materialId;
            }
        }
        info.setVertexMaterialIndex();
    }
}

/**
 * @brief loads the given primitive into the mesh
 * @param m
 * @param info
 * @param asset
 * @param p
 */
template<MeshConcept MeshType, LoggerConcept LogType>
void loadGltfMeshPrimitive(
    MeshType&                                             m,
    MeshInfo&                                             info,
    const fastgltf::Asset&                                asset,
    const fastgltf::Primitive&                            p,
    const LoadSettings&                                   settings,
    [[maybe_unused]] LogType&                             log,
    std::map<GltfVertexBufferKey, std::pair<uint, uint>>& loadedVertexBuffers)
{
    const ushort materialId =
        loadGltfPrimitiveMaterial(m, info, asset, p, settings);

    bool useFaceMat = false;
    if constexpr (HasFaces<MeshType> && HasFaceMaterialIndex<MeshType>) {
        if (p.type == fastgltf::PrimitiveType::Triangles) {
            useFaceMat = settings.enableOptionalComponents ||
                         m.isFaceMaterialIndexAvailable();
        }
    }

    // Primitives sharing the same vertex attribute accessors reuse the same
    // vertex range when materials are stored per-face. When falling back to
    // per-vertex materials, include the material index in the key so primitives
    // with different materials (or without one) do not overwrite each other.
    const GltfVertexBufferKey key {
        gltfPrimitiveAttributeKey(p),
        useFaceMat ? std::nullopt : p.materialIndex};

    const auto [it, inserted] =
        loadedVertexBuffers.try_emplace(key, m.vertexCount(), 0u);
    if (inserted) {
        loadGltfVertexAttributes(m, info, it->second.first, asset, p, settings);
        it->second.second = m.vertexCount() - it->second.first;
    }
    const auto [firstVertex, vertexCount] = it->second;

    uint firstFace       = 0;
    bool loadedTriangles = false;
    if constexpr (HasFaces<MeshType>) {
        // if primitive type is TRIANGLES
        if (p.type == fastgltf::PrimitiveType::Triangles) {
            firstFace       = m.faceCount();
            loadedTriangles = loadGltfAttribute(
                m,
                firstVertex,
                settings.enableOptionalComponents,
                asset,
                p,
                GltfAttrType::TRI_INDICES);
            if (loadedTriangles) {
                info.setTriangleMesh();
                info.setFaces();
                info.setFaceVertexReferences();
            }
        }
    }

    uint firstEdge   = 0;
    bool loadedEdges = false;
    if constexpr (HasEdges<MeshType>) {
        // if primitive type is LINES, we can load edges
        if (p.type == fastgltf::PrimitiveType::Lines) {
            firstEdge   = m.edgeCount();
            loadedEdges = loadGltfAttribute(
                m,
                firstVertex,
                settings.enableOptionalComponents,
                asset,
                p,
                GltfAttrType::LINE_INDICES);
            if (loadedEdges) {
                info.setEdges();
                info.setEdgeVertexReferences();
            }
        }
    }

    assignGltfPrimitiveMaterial(
        m,
        info,
        materialId,
        useFaceMat,
        loadedTriangles,
        firstFace,
        loadedEdges,
        firstEdge,
        firstVertex,
        vertexCount,
        settings);
}

/**
 * @brief loads a mesh from gltf file.
 * It merges all the primitives in the loaded mesh.
 *
 * @param m: the mesh that will contain the loaded mesh
 * @param fm: fastgltf structure of the mesh to load
 * @param asset: fastgltf asset
 * @param basePath: directory containing the glTF file: the mesh base path, from
 * which the external texture images are loaded
 */
template<
    MeshConcept     MeshType,
    Matrix44Concept MatrixType,
    LoggerConcept   LogType>
void gltfLoadMesh(
    MeshType&                    m,
    MeshInfo&                    info,
    const fastgltf::Mesh&        fm,
    const fastgltf::Asset&       asset,
    const std::filesystem::path& basePath,
    const MatrixType&            transf,
    const LoadSettings&          settings,
    LogType&                     log)
{
    if constexpr (HasName<MeshType>) {
        if (!fm.name.empty()) {
            m.name() = fm.name;
        }
    }
    if constexpr (HasMaterials<MeshType>) {
        m.meshBasePath() = (basePath.empty() || basePath == ".") ?
                               "" :
                               (basePath / "").generic_string();
    }

    log.startProgress("Reading primitives", fm.primitives.size());

    std::map<GltfVertexBufferKey, std::pair<uint, uint>> loadedVertexBuffers;

    // for each primitive, load it into the mesh
    for (uint i = 0; const fastgltf::Primitive& p : fm.primitives) {
        loadGltfMeshPrimitive(
            m, info, asset, p, settings, log, loadedVertexBuffers);
        log.progress(++i);
    }

    log.endProgress();

    if constexpr (HasMaterials<MeshType>) {
        if (settings.loadExternalTextureImages()) {
            // embedded images are already handled above: this loads external
            // ones from the paths of the texture descriptors
            loadTextureImages(m, m.meshBasePath(), BitSet16::ALL(), log);
        }
    }

    if constexpr (HasTransformMatrix<MeshType>) {
        m.transformMatrix() = transf;
    }
    else {
        // if the mesh does not have a transform matrix, apply the
        // transformation matrix to the vertices
        vcl::applyTransformMatrix(m, transf);
    }

    log.log(
        LogType::MESSAGE_LOG,
        "Loaded mesh '{}' with {} primitives.",
        fm.name,
        fm.primitives.size());
}

} // namespace vcl::detail

#endif // VCL_IO_MESH_GLTF_DETAIL_LOAD_MESH_H
