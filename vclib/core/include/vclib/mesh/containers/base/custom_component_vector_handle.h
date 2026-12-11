// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_MESH_CONTAINERS_BASE_CUSTOM_COMPONENT_VECTOR_HANDLE_H
#define VCL_MESH_CONTAINERS_BASE_CUSTOM_COMPONENT_VECTOR_HANDLE_H

#include <vclib/base.h>
#include <vclib/space/core/vector/contiguous_bool_vector.h>

#include <cassert>
#include <concepts>
#include <cstddef>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace vcl {

/**
 * @brief Lightweight zero-copy handle providing direct contiguous access to a
 * per-element custom component column stored in an `ElementContainer`.
 *
 * `CustomComponentVectorHandle<T>` stores a single pointer to the underlying
 * contiguous column container (`std::vector<T>`, or `vcl::ContiguousBoolVector`
 * when `T` is `bool`). Construction and mutable-to-const conversions are O(1)
 * with zero heap allocations, and its iterators satisfy
 * `std::contiguous_iterator`.
 *
 * Because the handle refers to the column container rather than individual
 * element slots, it automatically remains valid and up to date when elements
 * are added, resized, or compacted in the owning container. It is invalidated
 * only if the custom component itself is deleted or replaced, or if the owning
 * mesh/container is destroyed or overwritten.
 *
 * @note A `CustomComponentVectorHandle` does not allow modifying the size or
 * capacity of the column, protecting container Structure-of-Arrays (SoA)
 * synchronization invariants.
 *
 * @tparam T: The element type of the custom component (may be `const`-qualified
 * for read-only access).
 */
template<typename T>
class CustomComponentVectorHandle
{
    using RawType     = std::remove_const_t<T>;
    using StorageType = std::conditional_t<
        std::is_same_v<RawType, bool>,
        ContiguousBoolVector,
        std::vector<RawType>>;
    using VecType = std::conditional_t<
        std::is_const_v<T>,
        const StorageType,
        StorageType>;

    VecType* mVec = nullptr;

    template<typename>
    friend class CustomComponentVectorHandle;

public:
    using value_type      = RawType;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = T&;
    using const_reference = const RawType&;
    using pointer         = T*;
    using const_pointer   = const RawType*;

    using Iterator = std::conditional_t<
        std::is_const_v<T>,
        typename StorageType::const_iterator,
        typename StorageType::iterator>;
    using ConstIterator = typename StorageType::const_iterator;

    using iterator       = Iterator;
    using const_iterator = ConstIterator;

    /**
     * @brief Constructs an empty (invalid) handle.
     */
    CustomComponentVectorHandle() = default;

    /**
     * @brief Constructs a mutable handle bound to the given storage column.
     */
    explicit CustomComponentVectorHandle(StorageType& cc) noexcept
        requires (!std::is_const_v<T>) :
            mVec(&cc)
    {
    }

    /**
     * @brief Constructs a const handle bound to the given storage column.
     */
    explicit CustomComponentVectorHandle(const StorageType& cc) noexcept
        requires std::is_const_v<T> :
            mVec(&cc)
    {
    }

    /**
     * @brief Implicit O(1) conversion from a mutable handle to a const handle.
     */
    template<typename OtherT>
    requires std::is_same_v<const OtherT, T>
    CustomComponentVectorHandle(
        const CustomComponentVectorHandle<OtherT>& other) noexcept :
            mVec(other.mVec)
    {
    }

    /**
     * @brief Returns `true` if this handle is bound to a valid column.
     */
    bool isValid() const noexcept { return mVec != nullptr; }

    /**
     * @brief Explicit conversion to `bool`, returning `isValid()`.
     */
    explicit operator bool() const noexcept { return isValid(); }

    /**
     * @brief Returns `true` if the handle is unbound or the column has size 0.
     */
    bool empty() const noexcept { return !mVec || mVec->empty(); }

    /**
     * @brief Returns the number of slots in the underlying column.
     */
    std::size_t size() const noexcept { return mVec ? mVec->size() : 0; }

