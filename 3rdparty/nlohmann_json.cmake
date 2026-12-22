# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(NLOHMANN_JSON_VERSION 3.12.0)

vclib_find_system_3rdparty(
    NAME NLOHMANN_JSON
    PACKAGE nlohmann_json
    TARGET nlohmann_json::nlohmann_json
)

if(VCLIB_USED_SYSTEM_NLOHMANN_JSON)
    message(STATUS "- nlohmann_json - using system-provided library")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-nlohmann_json
        MODULE CORE
        SYSTEM
        LINK_LIBRARIES nlohmann_json::nlohmann_json
        COMPILE_DEFINITIONS VCLIB_WITH_JSON
    )
elseif(VCLIB_ALLOW_DOWNLOAD_NLOHMANN_JSON)
    message(STATUS "- nlohmann_json - using downloaded source")

    if(VCLIB_ALLOW_INSTALL_NLOHMANN_JSON)
        set(JSON_Install ON CACHE BOOL "" FORCE)
    else()
        set(JSON_Install OFF CACHE BOOL "" FORCE)
    endif()
    set(JSON_BuildTests OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v${NLOHMANN_JSON_VERSION}
    )
    vclib_make_available_3rdparty(nlohmann_json)

    vclib_register_3rdparty_target(
        NAME vclib-3rd-nlohmann_json
        MODULE CORE
        LINK_LIBRARIES nlohmann_json::nlohmann_json
        COMPILE_DEFINITIONS VCLIB_WITH_JSON
    )
else()
    vclib_3rdparty_not_found(
        "nlohmann_json"
        REQUIRED
        MESSAGE
            "nlohmann_json is required - VCLIB_ALLOW_DOWNLOAD_NLOHMANN_JSON must be enabled if not found."
    )
endif()
