# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(VCLIB_USED_SYSTEM_WAYLAND OFF CACHE INTERNAL "")

if(LINUX)
    vclib_find_system_3rdparty(
        NAME WAYLAND
        PACKAGE Wayland
        TARGET Wayland::Wayland
    )

    if(VCLIB_USED_SYSTEM_WAYLAND)
        message(STATUS "- Wayland - using system-provided library")

        vclib_register_3rdparty_target(
            NAME vclib-3rd-wayland
            MODULE RENDER
            SYSTEM
            LINK_LIBRARIES Wayland::Wayland
        )

        install(
            FILES ${CMAKE_CURRENT_SOURCE_DIR}/cmake/FindWayland.cmake
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vclib
        )
    else()
        vclib_3rdparty_not_found("Wayland")
    endif()
endif()
