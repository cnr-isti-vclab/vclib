# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(VCLIB_EIGEN_DIR ${CMAKE_CURRENT_LIST_DIR}/eigen-5.0.1)

vclib_find_system_3rdparty(NAME EIGEN PACKAGE Eigen3 TARGET Eigen3::Eigen)

if(VCLIB_USED_SYSTEM_EIGEN)
    message(STATUS "- Eigen - using system-provided library")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-eigen
        MODULE CORE
        SYSTEM
        LINK_LIBRARIES Eigen3::Eigen
        COMPILE_DEFINITIONS EIGEN_MAX_ALIGN_BYTES=16
    )
elseif(VCLIB_ALLOW_BUNDLED_EIGEN AND EXISTS "${VCLIB_EIGEN_DIR}/Eigen/Eigen")
    message(STATUS "- Eigen - using bundled source")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-eigen
        MODULE CORE
        SYSTEM_INCLUDES
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${VCLIB_EIGEN_DIR}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
        COMPILE_DEFINITIONS EIGEN_MAX_ALIGN_BYTES=16
    )
    add_library(Eigen3::Eigen ALIAS vclib-3rd-eigen)

    if(VCLIB_ALLOW_INSTALL_EIGEN)
        install(
            DIRECTORY ${VCLIB_EIGEN_DIR}/Eigen
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
        )
    endif()
else()
    vclib_3rdparty_not_found(
        "Eigen"
        REQUIRED
        MESSAGE
            "Eigen is required - at least one of VCLIB_ALLOW_SYSTEM_EIGEN or VCLIB_ALLOW_BUNDLED_EIGEN must be enabled and found."
    )
endif()
