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

TEST_CASE("Toolpath basic operations and cast")
{
    static_assert(vcl::ToolpathConcept<vcl::Toolpathf>);
    static_assert(vcl::ToolpathConcept<vcl::Toolpathd>);
    static_assert(!vcl::ToolpathConcept<int>);

    SECTION("Empty state, segments, layers, filaments, and bounding box")
    {
        vcl::Toolpathf tp;
        REQUIRE(tp.empty());
        REQUIRE(tp.segmentCount() == 0);
        REQUIRE(tp.layerCount() == 0);
        REQUIRE(tp.filamentCount() == 0);
        REQUIRE(tp.boundingBox().isNull());
        REQUIRE(tp.filamentColor(0) == vcl::Color::LightGray);

        tp.pushFilament({vcl::Color::Red, "PLA"});
        tp.pushFilament({vcl::Color::Blue, "PETG"});
        REQUIRE(tp.filamentCount() == 2);
        REQUIRE(tp.filamentColor(0) == vcl::Color::Red);
        REQUIRE(tp.filamentColor(1) == vcl::Color::Blue);
        REQUIRE(tp.filamentColor(2, vcl::Color::Black) == vcl::Color::Black);

        const uint32_t l0 = tp.beginLayer(0.2f, 0.2f);
        REQUIRE(l0 == 0);

        vcl::Toolpathf::Segment s0;
        s0.p0         = vcl::Point3f(0.0f, 0.0f, 0.2f);
        s0.p1         = vcl::Point3f(10.0f, 0.0f, 0.2f);
        s0.width      = 0.42f;
        s0.height     = 0.20f;
        s0.feedrate   = 3000.0f;
        s0.layerIndex = l0;
        s0.feature    = vcl::Toolpathf::FeatureType::OUTER_WALL;
        s0.filamentId = 0;

        vcl::Toolpathf::Segment s1;
        s1.p0         = vcl::Point3f(10.0f, 0.0f, 0.2f);
        s1.p1         = vcl::Point3f(10.0f, 5.0f, 0.2f);
        s1.layerIndex = l0;
        s1.feature    = vcl::Toolpathf::FeatureType::TRAVEL;

        tp.pushSegment(s0);
        tp.pushSegment(s1);

        const uint32_t l1 = tp.beginLayer(0.4f, 0.2f);
        REQUIRE(l1 == 1);

        vcl::Toolpathf::Segment s2;
        s2.p0         = vcl::Point3f(0.0f, 0.0f, 0.4f);
        s2.p1         = vcl::Point3f(0.0f, 4.0f, 0.4f);
        s2.layerIndex = l1;
        s2.feature    = vcl::Toolpathf::FeatureType::SPARSE_INFILL;
        s2.filamentId = 1;
        s2.isWipe     = true;

        tp.pushSegment(s2);
        tp.endLayer();

        REQUIRE_FALSE(tp.empty());
        REQUIRE(tp.segmentCount() == 3);
        REQUIRE(tp.layerCount() == 2);

        REQUIRE(tp.segment(0).isExtrusion());
        REQUIRE_FALSE(tp.segment(0).isTravel());
        REQUIRE(tp.segment(0).length() == 10.0f);
        REQUIRE(tp.segment(1).isTravel());
        REQUIRE_FALSE(tp.segment(1).isExtrusion());

        REQUIRE(tp.layer(0).firstSegment == 0);
        REQUIRE(tp.layer(0).segmentCount == 2);
        REQUIRE(tp.layer(1).firstSegment == 2);
        REQUIRE(tp.layer(1).segmentCount == 1);

        auto layer0Segs = tp.layerSegments(0);
        auto layer1Segs = tp.layerSegments(1);
        REQUIRE(layer0Segs.size() == 2);
        REQUIRE(layer0Segs[0] == s0);
        REQUIRE(layer0Segs[1] == s1);
        REQUIRE(layer1Segs.size() == 1);
        REQUIRE(layer1Segs[0] == s2);

        REQUIRE(tp.boundingBox().min() == vcl::Point3f(0.0f, 0.0f, 0.2f));
        REQUIRE(tp.boundingBox().max() == vcl::Point3f(10.0f, 5.0f, 0.4f));

        // Mutating segments and recomputing bounding box
        tp.segment(2).p1 = vcl::Point3f(0.0f, 8.0f, 1.0f);
        tp.recomputeBoundingBox();
        REQUIRE(tp.boundingBox().max() == vcl::Point3f(10.0f, 8.0f, 1.0f));

        // Cast to double
        vcl::Toolpathd tpd = tp.cast<double>();
        REQUIRE(tpd.segmentCount() == 3);
        REQUIRE(tpd.layerCount() == 2);
        REQUIRE(tpd.filamentCount() == 2);
        REQUIRE(
            tpd.segment(0).p1 ==
            vcl::Point3d(10.0, 0.0, static_cast<double>(0.2f)));
        REQUIRE(
            tpd.segment(2).feature ==
            vcl::Toolpathd::FeatureType::SPARSE_INFILL);
        REQUIRE(tpd.segment(2).isWipe == true);
        REQUIRE(tpd.filament(1).type == "PETG");
        REQUIRE(tpd.boundingBox().max() == vcl::Point3d(10.0, 8.0, 1.0));

        // Clear
        tp.clear();
        REQUIRE(tp.empty());
        REQUIRE(tp.layerCount() == 0);
        REQUIRE(tp.filamentCount() == 0);
        REQUIRE(tp.boundingBox().isNull());
    }
}
