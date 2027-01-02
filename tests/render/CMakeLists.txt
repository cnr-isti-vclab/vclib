# VCLib - Visual Computing Library
# Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

project(vclib-render-tests)

set(CMAKE_COMPILE_WARNING_AS_ERROR ${VCLIB_COMPILE_WARNINGS_AS_ERRORS})

add_subdirectory(common)

add_subdirectory(000-static-asserts)
add_subdirectory(017-mesh-render-data)

if(TARGET vclib-3rd-bgfx)
    add_subdirectory(001-hello-triangle-headless)
    add_subdirectory(002-mesh-surface-headless)
    add_subdirectory(003-points-headless)
    add_subdirectory(004-lines-headless)
    add_subdirectory(005-mesh-wireframe-headless)
    add_subdirectory(006-mesh-pbr-headless)
    add_subdirectory(007-interactive-editors-headless)
    add_subdirectory(008-focus-headless)
    add_subdirectory(009-camera-gltf-headless)
    add_subdirectory(013-render-teardown-headless)
    add_subdirectory(018-canvas-surface-headless)
    add_subdirectory(019-viewer-paint-requests-headless)
    if(TARGET vclib-3rd-glfw)
        add_subdirectory(010-glfw-window-lifecycle)
    endif()
    if(TARGET vclib-3rd-qt)
        add_subdirectory(011-qt-window-lifetime)
    endif()
endif()

if(TARGET vclib-3rd-glfw AND TARGET vclib-3rd-imgui)
    add_subdirectory(020-glfw-imgui-dpi)
endif()

if(TARGET vclib-3rd-qt)
    add_subdirectory(012-qt-render-init)
    if(TARGET vclib-3rd-imgui)
        add_subdirectory(014-qt-imgui-input)
    endif()
endif()

if(VCLIB_RENDER_BACKEND STREQUAL "opengl2")
    if(TARGET vclib-3rd-glfw AND TARGET vclib-3rd-imgui)
        add_subdirectory(015-glfw-opengl2-sharing)
    endif()
    if(TARGET vclib-3rd-qt AND TARGET vclib-3rd-imgui)
        add_subdirectory(016-qt-opengl2-sharing)
    endif()
endif()
