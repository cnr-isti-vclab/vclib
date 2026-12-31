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
    export_adjacencies.cpp
    export_buffer_fast_paths.cpp
    export_colors_quality.cpp
    export_gaussian_splats.cpp
    export_geometry.cpp
    export_normals_selection.cpp
    export_sentinels_bimap.cpp
    matrix_map.cpp
)

vclib_add_test(
    ${TEST_NAME}
    SOURCES ${HEADERS} ${SOURCES}
    ${HEADER_ONLY_OPTION}
)
