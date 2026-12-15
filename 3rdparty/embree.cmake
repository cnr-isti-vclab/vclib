# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(EMBREE_MAJOR 4)
set(EMBREE_MINOR 3)
set(EMBREE_PATCH 3)
set(EMBREE_VER "${EMBREE_MAJOR}.${EMBREE_MINOR}.${EMBREE_PATCH}")

vclib_find_system_3rdparty(
    NAME EMBREE
    PACKAGE embree
    VERSION ${EMBREE_MAJOR}
)

set(VCLIB_DOWNLOADED_EMBREE OFF)
if(NOT VCLIB_USED_SYSTEM_EMBREE AND WIN32 AND VCLIB_ALLOW_DOWNLOAD_EMBREE)
    FetchContent_Declare(
        vclib_embree_win
        URL
            "https://github.com/embree/embree/releases/download/v${EMBREE_VER}/embree-${EMBREE_VER}.x64.windows.zip"
    )
    FetchContent_MakeAvailable(vclib_embree_win)

    set(embree_DIR
        "${vclib_embree_win_SOURCE_DIR}/lib/cmake/embree-${EMBREE_VER}"
    )
    find_package(embree ${EMBREE_MAJOR} QUIET)

    if(embree_FOUND)
        set(VCLIB_DOWNLOADED_EMBREE ON)
        if(VCLIB_INSTALL_MODULE_EXTERNAL)
            install(
                FILES
                    "${vclib_embree_win_SOURCE_DIR}/bin/embree${EMBREE_MAJOR}.dll"
                    "${vclib_embree_win_SOURCE_DIR}/bin/tbb12.dll"
                DESTINATION ${VCLIB_3RDPARTY_INSTALL_BINDIR}
                COMPONENT Runtime
            )
            install(
                FILES
                    "${vclib_embree_win_SOURCE_DIR}/lib/embree${EMBREE_MAJOR}.lib"
                    "${vclib_embree_win_SOURCE_DIR}/lib/tbb12.lib"
                DESTINATION ${VCLIB_3RDPARTY_INSTALL_LIBDIR}
            )
            install(
                DIRECTORY "${vclib_embree_win_SOURCE_DIR}/include/embree4"
                DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
            )
        endif()
    endif()
endif()

if(VCLIB_USED_SYSTEM_EMBREE OR VCLIB_DOWNLOADED_EMBREE)
    if(VCLIB_DOWNLOADED_EMBREE)
        message(STATUS "- Embree - using downloaded library")
    else()
        message(STATUS "- Embree - using system-provided library")
    endif()

    set(_EMBREE_LINK_LIBS embree)

    # If we downloaded Embree, also expose its embedded TBB as an imported target
    # so that CMake's TARGET_RUNTIME_DLLS feature can detect and copy tbb12.dll automatically.
    if(VCLIB_DOWNLOADED_EMBREE AND WIN32)
        add_library(vclib-3rd-embree-tbb SHARED IMPORTED)
        set_target_properties(
            vclib-3rd-embree-tbb
            PROPERTIES
                IMPORTED_IMPLIB "${vclib_embree_win_SOURCE_DIR}/lib/tbb12.lib"
                IMPORTED_LOCATION "${vclib_embree_win_SOURCE_DIR}/bin/tbb12.dll"
        )
        list(APPEND _EMBREE_LINK_LIBS vclib-3rd-embree-tbb)
    endif()

    vclib_register_3rdparty_target(
        NAME vclib-3rd-embree
        MODULE EXTERNAL
        SYSTEM
        LINK_LIBRARIES ${_EMBREE_LINK_LIBS}
        COMPILE_DEFINITIONS VCLIB_WITH_EMBREE
    )
else()
    vclib_3rdparty_not_found("Embree")
endif()
