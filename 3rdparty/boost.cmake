# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(BOOST_VERSION 1.91.0)
string(REPLACE "." "_" BOOST_VERSION_UNDERSCORE "${BOOST_VERSION}")

vclib_find_system_3rdparty(NAME BOOST PACKAGE Boost TARGET Boost::boost)

if(VCLIB_USED_SYSTEM_BOOST)
    message(STATUS "- Boost - using system-provided library")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-boost
        MODULE EXTERNAL
        SYSTEM
        LINK_LIBRARIES Boost::boost
        COMPILE_DEFINITIONS VCLIB_WITH_BOOST
    )
elseif(VCLIB_ALLOW_DOWNLOAD_BOOST)
    message(STATUS "- Boost - using downloaded source")

    FetchContent_Declare(
        boost
        URL
            https://archives.boost.io/release/${BOOST_VERSION}/source/boost_${BOOST_VERSION_UNDERSCORE}.zip
        SOURCE_SUBDIR "include" # trick to avoid add_subdir
    )
    FetchContent_MakeAvailable(boost)

    vclib_register_3rdparty_target(
        NAME vclib-3rd-boost
        MODULE EXTERNAL
        SYSTEM_INCLUDES
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${boost_SOURCE_DIR}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
        COMPILE_DEFINITIONS VCLIB_WITH_BOOST
    )

    if(VCLIB_ALLOW_INSTALL_BOOST)
        install(
            DIRECTORY "${boost_SOURCE_DIR}/boost"
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
        )
    endif()
else()
    vclib_3rdparty_not_found("Boost")
endif()
