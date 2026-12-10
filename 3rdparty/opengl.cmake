# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

find_package(OpenGL QUIET)

if(OpenGL_FOUND)
    message(STATUS "- OpenGL - using system-provided library")

    set(_OPENGL_COMPILE_DEFS "")
    if(APPLE)
        set(_OPENGL_COMPILE_DEFS GL_SILENCE_DEPRECATION)
    endif()

    vclib_register_3rdparty_target(
        NAME vclib-3rd-opengl
        MODULE RENDER
        SYSTEM
        LINK_LIBRARIES OpenGL::GL OpenGL::GLU
        COMPILE_DEFINITIONS ${_OPENGL_COMPILE_DEFS}
    )
else()
    vclib_3rdparty_not_found(
        "OpenGL"
        REQUIRED
        MESSAGE "OpenGL is required - system-provided library not found."
    )
endif()
