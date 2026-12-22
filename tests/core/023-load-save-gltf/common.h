// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCLIB_CORE_TESTS_LOAD_SAVE_GLTF_COMMON_H
#define VCLIB_CORE_TESTS_LOAD_SAVE_GLTF_COMMON_H

#include <filesystem>
#include <string>

struct GltfTestTempDirGuard
{
    std::filesystem::path path;

    explicit GltfTestTempDirGuard(const std::string& name) :
            path(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove_all(path);
        std::filesystem::create_directories(path);
    }

    ~GltfTestTempDirGuard()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

#endif // VCLIB_CORE_TESTS_LOAD_SAVE_GLTF_COMMON_H
