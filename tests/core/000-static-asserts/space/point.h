// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef POINT_H
#define POINT_H

#include <vclib/space/core.h>

inline void pointStaticAsserts()
{
    using namespace vcl;

    using PointType  = Point<uint16_t, 5>;
    using Point2Type = Point2i;
    using Point3Type = Point3f;
    using Point4Type = Point4d;

    PointType p = Eigen::Matrix<uint16_t, 1, 5>();

    // point
    static_assert(
        PointConcept<PointType>, "Point does not satisfy the PointConcept");
    static_assert(
        PointConcept<const PointType>,
        "const Point does not satisfy the PointConcept");
    static_assert(
        PointConcept<PointType&>, "Point& does not satisfy the PointConcept");
    static_assert(
        PointConcept<const PointType&>,
        "const Point& does not satisfy the PointConcept");
    static_assert(
        PointConcept<PointType&&>, "Point&& does not satisfy the PointConcept");
    static_assert(Serializable<PointType>, "Point is not serializable");

    // point2
    static_assert(
        Point2Concept<Point2Type>, "Point2 does not satisfy the Point2Concept");
    static_assert(
        Point2Concept<const Point2Type>,
        "const Point2 does not satisfy the Point2Concept");
    static_assert(
        Point2Concept<Point2Type&>,
        "Point2& does not satisfy the Point2Concept");
    static_assert(
        Point2Concept<const Point2Type&>,
        "const Point2& does not satisfy the Point2Concept");
    static_assert(
        Point2Concept<Point2Type&&>,
        "Point2&& does not satisfy the Point2Concept");
    static_assert(Serializable<Point2Type>, "Point2 is not serializable");

    // point3
    static_assert(
        Point3Concept<Point3Type>, "Point3 does not satisfy the Point3Concept");
    static_assert(
        Point3Concept<const Point3Type>,
        "const Point3 does not satisfy the Point3Concept");
    static_assert(
        Point3Concept<Point3Type&>,
        "Point3& does not satisfy the Point3Concept");
    static_assert(
        Point3Concept<const Point3Type&>,
        "const Point3& does not satisfy the Point3Concept");
    static_assert(
        Point3Concept<Point3Type&&>,
        "Point3&& does not satisfy the Point3Concept");
    static_assert(Serializable<Point3Type>, "Point3 is not serializable");

    // point4
    static_assert(
        Point4Concept<Point4Type>, "Point4 does not satisfy the Point4Concept");
    static_assert(
        Point4Concept<const Point4Type>,
        "const Point4 does not satisfy the Point4Concept");
    static_assert(
        Point4Concept<Point4Type&>,
        "Point4& does not satisfy the Point4Concept");
    static_assert(
        Point4Concept<const Point4Type&>,
        "const Point4& does not satisfy the Point4Concept");
    static_assert(
        Point4Concept<Point4Type&&>,
        "Point4&& does not satisfy the Point4Concept");
    static_assert(Serializable<Point4Type>, "Point4 is not serializable");

    static_assert(
        PointIteratorConcept<std::vector<Point2d>::iterator>,
        "Vector of Point2 iterator does not satisfy the PointIteratorConcept");
    static_assert(
        PointIteratorConcept<std::vector<Point3d>::const_iterator>,
        "Vector of Point3 const iterator does not satisfy the "
        "PointIteratorConcept");

    // memory layout guarantees
    static_assert(
        std::is_standard_layout_v<PointType> &&
            sizeof(PointType) == 5 * sizeof(uint16_t),
        "Point<uint16_t, 5> must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point2i> &&
            sizeof(Point2i) == 2 * sizeof(int),
        "Point2i must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point2f> &&
            sizeof(Point2f) == 2 * sizeof(float),
        "Point2f must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point2d> &&
            sizeof(Point2d) == 2 * sizeof(double),
        "Point2d must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point3i> &&
            sizeof(Point3i) == 3 * sizeof(int),
        "Point3i must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point3f> &&
            sizeof(Point3f) == 3 * sizeof(float),
        "Point3f must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point3d> &&
            sizeof(Point3d) == 3 * sizeof(double),
        "Point3d must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point4i> &&
            sizeof(Point4i) == 4 * sizeof(int),
        "Point4i must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point4f> &&
            sizeof(Point4f) == 4 * sizeof(float),
        "Point4f must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point4d> &&
            sizeof(Point4d) == 4 * sizeof(double),
        "Point4d must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<Point4<uint8_t>> &&
            sizeof(Point4<uint8_t>) == 4 * sizeof(uint8_t),
        "Point4<uint8_t> must be tightly packed standard-layout");
}

#endif // POINT_H
