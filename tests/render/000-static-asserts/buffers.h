// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef BUFFERS_H
#define BUFFERS_H

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/buffers.h>

#include <concepts>
#include <type_traits>
#endif

inline void buffersStaticAsserts()
{
#ifdef VCLIB_RENDER_BACKEND_BGFX
    using namespace vcl;

    // Compact handle variant size (4 bytes)
    static_assert(
        sizeof(ComputeBuffer) <= 4,
        "ComputeBuffer should remain a lightweight 4-byte wrapper");
    static_assert(
        sizeof(RawBuffer) <= 4,
        "RawBuffer should remain a lightweight 4-byte wrapper");

    // ComputeBuffer cannot be constructed or swapped directly from outside
    static_assert(
        !std::default_initializable<ComputeBuffer>,
        "ComputeBuffer should not be publicly default-constructible");
    static_assert(
        !std::copy_constructible<ComputeBuffer>,
        "ComputeBuffer should not be copy-constructible");
    static_assert(
        !std::move_constructible<ComputeBuffer>,
        "ComputeBuffer should not be publicly move-constructible");
    static_assert(
        !std::swappable<ComputeBuffer>,
        "ComputeBuffer should not be publicly swappable");

    // RawBuffer properties
    static_assert(
        std::derived_from<RawBuffer, ComputeBuffer>,
        "RawBuffer must derive from ComputeBuffer");
    static_assert(
        std::default_initializable<RawBuffer>,
        "RawBuffer must be default-initializable");
    static_assert(
        !std::copy_constructible<RawBuffer>,
        "RawBuffer must not be copy-constructible");
    static_assert(
        !std::is_copy_assignable_v<RawBuffer>,
        "RawBuffer must not be copy-assignable");
    static_assert(
        std::movable<RawBuffer>, "RawBuffer must be movable and swappable");
    static_assert(std::swappable<RawBuffer>, "RawBuffer must be swappable");

    // Cannot construct RawBuffer from ComputeBuffer&& or const RawBuffer&&
    static_assert(
        !std::constructible_from<RawBuffer, ComputeBuffer&&>,
        "RawBuffer must not be constructible from ComputeBuffer&&");
    static_assert(
        !std::constructible_from<RawBuffer, const RawBuffer&&>,
        "RawBuffer must not be constructible from const RawBuffer&&");
#endif
}

#endif // BUFFERS_H