    /**
     * @brief Returns a pointer to the underlying contiguous data buffer, or
     * `nullptr` if the handle is unbound or has zero capacity.
     */
    T* data() noexcept { return mVec ? mVec->data() : nullptr; }

    /**
     * @brief Returns a const pointer to the underlying contiguous data buffer,
     * or `nullptr` if the handle is unbound or has zero capacity.
     */
    const RawType* data() const noexcept
    {
        return mVec ? mVec->data() : nullptr;
    }

    /**
     * @brief Returns a `std::span` over the underlying contiguous column data.
     */
    std::span<T> span() noexcept
    {
        return mVec ? std::span<T>(mVec->data(), mVec->size()) : std::span<T>();
    }

    /**
     * @brief Returns a read-only `std::span` over the underlying contiguous
     * column data.
     */
    std::span<const RawType> span() const noexcept
    {
        return mVec ? std::span<const RawType>(mVec->data(), mVec->size()) :
                      std::span<const RawType>();
    }

    T& at(std::size_t i)
    {
        if (!mVec) {
            throw std::out_of_range(
                "CustomComponentVectorHandle::at: handle is empty");
        }
        return mVec->at(i);
    }

    const RawType& at(std::size_t i) const
    {
        if (!mVec) {
            throw std::out_of_range(
                "CustomComponentVectorHandle::at: handle is empty");
        }
        return mVec->at(i);
    }

    T& front() noexcept
    {
        assert(mVec != nullptr && !mVec->empty());
        return mVec->front();
    }

    const RawType& front() const noexcept
    {
        assert(mVec != nullptr && !mVec->empty());
        return mVec->front();
    }

    T& back() noexcept
    {
        assert(mVec != nullptr && !mVec->empty());
        return mVec->back();
    }

    const RawType& back() const noexcept
    {
        assert(mVec != nullptr && !mVec->empty());
        return mVec->back();
    }

    T& operator[](std::size_t i) noexcept
    {
        assert(mVec != nullptr && i < mVec->size());
        return (*mVec)[i];
    }

    const RawType& operator[](std::size_t i) const noexcept
    {
        assert(mVec != nullptr && i < mVec->size());
        return (*mVec)[i];
    }

    /**
     * @brief Element-proxy indexing convenience: `handle[elem]` accesses
     * `handle[elem.index()]`.
     */
    template<typename Elem>
    requires (!std::integral<Elem>) && requires (const Elem& e) {
        { e.index() } -> std::convertible_to<std::size_t>;
    }
    T& operator[](const Elem& e) noexcept
    {
        return (*this)[static_cast<std::size_t>(e.index())];
    }

    /**
     * @brief Const element-proxy indexing convenience: `handle[elem]` accesses
     * `handle[elem.index()]`.
     */
    template<typename Elem>
    requires (!std::integral<Elem>) && requires (const Elem& e) {
        { e.index() } -> std::convertible_to<std::size_t>;
    }
    const RawType& operator[](const Elem& e) const noexcept
    {
        return (*this)[static_cast<std::size_t>(e.index())];
    }

    Iterator begin() noexcept { return mVec ? mVec->begin() : Iterator(); }

    Iterator end() noexcept { return mVec ? mVec->end() : Iterator(); }

    ConstIterator begin() const noexcept
    {
        return mVec ? mVec->cbegin() : ConstIterator();
    }

    ConstIterator end() const noexcept
    {
        return mVec ? mVec->cend() : ConstIterator();
    }

    ConstIterator cbegin() const noexcept { return begin(); }

    ConstIterator cend() const noexcept { return end(); }
};

template<typename T>
using ConstCustomComponentVectorHandle = CustomComponentVectorHandle<const T>;

} // namespace vcl

namespace std::ranges {

template<typename T>
inline constexpr bool
    enable_borrowed_range<vcl::CustomComponentVectorHandle<T>> = true;

template<typename T>
inline constexpr bool enable_view<vcl::CustomComponentVectorHandle<T>> = true;

} // namespace std::ranges

#endif // VCL_MESH_CONTAINERS_BASE_CUSTOM_COMPONENT_VECTOR_HANDLE_H
