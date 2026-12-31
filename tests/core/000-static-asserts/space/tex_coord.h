// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef TEX_COORD_H
#define TEX_COORD_H

#include <vclib/space/core.h>

inline void texCoordStaticAsserts()
{
    using namespace vcl;

    // TexCoord concept
    static_assert(
        TexCoordConcept<TexCoordf>,
        "TexCoordf does not satisfy the TexCoordConcept");
    static_assert(
        TexCoordConcept<const TexCoordf>,
        "const TexCoordf does not satisfy the TexCoordConcept");
    static_assert(
        TexCoordConcept<TexCoordf&>,
        "TexCoordf& does not satisfy the TexCoordConcept");
    static_assert(
        TexCoordConcept<const TexCoordf&>,
        "const TexCoordf& does not satisfy the TexCoordConcept");
    static_assert(
        TexCoordConcept<TexCoordf&&>,
        "TexCoordf&& does not satisfy the TexCoordConcept");

    // memory layout guarantees & data() accessor
    static_assert(
        std::is_standard_layout_v<TexCoordi> &&
            sizeof(TexCoordi) == 2 * sizeof(int),
        "TexCoordi must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<TexCoordf> &&
            sizeof(TexCoordf) == 2 * sizeof(float),
        "TexCoordf must be tightly packed standard-layout");
    static_assert(
        std::is_standard_layout_v<TexCoordd> &&
            sizeof(TexCoordd) == 2 * sizeof(double),
        "TexCoordd must be tightly packed standard-layout");

    static_assert(
        std::same_as<decltype(std::declval<TexCoordf&>().data()), float*>,
        "TexCoordf::data() must return float*");
    static_assert(
        std::same_as<
            decltype(std::declval<const TexCoordf&>().data()),
            const float*>,
        "const TexCoordf::data() must return const float*");
}

#endif // TEX_COORD_H
