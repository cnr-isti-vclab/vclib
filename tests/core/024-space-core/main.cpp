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

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <memory>
#include <ranges>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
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

        // the range can be a view of the same vector
        v.set(std::vector {1, 2, 3, 4, 5});
        v.set(v | std::views::reverse);
        REQUIRE(std::ranges::equal(v, std::vector {5, 4, 3, 2, 1}));
    }

    SECTION("Dynamic Vector with SmallVector storage")
    {
        vcl::Vector<int, -1, 4> v {10, 20, 30};

        static_assert(std::same_as<decltype(v.size()), std::size_t>);
        static_assert(std::same_as<decltype(v.indexOf(20)), std::size_t>);

        REQUIRE(v.size() == std::size_t(3));
        REQUIRE(v[0] == 10);
        REQUIRE(v(2) == 30);
        REQUIRE(v.at(1) == 20);
        REQUIRE(v.atMod(-1) == 30);
        REQUIRE(v.contains(20));
        REQUIRE(!v.contains(99));
        REQUIRE(v.indexOf(20) == std::size_t(1));
        REQUIRE(v.indexOf(99) == vcl::NULL_INDEX<std::size_t>);

        // Grow past inline capacity (4 -> 7)
        v.pushBack();
        v.pushBack(40);
        int fifty = 50;
        v.pushBack(fifty);
        v.insert(0, 5);
        REQUIRE(v.size() == std::size_t(7));
        REQUIRE(v[0] == 5);
        REQUIRE(v[4] == 0);
        REQUIRE(v[5] == 40);
        REQUIRE(v[6] == 50);

        v.insert(2);
        v.emplace(3, 15);
        REQUIRE(v[2] == 0);
        REQUIRE(v[3] == 15);

        v.erase(2);
        REQUIRE(v[2] == 15);

        v.resize(10, 7);
        REQUIRE(v.size() == std::size_t(10));
        REQUIRE(v[9] == 7);

        // Swap & serialization round-trip (both inline and heap)
        vcl::Vector<int, -1, 4> other {1, 2};
        v.swap(other);
        REQUIRE(v.size() == std::size_t(2));
        REQUIRE(other.size() == std::size_t(10));

        std::stringstream ss;
        vcl::serialize(ss, v, other);
        vcl::Vector<int, -1, 4> vOut;
        vcl::Vector<int, -1, 4> otherOut;
        vcl::deserialize(ss, vOut, otherOut);

        REQUIRE(vOut.size() == v.size());
        REQUIRE(std::equal(vOut.begin(), vOut.end(), v.begin()));
        REQUIRE(otherOut.size() == other.size());
        REQUIRE(std::equal(otherOut.begin(), otherOut.end(), other.begin()));

        // set(range), fill, clear
        std::vector<int> src = {3, 6, 9};
        other.set(src);
        REQUIRE(other.size() == std::size_t(3));
        REQUIRE(other[2] == 9);
        other.fill(42);
        REQUIRE(other[0] == 42);
        REQUIRE(other[2] == 42);
        other.clear();
        REQUIRE(other.empty());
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

        v.set(v | std::views::reverse);
        REQUIRE(std::ranges::equal(v, std::vector {6, 5, 4}));

        // the elements after the end of the range do not change
        v.set(std::vector {1});
        REQUIRE(std::ranges::equal(v, std::vector {1, 5, 4}));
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

namespace {

struct TrackedValue
{
    inline static int liveCount = 0;

    int         id = 0;
    std::string label;

    TrackedValue() : id(0), label("default") { ++liveCount; }

    explicit TrackedValue(int i, std::string s = "") :
            id(i), label(s.empty() ? "v" + std::to_string(i) : std::move(s))
    {
        ++liveCount;
    }

    TrackedValue(const TrackedValue& other) : id(other.id), label(other.label)
    {
        ++liveCount;
    }

    TrackedValue(TrackedValue&& other) noexcept :
            id(other.id), label(std::move(other.label))
    {
        ++liveCount;
    }

    TrackedValue& operator=(const TrackedValue& other)     = default;
    TrackedValue& operator=(TrackedValue&& other) noexcept = default;

    ~TrackedValue() noexcept { --liveCount; }

    bool operator==(const TrackedValue& other) const
    {
        return id == other.id && label == other.label;
    }
};

struct ThrowingRelocValue
{
    inline static int liveCount      = 0;
    inline static int throwCountdown = -1;

    int value = 0;

    static void tick()
    {
        if (throwCountdown > 0) {
            --throwCountdown;
            if (throwCountdown == 0) {
                throw std::runtime_error("Simulated construction failure");
            }
        }
    }

    ThrowingRelocValue()
    {
        tick();
        ++liveCount;
    }

    explicit ThrowingRelocValue(int v) : value(v)
    {
        tick();
        ++liveCount;
    }

    ThrowingRelocValue(const ThrowingRelocValue& other) : value(other.value)
    {
        tick();
        ++liveCount;
    }

    // Intentionally not noexcept so SmallVector exercises copy-fallback
    // relocation for strong exception safety.
    ThrowingRelocValue(ThrowingRelocValue&& other) : value(other.value)
    {
        tick();
        ++liveCount;
    }

    ThrowingRelocValue& operator=(const ThrowingRelocValue&) = default;
    ThrowingRelocValue& operator=(ThrowingRelocValue&&)      = default;

    ~ThrowingRelocValue() noexcept { --liveCount; }

    bool operator==(const ThrowingRelocValue& other) const
    {
        return value == other.value;
    }
};

struct alignas(32) OverAlignedValue
{
    int value = 0;

    bool operator==(const OverAlignedValue&) const = default;
};

} // namespace

TEST_CASE("SmallVector")
{
    SECTION("Constructors, inline capacity expansion, access, and span interop")
    {
        vcl::SmallVector<uint32_t, 4> empty;
        REQUIRE(empty.empty());
        REQUIRE(empty.size() == 0);
        REQUIRE(empty.isInline());
        REQUIRE(empty.capacity() == 4);
        REQUIRE(empty.begin() == empty.end());
        REQUIRE_THROWS_AS(empty.at(0), std::out_of_range);

        // Small element type automatically uses full union storage (16 bytes on
        // 64-bit).
        vcl::SmallVector<uint8_t, 4> bytes;
        const std::size_t            inlineCap = bytes.capacity();
        REQUIRE(inlineCap >= 4);
        for (std::size_t i = 0; i < inlineCap; ++i) {
            bytes.pushBack(static_cast<uint8_t>(i));
            REQUIRE(bytes.isInline());
        }
        bytes.pushBack(99);
        REQUIRE(!bytes.isInline());
        REQUIRE(bytes.size() == inlineCap + 1);
        REQUIRE(bytes.back() == 99);

        // Size & fill constructors (inline and heap)
        vcl::SmallVector<uint32_t, 4> inlDef(3);
        REQUIRE(inlDef.isInline());
        REQUIRE(inlDef.size() == 3);
        for (uint32_t v : inlDef) {
            REQUIRE(v == 0);
        }

        vcl::SmallVector<uint32_t, 4> heapDef(10);
        REQUIRE(!heapDef.isInline());
        REQUIRE(heapDef.size() == 10);
        REQUIRE(heapDef.capacity() == 10);

        vcl::SmallVector<uint32_t, 4> inlVal(4, 7u);
        REQUIRE(inlVal.isInline());
        REQUIRE(inlVal == (vcl::SmallVector<uint32_t, 4> {7, 7, 7, 7}));

        vcl::SmallVector<uint32_t, 4> heapVal(6, 9u);
        REQUIRE(!heapVal.isInline());
        REQUIRE(heapVal.size() == 6);
        for (uint32_t v : heapVal) {
            REQUIRE(v == 9u);
        }

        // Initializer list + element access + std::span interop
        vcl::SmallVector<uint32_t, 4> init {10, 20, 30, 40};
        REQUIRE(init.isInline());
        REQUIRE(init.front() == 10);
        REQUIRE(init.back() == 40);
        REQUIRE(init.at(2) == 30);
        REQUIRE_THROWS_AS(init.at(4), std::out_of_range);

        std::span<uint32_t> sp(init);
        REQUIRE(sp.size() == 4);
        REQUIRE(sp.data() == init.data());

        const auto&               cinit = init;
        std::span<const uint32_t> csp(cinit);
        REQUIRE(csp.size() == 4);
        REQUIRE(csp[3] == 40);

        // Forward iterator and single-pass input iterator constructors
        std::vector<uint32_t>         src {1, 2, 3, 4, 5, 6};
        vcl::SmallVector<uint32_t, 4> fromFwd(src.begin(), src.end());
        REQUIRE(!fromFwd.isInline());
        REQUIRE(fromFwd.size() == 6);
        REQUIRE(fromFwd[5] == 6);

        std::istringstream         iss("11 22 33 44 55");
        std::istream_iterator<int> itBegin(iss);
        std::istream_iterator<int> itEnd;
        vcl::SmallVector<int, 4>   fromInput(itBegin, itEnd);
        REQUIRE(!fromInput.isInline());
        REQUIRE(fromInput == (vcl::SmallVector<int, 4> {11, 22, 33, 44, 55}));
    }

    SECTION("Growth, reserve, shrinkToFit, resize, insert, erase, assign")
    {
        vcl::SmallVector<int, 4> v;
        for (int i = 0; i < 4; ++i) {
            v.pushBack(i * 10);
        }
        REQUIRE(v.isInline());
        REQUIRE(v.capacity() == 4);

        // Spill to heap on 5th element
        v.pushBack(40);
        REQUIRE(!v.isInline());
        REQUIRE(v.size() == 5);
        REQUIRE(v.capacity() >= 5);

        // Reserve & shrinkToFit
        v.reserve(32);
        REQUIRE(v.capacity() >= 32);
        v.shrinkToFit();
        REQUIRE(!v.isInline());
        REQUIRE(v.capacity() == 5);

        // Shrink back to <= INLINE_CAPACITY and reclaim heap buffer
        v.popBack();
        v.popBack();
        REQUIRE(v.size() == 3);
        REQUIRE(!v.isInline());
        v.shrinkToFit();
        REQUIRE(v.isInline());
        REQUIRE(v.capacity() == 4);
        REQUIRE(v == (vcl::SmallVector<int, 4> {0, 10, 20}));

        // Clear on heap + shrinkToFit returns inline
        v.reserve(16);
        REQUIRE(!v.isInline());
        v.clear();
        REQUIRE(v.empty());
        REQUIRE(!v.isInline());
        v.shrinkToFit();
        REQUIRE(v.isInline());
        REQUIRE(v.capacity() == 4);

        // Insert / emplace / erase across inline and heap states
        v.insert(0, 10);
        v.insert(1, 30);
        v.insert(1, 20);
        v.insert(3);
        REQUIRE(v.isInline());
        REQUIRE(v == (vcl::SmallVector<int, 4> {10, 20, 30, 0}));

        // Insert triggering spill
        v.insert(0, 5);
        REQUIRE(!v.isInline());
        REQUIRE(v == (vcl::SmallVector<int, 4> {5, 10, 20, 30, 0}));

        v.emplace(3, 25);
        REQUIRE(v == (vcl::SmallVector<int, 4> {5, 10, 20, 25, 30, 0}));

        v.erase(0);
        v.erase(4);
        v.erase(2);
        REQUIRE(v == (vcl::SmallVector<int, 4> {10, 20, 30}));

        // Resize & fill
        v.resize(6, 7);
        REQUIRE(v == (vcl::SmallVector<int, 4> {10, 20, 30, 7, 7, 7}));
        v.resize(2);
        REQUIRE(v == (vcl::SmallVector<int, 4> {10, 20}));
        v.resize(4);
        REQUIRE(v == (vcl::SmallVector<int, 4> {10, 20, 0, 0}));
        v.fill(42);
        REQUIRE(v == (vcl::SmallVector<int, 4> {42, 42, 42, 42}));

        // Assign from forward and input iterators
        std::vector<int> data {1, 2, 3};
        v.assign(data.begin(), data.end());
        REQUIRE(v == (vcl::SmallVector<int, 4> {1, 2, 3}));

        std::istringstream         iss("9 8 7 6 5");
        std::istream_iterator<int> itBegin(iss);
        std::istream_iterator<int> itEnd;
        v.assign(itBegin, itEnd);
        REQUIRE(v == (vcl::SmallVector<int, 4> {9, 8, 7, 6, 5}));
    }

    SECTION("Aliasing safety on reallocation and in-place shift")
    {
        // pushBack(v[0]) causing inline -> heap spill
        vcl::SmallVector<std::string, 2> v {
            "alpha-long-string-0123456789", "beta-long-string-0123456789"};
        REQUIRE(v.isInline());
        v.pushBack(v[0]);
        REQUIRE(!v.isInline());
        REQUIRE(v.size() == 3);
        REQUIRE(v[2] == "alpha-long-string-0123456789");

        // insert(0, v.back()) in-place without spill
        v.reserve(8);
        v.insert(0, v.back());
        REQUIRE(v[0] == "alpha-long-string-0123456789");
        REQUIRE(v.size() == 4);

        // insert(0, v.back()) triggering heap -> heap spill
        v.shrinkToFit();
        v.insert(0, v.back());
        REQUIRE(v[0] == "alpha-long-string-0123456789");
        REQUIRE(v.size() == 5);

        // resize(n, v[1]) triggering inline -> heap spill
        vcl::SmallVector<std::string, 2> r {
            "first-long-string-0123456789", "second-long-string-0123456789"};
        REQUIRE(r.isInline());
        r.resize(6, r[1]);
        REQUIRE(!r.isInline());
        REQUIRE(r.size() == 6);
        for (std::size_t i = 1; i < 6; ++i) {
            REQUIRE(r[i] == "second-long-string-0123456789");
        }
    }

    SECTION("Copy, move, copy-and-swap, and 4-way swap with lifetime tracking")
    {
        TrackedValue::liveCount = 0;
        {
            using SV = vcl::SmallVector<TrackedValue, 4>;

            auto makeVec = [](int start, int count) {
                SV out;
                for (int i = 0; i < count; ++i) {
                    out.emplaceBack(start + i);
                }
                return out;
            };

            // inline <-> inline swaps (equal, smaller/larger, empty/non-empty)
            {
                SV a = makeVec(0, 2);
                SV b = makeVec(10, 4);
                REQUIRE(a.isInline());
                REQUIRE(b.isInline());
                a.swap(b);
                REQUIRE(a.size() == 4);
                REQUIRE(b.size() == 2);
                REQUIRE(a[0].id == 10);
                REQUIRE(b[1].id == 1);

                SV e;
                a.swap(e);
                REQUIRE(a.empty());
                REQUIRE(e.size() == 4);
                REQUIRE(e[3].id == 13);
            }

            // inline <-> heap and heap <-> inline swaps
            {
                SV inl = makeVec(0, 3);
                SV hp  = makeVec(100, 7);
                REQUIRE(inl.isInline());
                REQUIRE(!hp.isInline());
                const TrackedValue* heapPtr = hp.data();

                inl.swap(hp);
                REQUIRE(!inl.isInline());
                REQUIRE(inl.data() == heapPtr);
                REQUIRE(inl.size() == 7);
                REQUIRE(hp.isInline());
                REQUIRE(hp.size() == 3);
                REQUIRE(hp[2].id == 2);

                using std::swap;
                swap(inl, hp);
                REQUIRE(inl.isInline());
                REQUIRE(!hp.isInline());
                REQUIRE(hp.data() == heapPtr);
                REQUIRE(inl.size() == 3);
                REQUIRE(hp.size() == 7);
            }

            // heap <-> heap swap
            {
                SV                  a    = makeVec(0, 6);
                SV                  b    = makeVec(50, 8);
                const TrackedValue* aPtr = a.data();
                const TrackedValue* bPtr = b.data();
                a.swap(b);
                REQUIRE(a.data() == bPtr);
                REQUIRE(b.data() == aPtr);
                REQUIRE(a.size() == 8);
                REQUIRE(b.size() == 6);
            }

            // Copy from heap vector with size <= INLINE_CAPACITY lands inline
            {
                SV hp = makeVec(0, 6);
                hp.resize(2);
                REQUIRE(!hp.isInline());
                SV copy(hp);
                REQUIRE(copy.isInline());
                REQUIRE(copy == hp);
            }

            // Move constructor (inline and heap)
            {
                SV inlSrc = makeVec(1, 3);
                SV inlDst(std::move(inlSrc));
                REQUIRE(inlSrc.empty());
                REQUIRE(inlSrc.isInline());
                REQUIRE(inlDst.isInline());
                REQUIRE(inlDst.size() == 3);
                REQUIRE(inlDst[2].id == 3);

                SV                  hpSrc   = makeVec(10, 6);
                const TrackedValue* origPtr = hpSrc.data();
                SV                  hpDst(std::move(hpSrc));
                REQUIRE(hpSrc.empty());
                REQUIRE(hpSrc.isInline());
                REQUIRE(!hpDst.isInline());
                REQUIRE(hpDst.data() == origPtr);
                REQUIRE(hpDst.size() == 6);
            }

            // Copy & move assignment across all 4 state pairs + self-assign
            {
                SV a = makeVec(0, 2);
                SV b = makeVec(10, 6);
                a    = b; // inline = heap
                REQUIRE(a == b);
                REQUIRE(!a.isInline());

                SV c = makeVec(20, 3);
                a    = c; // heap = inline
                REQUIRE(a == c);
                REQUIRE(a.isInline());

                SV& selfRef = b;
                b           = selfRef;
                b.swap(selfRef);
                REQUIRE(b.size() == 6);

                a = std::move(b);
                REQUIRE(a.size() == 6);
                REQUIRE(!a.isInline());

                a = {TrackedValue(77), TrackedValue(88)};
                REQUIRE(a.size() == 2);
                REQUIRE(a.isInline());
                REQUIRE(a[0].id == 77);

                a = {};
                REQUIRE(a.empty());
                REQUIRE(a.isInline());
            }
        }
        REQUIRE(TrackedValue::liveCount == 0);
    }

    SECTION("Move-only and over-aligned element types")
    {
        // Move-only (std::unique_ptr<int>)
        vcl::SmallVector<std::unique_ptr<int>, 4> up;
        up.emplaceBack(std::make_unique<int>(1));
        up.pushBack(std::make_unique<int>(2));
        up.pushBack();
        REQUIRE(up.isInline());
        REQUIRE(*up[0] == 1);
        REQUIRE(*up[1] == 2);
        REQUIRE(up[2] == nullptr);

        up.insert(0, std::make_unique<int>(0));
        up.insert(4, std::make_unique<int>(4)); // spills to heap
        REQUIRE(!up.isInline());
        REQUIRE(*up[0] == 0);
        REQUIRE(*up[4] == 4);

        up.erase(3);
        REQUIRE(up.size() == 4);
        up.shrinkToFit();
        REQUIRE(up.isInline());

        vcl::SmallVector<std::unique_ptr<int>, 4> up2(std::move(up));
        REQUIRE(up.empty());
        REQUIRE(up2.size() == 4);
        REQUIRE(*up2[0] == 0);

        vcl::SmallVector<std::unique_ptr<int>, 4> up3;
        up3.resize(6);
        REQUIRE(!up3.isInline());
        up3 = std::move(up2);
        REQUIRE(up3.isInline());
        REQUIRE(up3.size() == 4);
        REQUIRE(*up3[1] == 1);

        // Over-aligned type (alignas(32))
        vcl::SmallVector<OverAlignedValue, 4> oa;
        for (int i = 0; i < 4; ++i) {
            oa.pushBack(OverAlignedValue {i});
        }
        REQUIRE(oa.isInline());
        REQUIRE(reinterpret_cast<std::uintptr_t>(oa.data()) % 32 == 0);

        oa.pushBack(OverAlignedValue {4});
        REQUIRE(!oa.isInline());
        REQUIRE(reinterpret_cast<std::uintptr_t>(oa.data()) % 32 == 0);

        oa.reserve(32);
        REQUIRE(reinterpret_cast<std::uintptr_t>(oa.data()) % 32 == 0);

        oa.resize(2);
        oa.shrinkToFit();
        REQUIRE(oa.isInline());
        REQUIRE(reinterpret_cast<std::uintptr_t>(oa.data()) % 32 == 0);
        REQUIRE(oa[1].value == 1);
    }

    SECTION("Comparisons and binary serialization (inline, heap, nested)")
    {
        vcl::SmallVector<uint32_t, 4> a {1, 2, 3};
        vcl::SmallVector<uint32_t, 4> b {1, 2, 3};
        b.reserve(16); // heap storage with identical contents
        REQUIRE(a.isInline());
        REQUIRE(!b.isInline());
        REQUIRE(a == b);
        REQUIRE((a <=> b) == std::strong_ordering::equal);

        b.pushBack(4);
        REQUIRE(a != b);
        REQUIRE(a < b);
        REQUIRE(b > a);

        // Serialization round-trip: empty, inline, heap, nested
        vcl::SmallVector<uint32_t, 4> empty;
        vcl::SmallVector<uint32_t, 4> inl {10, 20, 30};
        vcl::SmallVector<uint32_t, 4> hp {1, 2, 3, 4, 5, 6, 7};
        vcl::SmallVector<vcl::SmallVector<uint32_t, 4>, 4> nested {
            empty, inl, hp};

        std::stringstream ss;
        vcl::serialize(ss, empty, inl, hp, nested);

        vcl::SmallVector<uint32_t, 4>                      emptyOut {99};
        vcl::SmallVector<uint32_t, 4>                      inlOut;
        vcl::SmallVector<uint32_t, 4>                      hpOut;
        vcl::SmallVector<vcl::SmallVector<uint32_t, 4>, 4> nestedOut;

        vcl::deserialize(ss, emptyOut, inlOut, hpOut, nestedOut);

        REQUIRE(emptyOut == empty);
        REQUIRE(inlOut == inl);
        REQUIRE(inlOut.isInline());
        REQUIRE(hpOut == hp);
        REQUIRE(!hpOut.isInline());
        REQUIRE(nestedOut == nested);
    }

    SECTION("Exception safety and leak freedom on throwing element types")
    {
        struct CountdownGuard
        {
            ~CountdownGuard() { ThrowingRelocValue::throwCountdown = -1; }
        } guard;

        ThrowingRelocValue::liveCount = 0;
        {
            using SV = vcl::SmallVector<ThrowingRelocValue, 4>;

            // Throw mid-way through count constructor (heap)
            ThrowingRelocValue::throwCountdown = 4;
            REQUIRE_THROWS_AS(SV(8), std::runtime_error);
            REQUIRE(ThrowingRelocValue::liveCount == 0);

            // Build inline vector of 4 elements
            ThrowingRelocValue::throwCountdown = -1;
            SV v;
            for (int i = 0; i < 4; ++i) {
                v.emplaceBack(i);
            }
            REQUIRE(v.isInline());
            REQUIRE(ThrowingRelocValue::liveCount == 4);

            // Throw during reserve() relocation -> strong guarantee
            ThrowingRelocValue::throwCountdown = 3;
            REQUIRE_THROWS_AS(v.reserve(10), std::runtime_error);
            REQUIRE(v.isInline());
            REQUIRE(v.size() == 4);
            REQUIRE(ThrowingRelocValue::liveCount == 4);
            for (int i = 0; i < 4; ++i) {
                REQUIRE(v[i].value == i);
            }

            // Throw during emplace() relocation on spill -> strong guarantee
            ThrowingRelocValue::throwCountdown = 3;
            REQUIRE_THROWS_AS(v.emplace(1, 99), std::runtime_error);
            REQUIRE(v.isInline());
            REQUIRE(v.size() == 4);
            REQUIRE(ThrowingRelocValue::liveCount == 4);
            for (int i = 0; i < 4; ++i) {
                REQUIRE(v[i].value == i);
            }

            // Throw during resize() relocation -> strong guarantee
            ThrowingRelocValue::throwCountdown = 5;
            REQUIRE_THROWS_AS(v.resize(8), std::runtime_error);
            REQUIRE(v.isInline());
            REQUIRE(v.size() == 4);
            REQUIRE(ThrowingRelocValue::liveCount == 4);
            for (int i = 0; i < 4; ++i) {
                REQUIRE(v[i].value == i);
            }
        }
        REQUIRE(ThrowingRelocValue::liveCount == 0);
    }

    SECTION("Copy-only elements and volatile pointer ranges")
    {
        struct CopyOnly
        {
            int value = 0;

            CopyOnly() = default;

            explicit CopyOnly(int v) : value(v) {}

            CopyOnly(const CopyOnly&)            = default;
            CopyOnly(CopyOnly&&)                 = delete;
            CopyOnly& operator=(const CopyOnly&) = default;
            CopyOnly& operator=(CopyOnly&&)      = delete;
        };

        using SV = vcl::SmallVector<CopyOnly, 4>;
        static_assert(std::is_copy_constructible_v<SV>);

        SV a;
        a.emplaceBack(1);
        a.emplaceBack(2);
        a.emplaceBack(3);

        SV b(a);
        REQUIRE(b.isInline());
        REQUIRE(b.size() == 3);
        REQUIRE(b[0].value == 1);
        REQUIRE(b[2].value == 3);

        a.reserve(8);
        REQUIRE(!a.isInline());
        SV c(a);
        REQUIRE(c.isInline());
        REQUIRE(c.size() == 3);
        REQUIRE(c[1].value == 2);

        volatile int             raw[6] = {10, 20, 30, 40, 50, 60};
        vcl::SmallVector<int, 4> vi(raw, raw + 4);
        REQUIRE(vi.isInline());
        REQUIRE(vi.size() == 4);
        REQUIRE(vi[0] == 10);
        REQUIRE(vi[3] == 40);

        vi.assign(raw, raw + 6);
        REQUIRE(!vi.isInline());
        REQUIRE(vi.size() == 6);
        REQUIRE(vi[5] == 60);

        const volatile int*      cvp = raw;
        vcl::SmallVector<int, 4> cvi(cvp, cvp + 3);
        REQUIRE(cvi.size() == 3);
        REQUIRE(cvi[2] == 30);
    }
}
