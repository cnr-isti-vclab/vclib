# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(VCG_VER 2026.12)

set(VCLIB_USED_SYSTEM_VCG OFF CACHE INTERNAL "")

if(VCLIB_ALLOW_SYSTEM_VCG AND (DEFINED VCG_INCLUDE_DIRS OR DEFINED VCG_DIR))
    if(DEFINED VCG_DIR)
        set(VCG_INCLUDE_DIRS ${VCG_DIR})
    endif()
    message(STATUS "- VCG - using system-provided library")
    set(VCLIB_USED_SYSTEM_VCG ON CACHE INTERNAL "")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-vcg
        MODULE EXTERNAL
        SYSTEM
        SYSTEM_INCLUDES
        INCLUDE_DIRECTORIES $<BUILD_INTERFACE:${VCG_INCLUDE_DIRS}>
        COMPILE_DEFINITIONS VCLIB_WITH_VCG
    )
    set_target_properties(
        vclib-3rd-vcg
        PROPERTIES VCG_INCLUDE_DIRS "${VCG_INCLUDE_DIRS}"
    )
elseif(VCLIB_ALLOW_DOWNLOAD_VCG)
    message(STATUS "- VCG - using downloaded source")

    FetchContent_Declare(
        vcglib
        GIT_REPOSITORY https://github.com/cnr-isti-vclab/vcglib.git
        GIT_TAG ${VCG_VER}
        SOURCE_SUBDIR "vcg" # trick to avoid add_subdir of vcglib directory
    )
    FetchContent_MakeAvailable(vcglib)

    set(VCG_INCLUDE_DIRS ${vcglib_SOURCE_DIR})

    vclib_register_3rdparty_target(
        NAME vclib-3rd-vcg
        MODULE EXTERNAL
        SYSTEM_INCLUDES
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${VCG_INCLUDE_DIRS}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
        COMPILE_DEFINITIONS VCLIB_WITH_VCG
    )
    set_target_properties(
        vclib-3rd-vcg
        PROPERTIES VCG_INCLUDE_DIRS "${VCG_INCLUDE_DIRS}"
    )

    if(VCLIB_ALLOW_INSTALL_VCG)
        install(
            DIRECTORY "${vcglib_SOURCE_DIR}/vcg"
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
            FILES_MATCHING
            PATTERN "*.h"
            PATTERN "*.ipp"
        )
        install(
            FILES "${vcglib_SOURCE_DIR}/wrap/callback.h"
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/vcg/wrap
        )
        install(
            DIRECTORY
                "${vcglib_SOURCE_DIR}/wrap/io_edgemesh"
                "${vcglib_SOURCE_DIR}/wrap/io_tetramesh"
                "${vcglib_SOURCE_DIR}/wrap/io_trimesh"
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/vcg/wrap
            FILES_MATCHING
            PATTERN "*.h"
            PATTERN "*.ipp"
        )
    endif()
else()
    vclib_3rdparty_not_found("VCG")
endif()
