// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_ALGORITHMS_MESH_IMPORT_EXPORT_DETAIL_H
#define VCL_ALGORITHMS_MESH_IMPORT_EXPORT_DETAIL_H

#include <vclib/base.h>
#include <vclib/space/complex.h>
#include <vclib/space/core.h>

#include <cmath>
#include <concepts>
#include <cstring>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace vcl::detail {

// given a buffer, returns a reference to the element at (i,j) considering the
// storage type (row-major or column-major)
inline auto& at(
    auto*             buffer,
    auto              i,
    auto              j,
    auto              numRows,
    auto              numCols,
    MatrixStorageType storage)
{
    if (storage == MatrixStorageType::ROW_MAJOR) {
        return buffer[i * numCols + j];
    }
    else {
        return buffer[j * numRows + i];
    }
}

inline TriPolyIndexBiMap indexMap;

/**
 * @brief Returns the sentinel value for a given buffer or scalar value type.
 * - For signed integer types, this evaluates to -1.
 * - For floating point types, this evaluates to -1.0.
 * - For unsigned integer types, this evaluates to the maximum representable
 *   value (e.g. UINT_NULL / USHORT_NULL).
 */
template<typename BufferValueType>
constexpr BufferValueType bufferSentinel()
{
    return static_cast<BufferValueType>(-1);
}

/**
 * @brief Converts a buffer or matrix scalar value to a valid ushort
 * MaterialIndex, mapping sentinels (-1, negative values, USHORT_NULL, or
 * bufferSentinel<T>()) to USHORT_NULL safely without undefined behavior when
 * casting negative floating point values to unsigned types.
 */
template<typename BufferValueType>
constexpr ushort toMaterialIndex(BufferValueType val)
{
    using T = std::remove_cvref_t<BufferValueType>;
    if constexpr (std::is_floating_point_v<T>) {
        if (std::isnan(val) || val < 0 || val == static_cast<T>(USHORT_NULL)) {
            return USHORT_NULL;
        }
        return static_cast<ushort>(val);
    }
    else if constexpr (std::is_signed_v<T>) {
        if (val < 0 || val == static_cast<T>(USHORT_NULL)) {
            return USHORT_NULL;
        }
        return static_cast<ushort>(val);
    }
    else {
        if (val == USHORT_NULL || val == bufferSentinel<T>()) {
            return USHORT_NULL;
        }
        return static_cast<ushort>(val);
    }
}

/**
 * @brief Verifies that BufferValueType has sufficient capacity to store indices
 * in the range [0, elementCount - 1]. If elementCount cannot be represented
 * safely in BufferValueType without overflowing or colliding with the sentinel
 * value, throws a WrongSizeException.
 */
template<typename BufferValueType, typename SizeType>
void checkBufferIndexCapacity(SizeType elementCount)
{
    using ValueType = std::remove_cvref_t<BufferValueType>;
    if constexpr (std::integral<ValueType>) {
        if (elementCount > 0) {
            auto lastIndex = elementCount - 1;
            if constexpr (std::is_signed_v<ValueType>) {
                if (std::cmp_greater(
                        lastIndex, std::numeric_limits<ValueType>::max())) {
                    throw WrongSizeException(
                        "Buffer element type is too small to represent the "
                        "indices of the mesh.");
                }
            }
            else {
                if (std::cmp_greater_equal(
                        lastIndex, std::numeric_limits<ValueType>::max())) {
                    throw WrongSizeException(
                        "Buffer element type is too small to represent the "
                        "indices of the mesh.");
                }
            }
        }
    }
}

/**
 * @brief Copies `count` scalar elements from `src` to `dst`.
 *
 * When `Dst` and `Src` are the same type, performs a single `std::memcpy`.
 * Otherwise performs a flat, branch-free element-wise `static_cast` loop.
 */
template<typename Dst, typename Src>
void copyScalarBuffer(Dst* dst, const Src* src, std::size_t count)
{
    if (count == 0)
        return;

    if constexpr (std::same_as<Dst, Src>) {
        std::memcpy(dst, src, count * sizeof(Dst));
    }
    else {
        for (std::size_t i = 0; i < count; ++i) {
            dst[i] = static_cast<Dst>(src[i]);
        }
    }
}

/**
 * @brief Copies `count` tightly packed `COLS`-element rows from `src` (AoS) to
 * `dst`, supporting both row-major and column-major layouts.
 *
 * When `storage` is `ROW_MAJOR`, delegates to `copyScalarBuffer` (`std::memcpy`
 * when `Dst` and `Src` match, or a flat cast loop otherwise). When `storage` is
 * `COLUMN_MAJOR`, writes each column with stride `numRows`.
 */
template<uint COLS, typename Dst, typename Src>
void copyAoSToBuffer(
    Dst*              dst,
    const Src*        src,
    std::size_t       count,
    MatrixStorageType storage,
    std::size_t       numRows)
{
    if (count == 0)
        return;

    if (storage == MatrixStorageType::ROW_MAJOR) {
        copyScalarBuffer(dst, src, count * COLS);
    }
    else {
        for (std::size_t i = 0; i < count; ++i) {
            for (uint j = 0; j < COLS; ++j) {
                dst[j * numRows + i] = static_cast<Dst>(src[i * COLS + j]);
            }
        }
    }
}

/**
 * @brief Copies `count` rows of `COLS` elements from `src` (in either row-major
 * or column-major layout with column stride `numRows`) into tightly packed
 * row-major storage `dst` (AoS).
 */
template<uint COLS, typename Dst, typename Src>
void copyBufferToAoS(
    Dst*              dst,
    const Src*        src,
    std::size_t       count,
    MatrixStorageType storage,
    std::size_t       numRows)
{
    if (count == 0)
        return;

    if (storage == MatrixStorageType::ROW_MAJOR) {
        copyScalarBuffer(dst, src, count * COLS);
    }
    else {
        for (std::size_t i = 0; i < count; ++i) {
            for (uint j = 0; j < COLS; ++j) {
                dst[i * COLS + j] = static_cast<Dst>(src[j * numRows + i]);
            }
        }
    }
}

} // namespace vcl::detail

#endif // VCL_ALGORITHMS_MESH_IMPORT_EXPORT_DETAIL_H
