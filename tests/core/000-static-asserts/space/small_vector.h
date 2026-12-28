// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef SMALL_VECTOR_H
#define SMALL_VECTOR_H

#include <vclib/space/core.h>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>

inline void smallVectorStaticAsserts()
{
    using namespace vcl;

    using SV4        = SmallVector<uint32_t, 4>;
    using SVMoveOnly = SmallVector<std::unique_ptr<int>, 4>;

    // iterator & range concepts
    static_assert(
        std::contiguous_iterator<SV4::Iterator>,
        "SmallVector::Iterator must be a contiguous_iterator");
    static_assert(
        std::contiguous_iterator<SV4::ConstIterator>,
        "SmallVector::ConstIterator must be a contiguous_iterator");
    static_assert(
        std::ranges::contiguous_range<SV4>,
        "SmallVector must satisfy contiguous_range");
    static_assert(
        std::ranges::contiguous_range<const SV4>,
        "const SmallVector must satisfy contiguous_range");
    static_assert(
        std::ranges::sized_range<SV4>, "SmallVector must satisfy sized_range");
    static_assert(
        std::ranges::sized_range<const SV4>,
        "const SmallVector must satisfy sized_range");

    // return types & const-correctness
    static_assert(
        std::same_as<decltype(std::declval<SV4&>()[0]), uint32_t&>,
        "SmallVector::operator[] must return T&");
    static_assert(
        std::same_as<decltype(std::declval<const SV4&>()[0]), const uint32_t&>,
        "const SmallVector::operator[] must return const T&");
    static_assert(
        std::same_as<decltype(std::declval<SV4&>().data()), uint32_t*>,
        "SmallVector::data() must return T*");
    static_assert(
        std::same_as<
            decltype(std::declval<const SV4&>().data()),
            const uint32_t*>,
        "const SmallVector::data() must return const T*");
    static_assert(
        std::same_as<decltype(std::declval<SV4&>().size()), std::size_t>,
        "SmallVector::size() must return std::size_t");

    // copy / move / swap traits
    static_assert(
        std::is_copy_constructible_v<SV4>,
        "SmallVector of copyable T must be copy constructible");
    static_assert(
        std::is_copy_assignable_v<SV4>,
        "SmallVector of copyable T must be copy assignable");
    static_assert(
        std::is_nothrow_move_constructible_v<SV4>,
        "SmallVector of nothrow-movable T must be nothrow move constructible");
    static_assert(
        std::is_nothrow_move_assignable_v<SV4>,
        "SmallVector of nothrow-movable T must be nothrow move assignable");
    static_assert(
        std::is_nothrow_swappable_v<SV4>,
        "SmallVector of nothrow-swappable T must be nothrow swappable");

    static_assert(
        !std::is_copy_constructible_v<SVMoveOnly>,
        "SmallVector of move-only T must not be copy constructible");
    static_assert(
        !std::is_copy_assignable_v<SVMoveOnly>,
        "SmallVector of move-only T must not be copy assignable");
    static_assert(
        std::is_nothrow_move_constructible_v<SVMoveOnly>,
        "SmallVector of unique_ptr must be nothrow move constructible");
    static_assert(
        std::is_nothrow_move_assignable_v<SVMoveOnly>,
        "SmallVector of unique_ptr must be nothrow move assignable");
    static_assert(
        std::is_nothrow_swappable_v<SVMoveOnly>,
        "SmallVector of unique_ptr must be nothrow swappable");

    // serialization concepts
    static_assert(
        Serializable<SV4>, "SmallVector<uint32_t, 4> is serializable");
    static_assert(
        Serializable<SmallVector<Point3d, 4>>,
        "SmallVector<Point3d, 4> is serializable");
    static_assert(
        Serializable<SmallVector<SmallVector<uint32_t, 4>, 4>>,
        "Nested SmallVector is serializable");
    static_assert(
        !Serializable<SVMoveOnly>,
        "SmallVector of non-serializable T must not satisfy Serializable");
    static_assert(
        !CanSerialize<SVMoveOnly>,
        "SmallVector of non-serializable T must not satisfy CanSerialize");
    static_assert(
        !CanDeserialize<SVMoveOnly>,
        "SmallVector of non-serializable T must not satisfy CanDeserialize");

    // 64-bit memory layout & inline capacity guarantees
    constexpr bool IS_64_BIT = (sizeof(void*) == 8 && sizeof(std::size_t) == 8);

    static_assert(
        SV4::MIN_INLINE_CAPACITY == 4, "MIN_INLINE_CAPACITY must match K");
    static_assert(
        !IS_64_BIT || SV4::INLINE_CAPACITY == 4,
        "SmallVector<uint32_t, 4>::INLINE_CAPACITY must be 4 on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SV4) == 24,
        "SmallVector<uint32_t, 4> must be 24 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<uint32_t, 6>) == 32,
        "SmallVector<uint32_t, 6> must be 32 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<uint32_t, 8>) == 40,
        "SmallVector<uint32_t, 8> must be 40 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || SmallVector<uint8_t, 4>::INLINE_CAPACITY == 16,
        "SmallVector<uint8_t, 4> must expand INLINE_CAPACITY to 16 on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<uint8_t, 4>) == 24,
        "SmallVector<uint8_t, 4> must be 24 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || SmallVector<BitSet<uchar>, 4>::INLINE_CAPACITY == 16,
        "SmallVector<BitSet<uchar>, 4> must hold 16 edge flags inline");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<BitSet<uchar>, 4>) == 24,
        "SmallVector<BitSet<uchar>, 4> must be 24 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<uint64_t, 4>) == 40,
        "SmallVector<uint64_t, 4> must be 40 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<Color, 4>) == 24,
        "SmallVector<Color, 4> must be 24 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<TexCoordf, 4>) == 40,
        "SmallVector<TexCoordf, 4> must be 40 bytes on 64-bit");
    static_assert(
        !IS_64_BIT || sizeof(SmallVector<TexCoordd, 4>) ==
                          std::max<std::size_t>(8, alignof(TexCoordd)) +
                              4 * sizeof(TexCoordd),
        "SmallVector<TexCoordd, 4> must pack header + 4 inline TexCoordd");

    // vcl::Vector<T, N, SMALL_SIZE> storage selection & traits
    using DynVecDefault = Vector<uint32_t, -1>;
    using DynVecSmall4  = Vector<uint32_t, -1, 4>;
    using DynVecSmall8  = Vector<uint32_t, -1, 8>;
    using StaticVec3    = Vector<uint32_t, 3, 4>;

    static_assert(
        sizeof(DynVecDefault) == sizeof(std::vector<uint32_t>),
        "Vector<T, -1> with default SMALL_SIZE=0 must use std::vector");
    static_assert(
        sizeof(DynVecSmall4) == sizeof(SmallVector<uint32_t, 4>),
        "Vector<T, -1, 4> must wrap SmallVector<T, 4>");
    static_assert(
        sizeof(DynVecSmall8) == sizeof(SmallVector<uint32_t, 8>),
        "Vector<T, -1, 8> must wrap SmallVector<T, 8>");
    static_assert(
        sizeof(StaticVec3) == sizeof(std::array<uint32_t, 3>),
        "Vector<T, N, K> with N >= 0 must still use std::array<T, N>");
    static_assert(
        std::is_nothrow_move_constructible_v<DynVecSmall4> &&
            std::is_nothrow_move_assignable_v<DynVecSmall4> &&
            std::is_nothrow_swappable_v<DynVecSmall4>,
        "Vector<uint32_t, -1, 4> must be nothrow movable and swappable");
    static_assert(
        Serializable<DynVecSmall4>, "Vector<uint32_t, -1, 4> is serializable");
}

#endif // SMALL_VECTOR_H
