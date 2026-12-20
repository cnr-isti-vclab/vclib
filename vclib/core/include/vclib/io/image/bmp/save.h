// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_BMP_SAVE_H
#define VCL_IO_IMAGE_BMP_SAVE_H

#include "../detail/buffer.h"

#include <vclib/io/file_info.h>

#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace vcl {

namespace detail {

template<typename WriteFn>
inline void writeBmp(WriteFn&& write, int w, int h, const unsigned char* data)
{
    // BMP file header
    unsigned char fileHeader[14] = {
        'B',
        'M', // Signature
        0,
        0,
        0,
        0, // File size in bytes
        0,
        0, // Reserved
        0,
        0, // Reserved
        54,
        0,
        0,
        0 // Offset to pixel data
    };

    // BMP info header
    unsigned char infoHeader[40] = {
        40, 0, 0, 0, // Header size
        0,  0, 0, 0, // Image width
        0,  0, 0, 0, // Image height
        1,  0,       // Planes
        32, 0,       // Bits per pixel
        0,  0, 0, 0, // Compression (none)
        0,  0, 0, 0, // Image size (can be 0 for uncompressed)
        0,  0, 0, 0, // X pixels per meter
        0,  0, 0, 0, // Y pixels per meter
        0,  0, 0, 0, // Total colors (0 = default)
        0,  0, 0, 0  // Important colors (0 = all)
    };

    // Fill in file size
    int fileSize  = 54 + w * h * 4; // Header size + pixel data size
    fileHeader[2] = static_cast<unsigned char>(fileSize);
    fileHeader[3] = static_cast<unsigned char>(fileSize >> 8);
    fileHeader[4] = static_cast<unsigned char>(fileSize >> 16);
    fileHeader[5] = static_cast<unsigned char>(fileSize >> 24);

    // Fill in image width and height
    infoHeader[4]  = static_cast<unsigned char>(w);
    infoHeader[5]  = static_cast<unsigned char>(w >> 8);
    infoHeader[6]  = static_cast<unsigned char>(w >> 16);
    infoHeader[7]  = static_cast<unsigned char>(w >> 24);
    infoHeader[8]  = static_cast<unsigned char>(h);
    infoHeader[9]  = static_cast<unsigned char>(h >> 8);
    infoHeader[10] = static_cast<unsigned char>(h >> 16);
    infoHeader[11] = static_cast<unsigned char>(h >> 24);

    // Write headers
    write(fileHeader, sizeof(fileHeader));
    write(infoHeader, sizeof(infoHeader));

    // Write pixel data. BMP stores the rows bottom-up, and each 32-bit pixel
    // as B, G, R, A bytes, while the ABGR pixels of data are R, G, B, A bytes
    // in memory (little endian).
    const std::size_t          rowBytes = static_cast<std::size_t>(w) * 4;
    std::vector<unsigned char> row(rowBytes);
    for (int y = h - 1; y >= 0; --y) {
        const unsigned char* src =
            data + static_cast<std::size_t>(y) * rowBytes;
        for (std::size_t i = 0; i < rowBytes; i += 4) {
            row[i]     = src[i + 2];
            row[i + 1] = src[i + 1];
            row[i + 2] = src[i];
            row[i + 3] = src[i + 3];
        }
        write(row.data(), rowBytes);
    }
}

} // namespace detail

/**
 * @brief Save the image data to a BMP file.
 *
 * The data is assumed to be in ABGR format (pixels of 32 bits, 8 bits per
 * channel).
 *
 * @param[in] filename: the name of the file to save. If the extension is not
 * '.bmp', it is added.
 * @param[in] w: the width of the image.
 * @param[in] h: the height of the image.
 * @param[in] data: the pixel data in ABGR format.
 */
inline void saveImageToBmp(
    const std::string&   filename,
    int                  w,
    int                  h,
    const unsigned char* data)
{
    std::string fn  = filename;
    std::string ext = FileInfo::extension(filename);
    ext             = toLower(ext);
    if (ext != ".bmp") {
        fn += ".bmp";
    }

    std::ofstream file(fn, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to open file for writing: " + fn);
    }

    detail::writeBmp(
        [&](const void* ptr, std::size_t size) {
            file.write(
                static_cast<const char*>(ptr),
                static_cast<std::streamsize>(size));
        },
        w,
        h,
        data);

    file.close();
}

/**
 * @brief Encodes the image data in BMP format into a memory buffer.
 *
 * The data is assumed to be in ABGR format (pixels of 32 bits, 8 bits per
 * channel).
 *
 * @tparam Container: Byte container type satisfying detail::ByteBufferConcept.
 * @param[out] buffer: Destination buffer receiving the encoded BMP bytes.
 * @param[in] w: the width of the image.
 * @param[in] h: the height of the image.
 * @param[in] data: the pixel data in ABGR format.
 */
template<detail::ByteBufferConcept Container>
inline void saveImageToBmp(
    Container&           buffer,
    int                  w,
    int                  h,
    const unsigned char* data)
{
    buffer.clear();
    if constexpr (requires { buffer.reserve(std::size_t {}); }) {
        buffer.reserve(
            54 + static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4);
    }

    detail::writeBmp(
        [&](const void* ptr, std::size_t size) {
            detail::appendBytesToBuffer(buffer, ptr, size);
        },
        w,
        h,
        data);
}

} // namespace vcl

#endif // VCL_IO_IMAGE_BMP_SAVE_H
