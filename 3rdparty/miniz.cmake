# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(MINIZ_VERSION 3.1.2)

if(VCLIB_ALLOW_DOWNLOAD_MINIZ)
    message(STATUS "- miniz - using downloaded source")

    FetchContent_Declare(
        miniz
        URL
            https://github.com/richgel999/miniz/releases/download/${MINIZ_VERSION}/miniz-${MINIZ_VERSION}.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_DIR ${CMAKE_CURRENT_BINARY_DIR}/miniz_include/miniz
    )
    FetchContent_MakeAvailable(miniz)

    add_library(
        vclib-3rd-miniz
        STATIC
        ${CMAKE_CURRENT_BINARY_DIR}/miniz_include/miniz/miniz.c
    )

    vclib_disable_target_warnings(vclib-3rd-miniz)
    set_target_properties(
        vclib-3rd-miniz
        PROPERTIES POSITION_INDEPENDENT_CODE ON
    )

    target_include_directories(
        vclib-3rd-miniz
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/miniz_include>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/miniz_include/miniz>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/miniz>
    )
    target_compile_definitions(
        vclib-3rd-miniz
        PUBLIC VCLIB_WITH_MINIZ MINIZ_NO_ZLIB_COMPATIBLE_NAMES
    )
    vclib_register_3rdparty_target(NAME vclib-3rd-miniz MODULE CORE)

    if(VCLIB_ALLOW_INSTALL_MINIZ)
        install(
            DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/miniz_include/miniz
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
            FILES_MATCHING
            PATTERN "*.h"
            PATTERN "examples" EXCLUDE
        )
    endif()
else()
    vclib_3rdparty_not_found("miniz")
endif()
