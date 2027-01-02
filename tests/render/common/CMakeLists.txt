# VCLib - Visual Computing Library
# Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

project(common)

set(HEADERS
    font_probe.h
    opengl2_textures.h
    qt_wait.h
    run_render_test.h
    shared_objects.h
    test_application.h
    window_test.h
)

add_library(vclib-render-tests-common INTERFACE)

target_include_directories(
    vclib-render-tests-common
    INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(vclib-render-tests-common PRIVATE ${HEADERS})
