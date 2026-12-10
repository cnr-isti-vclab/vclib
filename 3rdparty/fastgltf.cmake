# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

if(VCLIB_ALLOW_DOWNLOAD_FASTGLTF)
    message(STATUS "- fastgltf - using downloaded source")

    set(FASTGLTF_VERSION 1.0.1)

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
    vclib_begin_3rdparty_install_scope()

    # Force fastgltf to download and build static simdjson/simdutf instead of
    # picking up system/Homebrew shared libraries (which break portable wheels).
    set(_vclib_prev_disable_simdjson "${CMAKE_DISABLE_FIND_PACKAGE_simdjson}")
    set(_vclib_prev_disable_simdutf "${CMAKE_DISABLE_FIND_PACKAGE_simdutf}")
    set(CMAKE_DISABLE_FIND_PACKAGE_simdjson ON)
    set(CMAKE_DISABLE_FIND_PACKAGE_simdutf ON)

    FetchContent_MakeAvailable(fastgltf)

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

    vclib_end_3rdparty_install_scope()

    vclib_disable_target_warnings(fastgltf)
    vclib_disable_target_warnings(fastgltf_simdjson)
    vclib_disable_target_warnings(fastgltf_simdutf)

    add_library(vclib-3rd-fastgltf INTERFACE)
    target_link_libraries(vclib-3rd-fastgltf INTERFACE fastgltf::fastgltf)

    list(APPEND VCLIB_CORE_3RDPARTY_LIBRARIES vclib-3rd-fastgltf)

    target_compile_definitions(vclib-3rd-fastgltf INTERFACE VCLIB_WITH_FASTGLTF)
else()
    if(VCLIB_BUILD_MODULE_RENDER)
        message(
            FATAL_ERROR
            "fastgltf is required by the render module - VCLIB_ALLOW_DOWNLOAD_FASTGLTF must be enabled."
        )
    endif()
endif()
