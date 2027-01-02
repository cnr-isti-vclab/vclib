// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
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

    // No vtable and no extra per-subclass storage overhead (independent of
    // std::variant discriminator size across libstdc++/libc++/MSVC)
    static_assert(
        !std::is_polymorphic_v<ComputeBuffer>,
        "ComputeBuffer must not have a vtable");
    static_assert(
        sizeof(RawBuffer) == sizeof(ComputeBuffer),
        "RawBuffer must not add storage overhead over ComputeBuffer");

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

    // VertexBuffer, IndexBuffer, DynamicVertexBuffer, DynamicIndexBuffer
    auto checkDerivedComputeBuffer = []<typename T>() {
        static_assert(
            sizeof(T) == sizeof(ComputeBuffer),
            "ComputeBuffer subclasses must not add storage overhead over "
            "ComputeBuffer");
        static_assert(
            std::derived_from<T, ComputeBuffer>,
            "Buffer must derive from ComputeBuffer");
        static_assert(
            std::default_initializable<T>,
            "Buffer must be default-initializable");
        static_assert(
            !std::copy_constructible<T>,
            "Buffer must not be copy-constructible");
        static_assert(
            !std::is_copy_assignable_v<T>,
            "Buffer must not be copy-assignable");
        static_assert(std::movable<T>, "Buffer must be movable");
        static_assert(std::swappable<T>, "Buffer must be swappable");

        // Unidirectional move-conversion to RawBuffer
        static_assert(
            std::constructible_from<RawBuffer, T&&>,
            "RawBuffer must be move-constructible from T&&");
        static_assert(
            std::is_assignable_v<RawBuffer&, T&&>,
            "RawBuffer must be move-assignable from T&&");

        // Reverse conversion is forbidden
        static_assert(
            !std::constructible_from<T, RawBuffer&&>,
            "T must not be constructible from RawBuffer&&");
        static_assert(
            !std::constructible_from<T, ComputeBuffer&&>,
            "T must not be constructible from ComputeBuffer&&");

        // Const rvalue / lvalue conversion to RawBuffer is forbidden
        static_assert(
            !std::constructible_from<RawBuffer, const T&&>,
            "RawBuffer must not be constructible from const T&&");
        static_assert(
            !std::constructible_from<RawBuffer, const T&>,
            "RawBuffer must not be constructible from const T&");
        static_assert(
            !std::constructible_from<RawBuffer, T&>,
            "RawBuffer must not be constructible from T&");

        // Cross-type swap is forbidden
        static_assert(
            !std::swappable_with<RawBuffer&, T&>,
            "RawBuffer and T must not be swappable with each other");
    };

    checkDerivedComputeBuffer.template operator()<VertexBuffer>();
    checkDerivedComputeBuffer.template operator()<IndexBuffer>();
    checkDerivedComputeBuffer.template operator()<DynamicVertexBuffer>();
    checkDerivedComputeBuffer.template operator()<DynamicIndexBuffer>();

    static_assert(
        !std::constructible_from<VertexBuffer, IndexBuffer&&>,
        "VertexBuffer must not be constructible from IndexBuffer&&");
    static_assert(
        !std::constructible_from<IndexBuffer, VertexBuffer&&>,
        "IndexBuffer must not be constructible from VertexBuffer&&");
    static_assert(
        !std::swappable_with<VertexBuffer&, IndexBuffer&>,
        "VertexBuffer and IndexBuffer must not be swappable with each other");

    // IndexBuffer::bind must not silently accept bgfx::Access::Enum as
    // numIndices
    []<typename IB>() {
        static_assert(
            requires (const IB& ib) {
                ib.bind();
                ib.bind(0u, 3u);
                ib.bindCompute(0u);
                ib.bindCompute(0u, bgfx::Access::Read);
            },
            "IndexBuffer graphics bind and compute bindCompute must be valid");
        static_assert(
            !requires (const IB& ib) { ib.bind(0u); },
            "IndexBuffer::bind(stage) must not compile");
        static_assert(
            !requires (const IB& ib) { ib.bind(0u, bgfx::Access::Read); },
            "IndexBuffer::bind(stage, bgfx::Access::Enum) must be deleted");
    }.template operator()<IndexBuffer>();

    // OwnedOrRefRawBuffer (= OwnedOrRefBuffer<RawBuffer, ComputeBuffer>)
    static_assert(
        std::default_initializable<OwnedOrRefRawBuffer>,
        "OwnedOrRefRawBuffer must be default-initializable");
    static_assert(
        !std::copy_constructible<OwnedOrRefRawBuffer>,
        "OwnedOrRefRawBuffer must not be copy-constructible");
    static_assert(
        std::movable<OwnedOrRefRawBuffer>,
        "OwnedOrRefRawBuffer must be movable");
    static_assert(
        std::same_as<
            decltype(std::declval<const OwnedOrRefRawBuffer&>().get()),
            const ComputeBuffer&>,
        "OwnedOrRefRawBuffer::get() must return const ComputeBuffer&");
    static_assert(
        std::convertible_to<const ComputeBuffer&, OwnedOrRefRawBuffer>,
        "OwnedOrRefRawBuffer must accept const ComputeBuffer&");
    static_assert(
        !std::constructible_from<OwnedOrRefRawBuffer, const ComputeBuffer&&>,
        "OwnedOrRefRawBuffer must reject const ComputeBuffer&&");

    auto checkOwnedOrRefRawCompatible = []<typename T>() {
        static_assert(
            std::convertible_to<T&&, OwnedOrRefRawBuffer>,
            "OwnedOrRefRawBuffer must accept T&& (as owned)");
        static_assert(
            std::convertible_to<T&, OwnedOrRefRawBuffer>,
            "OwnedOrRefRawBuffer must accept T& (as reference)");
        static_assert(
            std::convertible_to<const T&, OwnedOrRefRawBuffer>,
            "OwnedOrRefRawBuffer must accept const T& (as reference)");
        static_assert(
            !std::constructible_from<OwnedOrRefRawBuffer, const T&&>,
            "OwnedOrRefRawBuffer must reject const T&& (dangling prevention)");
    };

    checkOwnedOrRefRawCompatible.template operator()<RawBuffer>();
    checkOwnedOrRefRawCompatible.template operator()<VertexBuffer>();
    checkOwnedOrRefRawCompatible.template operator()<IndexBuffer>();
    checkOwnedOrRefRawCompatible.template operator()<DynamicVertexBuffer>();
    checkOwnedOrRefRawCompatible.template operator()<DynamicIndexBuffer>();

    // Backward compatibility for single-parameter OwnedOrRefBuffer<T>
    using OwnedOrRefBool = OwnedOrRefBuffer<BooleanBuffer>;
    static_assert(
        std::convertible_to<BooleanBuffer&&, OwnedOrRefBool>,
        "OwnedOrRefBuffer<BooleanBuffer> must accept BooleanBuffer&&");
    static_assert(
        std::convertible_to<const BooleanBuffer&, OwnedOrRefBool>,
        "OwnedOrRefBuffer<BooleanBuffer> must accept const BooleanBuffer&");
    static_assert(
        !std::constructible_from<OwnedOrRefBool, const BooleanBuffer&&>,
        "OwnedOrRefBuffer<BooleanBuffer> must reject const BooleanBuffer&&");
    static_assert(
        std::same_as<
            decltype(std::declval<const OwnedOrRefBool&>().get()),
            const BooleanBuffer&>,
        "OwnedOrRefBuffer<BooleanBuffer>::get() must return const "
        "BooleanBuffer&");
#endif
}

#endif // BUFFERS_H
