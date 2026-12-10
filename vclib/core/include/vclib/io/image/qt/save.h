// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_QT_SAVE_H
#define VCL_IO_IMAGE_QT_SAVE_H

#include "../detail/buffer.h"

#include <vclib/io/exceptions.h>
#include <vclib/io/file_format.h>
#include <vclib/io/file_info.h>

#include <QBuffer>
#include <QByteArray>
#include <QImage>

#include <algorithm>
#include <cstddef>
#include <set>
#include <stdexcept>
#include <string>

namespace vcl::qt {

namespace detail {

inline QImage createQtImage(int w, int h, const unsigned char* data)
{
    QImage image(w, h, QImage::Format_RGBA8888);
    std::copy(
        data,
        data + static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4,
        image.bits());
    return image;
}

inline int qtSaveQuality(const FileFormat& ff, uint quality)
{
    // -1 is default compression for PNG (0 is max compression, 90 means
    // almost NO compression)
    return (ff == FileFormat("png")) ? -1 : static_cast<int>(quality);
}

} // namespace detail

inline std::set<FileFormat> saveImageFormats()
{
    return {
        FileFormat("bmp", "Bitmap"),
        FileFormat(
            std::vector<std::string> {"jpg", "jpeg"},
            "Joint Photographic Experts Group"),
        FileFormat("png", "Portable Network Graphics"),
        FileFormat("ppm", "Portable Pixmap"),
        FileFormat("xbm", "X11 Bitmap"),
        FileFormat("xpm", "X11 Pixmap"),
    };
}

inline void saveImageData(
    const std::string&   filename,
    int                  w,
    int                  h,
    const unsigned char* data,
    uint                 quality = 90)
{
    QImage     image = detail::createQtImage(w, h, data);
    FileFormat ff    = FileInfo::fileFormat(filename);

    bool res = image.save(
        QString::fromStdString(filename),
        nullptr,
        detail::qtSaveQuality(ff, quality));
    if (!res) {
        throw std::runtime_error(
            "Failed to save image data to file: " + filename);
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
    const std::string ext = format.extensions().empty() ?
                                std::string() :
                                format.extensions().front();
    if (!saveImageFormats().contains(format)) {
        throw UnknownFileFormatException(ext);
    }

    QImage     image = detail::createQtImage(w, h, data);
    QByteArray ba;
    QBuffer    qBuf(&ba);
    qBuf.open(QIODevice::WriteOnly);

    bool res =
        image.save(&qBuf, ext.c_str(), detail::qtSaveQuality(format, quality));
    if (!res) {
        throw std::runtime_error(
            "Failed to save image data to buffer with format: " + ext);
    }

    buffer.clear();
    vcl::detail::appendBytesToBuffer(
        buffer, ba.constData(), static_cast<std::size_t>(ba.size()));
}

} // namespace vcl::qt

#endif // VCL_IO_IMAGE_QT_SAVE_H
