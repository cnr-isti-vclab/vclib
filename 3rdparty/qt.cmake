# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(QT_MINIMUM_VERSION 6.7)

# on linux, avoid extra dependency to libOpengl.so, linked by Qt::Gui module
set(OpenGL_GL_PREFERENCE LEGACY)

set(QT_COMPONENTS Core Gui)
if(VCLIB_BUILD_MODULE_RENDER)
    list(APPEND QT_COMPONENTS Xml Widgets)
    if(VCLIB_RENDER_BACKEND STREQUAL "opengl2")
        list(APPEND QT_COMPONENTS OpenGL OpenGLWidgets)
    endif()
endif()

vclib_find_system_3rdparty(
    NAME QT
    PACKAGE Qt6
    VERSION ${QT_MINIMUM_VERSION}
    COMPONENTS ${QT_COMPONENTS}
)

if(VCLIB_USED_SYSTEM_QT)
    message(STATUS "- Qt6 - using system-provided library")

    set(_QT_LINK_LIBS Qt6::Core Qt6::Gui)
    if(VCLIB_BUILD_MODULE_RENDER)
        list(APPEND _QT_LINK_LIBS Qt6::Widgets Qt6::Xml)
        if(VCLIB_RENDER_BACKEND STREQUAL "opengl2")
            list(APPEND _QT_LINK_LIBS Qt6::OpenGL Qt6::OpenGLWidgets)
        endif()
    endif()

    vclib_register_3rdparty_target(
        NAME vclib-3rd-qt
        MODULE CORE
        SYSTEM
        LINK_LIBRARIES ${_QT_LINK_LIBS}
        COMPILE_DEFINITIONS VCLIB_WITH_QT
    )

    if(WIN32)
        find_program(
            VCLIB_WINDEPLOYQT_EXECUTABLE
            windeployqt
            HINTS "${Qt6_DIR}/../../../bin"
        )
        if(VCLIB_WINDEPLOYQT_EXECUTABLE)
            set(VCLIB_WINDEPLOYQT_EXECUTABLE
                ${VCLIB_WINDEPLOYQT_EXECUTABLE}
                CACHE INTERNAL
                "Path to windeployqt"
            )
        endif()
    endif()
elseif(VCLIB_REQUIRES_QT)
    vclib_3rdparty_not_found(
        "Qt6"
        REQUIRED
        MESSAGE
            "Qt6 >= ${QT_MINIMUM_VERSION} is required (VCLIB_REQUIRES_QT is ON) - ensure VCLIB_ALLOW_SYSTEM_QT is enabled and Qt6 is installed."
    )
else()
    vclib_3rdparty_not_found("Qt6")
endif()
