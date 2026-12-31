// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/algorithms.h>
#include <vclib/io.h>
#include <vclib/meshes.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <iostream>
#include <ranges>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>

TEMPLATE_TEST_CASE(
    "Test Custom Components and Handles",
    "",
    vcl::TriMesh,
    vcl::TriMeshf,
    vcl::TriMesh64,
    vcl::TriMesh64f)
{
    using TriMesh = TestType;

    TriMesh m;
    m.addVertices(10);

    m.template addVertexCustomComponent<int>("flag");

    REQUIRE(m.hasVertexCustomComponent("flag"));

    for (auto&& v : m.vertices()) {
        v.template customComponent<int>("flag") = -4;
    }

    REQUIRE(m.vertex(3).template customComponent<int>("flag") == -4);

    vcl::CustomComponentVectorHandle<int> v =
        m.template vertexCustomComponentVectorHandle<int>("flag");

    int tmp = 8;
    for (auto& m : v) {
        m = tmp;
    }
    int tmp2 = 4;

    v.front() = tmp2;

    m.vertex(1).template customComponent<int>("flag") = 2;

    REQUIRE(m.vertex(0).template customComponent<int>("flag") == 4);
    REQUIRE(tmp == 8);
    REQUIRE(m.vertex(9).template customComponent<int>("flag") == 8);

    // Test Iterator operator[] and random_access_iterator concept
    static_assert(std::random_access_iterator<
                  typename vcl::CustomComponentVectorHandle<int>::Iterator>);
    static_assert(
        std::random_access_iterator<
            typename vcl::CustomComponentVectorHandle<int>::ConstIterator>);
    auto it = v.begin();
    REQUIRE(it[0] == 4);
    REQUIRE(it[1] == 2);

    m.deleteVertexCustomComponent("flag");

    REQUIRE(!m.hasVertexCustomComponent("flag"));

    // Test replacement of a custom component with a different type
    m.template addVertexCustomComponent<int>("val");
    m.vertex(0).template customComponent<int>("val") = 42;
    m.template addVertexCustomComponent<float>("val");
    REQUIRE(m.template isVertexCustomComponentOfType<float>("val"));
    REQUIRE(!m.template isVertexCustomComponentOfType<int>("val"));
    REQUIRE(m.vertex(0).template customComponent<float>("val") == 0.0f);

    // Test resize and const access
    m.resizeVertices(20);
    const TriMesh& constM = m;
    REQUIRE(constM.vertex(15).template customComponent<float>("val") == 0.0f);
}

