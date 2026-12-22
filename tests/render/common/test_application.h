// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCLIB_RENDER_TESTS_COMMON_TEST_APPLICATION_H
#define VCLIB_RENDER_TESTS_COMMON_TEST_APPLICATION_H

#include <vclib/render/application.h>

#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <typeinfo>

// The headless application shared by all the tests of an executable. It is
// created at first use and destroyed when the test run ends, so the render
// context, and the GPU resources created by a test, survive between tests.

namespace detail {

inline std::optional<vcl::HeadlessApplication> sTestApplication;

// objects shared by the tests (see sharedObject()): they keep GPU resources,
// so they are released before the application
inline std::map<std::string, std::shared_ptr<void>> sSharedObjects;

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

/**
 * @brief Returns the object of type T with the given key shared by all the
 * tests of the executable, created by `create` at the first call only.
 *
 * Use it for objects that are expensive to build and keep GPU resources (e.g.
 * drawable objects, environments): they survive between tests, and are
 * released before the shared application.
 *
 * @param[in] key: The key of the object, among the objects of type T.
 * @param[in] create: Returns a std::shared_ptr<T> to the new object.
 * @return The shared object.
 */
template<typename T, typename CreateFunction>
std::shared_ptr<T> sharedObject(const std::string& key, CreateFunction&& create)
{
    // the object keeps GPU resources, which need the shared application
    testApplication();

    const std::string typedKey = std::string(typeid(T).name()) + ':' + key;

    auto& objects = detail::sSharedObjects;
    auto  it      = objects.find(typedKey);
    if (it == objects.end()) {
        std::shared_ptr<T> object = create();
        it = objects.emplace(typedKey, std::move(object)).first;
    }
    return std::static_pointer_cast<T>(it->second);
}

class TestApplicationListener : public Catch::EventListenerBase
{
public:
    using Catch::EventListenerBase::EventListenerBase;

    // releases the shared objects, then destroys the application, which
    // shuts down the render context, while main() is still running
    void testRunEnded(const Catch::TestRunStats&) override
    {
        detail::sSharedObjects.clear();
        detail::sTestApplication.reset();
    }
};

CATCH_REGISTER_LISTENER(TestApplicationListener)

#endif // VCLIB_RENDER_TESTS_COMMON_TEST_APPLICATION_H
