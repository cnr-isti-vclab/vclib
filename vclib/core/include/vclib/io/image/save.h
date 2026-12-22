// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_SAVE_H
#define VCL_IO_IMAGE_SAVE_H

#include "bmp/save.h"
#include "detail/buffer.h"

#ifdef VCLIB_WITH_QT
#include "qt/save.h"
#endif

#ifdef VCLIB_WITH_STB
#include "stb/save.h"
#endif

#include <vclib/io/file_info.h>

#include <vclib/base.h>
#include <vclib/mesh.h>
#include <vclib/space/core.h>

#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace vcl {

namespace detail {

template<typename SaveFnQt, typename SaveFnStb, typename SaveFnBmp>
inline void dispatchSaveImage(
    const FileFormat&            format,
    [[maybe_unused]] SaveFnQt&&  saveQt,
    [[maybe_unused]] SaveFnStb&& saveStb,
    SaveFnBmp&&                  saveBmp)
{
#ifdef VCLIB_WITH_QT
    if (qt::saveImageFormats().contains(format)) {
        return saveQt();
    }
#endif

#ifdef VCLIB_WITH_STB
    if (stb::saveImageFormats().contains(format)) {
        return saveStb();
    }
#endif

    if (format == FileFormat("bmp")) {
        return saveBmp();
    }
    throw UnknownFileFormatException(
        format.extensions().empty() ? "" : format.extensions().front());
}

} // namespace detail

/**
 * @brief Returns the set of image formats supported for saving.
 *
 * The set contains all the image formats that can be saved using all the
 * external libraries compiled with VCLib, and always `bmp`, which the built-in
 * writer saves when no library does.
 *
 * @return A set of image formats supported for saving.
 */
inline std::set<FileFormat> saveImageFormats()
{
    std::set<FileFormat> ff;

#ifdef VCLIB_WITH_QT
    auto fqt = qt::saveImageFormats();
    ff.insert(fqt.begin(), fqt.end());
#endif

#ifdef VCLIB_WITH_STB
    auto fstb = stb::saveImageFormats();
    ff.insert(fstb.begin(), fstb.end());
#endif

    ff.insert(FileFormat("bmp", "Bitmap")); // the built-in writer
    return ff;
}

inline void saveImageData(
    const std::string&    filename,
    int                   w,
    int                   h,
    const unsigned char*  data,
    [[maybe_unused]] uint quality = 90)
{
    FileFormat ff = FileInfo::fileFormat(filename);

    detail::dispatchSaveImage(
        ff,
        [&]() {
#ifdef VCLIB_WITH_QT
            qt::saveImageData(filename, w, h, data, quality);
#endif
        },
        [&]() {
#ifdef VCLIB_WITH_STB
            stb::saveImageData(filename, w, h, data, quality);
#endif
        },
        [&]() { saveImageToBmp(filename, w, h, data); });
}

/**
 * @brief Encodes raw RGBA8/ABGR image pixel data into a memory buffer in the
 * given image format.
 *
 * @tparam Container: Byte container type satisfying detail::ByteBufferConcept.
 * @param[out] buffer: Destination buffer receiving the encoded image bytes.
 * @param[in] format: Target image format (e.g. "png", "jpg", "bmp").
 * @param[in] w: Width of the image in pixels.
 * @param[in] h: Height of the image in pixels.
 * @param[in] data: Pointer to the pixel data.
 * @param[in] quality: Compression quality for lossy formats (0-100).
 * @throws vcl::UnknownFileFormatException if the format is not supported.
 */
template<detail::ByteBufferConcept Container>
inline void saveImageData(
    Container&            buffer,
    const FileFormat&     format,
    int                   w,
    int                   h,
    const unsigned char*  data,
    [[maybe_unused]] uint quality = 90)
{
    detail::dispatchSaveImage(
        format,
        [&]() {
#ifdef VCLIB_WITH_QT
            qt::saveImageData(buffer, format, w, h, data, quality);
#endif
        },
        [&]() {
#ifdef VCLIB_WITH_STB
            stb::saveImageData(buffer, format, w, h, data, quality);
#endif
        },
        [&]() { saveImageToBmp(buffer, w, h, data); });
}

