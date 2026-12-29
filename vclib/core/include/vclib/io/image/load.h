// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_LOAD_H
#define VCL_IO_IMAGE_LOAD_H

#ifdef VCLIB_WITH_QT
#include "qt/load.h"
#endif

#ifdef VCLIB_WITH_STB
#include "stb/load.h"
#endif

#include <vclib/io/file_format.h>
#include <vclib/io/file_info.h>

#include <vclib/mesh.h>
#include <vclib/space/core.h>

#include <cstddef>
#include <exception>
#include <memory>
#include <set>
#include <string>

namespace vcl {

namespace detail {

inline Image imageFromLoadedData(
    const std::shared_ptr<unsigned char>& data,
    int                                   w,
    int                                   h)
{
    if (!data) {
        return Image();
    }
    return Image(data.get(), w, h);
}

} // namespace detail

/**
 * @brief Returns the set of image formats supported for loading.
 *
 * The set contains all the image formats that can be loaded using all the
 * external libraries compiled with VCLib.
 *
 * @return A set of image formats supported for loading.
 */
inline std::set<FileFormat> loadImageFormats()
{
    std::set<FileFormat> ff;

#ifdef VCLIB_WITH_QT
    auto fqt = qt::loadImageFormats();
    ff.insert(fqt.begin(), fqt.end());
#endif

#ifdef VCLIB_WITH_STB
    auto fstb = stb::loadImageFormats();
    ff.insert(fstb.begin(), fstb.end());
#endif
    return ff;
}

inline std::shared_ptr<unsigned char> loadImageData(
    const std::string&    filename,
    [[maybe_unused]] int& w,
    [[maybe_unused]] int& h)
{
    FileFormat ff = FileInfo::fileFormat(filename);

#ifdef VCLIB_WITH_QT
    if (qt::loadImageFormats().contains(ff)) {
        return qt::loadImageData(filename, w, h);
    }
#endif

#ifdef VCLIB_WITH_STB
    if (stb::loadImageFormats().contains(ff)) {
        return stb::loadImageData(filename, w, h);
    }
#endif
    throw UnknownFileFormatException(ff.extensions().front());
}

/**
 * @brief Loads raw RGBA8 image pixel data from an encoded image buffer in
 * memory.
 *
 * @param[in] buffer: Pointer to the encoded image bytes in memory.
 * @param[in] size: Size of the encoded image buffer in bytes.
 * @param[out] w: Width of the loaded image in pixels.
 * @param[out] h: Height of the loaded image in pixels.
 * @return A shared pointer to the decoded RGBA8 pixel data, or nullptr if
 * decoding fails or no image backend is available.
 */
inline std::shared_ptr<unsigned char> loadImageData(
    const void*           buffer,
    std::size_t           size,
    [[maybe_unused]] int& w,
    [[maybe_unused]] int& h)
{
    if (!buffer || size == 0) {
        return nullptr;
    }

#ifdef VCLIB_WITH_QT
    if (auto ptr = qt::loadImageData(buffer, size, w, h)) {
        return ptr;
    }
#endif

#ifdef VCLIB_WITH_STB
    if (auto ptr = stb::loadImageData(buffer, size, w, h)) {
        return ptr;
    }
#endif
    return nullptr;
}

inline Image loadImage(const std::string& filename)
{
    int  w    = 0;
    int  h    = 0;
    auto data = loadImageData(filename, w, h);
    return detail::imageFromLoadedData(data, w, h);
}

/**
 * @brief Loads an Image from an encoded image buffer in memory.
 *
 * @param[in] buffer: Pointer to the encoded image bytes in memory.
 * @param[in] size: Size of the encoded image buffer in bytes.
 * @return The loaded Image, or a null Image if decoding fails.
 */
inline Image loadImage(const void* buffer, std::size_t size)
{
    int  w    = 0;
    int  h    = 0;
    auto data = loadImageData(buffer, size, w, h);
    return detail::imageFromLoadedData(data, w, h);
}

/**
 * @brief Loads a single texture image from a file, resolving relative paths
 * against the given base path.
 *
 * Resolves `texturePath` against `basePath` using FileInfo::resolvePath()
 * (absolute paths are used as they are), loads the image, and sets its color
 * space according to `textureType`.
 *
 * If the file cannot be read, or its image format is not supported, a warning
 * is logged to `log` and a null Image is returned without throwing. If
 * `texturePath` is empty there is no texture to load: a null Image is returned
 * without a warning.
 *
 * @tparam LogType: The type of the logger.
 * @param[in] texturePath: The path of the texture (relative to `basePath`, or
 * absolute).
 * @param[in] basePath: The base directory path used to resolve relative
 * texture paths.
 * @param[in] textureType: The material texture type, used to assign the color
 * space of the loaded image.
 * @param[in] log: The logger to use to log warning messages.
 * @return The loaded Image, or a null Image if loading fails.
 */
template<LoggerConcept LogType = NullLogger>
Image loadTextureImage(
    const std::string&    texturePath,
    const std::string&    basePath    = "",
    Material::TextureType textureType = Material::TextureType::BASE_COLOR,
    LogType&              log         = nullLogger)
{
    if (texturePath.empty()) {
        return Image();
    }

    const std::string resolvedPath =
        FileInfo::resolvePath(basePath, texturePath);

    Image img;
    try {
        img = loadImage(resolvedPath);
    }
    catch (const std::exception& e) {
        log.log(
            LogType::WARNING_LOG,
            "Cannot load texture {}: {}",
            texturePath,
            e.what());
        return Image();
    }

    if (img.isNull()) {
        log.log(LogType::WARNING_LOG, "Cannot load texture {}", texturePath);
    }
    else {
        img.colorSpace() = Material::textureTypeToColorSpace(textureType);
    }

    return img;
}

/**
 * @brief Loads from files the texture images of the materials of a mesh.
 *
 * The images are loaded from the given base path (or the mesh base path if
 * `basePath` is left empty), using the paths stored in the texture descriptors
 * of the materials. Absolute paths are used as they are. Embedded textures
 * (where `TextureDescriptor::embedded()` is true) and images already in the
 * mesh are skipped.
 *
 * @tparam MeshType: The type of the mesh.
 * @tparam LogType: The type of the logger.
 * @param[in] mesh: The mesh containing the materials.
 * @param[in] basePath: The base path where to load the texture images.
 * @param[in] textureTypesToLoad: A BitSet indicating which texture types to
 * load. By default, all texture types are loaded.
 * @param[in] log: The logger to use to log messages.
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void loadTextureImages(
    MeshType&       mesh,
    std::string     basePath           = "",
    const BitSet16& textureTypesToLoad = BitSet16::ALL(),
    LogType&        log = nullLogger) requires HasMaterials<MeshType>
{
    using enum Material::TextureType;
    constexpr uint N_TEXTURE_TYPES = toUnderlying(COUNT);
    static_assert(
        N_TEXTURE_TYPES <= BitSet16::SIZE,
        "BitSet16 is too small for Material::TextureType::COUNT");

    if (basePath.empty()) {
        basePath = mesh.meshBasePath();
    }

    // avoid retrying the same path multiple times within a single call
    std::set<std::string> attemptedPaths;

    for (const Material& mat : mesh.materials()) {
        for (uint i = 0; i < N_TEXTURE_TYPES; ++i) {
            auto texType = static_cast<Material::TextureType>(i);
            // supported textures to load
            if (textureTypesToLoad[i]) {
                const TextureDescriptor& tex = mat.textureDescriptor(i);
                if (!tex.isNull() && !tex.embedded() &&
                    !attemptedPaths.contains(tex.path())) {
                    // if not already loaded
                    if (mesh.textureImage(tex.path()).isNull()) {
                        attemptedPaths.insert(tex.path());
                        Image img = loadTextureImage(
                            tex.path(), basePath, texType, log);
                        if (!img.isNull()) {
                            mesh.pushTextureImage(tex.path(), std::move(img));
                        }
                    }
                }
            }
        }
    }
}

} // namespace vcl

#endif // VCL_IO_IMAGE_LOAD_H
