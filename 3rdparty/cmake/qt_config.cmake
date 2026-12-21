# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

# Qt settings shared by the vclib build (3rdparty/qt.cmake) and by the
# installed package (vclibConfig.cmake).

set(VCLIB_QT_MINIMUM_VERSION 6.7)

# Sets OUT_VAR to the Qt6 components linked by vclib: Core and Gui, plus Xml
# and Widgets if WITH_RENDER is true, plus OpenGL and OpenGLWidgets if the
# RENDER_BACKEND is opengl2.
function(_vclib_qt_components OUT_VAR WITH_RENDER RENDER_BACKEND)
    set(_components Core Gui)
    if(WITH_RENDER)
        list(APPEND _components Xml Widgets)
        if(RENDER_BACKEND STREQUAL "opengl2")
            list(APPEND _components OpenGL OpenGLWidgets)
        endif()
    endif()
    set(${OUT_VAR} ${_components} PARENT_SCOPE)
endfunction()

# Workaround for QTBUG-137687: Qt < 6.9.2 (or < 6.8.4 commercial LTS)
# unconditionally links "-framework AGL" via WrapOpenGL::WrapOpenGL on macOS,
# but Apple removed AGL.framework in the macOS 26 (Xcode 26) SDK, causing
# linker failures ("ld: framework 'AGL' not found").
# Call it after find_package(Qt6).
function(_vclib_qt_remove_agl)
    if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
        get_target_property(
            _libs
            WrapOpenGL::WrapOpenGL
            INTERFACE_LINK_LIBRARIES
        )
        if(_libs)
            list(
                FILTER _libs
                EXCLUDE
                REGEX "(^|[/ ])AGL(\\.(framework|tbd))?$"
            )
            set_target_properties(
                WrapOpenGL::WrapOpenGL
                PROPERTIES INTERFACE_LINK_LIBRARIES "${_libs}"
            )
        endif()
    endif()
endfunction()
