# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(VCLIB_MAPBOX_EARCUT_DIR ${CMAKE_CURRENT_LIST_DIR}/earcut.hpp-2.2.3)
set(MAPBOX_EARCUT_INCLUDE_DIRS ${VCLIB_MAPBOX_EARCUT_DIR}/include)

if(
    VCLIB_ALLOW_BUNDLED_MAPBOX_EARCUT
    AND EXISTS "${MAPBOX_EARCUT_INCLUDE_DIRS}/mapbox/earcut.hpp"
)
    message(STATUS "- Mapbox-Earcut - using bundled source")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-mapbox-earcut
        MODULE CORE
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${MAPBOX_EARCUT_INCLUDE_DIRS}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
    )

    if(VCLIB_ALLOW_INSTALL_MAPBOX_EARCUT)
        install(
            DIRECTORY ${MAPBOX_EARCUT_INCLUDE_DIRS}/mapbox
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
        )
    endif()
else()
    vclib_3rdparty_not_found(
        "Mapbox-Earcut"
        REQUIRED
        MESSAGE
            "MapBox earcut is required - VCLIB_ALLOW_BUNDLED_MAPBOX_EARCUT must be enabled and found."
    )
endif()