TEMPLATE_TEST_CASE(
    "Custom Components: Contiguous Storage, Stability, Bool, and Lifecycle",
    "",
    vcl::TriMesh,
    vcl::TriMeshf,
    vcl::TriMesh64,
    vcl::TriMesh64f)
{
    using TriMesh = TestType;

    // Static checks for contiguous handle properties
    static_assert(std::contiguous_iterator<
                  typename vcl::CustomComponentVectorHandle<int>::Iterator>);
    static_assert(
        std::contiguous_iterator<
            typename vcl::ConstCustomComponentVectorHandle<int>::Iterator>);
    static_assert(std::contiguous_iterator<
                  typename vcl::CustomComponentVectorHandle<bool>::Iterator>);
    static_assert(
        std::contiguous_iterator<
            typename vcl::ConstCustomComponentVectorHandle<bool>::Iterator>);
    static_assert(
        std::ranges::contiguous_range<vcl::CustomComponentVectorHandle<int>>);
    static_assert(
        std::ranges::contiguous_range<vcl::CustomComponentVectorHandle<bool>>);
    static_assert(
        std::ranges::borrowed_range<vcl::CustomComponentVectorHandle<int>>);
    static_assert(std::ranges::view<vcl::CustomComponentVectorHandle<int>>);

    SECTION("Default handle and error handling")
    {
        vcl::CustomComponentVectorHandle<int> emptyHandle;
        REQUIRE(!emptyHandle.isValid());
        REQUIRE(!static_cast<bool>(emptyHandle));
        REQUIRE(emptyHandle.empty());
        REQUIRE(emptyHandle.size() == 0);
        REQUIRE(emptyHandle.data() == nullptr);
        REQUIRE(emptyHandle.span().empty());
        REQUIRE(emptyHandle.begin() == emptyHandle.end());
        REQUIRE_THROWS_AS(emptyHandle.at(0), std::out_of_range);

        TriMesh m;
        m.addVertices(4);
        m.template addVertexCustomComponent<int>("id");

        REQUIRE_THROWS_AS(
            m.template vertexCustomComponentVectorHandle<double>("id"),
            vcl::BadCustomComponentTypeException);
        REQUIRE_THROWS_AS(
            m.template vertexCustomComponentVectorHandle<int>("missing"),
            std::out_of_range);
    }

    SECTION("Contiguous storage, proxy indexing, and handle stability")
    {
        TriMesh m;
        m.addVertices(10);
        m.template addVertexCustomComponent<int>("id");
        m.template addVertexCustomComponent<vcl::Point3d>("orig");
        m.template addVertexCustomComponent<bool>("visited");

        auto idHandle = m.template vertexCustomComponentVectorHandle<int>("id");
        auto origHandle =
            m.template vertexCustomComponentVectorHandle<vcl::Point3d>("orig");
        auto visitedHandle =
            m.template vertexCustomComponentVectorHandle<bool>("visited");

        REQUIRE(idHandle.isValid());
        REQUIRE(static_cast<bool>(idHandle));
        REQUIRE(idHandle.size() == 10);
        REQUIRE(origHandle.size() == 10);
        REQUIRE(visitedHandle.size() == 10);

        // Verify true contiguity and bool& / bool* support
        static_assert(std::same_as<decltype(visitedHandle[0]), bool&>);
        static_assert(std::same_as<decltype(visitedHandle.data()), bool*>);

        for (auto v : m.vertices()) {
            const auto   idx = v.index();
            const double d   = static_cast<double>(idx);
            idHandle[v]      = static_cast<int>(idx * 10);
            origHandle[v]    = vcl::Point3d(d, d + 1.0, d + 2.0);
            visitedHandle[v] = (idx % 2 == 0);

            REQUIRE(&idHandle[idx] == idHandle.data() + idx);
            REQUIRE(&origHandle[idx] == origHandle.data() + idx);
            REQUIRE(&visitedHandle[idx] == visitedHandle.data() + idx);
        }

        // Const handle conversion is O(1) and points to the exact same buffer
        vcl::ConstCustomComponentVectorHandle<int> constIdHandle = idHandle;
        REQUIRE(constIdHandle.data() == idHandle.data());
        REQUIRE(constIdHandle.span().size() == 10);

        // Handle stays valid and reflects new elements after growth
        m.addVertices(5);
        REQUIRE(idHandle.size() == 15);
        REQUIRE(origHandle.size() == 15);
        REQUIRE(visitedHandle.size() == 15);
        REQUIRE(idHandle[14] == 0);
        REQUIRE(visitedHandle[14] == false);
        idHandle[14]      = 140;
        visitedHandle[14] = true;
        REQUIRE(m.vertex(14).template customComponent<int>("id") == 140);
        REQUIRE(m.vertex(14).template customComponent<bool>("visited") == true);

        // Handle stays valid after deletion and compaction
        m.deleteVertex(0);
        m.deleteVertex(2);
        m.compactVertices();

        REQUIRE(idHandle.size() == 13);
        REQUIRE(origHandle.size() == 13);
        REQUIRE(visitedHandle.size() == 13);
        REQUIRE(idHandle[0] == 10); // old vertex 1
        REQUIRE(idHandle[1] == 30); // old vertex 3
        REQUIRE(idHandle[12] == 140);
        REQUIRE(visitedHandle[0] == false);
        REQUIRE(visitedHandle[12] == true);
        REQUIRE(origHandle[0] == vcl::Point3d(1, 2, 3));
    }

    SECTION("Copy, append, cross-mesh importFrom, and bool serialization")
    {
        TriMesh m1;
        m1.addVertices(4);
        m1.template addVertexCustomComponent<int>("score");
        m1.template addVertexCustomComponent<bool>("flag");
        m1.template addVertexCustomComponent<std::string>("tag");

        for (auto v : m1.vertices()) {
            const auto i                             = v.index();
            v.template customComponent<int>("score") = static_cast<int>(i + 1);
            v.template customComponent<bool>("flag") = (i % 2 == 1);
            v.template customComponent<std::string>("tag") =
                "v" + std::to_string(i);
        }

        // Deep copy independence
        TriMesh mCopy                                          = m1;
        mCopy.vertex(0).template customComponent<int>("score") = 999;
        mCopy.vertex(0).template customComponent<bool>("flag") = true;
        REQUIRE(m1.vertex(0).template customComponent<int>("score") == 1);
        REQUIRE(m1.vertex(0).template customComponent<bool>("flag") == false);

        // Append
        m1.append(mCopy);
        REQUIRE(m1.vertexCount() == 8);
        REQUIRE(m1.vertex(4).template customComponent<int>("score") == 999);
        REQUIRE(m1.vertex(4).template customComponent<bool>("flag") == true);
        REQUIRE(
            m1.vertex(5).template customComponent<std::string>("tag") == "v1");

        // Cross-mesh importFrom (different index width)
        vcl::TriMesh64 m64;
        m64.importFrom(m1);
        REQUIRE(m64.vertexCount() == 8);
        REQUIRE(m64.hasVertexCustomComponent("score"));
        REQUIRE(m64.hasVertexCustomComponent("flag"));
        REQUIRE(m64.vertex(4).template customComponent<int>("score") == 999);
        REQUIRE(m64.vertex(4).template customComponent<bool>("flag") == true);

        // Serialization round-trip including bool custom component
        std::stringstream ss;
        m1.serialize(ss);
        m1.template serializeVertexCustomComponentsOfType<int>(ss);
        m1.template serializeVertexCustomComponentsOfType<bool>(ss);

        TriMesh mLoaded;
        mLoaded.deserialize(ss);
        mLoaded.template deserializeVertexCustomComponentsOfType<int>(ss);
        mLoaded.template deserializeVertexCustomComponentsOfType<bool>(ss);

        REQUIRE(mLoaded.hasVertexCustomComponent("score"));
        REQUIRE(mLoaded.hasVertexCustomComponent("flag"));
        auto scoreH =
            mLoaded.template vertexCustomComponentVectorHandle<int>("score");
        auto flagH =
            mLoaded.template vertexCustomComponentVectorHandle<bool>("flag");
        REQUIRE(scoreH.size() == 8);
        REQUIRE(flagH.size() == 8);
        REQUIRE(scoreH[0] == 1);
        REQUIRE(scoreH[4] == 999);
        REQUIRE(flagH[0] == false);
        REQUIRE(flagH[1] == true);
        REQUIRE(flagH[4] == true);
    }
}
