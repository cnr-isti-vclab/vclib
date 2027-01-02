// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCLIB_TESTS_COMMON_TEMP_DIR_GUARD_H
#define VCLIB_TESTS_COMMON_TEMP_DIR_GUARD_H

#include <filesystem>
#include <string>
#include <system_error>

// An empty folder among the temporary files of the system, removed when the
// guard is destroyed.
struct TempDirGuard
{
    std::filesystem::path path;

    explicit TempDirGuard(const std::string& name) :
            path(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove_all(path);
        std::filesystem::create_directories(path);
    }

    TempDirGuard(const TempDirGuard&)            = delete;
    TempDirGuard& operator=(const TempDirGuard&) = delete;

    ~TempDirGuard()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

#endif // VCLIB_TESTS_COMMON_TEMP_DIR_GUARD_H
