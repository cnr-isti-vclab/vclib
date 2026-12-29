// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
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
#endif
}

#endif // PRIMITIVES_H
