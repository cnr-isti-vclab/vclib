# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

get_filename_component(TEST_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)
project(vclib-core-test-${TEST_NAME})

set(HEADERS helpers.h)

set(SOURCES
    import_attributes.cpp
    import_buffer_fast_paths.cpp
    import_colors.cpp
    import_errors_sentinels.cpp
    import_geometry.cpp
    import_texcoords.cpp
)

vclib_add_test(
    ${TEST_NAME}
    SOURCES ${HEADERS} ${SOURCES}
    ${HEADER_ONLY_OPTION}
)
