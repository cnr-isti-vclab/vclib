// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_STB_LOAD_H
#define VCL_IO_IMAGE_STB_LOAD_H

#include <vclib/io/file_info.h>

// disable deprecated warnings - just for stb
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

#include <stb_image.h>

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include <cstddef>
#include <limits>
#include <memory>
#include <set>
#include <string>

namespace vcl::stb {

inline std::set<FileFormat> loadImageFormats()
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

inline std::shared_ptr<unsigned char> loadImageData(
    const std::string& filename,
    int&               w,
    int&               h)
{
    return std::shared_ptr<unsigned char>(
        stbi_load(filename.c_str(), &w, &h, nullptr, 4), stbi_image_free);
}

inline std::shared_ptr<unsigned char> loadImageData(
    const void* buffer,
    std::size_t size,
    int&        w,
    int&        h)
{
    if (!buffer || size == 0 ||
        size > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return nullptr;
    }
    return std::shared_ptr<unsigned char>(
        stbi_load_from_memory(
            static_cast<const stbi_uc*>(buffer),
            static_cast<int>(size),
            &w,
            &h,
            nullptr,
            4),
        stbi_image_free);
}

} // namespace vcl::stb

#endif // VCL_IO_IMAGE_STB_LOAD_H
