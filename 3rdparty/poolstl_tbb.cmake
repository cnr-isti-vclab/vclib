# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

# Try to find TBB first
set(VCLIB_USED_SYSTEM_TBB OFF CACHE INTERNAL "")
if(UNIX)
    if(VCLIB_ALLOW_SYSTEM_TBB)
        find_package(Threads QUIET)
        find_package(TBB QUIET)
        if(TARGET TBB::tbb AND TARGET Threads::Threads)
            set(VCLIB_USED_SYSTEM_TBB ON CACHE INTERNAL "")
        endif()
    endif()

    if(VCLIB_USED_SYSTEM_TBB)
        message(STATUS "- TBB - using system-provided library")

        vclib_register_3rdparty_target(
            NAME vclib-3rd-tbb
            MODULE CORE
            SYSTEM
            LINK_LIBRARIES TBB::tbb Threads::Threads
        )
    else()
        vclib_3rdparty_not_found("TBB")
    endif()
endif()

set(POOLSTL_VERSION 0.3.5)
set(VCLIB_POOLSTL_DIR ${CMAKE_CURRENT_LIST_DIR}/poolSTL-${POOLSTL_VERSION})
set(POOLSTL_INCLUDE_DIRS ${VCLIB_POOLSTL_DIR}/include)

if(
    VCLIB_ALLOW_BUNDLED_POOLSTL
    AND EXISTS "${POOLSTL_INCLUDE_DIRS}/poolstl/poolstl.hpp"
)
    message(STATUS "- poolstl - using bundled source")

    # in case of non MSVC (which supports c++17 parallel algorithms) and no TBB,
    # we need to force the usage of the poolSTL std::execution::parallel policy
    set(_POOLSTL_DEFS "")
    if(NOT TARGET vclib-3rd-tbb AND NOT MSVC)
        set(_POOLSTL_DEFS
            $<BUILD_INTERFACE:POOLSTL_STD_SUPPLEMENT_NO_INCLUDE>
            $<BUILD_INTERFACE:POOLSTL_STD_SUPPLEMENT_FORCE>
        )
    endif()

    vclib_register_3rdparty_target(
        NAME vclib-3rd-poolstl
        MODULE CORE
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${POOLSTL_INCLUDE_DIRS}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
        COMPILE_DEFINITIONS ${_POOLSTL_DEFS}
    )

    if(VCLIB_ALLOW_INSTALL_POOLSTL)
        install(
            DIRECTORY ${POOLSTL_INCLUDE_DIRS}/poolstl
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
        )
    endif()
else()
    vclib_3rdparty_not_found(
        "poolSTL"
        REQUIRED
        MESSAGE
            "poolSTL is required to full support parallel algorithms - VCLIB_ALLOW_BUNDLED_POOLSTL must be enabled and found."
    )
endif()
