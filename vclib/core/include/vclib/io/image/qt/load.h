// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_QT_LOAD_H
#define VCL_IO_IMAGE_QT_LOAD_H

#include <vclib/io/file_info.h>

#include <QImage>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <set>
#include <string>

namespace vcl::qt {

namespace detail {

inline std::shared_ptr<unsigned char> qtImageToRgbaData(
    QImage& img,
    int&    w,
    int&    h)
{
    std::shared_ptr<unsigned char> ptr;
    if (!img.isNull()) {
        img.convertTo(QImage::Format_RGBA8888);

        w = img.width();
        h = img.height();

        const std::size_t byteSize =
            static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4;
        ptr = std::shared_ptr<unsigned char>(
            new unsigned char[byteSize],
            std::default_delete<unsigned char[]>());
        std::copy(img.bits(), img.bits() + byteSize, ptr.get());
    }
    return ptr;
}

} // namespace detail

inline std::set<FileFormat> loadImageFormats()
{
    return {
        FileFormat("bmp", "Bitmap"),
        FileFormat(
            std::vector<std::string> {"jpg", "jpeg"},
            "Joint Photographic Experts Group"),
        FileFormat("png", "Portable Network Graphics"),
        FileFormat("pbm", "Portable Bitmap"),
        FileFormat("pgm", "Portable Graymap"),
        FileFormat("ppm", "Portable Pixmap"),
        FileFormat("xbm", "X11 Bitmap"),
        FileFormat("xpm", "X11 Pixmap"),
    };
}

inline std::shared_ptr<unsigned char> loadImageData(
    const std::string& filename,
    int&               w,
    int&               h)
{
    QImage img(filename.c_str());
    return detail::qtImageToRgbaData(img, w, h);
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
    QImage img = QImage::fromData(
        static_cast<const uchar*>(buffer), static_cast<int>(size));
    return detail::qtImageToRgbaData(img, w, h);
}

} // namespace vcl::qt

#endif // VCL_IO_IMAGE_QT_LOAD_H
