# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

if(VCLIB_ALLOW_DOWNLOAD_STB)
    message(STATUS "- stb - using downloaded source")

    FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG master
        SOURCE_DIR ${CMAKE_CURRENT_BINARY_DIR}/stb_include/stb
    )
    FetchContent_MakeAvailable(stb)

    file(
        CONFIGURE
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/stb_impl.cpp
        CONTENT
            "#define STB_IMAGE_IMPLEMENTATION\n#define STB_IMAGE_WRITE_IMPLEMENTATION\n#include <stb_image.h>\n#include <stb_image_write.h>\n"
    )

    add_library(vclib-3rd-stb STATIC ${CMAKE_CURRENT_BINARY_DIR}/stb_impl.cpp)

    vclib_disable_target_warnings(vclib-3rd-stb)
    set_target_properties(
        vclib-3rd-stb
        PROPERTIES POSITION_INDEPENDENT_CODE ON
    )

    target_include_directories(
        vclib-3rd-stb
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/stb_include>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/stb_include/stb>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/stb>
    )
    target_compile_definitions(vclib-3rd-stb PUBLIC VCLIB_WITH_STB)
    list(APPEND VCLIB_CORE_3RDPARTY_LIBRARIES vclib-3rd-stb)

    if(VCLIB_ALLOW_INSTALL_STB)
        # Export for installation
        install(
            DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/stb_include/stb
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
            FILES_MATCHING
            PATTERN "*.h"
            PATTERN "deprecated" EXCLUDE
            PATTERN "tests" EXCLUDE
            PATTERN "stb_image_resize_test" EXCLUDE
            PATTERN "tools" EXCLUDE
        )
    endif()
endif()