inline void saveImage(
    const Image&       image,
    const std::string& filename,
    uint               quality = 90)
{
    saveImageData(
        filename, image.width(), image.height(), image.data(), quality);
}

/**
 * @brief Encodes an Image into an existing memory buffer in the given format.
 *
 * @tparam Container: Byte container type satisfying detail::ByteBufferConcept.
 * @param[in] image: The Image to encode.
 * @param[out] buffer: Destination buffer receiving the encoded image bytes.
 * @param[in] format: Target image format (e.g. "png", "jpg", "bmp").
 * @param[in] quality: Compression quality for lossy formats (0-100).
 * @throws vcl::UnknownFileFormatException if the format is not supported.
 */
template<detail::ByteBufferConcept Container>
inline void saveImage(
    const Image&      image,
    Container&        buffer,
    const FileFormat& format,
    uint              quality = 90)
{
    saveImageData(
        buffer, format, image.width(), image.height(), image.data(), quality);
}

/**
 * @brief Encodes an Image into a newly allocated vector of bytes in the given
 * format.
 *
 * @tparam ByteType: Byte element type (size 1, defaults to unsigned char).
 * @param[in] image: The Image to encode.
 * @param[in] format: Target image format (e.g. "png", "jpg", "bmp").
 * @param[in] quality: Compression quality for lossy formats (0-100).
 * @return A vector containing the encoded image bytes.
 * @throws vcl::UnknownFileFormatException if the format is not supported.
 */
template<typename ByteType = unsigned char>
requires (sizeof(ByteType) == 1)
inline std::vector<ByteType> saveImageToBuffer(
    const Image&      image,
    const FileFormat& format,
    uint              quality = 90)
{
    std::vector<ByteType> buffer;
    saveImage(image, buffer, format, quality);
    return buffer;
}

/**
 * @brief Saves the texture images of the materials of a mesh to files.
 *
 * The images are saved in the given base path, using the paths stored in the
 * texture descriptors of the materials.
 *
 * @tparam MeshType: The type of the mesh.
 * @tparam LogType: The type of the logger.
 * @param[in] mesh: The mesh containing the materials and their texture images.
 * @param[in] basePath: The base path where to save the texture images.
 * @param[in] textureTypesToSave: A BitSet indicating which texture types to
 * save. By default, all texture types are saved.
 * @param[in] log: The logger to use to log messages.
 */
template<MeshConcept MeshType, LoggerConcept LogType = NullLogger>
void saveTextureImages(
    const MeshType&    mesh,
    const std::string& basePath,
    const BitSet16&    textureTypesToSave = BitSet16::ALL(),
    LogType&           log = nullLogger) requires HasMaterials<MeshType>
{
    using enum Material::TextureType;
    constexpr uint N_TEXTURE_TYPES = toUnderlying(COUNT);
    static_assert(
        N_TEXTURE_TYPES <= BitSet16::SIZE,
        "BitSet16 is too small for Material::TextureType::COUNT");

    // to avoid saving the same image multiple times
    std::set<std::string> savedImages;

    for (const Material& mat : mesh.materials()) {
        for (uint i = 0; i < N_TEXTURE_TYPES; ++i) {
            // supported textures to save
            if (textureTypesToSave[i]) {
                const TextureDescriptor& t = mat.textureDescriptor(i);
                if (!t.isNull() && !savedImages.contains(t.path())) {
                    const Image& img = mesh.textureImage(t.path());
                    if (img.isNull()) {
                        log.log(
                            LogType::WARNING_LOG,
                            "Cannot save null texture {}",
                            t.path());
                    }
                    else {
                        const std::filesystem::path fullPath(
                            FileInfo::resolvePath(basePath, t.path()));
                        if (fullPath.has_parent_path()) {
                            std::filesystem::create_directories(
                                fullPath.parent_path());
                        }
                        saveImage(img, fullPath.string());
                        savedImages.insert(t.path());
                    }
                }
            }
        }
    }
}

} // namespace vcl

#endif // VCL_IO_IMAGE_SAVE_H
