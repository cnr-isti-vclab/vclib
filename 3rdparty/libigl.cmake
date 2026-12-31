# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(LIBIGL_VER 2.6.0)

vclib_find_system_3rdparty(NAME LIBIGL PACKAGE libigl TARGET igl::core)

if(VCLIB_USED_SYSTEM_LIBIGL)
    message(STATUS "- libigl - using system-provided library")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-libigl
        MODULE EXTERNAL
        SYSTEM
        LINK_LIBRARIES igl::core igl::copyleft::cgal
        COMPILE_DEFINITIONS VCLIB_WITH_LIBIGL CGAL_NO_DEPRECATION_WARNINGS
    )
elseif(VCLIB_ALLOW_DOWNLOAD_LIBIGL)
    message(STATUS "- libigl - using downloaded source")

    FetchContent_Declare(
        libigl
        GIT_REPOSITORY https://github.com/libigl/libigl.git
        GIT_TAG v${LIBIGL_VER}
        EXCLUDE_FROM_ALL
        SYSTEM
    )
    FetchContent_MakeAvailable(libigl)

    vclib_register_3rdparty_target(
        NAME vclib-3rd-libigl
        MODULE EXTERNAL
        LINK_LIBRARIES igl::core
        COMPILE_DEFINITIONS VCLIB_WITH_LIBIGL CGAL_NO_DEPRECATION_WARNINGS
    )

    if(VCLIB_ALLOW_INSTALL_LIBIGL)
        install(
            DIRECTORY "${libigl_SOURCE_DIR}/include/igl"
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
        )
    endif()
else()
    vclib_3rdparty_not_found("libigl")
endif()
