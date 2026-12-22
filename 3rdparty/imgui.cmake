# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(IMGUI_VERSION v1.93.1-docking)

# Dear ImGui 1.93.1 WIP (19302), docking branch, is imported by bgfx
# aaa13c88f (bgfx.cmake v1.175.9677-624). Fetch upstream for the platform backends.
# set(IMGUI_REVISION 5c7c293a66d7a659d4e6a1abdf18291ce004c07e)

if(VCLIB_ALLOW_DOWNLOAD_IMGUI)
    message(STATUS "- ImGui - using downloaded source")

    set(IMGUI_EXCLUDE_FROM_ALL_OPTION "")
    if(NOT VCLIB_ALLOW_INSTALL_IMGUI)
        set(IMGUI_EXCLUDE_FROM_ALL_OPTION EXCLUDE_FROM_ALL)
    endif()

    # ImGui (glfw + bgfx)
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG ${IMGUI_VERSION}
        # GIT_TAG ${IMGUI_REVISION}
        SOURCE_DIR ${FETCHCONTENT_BASE_DIR}/imgui-src/imgui
        ${IMGUI_EXCLUDE_FROM_ALL_OPTION}
    )
    FetchContent_MakeAvailable(imgui)

    file(GLOB IMGUI_SOURCES ${imgui_SOURCE_DIR}/*.cpp ${imgui_SOURCE_DIR}/*.h)
    add_library(
        imgui
        ${IMGUI_SOURCES}
        ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp # TODO: std::string? check
    )
    if(TARGET vclib-3rd-glfw)
        target_sources(
            imgui
            PRIVATE
                ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
                ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.h
        )
        target_link_libraries(imgui PRIVATE vclib-3rd-glfw)
    endif()

    if(VCLIB_RENDER_BACKEND STREQUAL "opengl2")
        target_sources(
            imgui
            PRIVATE
                ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl2.cpp
                ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl2.h
        )
    endif()

    target_include_directories(
        imgui
        PUBLIC
            ${imgui_SOURCE_DIR}
            ${imgui_SOURCE_DIR}/misc/cpp
            ${imgui_SOURCE_DIR}/backends
    )
    # this is the way to include the custom imconfig.h
    # target_compile_definitions(imgui PRIVATE IMGUI_USER_CONFIG="<vclib/bgfx/imgui/imconfig.h>")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-imgui
        MODULE RENDER
        LINK_LIBRARIES imgui
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${imgui_SOURCE_DIR}/..>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/imgui>
        COMPILE_DEFINITIONS VCLIB_WITH_IMGUI
    )

    if(VCLIB_ALLOW_INSTALL_IMGUI)
        install(
            FILES
                ${imgui_SOURCE_DIR}/imgui.h
                ${imgui_SOURCE_DIR}/imgui_internal.h
                ${imgui_SOURCE_DIR}/imstb_rectpack.h
                ${imgui_SOURCE_DIR}/imstb_textedit.h
                ${imgui_SOURCE_DIR}/imstb_truetype.h
                ${imgui_SOURCE_DIR}/imconfig.h
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/imgui
        )
        install(
            DIRECTORY ${imgui_SOURCE_DIR}/backends/
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/imgui/backends
            FILES_MATCHING
            PATTERN "imgui_impl_*.h"
        )
        install(
            DIRECTORY ${imgui_SOURCE_DIR}/misc/cpp/
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}/imgui/misc/cpp
            FILES_MATCHING
            PATTERN "*.h"
        )
    endif()
else()
    vclib_3rdparty_not_found("ImGui")
endif()
