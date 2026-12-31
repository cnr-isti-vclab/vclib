# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

# Searches for a system-provided 3rdparty package only when VCLIB_ALLOW_SYSTEM_<NAME> is ON.
# Always resets VCLIB_USED_SYSTEM_<NAME> in cache so reconfiguring cleanly updates state.
#
# Arguments:
#   NAME <name>              - Suffix for VCLIB_ALLOW_SYSTEM_<NAME> and VCLIB_USED_SYSTEM_<NAME>
#   PACKAGE <pkg>            - Package name passed to find_package()
#   [VERSION <ver>]          - Optional minimum version passed to find_package()
#   [COMPONENTS <comp>...]   - Optional COMPONENTS passed to find_package()
#   [TARGET <tgt>]           - Optional target required in addition to <pkg>_FOUND
#   [REQUIRED]               - Pass REQUIRED to find_package() when system lookup is enabled
macro(vclib_find_system_3rdparty)
    set(_VCLIB_FS_OPTIONS REQUIRED)
    set(_VCLIB_FS_ONE_VALUE NAME PACKAGE VERSION TARGET)
    set(_VCLIB_FS_MULTI_VALUE COMPONENTS)
    cmake_parse_arguments(
        _VCLIB_FS
        "${_VCLIB_FS_OPTIONS}"
        "${_VCLIB_FS_ONE_VALUE}"
        "${_VCLIB_FS_MULTI_VALUE}"
        ${ARGN}
    )

    set(VCLIB_USED_SYSTEM_${_VCLIB_FS_NAME} OFF CACHE INTERNAL "")

    if(VCLIB_ALLOW_SYSTEM_${_VCLIB_FS_NAME})
        set(_VCLIB_FS_FIND_ARGS QUIET)
        if(_VCLIB_FS_VERSION)
            list(PREPEND _VCLIB_FS_FIND_ARGS "${_VCLIB_FS_VERSION}")
        endif()
        if(_VCLIB_FS_COMPONENTS)
            list(APPEND _VCLIB_FS_FIND_ARGS COMPONENTS ${_VCLIB_FS_COMPONENTS})
        endif()
        if(_VCLIB_FS_REQUIRED)
            list(APPEND _VCLIB_FS_FIND_ARGS REQUIRED)
        endif()

        find_package(${_VCLIB_FS_PACKAGE} ${_VCLIB_FS_FIND_ARGS})

        if(${_VCLIB_FS_PACKAGE}_FOUND)
            if(NOT _VCLIB_FS_TARGET OR TARGET ${_VCLIB_FS_TARGET})
                set(VCLIB_USED_SYSTEM_${_VCLIB_FS_NAME} ON CACHE INTERNAL "")
            endif()
        endif()
    endif()
endmacro()

# Calls FetchContent_MakeAvailable inside an isolated 3rdparty install scope so
# subprojects install into VCLIB_3RDPARTY_INSTALL_* instead of the root prefix.
macro(vclib_make_available_3rdparty _VCLIB_MA_NAME)
    vclib_begin_3rdparty_install_scope()
    FetchContent_MakeAvailable(${_VCLIB_MA_NAME})
    vclib_end_3rdparty_install_scope()
endmacro()

# Creates (if not already present) and registers a vclib-3rd-* target into either
# VCLIB_<MODULE>_OPTIONAL_SYSTEM_LIBRARIES (when SYSTEM is set) or
# VCLIB_<MODULE>_3RDPARTY_LIBRARIES.
#
# Arguments:
#   NAME <target_name>               - Target name (e.g., vclib-3rd-eigen)
#   MODULE <CORE|EXTERNAL|RENDER>    - Owning VCLib module
#   [SYSTEM]                         - Mark as system/external imported dependency
#   [SYSTEM_INCLUDES]                - Mark INCLUDE_DIRECTORIES as SYSTEM
#   [LINK_LIBRARIES <lib>...]        - INTERFACE link libraries
#   [INCLUDE_DIRECTORIES <dir>...]   - INTERFACE include directories
#   [COMPILE_DEFINITIONS <def>...]   - INTERFACE compile definitions
function(vclib_register_3rdparty_target)
    set(options SYSTEM SYSTEM_INCLUDES)
    set(oneValueArgs NAME MODULE)
    set(multiValueArgs LINK_LIBRARIES INCLUDE_DIRECTORIES COMPILE_DEFINITIONS)
    cmake_parse_arguments(
        PARSE_ARGV 0
        ARG
        "${options}"
        "${oneValueArgs}"
        "${multiValueArgs}"
    )

    if(NOT ARG_NAME)
        message(FATAL_ERROR "vclib_register_3rdparty_target: missing NAME")
    endif()
    if(NOT ARG_MODULE)
        message(FATAL_ERROR "vclib_register_3rdparty_target: missing MODULE")
    endif()

    if(NOT TARGET ${ARG_NAME})
        add_library(${ARG_NAME} INTERFACE)
    endif()

    if(ARG_LINK_LIBRARIES)
        target_link_libraries(${ARG_NAME} INTERFACE ${ARG_LINK_LIBRARIES})
    endif()

    if(ARG_INCLUDE_DIRECTORIES)
        if(ARG_SYSTEM_INCLUDES)
            target_include_directories(
                ${ARG_NAME}
                SYSTEM
                INTERFACE ${ARG_INCLUDE_DIRECTORIES}
            )
        else()
            target_include_directories(
                ${ARG_NAME}
                INTERFACE ${ARG_INCLUDE_DIRECTORIES}
            )
        endif()
    endif()

    if(ARG_COMPILE_DEFINITIONS)
        target_compile_definitions(
            ${ARG_NAME}
            INTERFACE ${ARG_COMPILE_DEFINITIONS}
        )
    endif()

    if(ARG_SYSTEM)
        set(_LIST_VAR "VCLIB_${ARG_MODULE}_OPTIONAL_SYSTEM_LIBRARIES")
    else()
        set(_LIST_VAR "VCLIB_${ARG_MODULE}_3RDPARTY_LIBRARIES")
    endif()

    set(_UPDATED_LIST "${${_LIST_VAR}}")
    list(APPEND _UPDATED_LIST ${ARG_NAME})
    set(${_LIST_VAR} "${_UPDATED_LIST}" PARENT_SCOPE)
endfunction()

# Logs a consistent message when a 3rdparty dependency cannot be found/enabled.
#
# Arguments:
#   <display_name>    - Human-readable library name
#   [REQUIRED]        - Emit FATAL_ERROR instead of STATUS
#   [MESSAGE <msg>]   - Custom error message (used with REQUIRED)
function(vclib_3rdparty_not_found DISPLAY_NAME)
    set(options REQUIRED)
    set(oneValueArgs MESSAGE)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "${options}" "${oneValueArgs}" "")

    if(ARG_REQUIRED)
        if(ARG_MESSAGE)
            message(FATAL_ERROR "${ARG_MESSAGE}")
        else()
            message(
                FATAL_ERROR
                "${DISPLAY_NAME} is required - enable system or download/bundled option."
            )
        endif()
    else()
        message(STATUS "- ${DISPLAY_NAME} - not found, skipping")
    endif()
endfunction()
