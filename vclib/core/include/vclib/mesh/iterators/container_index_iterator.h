// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_MESH_ITERATORS_CONTAINER_INDEX_ITERATOR_H
#define VCL_MESH_ITERATORS_CONTAINER_INDEX_ITERATOR_H

#include <vclib/base.h>

#include <cassert>
#include <concepts>
#include <iterator>
#include <type_traits>

namespace vcl::mesh {

/**
 * @brief Concept that checks whether a type T is an index-based container
 * iterator compatible with ContainerIndexIterator.
 */
template<typename T>
concept ContainerIndexIteratorConcept =
    (!std::integral<T>) && requires (const T& it) {
        it.index();
        it.parentContainer();
    };

/**
 * @brief Base class for bidirectional iterators that index into an
 * ElementContainer.
 *
 * It manages the container pointer, current element index, skipping of deleted
 * elements, bidirectional traversal (`++` and `--`), and equality comparisons
 * using C++23 deducing this.
 *
 * Because skipping deleted elements cannot satisfy O(1) random-access
 * arithmetic on non-compact containers, this iterator models
 * `std::bidirectional_iterator` (`iterator_concept =
 * std::bidirectional_iterator_tag`). Its legacy `iterator_category` is
 * `std::bidirectional_iterator_tag` when `ReferenceType` is a real lvalue
 * reference (e.g. `ComponentIterator`), and `std::input_iterator_tag` when
 * `ReferenceType` is a prvalue proxy (e.g. `ElementIterator`), in full
 * compliance with C++17 and C++20/23 iterator requirements.
 *
 * For parallel iteration over mesh elements or components, use
 * `vcl::parallelFor`, which splits the underlying container index space into
 * chunks automatically. For contiguous random-access views over a single
 * component column, use `ComponentView::span()`.
 *
 * Derived classes (such as ElementIterator and ComponentIterator) only need to
 * provide `operator*()` and `operator->()`.
 *
 * @tparam ContainerType: The container type (const or non-const).
 * @tparam ValueType: The value_type of the iterator.
 * @tparam ReferenceType: The reference type returned by operator*().
 * @tparam PointerType: The pointer type returned by operator->().
 */
template<
    typename ContainerType,
    typename ValueType,
    typename ReferenceType,
    typename PointerType = ReferenceType*>
class ContainerIndexIterator
{
public:
    using ContainerTraits = std::remove_cv_t<ContainerType>;
    using IndexType       = ContainerTraits::IndexType;

    // Standard C++20/23 and legacy C++17 iterator traits
    using difference_type   = std::ptrdiff_t;
    using value_type        = ValueType;
    using reference         = ReferenceType;
    using pointer           = PointerType;
    using iterator_concept  = std::bidirectional_iterator_tag;
    using iterator_category = std::conditional_t<
        std::is_reference_v<ReferenceType>,
        std::bidirectional_iterator_tag,
        std::input_iterator_tag>;

protected:
    ContainerType* mContainer   = nullptr;
    IndexType      mIndex       = 0;
    bool           mJumpDeleted = true;

public:
    ContainerIndexIterator() = default;

    ContainerIndexIterator(
        ContainerType& container,
        IndexType      index,
        bool           jumpDeleted = true) :
            mContainer(&container), mIndex(index), mJumpDeleted(jumpDeleted)
    {
        if (mJumpDeleted) [[unlikely]] {
            advanceForward();
        }
    }

    // Conversion constructor from compatible (e.g. mutable to const) iterator
    // base
    template<
        typename OtherContainerType,
        typename OtherV,
        typename OtherR,
        typename OtherP>
    requires std::is_same_v<ContainerType, const OtherContainerType>
    ContainerIndexIterator(
        const ContainerIndexIterator<
            OtherContainerType,
            OtherV,
            OtherR,
            OtherP>& other) :
            mContainer(other.parentContainer()), mIndex(other.index()),
            mJumpDeleted(other.jumpDeleted())
    {
    }

    ContainerType* parentContainer() const { return mContainer; }

    IndexType index() const { return mIndex; }

    bool jumpDeleted() const { return mJumpDeleted; }

    // Pre-increment
    decltype(auto) operator++(this auto&& self)
    {
        ++self.mIndex;
        if (self.mJumpDeleted) [[unlikely]] {
            self.advanceForward();
        }
        return (self);
    }

    // Post-increment
    auto operator++(this auto&& self, int)
    {
        auto tmp = self;
        ++self;
        return tmp;
    }

    // Pre-decrement
    decltype(auto) operator--(this auto&& self)
    {
        --self.mIndex;
        if (self.mJumpDeleted) [[unlikely]] {
            self.advanceBackward();
        }
        return (self);
    }

    // Post-decrement
    auto operator--(this auto&& self, int)
    {
        auto tmp = self;
        --self;
        return tmp;
    }

    // Equality comparison (operator!= synthesized in C++20)
    template<ContainerIndexIteratorConcept OtherIt>
    bool operator==(this const auto& self, const OtherIt& other)
    {
        return self.mIndex == other.index() &&
               self.mContainer == other.parentContainer();
    }

protected:
    void advanceForward()
    {
        if (mContainer) {
            std::size_t sz = mContainer->elementContainerSize();
            while (mIndex < sz && mContainer->isElementDeleted(mIndex)) {
                ++mIndex;
            }
        }
    }

    void advanceBackward()
    {
        if (mContainer) {
            while (mIndex > 0 && mContainer->isElementDeleted(mIndex)) {
                --mIndex;
            }
        }
    }
};

} // namespace vcl::mesh

#endif // VCL_MESH_ITERATORS_CONTAINER_INDEX_ITERATOR_H
