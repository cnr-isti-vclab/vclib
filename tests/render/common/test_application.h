// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCLIB_RENDER_TESTS_COMMON_TEST_APPLICATION_H
#define VCLIB_RENDER_TESTS_COMMON_TEST_APPLICATION_H

#include <vclib/render/application.h>
#include <vclib/render/drawable/drawable_object.h>

#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include <map>
#include <memory>
#include <optional>
#include <string>

// The headless application shared by all the tests of an executable. It is
// created at first use and destroyed when the test run ends, so the render
// context, and the GPU resources created by a test, survive between tests.

namespace detail {

inline std::optional<vcl::HeadlessApplication> sTestApplication;

// drawable objects shared by the tests (see shared_drawable_mesh.h): they keep
// GPU resources, so they are released before the application
inline std::map<std::string, std::shared_ptr<vcl::DrawableObject>>
    sSharedDrawableObjects;

} // namespace detail

/**
 * @brief Returns the shared headless application, creating it at the first
 * call.
 */
inline vcl::HeadlessApplication& testApplication()
{
    if (!detail::sTestApplication)
        detail::sTestApplication.emplace();
    return *detail::sTestApplication;
}

class TestApplicationListener : public Catch::EventListenerBase
{
public:
    using Catch::EventListenerBase::EventListenerBase;

    // releases the shared drawable objects, then destroys the application,
    // which shuts down the render context, while main() is still running
    void testRunEnded(const Catch::TestRunStats&) override
    {
        detail::sSharedDrawableObjects.clear();
        detail::sTestApplication.reset();
    }
};

CATCH_REGISTER_LISTENER(TestApplicationListener)

#endif // VCLIB_RENDER_TESTS_COMMON_TEST_APPLICATION_H
