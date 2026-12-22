// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_GCODE_DETAIL_ARC_H
#define VCL_IO_GCODE_DETAIL_ARC_H

#include <vclib/io/gcode/settings.h>
#include <vclib/space/core/point.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace vcl::detail {

/**
 * @brief Tessellates a G2 (clockwise) or G3 (counter-clockwise) arc in the XY
 * plane into linear chords and invokes `emitLinear(stepPos, stepDeltaE)` for
 * each chord.
 *
 * Supports both `I`/`J` center-offset notation (including full circles and
 * multi-turn helical arcs with `P`) and `R` signed-radius notation.
 */
template<typename Scalar, typename MoveParams, typename EmitLinearFn>
void tessellateGCodeArc(
    const Point3<Scalar>&    startPos,
    const Point3<Scalar>&    endPos,
    const MoveParams&        params,
    bool                     clockwise,
    double                   deltaE,
    const GCodeLoadSettings& settings,
    EmitLinearFn&&           emitLinear)
{
    constexpr double TWO_PI       = 2.0 * std::numbers::pi;
    constexpr double MAX_STEP_ANG = std::numbers::pi / 4.0; // <= 45 deg/chord
    constexpr double DIST_EPS     = 1e-6;

    const double x0 = static_cast<double>(startPos.x());
    const double y0 = static_cast<double>(startPos.y());
    const double z0 = static_cast<double>(startPos.z());
    const double x1 = static_cast<double>(endPos.x());
    const double y1 = static_cast<double>(endPos.y());
    const double z1 = static_cast<double>(endPos.z());

    const double dx = x1 - x0;
    const double dy = y1 - y0;
    const double d  = std::hypot(dx, dy);

    double cx       = 0.0;
    double cy       = 0.0;
    bool   hasValid = false;

    if (params.hasI || params.hasJ) {
        cx       = x0 + (params.hasI ? params.i : 0.0);
        cy       = y0 + (params.hasJ ? params.j : 0.0);
        hasValid = true;
    }
    else if (params.hasR && d > DIST_EPS) {
        double       rAbs = std::abs(params.r);
        const double half = 0.5 * d;
        if (rAbs < half)
            rAbs = half;

        const double h = std::sqrt(std::max(0.0, rAbs * rAbs - half * half));
        const double mx   = 0.5 * (x0 + x1);
        const double my   = 0.5 * (y0 + y1);
        const double sign =
            (clockwise ? -1.0 : 1.0) * (params.r >= 0.0 ? 1.0 : -1.0);

        cx       = mx + sign * h * (-dy / d);
        cy       = my + sign * h * (dx / d);
        hasValid = true;
    }

    if (!hasValid) {
        emitLinear(endPos, deltaE);
        return;
    }

    const double rStart = std::hypot(x0 - cx, y0 - cy);
    const double rEnd   = std::hypot(x1 - cx, y1 - cy);
    if (rStart <= DIST_EPS && rEnd <= DIST_EPS) {
        emitLinear(endPos, deltaE);
        return;
    }

    const double startAngle = std::atan2(y0 - cy, x0 - cx);
    const double endAngle   = std::atan2(y1 - cy, x1 - cx);

    const double turns =
        (params.hasP && params.p >= 1.0) ? std::floor(params.p) : 1.0;

    double sweep = 0.0;
    if (d <= DIST_EPS) {
        // Full circle (or multi-turn spiral when P > 1)
        sweep = (clockwise ? -TWO_PI : TWO_PI) * turns;
    }
    else {
        sweep = endAngle - startAngle;
        if (clockwise) {
            if (sweep >= 0.0)
                sweep -= TWO_PI;
            if (turns > 1.0)
                sweep -= (turns - 1.0) * TWO_PI;
        }
        else {
            if (sweep <= 0.0)
                sweep += TWO_PI;
            if (turns > 1.0)
                sweep += (turns - 1.0) * TWO_PI;
        }
    }

    const double stepLen = (settings.arcTessellationLength > 0.0f) ?
                               static_cast<double>(settings.arcTessellationLength) :
                               0.2;

    const double rMid     = 0.5 * (rStart + rEnd);
    const double arcLen   = std::abs(sweep) * rMid;
    const double lenSteps = std::ceil(arcLen / stepLen);
    const double angSteps = std::ceil(std::abs(sweep) / MAX_STEP_ANG);
    const uint32_t steps =
        std::max<uint32_t>(1u, static_cast<uint32_t>(std::max(lenSteps, angSteps)));

    const double stepDeltaE = deltaE / static_cast<double>(steps);

    for (uint32_t k = 1; k <= steps; ++k) {
        Point3<Scalar> stepPos;
        if (k == steps) {
            stepPos = endPos;
        }
        else {
            const double t   = static_cast<double>(k) / static_cast<double>(steps);
            const double ang = startAngle + sweep * t;
            const double r   = rStart + (rEnd - rStart) * t;
            const double px  = cx + r * std::cos(ang);
            const double py  = cy + r * std::sin(ang);
            const double pz  = z0 + (z1 - z0) * t;
            stepPos = Point3<Scalar>(
                static_cast<Scalar>(px),
                static_cast<Scalar>(py),
                static_cast<Scalar>(pz));
        }
        emitLinear(stepPos, stepDeltaE);
    }
}

} // namespace vcl::detail

#endif // VCL_IO_GCODE_DETAIL_ARC_H
