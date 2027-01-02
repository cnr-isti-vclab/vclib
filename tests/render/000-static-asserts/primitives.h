// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef PRIMITIVES_H
#define PRIMITIVES_H

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/primitives/lines.h>
#include <vclib/bgfx/primitives/points.h>
#include <vclib/bgfx/screenspace/primitives/screenspace_lines.h>
#include <vclib/bgfx/screenspace/primitives/screenspace_points.h>

#include <concepts>
#include <ranges>
#include <vector>
#endif

void primitivesStaticAsserts()
{
#ifdef VCLIB_RENDER_BACKEND_BGFX
    using namespace vcl;

    using Points2 = std::vector<Point2f>;
    using Points3 = std::vector<Point3f>;
    using Colors  = std::vector<Color>;

    static_assert(
        std::constructible_from<Points, const Points3&>,
        "Points is not constructible from the positions only");
    static_assert(
        std::constructible_from<
            Points,
            const Points3&,
            const Points3&,
            const Colors&>,
        "Points is not constructible from positions, normals and colors");

    static_assert(
        std::constructible_from<Lines, const Points3&>,
        "Lines is not constructible from the positions only");

    static_assert(
        std::constructible_from<ScreenSpacePoints, const Points2&>,
        "ScreenSpacePoints is not constructible from the positions only");
    static_assert(
        std::constructible_from<
            ScreenSpacePoints,
            const Points2&,
            const Colors&>,
        "ScreenSpacePoints is not constructible from positions and colors");

    static_assert(
        std::constructible_from<ScreenSpaceLines, const Points2&>,
        "ScreenSpaceLines is not constructible from the positions only");

    // Buffer-based construction (RawBuffer and VertexBuffer interchangeability)
    auto checkPrimitiveBufferCtors = []<typename PrimT>() {
        static_assert(
            std::constructible_from<PrimT, uint, const VertexBuffer&>,
            "Primitive must accept const VertexBuffer&");
        static_assert(
            std::constructible_from<PrimT, uint, VertexBuffer&&>,
            "Primitive must accept VertexBuffer&&");
        static_assert(
            std::constructible_from<PrimT, uint, const RawBuffer&>,
            "Primitive must accept const RawBuffer&");
        static_assert(
            std::constructible_from<PrimT, uint, RawBuffer&&>,
            "Primitive must accept RawBuffer&&");
        static_assert(
            !std::constructible_from<PrimT, uint, const VertexBuffer&&>,
            "Primitive must reject const VertexBuffer&&");
        static_assert(
            !std::constructible_from<PrimT, uint, const RawBuffer&&>,
            "Primitive must reject const RawBuffer&&");
    };

    checkPrimitiveBufferCtors.template operator()<Points>();
    checkPrimitiveBufferCtors.template operator()<Lines>();
    checkPrimitiveBufferCtors.template operator()<ScreenSpacePoints>();
    checkPrimitiveBufferCtors.template operator()<ScreenSpaceLines>();

    // Move-only color views (e.g. std::ranges::owning_view) must instantiate
    // cleanly through setVertexColors / setLineColors ->
    // detail::colorRawBuffer. A `requires` expression would only check the
    // template signature without instantiating the body; an uninvoked lambda
    // forces full instantiation at compile time without touching bgfx/GPU at
    // runtime.
    [[maybe_unused]] auto checkMoveOnlyColorViews = []() {
        using MoveOnlyColors = std::ranges::owning_view<Colors>;
        MoveOnlyColors    lv(Colors {});
        Points            p;
        Lines             l;
        ScreenSpacePoints sp;
        ScreenSpaceLines  sl;
        p.setVertexColors(lv);
        p.setVertexColors(MoveOnlyColors(Colors {}));
        l.setVertexColors(lv);
        l.setLineColors(lv);
        sp.setVertexColors(lv);
        sp.setVertexColors(MoveOnlyColors(Colors {}));
        sl.setVertexColors(lv);
        sl.setLineColors(lv);
    };
#endif
}

#endif // PRIMITIVES_H
