// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_GCODE_DETAIL_ZIP_H
#define VCL_IO_GCODE_DETAIL_ZIP_H

#ifdef VCLIB_WITH_MINIZ

#include <vclib/base/string.h>
#include <vclib/io/exceptions.h>

#include <miniz.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

namespace vcl::detail {

struct MinizHeapBuffer
{
    struct Deleter
    {
        void operator()(void* ptr) const noexcept
        {
            if (ptr)
                mz_free(ptr);
        }
    };

    std::unique_ptr<void, Deleter> ptr;
    std::size_t                    size = 0;

    std::string_view view() const noexcept
    {
        if (!ptr || size == 0)
            return {};
        return std::string_view(static_cast<const char*>(ptr.get()), size);
    }
};

inline std::string normalizeZipEntryPath(std::string_view path)
{
    std::string res(path);
    std::ranges::replace(res, '\\', '/');
    while (!res.empty() && res.front() == '/') {
        res.erase(0, 1);
    }
    return res;
}

/**
 * @brief Extracts a G-code entry (`Metadata/plate_<plateIndex>.gcode`) from a
 * `.gcode.3mf` / `.3mf` ZIP archive into memory using miniz.
 *
 * When `plateIndex == 1` and `Metadata/plate_1.gcode` is not found, falls back
 * to the first `.gcode` entry found in the archive (preferring `Metadata/`).
 *
 * @throws MalformedFileException if the archive cannot be opened or contains no
 * matching G-code entry.
 */
inline MinizHeapBuffer extractGCodeFrom3mf(
    const std::string& filename,
    uint               plateIndex)
{
    mz_zip_archive zip {};
    if (!mz_zip_reader_init_file(&zip, filename.c_str(), 0)) {
        throw MalformedFileException(
            "Failed to open 3MF archive: " + filename);
    }

    struct ZipGuard
    {
        mz_zip_archive& archive;
        ~ZipGuard() { mz_zip_reader_end(&archive); }
    } guard {zip};

    const std::string targetPath =
        "Metadata/plate_" + std::to_string(plateIndex) + ".gcode";

    int targetIdx           = -1;
    int fallbackMetadataIdx = -1;
    int fallbackAnyIdx      = -1;

    const mz_uint numFiles = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < numFiles; ++i) {
        mz_zip_archive_file_stat st {};
        if (!mz_zip_reader_file_stat(&zip, i, &st))
            continue;
        if (st.m_is_directory)
            continue;

        const std::string norm = normalizeZipEntryPath(st.m_filename);
        if (equalsCaseInsensitive(norm, targetPath)) {
            targetIdx = static_cast<int>(i);
            break;
        }

        if (plateIndex == 1 && endsWithCaseInsensitive(norm, ".gcode")) {
            if (fallbackMetadataIdx < 0 &&
                startsWithCaseInsensitive(norm, "Metadata/")) {
                fallbackMetadataIdx = static_cast<int>(i);
            }
            else if (fallbackAnyIdx < 0) {
                fallbackAnyIdx = static_cast<int>(i);
            }
        }
    }

    if (targetIdx < 0) {
        if (fallbackMetadataIdx >= 0)
            targetIdx = fallbackMetadataIdx;
        else if (fallbackAnyIdx >= 0)
            targetIdx = fallbackAnyIdx;
    }

    if (targetIdx < 0) {
        throw MalformedFileException(
            "No G-code found for plate " + std::to_string(plateIndex) +
            " in 3MF archive: " + filename);
    }

    std::size_t uncompSize = 0;
    void*       raw        = mz_zip_reader_extract_to_heap(
        &zip, static_cast<mz_uint>(targetIdx), &uncompSize, 0);
    if (!raw) {
        throw MalformedFileException(
            "Failed to extract G-code from 3MF archive: " + filename);
    }

    MinizHeapBuffer buf;
    buf.ptr.reset(raw);
    buf.size = uncompSize;
    return buf;
}

} // namespace vcl::detail

#endif // VCLIB_WITH_MINIZ

#endif // VCL_IO_GCODE_DETAIL_ZIP_H
