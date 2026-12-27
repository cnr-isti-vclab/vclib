// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/space.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_adapters.hpp>
#include <catch2/generators/catch_generators_random.hpp>

#include <ranges>
#include <span>
#include <sstream>
#include <stdexcept>
#include <type_traits>

TEST_CASE("Camera cast")
{
    vcl::Camera<double> camera;
    camera.center()         = vcl::Point3d(1.25, 2.5, 3.75);
    camera.eye()            = vcl::Point3d(4.5, 5.25, 6.0);
    camera.up()             = vcl::Point3d(0.0, 0.0, 1.0);
    camera.fieldOfView()    = 50.0;
    camera.projectionMode() = vcl::Camera<double>::ProjectionMode::ORTHO;
    camera.verticalHeight() = 4.0;
    camera.aspectRatio()    = 2.0;
    camera.nearPlane()      = 0.25;
    camera.farPlane()       = 1000.0;

    vcl::Camera<float> cast = camera.cast<float>();

    REQUIRE(cast.center() == vcl::Point3f(1.25, 2.5, 3.75));
    REQUIRE(cast.eye() == vcl::Point3f(4.5, 5.25, 6.0));
    REQUIRE(cast.up() == vcl::Point3f(0.0, 0.0, 1.0));
    REQUIRE(cast.fieldOfView() == 50.0f);
    REQUIRE(cast.projectionMode() == vcl::Camera<float>::ProjectionMode::ORTHO);
    REQUIRE(cast.verticalHeight() == 4.0f);
    REQUIRE(cast.aspectRatio() == 2.0f);
    REQUIRE(cast.nearPlane() == 0.25f);
    REQUIRE(cast.farPlane() == 1000.0f);
}

TEST_CASE("Point sorting and min, max operations")
{
    vcl::Point2d a = {0.0, 0.0};
    vcl::Point2d b = {1.0, 0.0};
    vcl::Point2d c = {1.0, 1.0};
    vcl::Point2d d = {0.0, 1.0};

    std::vector<vcl::Point2d> points = {c, b, a, d};
    std::sort(points.begin(), points.end());

    REQUIRE(points[0] == a);
    REQUIRE(points[1] == d);
    REQUIRE(points[2] == b);
    REQUIRE(points[3] == c);

    auto minPoint = vcl::min(b, d);
    auto maxPoint = vcl::max(b, d);

    REQUIRE(minPoint == a);
    REQUIRE(maxPoint == c);
}

TEST_CASE("ContiguousBoolVector")
{
    using CBV = vcl::ContiguousBoolVector;

    static_assert(std::contiguous_iterator<CBV::iterator>);
    static_assert(std::contiguous_iterator<CBV::const_iterator>);
    static_assert(std::ranges::contiguous_range<CBV>);
    static_assert(std::ranges::sized_range<CBV>);
    static_assert(std::same_as<decltype(std::declval<CBV&>()[0]), bool&>);
    static_assert(
        std::same_as<decltype(std::declval<const CBV&>()[0]), const bool&>);
    static_assert(std::same_as<decltype(std::declval<CBV&>().data()), bool*>);
    static_assert(
        std::same_as<decltype(std::declval<const CBV&>().data()), const bool*>);
    static_assert(vcl::HasMemberSerialization<CBV>);

    SECTION("Default, fill, initializer list, and range constructors")
    {
        CBV empty;
        REQUIRE(empty.empty());
        REQUIRE(empty.size() == 0);
        REQUIRE(empty.capacity() == 0);
        REQUIRE(empty.data() == nullptr);
        REQUIRE(empty.begin() == empty.end());
        REQUIRE_THROWS_AS(empty.at(0), std::out_of_range);

        CBV falses(5);
        REQUIRE(falses.size() == 5);
        for (std::size_t i = 0; i < 5; ++i) {
            REQUIRE(falses[i] == false);
        }

        CBV trues(4, true);
        REQUIRE(trues.size() == 4);
        for (bool b : trues) {
            REQUIRE(b == true);
        }

        CBV init = {true, false, true, true};
        REQUIRE(init.size() == 4);
        REQUIRE(init.front() == true);
        REQUIRE(init.back() == true);
        REQUIRE(init.at(1) == false);
        REQUIRE_THROWS_AS(init.at(4), std::out_of_range);

        // Contiguous memory & std::span interop
        std::span<bool> sp(init);
        REQUIRE(sp.size() == 4);
        REQUIRE(sp.data() == init.data());
        for (std::size_t i = 0; i < init.size(); ++i) {
            REQUIRE(&init[i] == init.data() + i);
        }

        CBV fromRange(init.begin(), init.end());
        REQUIRE(fromRange == init);
    }

    SECTION("Copy, move, swap, modifiers, and resize semantics")
    {
        CBV a = {true, false, true};
        CBV b = a;
        REQUIRE(a == b);
        b[1] = true;
        REQUIRE(a[1] == false);
        REQUIRE(b[1] == true);
        REQUIRE(a != b);
        REQUIRE(a < b);

        CBV c = std::move(b);
        REQUIRE(b.empty());
        REQUIRE(c == CBV {true, true, true});

        c.resize(1);
        REQUIRE(c.size() == 1);
        c.resize(4, false);
        REQUIRE(c == CBV {true, false, false, false});

        c.push_back(true);
        c.emplace_back(false);
        REQUIRE(c == CBV {true, false, false, false, true, false});
        c.pop_back();
        REQUIRE(c.size() == 5);
        REQUIRE(c.back() == true);

        c.reserve(32);
        REQUIRE(c.capacity() >= 32);
        c.shrink_to_fit();
        REQUIRE(c.capacity() == c.size());

        c.fill(true);
        for (bool v : c) {
            REQUIRE(v == true);
        }

        c.clear();
        REQUIRE(c.empty());
        c.shrink_to_fit();
        REQUIRE(c.capacity() == 0);
        REQUIRE(c.data() == nullptr);
    }

    SECTION("compactVector, permuteInPlace, and binary serialization")
    {
        CBV                    v          = {true, false, true, false, true};
        std::vector<vcl::uint> newIndices = {
            0, vcl::UINT_NULL, 1, vcl::UINT_NULL, 2};
        vcl::compactVector(v, newIndices);
        REQUIRE(v == CBV {true, true, true});

        CBV                    p    = {true, false, false, true};
        std::vector<vcl::uint> perm = {2, 0, 3, 1};
        vcl::permuteInPlace(p, perm);
        REQUIRE(p == CBV {false, true, true, false});

        std::stringstream ss;
        vcl::serialize(ss, p);
        CBV loaded;
        vcl::deserialize(ss, loaded);
        REQUIRE(loaded == p);
    }
}

