# VCLib - Visual Computing Library
# Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

vclib_add_test(
    020-glfw-imgui-dpi
    MODULE render
    SOURCES main.cpp
)

# This test requires a display server; it skips with code 77 in CI or headless
# environments (opt out with VCLIB_SKIP_WINDOW_TESTS=1 or `ctest -LE window`).
# The CI runs it on Windows and on X11, in a step of its own.
if(TEST 020-glfw-imgui-dpi)
    set_tests_properties(
        020-glfw-imgui-dpi
        PROPERTIES SKIP_RETURN_CODE 77 LABELS "window"
    )
endif()
