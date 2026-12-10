# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(FASTGLTF_VERSION 1.0.2)

if(VCLIB_ALLOW_DOWNLOAD_FASTGLTF)
    message(STATUS "- fastgltf - using downloaded source")

    set(FASTGLTF_DOWNLOAD_SIMDJSON ON CACHE BOOL "" FORCE)
    set(FASTGLTF_DOWNLOAD_SIMDUTF ON CACHE BOOL "" FORCE)

    if(VCLIB_ALLOW_INSTALL_FASTGLTF)
        set(FASTGLTF_ENABLE_INSTALL ON CACHE BOOL "" FORCE)
    else()
        set(FASTGLTF_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    endif()

    FetchContent_Declare(
        fastgltf
        GIT_REPOSITORY https://github.com/spnda/fastgltf.git
        GIT_TAG v${FASTGLTF_VERSION}
    )

    # Force fastgltf to download and build static simdjson/simdutf instead of
    # picking up system/Homebrew shared libraries (which break portable wheels).
    set(_vclib_prev_disable_simdjson "${CMAKE_DISABLE_FIND_PACKAGE_simdjson}")
    set(_vclib_prev_disable_simdutf "${CMAKE_DISABLE_FIND_PACKAGE_simdutf}")
    set(CMAKE_DISABLE_FIND_PACKAGE_simdjson ON)
    set(CMAKE_DISABLE_FIND_PACKAGE_simdutf ON)

    vclib_make_available_3rdparty(fastgltf)

    if(
        DEFINED _vclib_prev_disable_simdjson
        AND NOT _vclib_prev_disable_simdjson STREQUAL ""
    )
        set(CMAKE_DISABLE_FIND_PACKAGE_simdjson
            "${_vclib_prev_disable_simdjson}"
        )
    else()
        unset(CMAKE_DISABLE_FIND_PACKAGE_simdjson)
    endif()
    if(
        DEFINED _vclib_prev_disable_simdutf
        AND NOT _vclib_prev_disable_simdutf STREQUAL ""
    )
        set(CMAKE_DISABLE_FIND_PACKAGE_simdutf "${_vclib_prev_disable_simdutf}")
    else()
        unset(CMAKE_DISABLE_FIND_PACKAGE_simdutf)
    endif()

    vclib_disable_target_warnings(fastgltf)
    vclib_disable_target_warnings(fastgltf_simdjson)
    vclib_disable_target_warnings(fastgltf_simdutf)

    vclib_register_3rdparty_target(
        NAME vclib-3rd-fastgltf
        MODULE CORE
        LINK_LIBRARIES fastgltf::fastgltf
        COMPILE_DEFINITIONS VCLIB_WITH_FASTGLTF
    )
elseif(VCLIB_BUILD_MODULE_RENDER)
    vclib_3rdparty_not_found(
        "fastgltf"
        REQUIRED
        MESSAGE
            "fastgltf is required by the render module - VCLIB_ALLOW_DOWNLOAD_FASTGLTF must be enabled."
    )
else()
    vclib_3rdparty_not_found("fastgltf")
endif()