TEST_CASE("Vector and PointerVector std::size_t interface")
{
    SECTION("Dynamic Vector")
    {
        vcl::Vector<int, -1> v {10, 20, 30};

        static_assert(std::same_as<decltype(v.size()), std::size_t>);
        static_assert(std::same_as<decltype(v.indexOf(20)), std::size_t>);

        REQUIRE(v.size() == std::size_t(3));
        REQUIRE(v[std::size_t(0)] == 10);
        REQUIRE(v(std::size_t(2)) == 30);
        REQUIRE(v.at(std::size_t(1)) == 20);
        REQUIRE_THROWS_AS(v.at(std::size_t(3)), std::out_of_range);

        REQUIRE(v.atMod(std::ptrdiff_t(-1)) == 30);
        REQUIRE(v.atMod(std::ptrdiff_t(-4)) == 30);
        REQUIRE(v.atMod(std::ptrdiff_t(4)) == 20);

        REQUIRE(v.indexOf(20) == std::size_t(1));
        REQUIRE(v.indexOf(99) == vcl::NULL_INDEX<std::size_t>);

        v.set(std::size_t(1), 25);
        REQUIRE(v[1] == 25);

        v.insert(std::size_t(1), 15);
        v.emplace(std::size_t(4), 40);
        REQUIRE(v.size() == std::size_t(5));
        REQUIRE(v[1] == 15);
        REQUIRE(v[4] == 40);

        v.erase(std::size_t(1));
        REQUIRE(v.size() == std::size_t(4));
        REQUIRE(v[1] == 25);

        v.resize(std::size_t(6), 7);
        REQUIRE(v.size() == std::size_t(6));
        REQUIRE(v[5] == 7);

        std::vector<int> src = {1, 2};
        v.set(src);
        REQUIRE(v.size() == std::size_t(2));
        REQUIRE(v[0] == 1);
        REQUIRE(v[1] == 2);
    }

    SECTION("Static Vector")
    {
        vcl::Vector<int, 3> v {4, 5, 6};

        static_assert(std::same_as<decltype(v.size()), std::size_t>);
        static_assert(std::same_as<decltype(v.indexOf(5)), std::size_t>);

        REQUIRE(v.size() == std::size_t(3));
        REQUIRE(v.atMod(std::ptrdiff_t(-1)) == 6);
        REQUIRE(v.indexOf(5) == std::size_t(1));
        REQUIRE(v.indexOf(42) == vcl::NULL_INDEX<std::size_t>);
        REQUIRE_THROWS_AS(
            (vcl::Vector<int, 3>(std::size_t(2), 0)), vcl::WrongSizeException);
    }

    SECTION("PointerVector")
    {
        int a = 1;
        int b = 2;
        int c = 3;
        int d = 4;

        vcl::PointerVector<int*> pv {&a, &b, &c};
        const auto&              cpv = pv;

        static_assert(std::same_as<decltype(pv.size()), std::size_t>);
        static_assert(std::same_as<decltype(pv.indexOf(&a)), std::size_t>);
        static_assert(std::same_as<decltype(cpv[std::size_t(0)]), const int*>);
        static_assert(
            std::same_as<decltype(cpv.at(std::size_t(0))), const int*>);
        static_assert(
            std::same_as<decltype(cpv.atMod(std::ptrdiff_t(-1))), const int*>);
        static_assert(std::same_as<decltype(*cpv.find(&b)), const int*>);

        REQUIRE(cpv[std::size_t(0)] == &a);
        REQUIRE(cpv(std::size_t(2)) == &c);
        REQUIRE(cpv.at(std::size_t(1)) == &b);
        REQUIRE(cpv.atMod(std::ptrdiff_t(-1)) == &c);
        REQUIRE(cpv.indexOf(&b) == std::size_t(1));
        REQUIRE(cpv.indexOf(&d) == vcl::NULL_INDEX<std::size_t>);
        REQUIRE(cpv.find(&b) != cpv.end());
        REQUIRE(*cpv.find(&b) == &b);
        REQUIRE(cpv.find(&d) == cpv.end());
    }
}
