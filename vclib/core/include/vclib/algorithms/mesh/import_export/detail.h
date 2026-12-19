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
#include <span>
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
 * @brief Copies `src` (a contiguous span of tightly packed `COLS`-scalar
 * elements, e.g. `Point3`, `Color`, `TexCoord`, or static `ReferenceVector`)
 * into `dst`, supporting both row-major and column-major layouts.
 *
 * When `storage` is `ROW_MAJOR` and `Dst` matches the element scalar type,
 * performs a single `std::memcpy`. Otherwise iterates per element using
 * `src[i].data()[j]` so pointer provenance stays strictly within each element
 * subobject.
 */
template<uint COLS, typename Dst, typename SrcElem>
void copySpanToBuffer(
    Dst*               dst,
    std::span<SrcElem> src,
    MatrixStorageType  storage,
    std::size_t        numRows)
{
    if (src.empty())
        return;

    using SrcScalar = std::remove_cvref_t<decltype(*src[0].data())>;

    if (storage == MatrixStorageType::ROW_MAJOR) {
        if constexpr (std::same_as<Dst, SrcScalar>) {
            std::memcpy(
                dst, static_cast<const void*>(src.data()), src.size_bytes());
        }
        else {
            for (std::size_t i = 0; i < src.size(); ++i) {
                const SrcScalar* row = src[i].data();
                for (uint j = 0; j < COLS; ++j) {
                    dst[i * COLS + j] = static_cast<Dst>(row[j]);
                }
            }
        }
    }
    else {
        for (std::size_t i = 0; i < src.size(); ++i) {
            const SrcScalar* row = src[i].data();
            for (uint j = 0; j < COLS; ++j) {
                dst[j * numRows + i] = static_cast<Dst>(row[j]);
            }
        }
    }
}

/**
 * @brief Copies `dst.size()` rows of `COLS` scalars from `src` (in either
 * row-major or column-major layout with column stride `numRows`) into a
 * contiguous span `dst` of tightly packed `COLS`-scalar elements.
 *
 * When `storage` is `ROW_MAJOR` and `Src` matches the element scalar type,
 * performs a single `std::memcpy`. Otherwise iterates per element using
 * `dst[i].data()[j]` so pointer provenance stays strictly within each element
 * subobject.
 */
template<uint COLS, typename DstElem, typename Src>
void copyBufferToSpan(
    std::span<DstElem> dst,
    const Src*         src,
    MatrixStorageType  storage,
    std::size_t        numRows)
{
    if (dst.empty())
        return;

    using DstScalar = std::remove_cvref_t<decltype(*dst[0].data())>;

    if (storage == MatrixStorageType::ROW_MAJOR) {
        if constexpr (std::same_as<DstScalar, Src>) {
            std::memcpy(
                static_cast<void*>(dst.data()), src, dst.size_bytes());
        }
        else {
            for (std::size_t i = 0; i < dst.size(); ++i) {
                DstScalar* row = dst[i].data();
                for (uint j = 0; j < COLS; ++j) {
                    row[j] = static_cast<DstScalar>(src[i * COLS + j]);
                }
            }
        }
    }
    else {
        for (std::size_t i = 0; i < dst.size(); ++i) {
            DstScalar* row = dst[i].data();
            for (uint j = 0; j < COLS; ++j) {
                row[j] = static_cast<DstScalar>(src[j * numRows + i]);
            }
        }
    }
}

} // namespace vcl::detail

#endif // VCL_ALGORITHMS_MESH_IMPORT_EXPORT_DETAIL_H
