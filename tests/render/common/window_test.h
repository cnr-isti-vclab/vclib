// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_TESTS_RENDER_COMMON_WINDOW_TEST_H
#define VCL_TESTS_RENDER_COMMON_WINDOW_TEST_H

// Helpers for render tests that open real window-system windows (GLFW or Qt).
//
// These tests run by default when a display server is available, and exit with
// WINDOW_TEST_SKIP_CODE (77, matching CTest SKIP_RETURN_CODE) when they cannot
// run or are explicitly disabled:
// - Set VCLIB_SKIP_WINDOW_TESTS=1 to opt out locally.
// - In CI environments (CI / GITHUB_ACTIONS), tests are skipped by default
//   unless VCLIB_SKIP_WINDOW_TESTS=0 is explicitly set.
// - On Linux without an active display server (DISPLAY / WAYLAND_DISPLAY),
//   tests are skipped before initializing GLFW or Qt (avoiding Qt's fatal abort
//   when xcb cannot connect to an X server).

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

constexpr int WINDOW_TEST_SKIP_CODE = 77;

namespace window_test_detail {

inline bool envIsSet(const char* name)
{
    const char* value = std::getenv(name);
    return value != nullptr && value[0] != '\0';
}

inline bool isTruthyEnvValue(std::string_view value)
{
    if (value.empty())
        return false;

    std::string lower;
    lower.reserve(value.size());
    for (char c : value) {
        lower.push_back(
            static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }

    return lower != "0" && lower != "false" && lower != "off" && lower != "no";
}

inline bool shouldSkipCommon()
{
    if (const char* skip = std::getenv("VCLIB_SKIP_WINDOW_TESTS");
        skip != nullptr && skip[0] != '\0') {
        if (isTruthyEnvValue(skip)) {
            std::cerr << "Skipped: VCLIB_SKIP_WINDOW_TESTS is set\n";
            return true;
        }
        // Explicitly set to a falsy value (e.g. 0): do not auto-skip in CI.
        return false;
    }

    if (const char* ci = std::getenv("CI");
        ci != nullptr && isTruthyEnvValue(ci)) {
        std::cerr << "Skipped: CI environment detected "
                     "(set VCLIB_SKIP_WINDOW_TESTS=0 to run)\n";
        return true;
    }

    if (const char* gha = std::getenv("GITHUB_ACTIONS");
        gha != nullptr && isTruthyEnvValue(gha)) {
        std::cerr << "Skipped: GitHub Actions environment detected "
                     "(set VCLIB_SKIP_WINDOW_TESTS=0 to run)\n";
        return true;
    }

    return false;
}

} // namespace window_test_detail

inline bool shouldSkipGlfwWindowTest()
{
    if (window_test_detail::shouldSkipCommon())
        return true;

#ifdef __linux__
    if (!window_test_detail::envIsSet("DISPLAY") &&
        !window_test_detail::envIsSet("WAYLAND_DISPLAY")) {
        std::cerr << "Skipped: no X11 or Wayland display available\n";
        return true;
    }
#endif

    return false;
}

inline bool shouldSkipQtWindowTest()
{
    if (window_test_detail::shouldSkipCommon())
        return true;

#ifdef __linux__
#ifndef VCLIB_RENDER_WITH_WAYLAND
    // vcl::qt::detail::initXcb() forces the xcb platform plugin on Linux.
    if (!window_test_detail::envIsSet("DISPLAY")) {
        std::cerr << "Skipped: no X11 display available (DISPLAY is not set)\n";
        return true;
    }
#else
    if (!window_test_detail::envIsSet("DISPLAY") &&
        !window_test_detail::envIsSet("WAYLAND_DISPLAY")) {
        std::cerr << "Skipped: no X11 or Wayland display available\n";
        return true;
    }
    if (const char* qpa = std::getenv("QT_QPA_PLATFORM");
        qpa != nullptr && qpa[0] != '\0') {
        const std::string_view platform(qpa);
        if (platform == "offscreen" || platform == "minimal" ||
            platform == "minimalegl") {
            std::cerr << "Skipped: incompatible QT_QPA_PLATFORM=" << platform
                      << "\n";
            return true;
        }
    }
#endif
#endif

    return false;
}

#endif // VCL_TESTS_RENDER_COMMON_WINDOW_TEST_H
