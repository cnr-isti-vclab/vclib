// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_STB_SAVE_H
#define VCL_IO_IMAGE_STB_SAVE_H

#include "../detail/buffer.h"

#include <vclib/io/exceptions.h>
#include <vclib/io/file_info.h>

// disable deprecated warnings - just for stb
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

#include <stb_image_write.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include <cstddef>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

namespace vcl::stb {

namespace detail {

inline int writeStbImageToFunc(
    stbi_write_func*     func,
    void*                context,
    const FileFormat&    format,
    int                  w,
    int                  h,
    const unsigned char* data,
    uint                 quality)
{
    if (format == FileFormat("png")) {
        stbi_write_force_png_filter =
            4; // Use Paeth filter for optimal compression
        return stbi_write_png_to_func(func, context, w, h, 4, data, 0);
    }
    else if (format == FileFormat("bmp")) {
        return stbi_write_bmp_to_func(func, context, w, h, 4, data);
    }
    else if (format == FileFormat("tga")) {
        return stbi_write_tga_to_func(func, context, w, h, 4, data);
    }
    else if (format == FileFormat("jpg") || format == FileFormat("jpeg")) {
        return stbi_write_jpg_to_func(func, context, w, h, 4, data, quality);
    }
    else {
        throw UnknownFileFormatException(
            format.extensions().empty() ? "" : format.extensions().front());
    }
}

} // namespace detail

inline std::set<FileFormat> saveImageFormats()
{
    return {
        FileFormat("png", "Portable Network Graphics"),
        FileFormat("bmp", "Bitmap"),
        FileFormat("tga", "Truevision TGA"),
        FileFormat(
            std::vector<std::string> {"jpg", "jpeg"},
            "Joint Photographic Experts Group"),
    };
}

inline void saveImageData(
    const std::string&   filename,
    int                  w,
    int                  h,
    const unsigned char* data,
    uint                 quality = 90)
{
    FileFormat ff = FileInfo::fileFormat(filename);
    if (!saveImageFormats().contains(ff)) {
        throw UnknownFileFormatException(FileInfo::extension(filename));
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        throw CannotOpenFileException(filename);
    }

    auto writeToStream = [](void* context, void* buf, int size) {
        auto* os = static_cast<std::ofstream*>(context);
        os->write(static_cast<const char*>(buf), size);
    };

    int ret = detail::writeStbImageToFunc(
        writeToStream, &file, ff, w, h, data, quality);
    if (ret == 0 || !file) {
        throw CannotOpenFileException(filename);
    }
}

template<vcl::detail::ByteBufferConcept Container>
inline void saveImageData(
    Container&           buffer,
    const FileFormat&    format,
    int                  w,
    int                  h,
    const unsigned char* data,
    uint                 quality = 90)
{
    buffer.clear();

    auto writeToBuffer = [](void* context, void* buf, int size) {
        if (size > 0) {
            auto* out = static_cast<Container*>(context);
            vcl::detail::appendBytesToBuffer(
                *out, buf, static_cast<std::size_t>(size));
        }
    };

    int ret = detail::writeStbImageToFunc(
        writeToBuffer, &buffer, format, w, h, data, quality);
    if (ret == 0) {
        throw std::runtime_error(
            "Failed to save image data to buffer with format: " +
            (format.extensions().empty() ? std::string() :
                                           format.extensions().front()));
    }
}

} // namespace vcl::stb

#endif // VCL_IO_IMAGE_STB_SAVE_H
