# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

vclib_find_system_3rdparty(NAME GLFW PACKAGE glfw3 VERSION 3.4 TARGET glfw)

if(VCLIB_USED_SYSTEM_GLFW)
    message(STATUS "- GLFW - using system-provided library")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-glfw
        MODULE RENDER
        SYSTEM
        LINK_LIBRARIES glfw
        COMPILE_DEFINITIONS VCLIB_WITH_GLFW
    )
elseif(VCLIB_ALLOW_DOWNLOAD_GLFW)
    message(STATUS "- GLFW - using downloaded source")

    if(LINUX)
        set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE)
        set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)
    endif()

    set(GLFW_EXCLUDE_FROM_ALL_OPTION "")
    if(NOT VCLIB_ALLOW_INSTALL_GLFW)
        set(GLFW_EXCLUDE_FROM_ALL_OPTION EXCLUDE_FROM_ALL)
    endif()

    FetchContent_Declare(
        glfw3
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
        ${GLFW_EXCLUDE_FROM_ALL_OPTION}
    )
    vclib_make_available_3rdparty(glfw3)

    vclib_register_3rdparty_target(
        NAME vclib-3rd-glfw
        MODULE RENDER
        LINK_LIBRARIES glfw
        COMPILE_DEFINITIONS VCLIB_WITH_GLFW
    )
else()
    vclib_3rdparty_not_found("GLFW")
endif()
