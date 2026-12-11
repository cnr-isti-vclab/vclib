// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_VECTOR_CONTIGUOUS_BOOL_VECTOR_H
#define VCL_SPACE_CORE_VECTOR_CONTIGUOUS_BOOL_VECTOR_H

#include <vclib/base.h>

#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <istream>
#include <iterator>
#include <limits>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vcl {

/**
 * @brief The ContiguousBoolVector class is a dynamic, contiguous container of
 * `bool` values that avoids the bit-packed `std::vector<bool>` specialization.
 *
 * Unlike `std::vector<bool>`, which packs multiple booleans into machine words
 * and therefore returns proxy references and omits `.data()`,
 * `ContiguousBoolVector` stores one `bool` per element in a contiguous
 * dynamically allocated `bool[]` array. This guarantees:
 *
 * - True `bool&` and `const bool&` element references (no proxy objects);
 * - Direct pointer access via `data()` (`bool*` / `const bool*`);
 * - Standard `std::contiguous_iterator` iterators (`bool*` / `const bool*`),
 *   making it directly compatible with `std::span`, `std::ranges`, C APIs, and
 *   SIMD auto-vectorization;
 * - Thread-safe concurrent reads and writes to distinct indices (unlike
 *   bit-packed containers, which share bytes across neighboring elements).
 *
 * @note **ContiguousBoolVector vs. BitVector**: `ContiguousBoolVector` stores
 * 1 byte per element (`sizeof(bool)`) to provide true `bool&` references,
 * `bool*` contiguous iterators, and thread-safe element-wise writes. If minimal
 * memory footprint (1 bit per element) or direct GPU bitfield packing is needed
 * (e.g., selection bitmasks or compact undo snapshots), use `vcl::BitVector`
 * instead.
 *
 * @see BitVector
 *
 * @ingroup space_core
 */
class ContiguousBoolVector
{
    std::unique_ptr<bool[]> mData;
    std::size_t             mSize     = 0;
    std::size_t             mCapacity = 0;

    static std::size_t grownCapacity(
        std::size_t currentCap,
        std::size_t minCap) noexcept
    {
        constexpr std::size_t MAX_SIZE =
            std::numeric_limits<std::size_t>::max();
        if (currentCap > MAX_SIZE / 2) {
            return minCap;
        }
        return std::max(minCap, currentCap == 0 ? std::size_t(1) : currentCap * 2);
    }

public:
    /* Standard STL container typedefs */

    using value_type             = bool;
    using size_type              = std::size_t;
    using difference_type        = std::ptrdiff_t;
    using reference              = bool&;
    using const_reference        = const bool&;
    using pointer                = bool*;
    using const_pointer          = const bool*;
    using iterator               = bool*;
    using const_iterator         = const bool*;
    using reverse_iterator       = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    /* VCLib style typedefs */

    using ValueType      = value_type;
    using Reference      = reference;
    using ConstReference = const_reference;
    using Pointer        = pointer;
    using ConstPointer   = const_pointer;
    using Iterator       = iterator;
    using ConstIterator  = const_iterator;

    /* Constructors */

    /**
     * @brief Constructs an empty ContiguousBoolVector with zero size and
     * capacity.
     */
    ContiguousBoolVector() = default;

    /**
     * @brief Constructs a ContiguousBoolVector with `count` elements
     * initialized to `value`.
     *
     * @param[in] count: The initial number of elements.
     * @param[in] value: The initial boolean value for each element (default:
     * `false`).
     */
    explicit ContiguousBoolVector(std::size_t count, bool value = false) :
            mData(
                count > 0 ? std::make_unique<bool[]>(count) :
                            std::unique_ptr<bool[]>()),
            mSize(count), mCapacity(count)
    {
        if (value && count > 0) {
            std::fill_n(mData.get(), count, true);
        }
    }

    /**
     * @brief Constructs a ContiguousBoolVector from an initializer list of
     * boolean values.
     *
     * @param[in] init: The initializer list of boolean values.
     */
    ContiguousBoolVector(std::initializer_list<bool> init) :
            mData(
                init.size() > 0 ? std::make_unique<bool[]>(init.size()) :
                                  std::unique_ptr<bool[]>()),
            mSize(init.size()), mCapacity(init.size())
    {
        if (mSize > 0) {
            std::copy(init.begin(), init.end(), mData.get());
        }
    }

    /**
     * @brief Constructs a ContiguousBoolVector from the range `[first, last)`.
     *
     * @tparam InputIt: An input iterator type dereferencing to a value
     * convertible to `bool`.
     * @param[in] first: Iterator to the beginning of the range.
     * @param[in] last: Iterator to the end of the range.
     */
    template<std::input_iterator InputIt>
    ContiguousBoolVector(InputIt first, InputIt last)
    {
        assign(first, last);
    }

    /**
     * @brief Copy constructor. Performs a deep copy of the stored elements.
     *
     * @param[in] other: The ContiguousBoolVector to copy from.
     */
    ContiguousBoolVector(const ContiguousBoolVector& other) :
            mData(
                other.mSize > 0 ? std::make_unique<bool[]>(other.mSize) :
                                  std::unique_ptr<bool[]>()),
            mSize(other.mSize), mCapacity(other.mSize)
    {
        if (mSize > 0) {
            std::copy_n(other.mData.get(), mSize, mData.get());
        }
    }

    /**
     * @brief Move constructor. Transfers ownership of the underlying buffer in
     * O(1) time, leaving `other` empty.
     *
     * @param[in,out] other: The ContiguousBoolVector to move from.
     */
    ContiguousBoolVector(ContiguousBoolVector&& other) noexcept :
            mData(std::move(other.mData)),
            mSize(std::exchange(other.mSize, 0)),
            mCapacity(std::exchange(other.mCapacity, 0))
    {
    }

    /**
     * @brief Copy and move assignment operator (copy-and-swap idiom).
     *
     * @param[in] other: The ContiguousBoolVector to copy or move from.
     * @return Reference to `*this`.
     */
    ContiguousBoolVector& operator=(ContiguousBoolVector other) noexcept
    {
        swap(other);
        return *this;
    }

    /* Capacity */

    /**
     * @brief Returns the number of elements stored in the vector.
     */
    std::size_t size() const noexcept { return mSize; }

    /**
     * @brief Returns the number of elements that can be held without
     * reallocation.
     */
    std::size_t capacity() const noexcept { return mCapacity; }

    /**
     * @brief Checks whether the vector has no elements (`size() == 0`).
     */
    bool empty() const noexcept { return mSize == 0; }

    /**
     * @brief Increases the capacity of the vector to at least `newCap`.
     *
     * If `newCap <= capacity()`, this function does nothing.
     *
     * @param[in] newCap: The new minimum capacity.
     */
    void reserve(std::size_t newCap)
    {
        if (newCap <= mCapacity) {
            return;
        }
        assert(mSize <= mCapacity);
        auto              newData = std::make_unique<bool[]>(newCap);
        const std::size_t toCopy  = std::min(mSize, newCap);
        if (toCopy > 0) {
            std::copy_n(mData.get(), toCopy, newData.get());
        }
        mData     = std::move(newData);
        mCapacity = newCap;
    }

    /**
     * @brief Reduces memory usage by shrinking capacity to match `size()`.
     */
    void shrink_to_fit()
    {
        if (mSize == mCapacity) {
            return;
        }
        if (mSize == 0) {
            mData.reset();
            mCapacity = 0;
            return;
        }
        auto newData = std::make_unique<bool[]>(mSize);
        std::copy_n(mData.get(), mSize, newData.get());
        mData     = std::move(newData);
        mCapacity = mSize;
    }

    /**
     * @brief Alias for `shrink_to_fit()`.
     */
    void shrinkToFit() { shrink_to_fit(); }

    /* Element access */

    /**
     * @brief Returns a reference to the element at index `i`, with bounds
     * checking.
     *
     * @throws std::out_of_range if `i >= size()`.
     * @param[in] i: Element index.
     * @return Reference to the boolean at index `i`.
     */
    reference at(std::size_t i)
    {
        if (i >= mSize) {
            throw std::out_of_range(
                "ContiguousBoolVector::at: index out of range");
        }
        return mData[i];
    }

    /**
     * @brief Returns a const reference to the element at index `i`, with
     * bounds checking.
     *
     * @throws std::out_of_range if `i >= size()`.
     * @param[in] i: Element index.
     * @return Const reference to the boolean at index `i`.
     */
    const_reference at(std::size_t i) const
    {
        if (i >= mSize) {
            throw std::out_of_range(
                "ContiguousBoolVector::at: index out of range");
        }
        return mData[i];
    }

    /**
     * @brief Returns a reference to the element at index `i` (unchecked).
     *
     * @param[in] i: Element index (`i < size()`).
     * @return Reference to the boolean at index `i`.
     */
    reference operator[](std::size_t i) noexcept
    {
        assert(i < mSize);
        return mData[i];
    }

    /**
     * @brief Returns a const reference to the element at index `i` (unchecked).
     *
     * @param[in] i: Element index (`i < size()`).
     * @return Const reference to the boolean at index `i`.
     */
    const_reference operator[](std::size_t i) const noexcept
    {
        assert(i < mSize);
        return mData[i];
    }

    /**
     * @brief Returns a reference to the first element.
     */
    reference front() noexcept
    {
        assert(mSize > 0);
        return mData[0];
    }

    /**
     * @brief Returns a const reference to the first element.
     */
    const_reference front() const noexcept
    {
        assert(mSize > 0);
        return mData[0];
    }

    /**
     * @brief Returns a reference to the last element.
     */
    reference back() noexcept
    {
        assert(mSize > 0);
        return mData[mSize - 1];
    }

    /**
     * @brief Returns a const reference to the last element.
     */
    const_reference back() const noexcept
    {
        assert(mSize > 0);
        return mData[mSize - 1];
    }

    /**
     * @brief Returns a pointer to the underlying contiguous `bool` array.
     *
     * May return `nullptr` if the vector has zero capacity.
     */
    pointer data() noexcept { return mData.get(); }

    /**
     * @brief Returns a const pointer to the underlying contiguous `bool` array.
     *
     * May return `nullptr` if the vector has zero capacity.
     */
    const_pointer data() const noexcept { return mData.get(); }

    /* Iterators */

    iterator begin() noexcept { return mData.get(); }

    const_iterator begin() const noexcept { return mData.get(); }

    const_iterator cbegin() const noexcept { return mData.get(); }

    iterator end() noexcept { return mData.get() + mSize; }

    const_iterator end() const noexcept { return mData.get() + mSize; }

    const_iterator cend() const noexcept { return mData.get() + mSize; }

    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return const_reverse_iterator(cend());
    }

    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crend() const noexcept
    {
        return const_reverse_iterator(cbegin());
    }

    /* Modifiers */

    /**
     * @brief Clears all elements from the vector without releasing capacity.
     */
    void clear() noexcept { mSize = 0; }

    /**
     * @brief Replaces the contents with `count` copies of `value`.
     *
     * @param[in] count: The new number of elements.
     * @param[in] value: The value to assign to all elements.
     */
    void assign(std::size_t count, bool value)
    {
        if (count > mCapacity) {
            mData     = std::make_unique<bool[]>(count);
            mCapacity = count;
        }
        mSize = count;
        if (count > 0) {
            std::fill_n(mData.get(), count, value);
        }
    }

    /**
     * @brief Replaces the contents with copies of those in the range
     * `[first, last)`.
     *
     * @tparam InputIt: An input iterator type.
     * @param[in] first: Iterator to the beginning of the range.
     * @param[in] last: Iterator to the end of the range.
     */
    template<std::input_iterator InputIt>
    void assign(InputIt first, InputIt last)
    {
        if constexpr (std::forward_iterator<InputIt>) {
            const std::size_t count =
                static_cast<std::size_t>(std::distance(first, last));
            if (count > mCapacity) {
                mData     = std::make_unique<bool[]>(count);
                mCapacity = count;
            }
            mSize = count;
            if (count > 0) {
                std::copy(first, last, mData.get());
            }
        }
        else {
            clear();
            for (; first != last; ++first) {
                push_back(static_cast<bool>(*first));
            }
        }
    }

    /**
     * @brief Replaces the contents with the elements from `init`.
     *
     * @param[in] init: Initializer list of boolean values.
     */
    void assign(std::initializer_list<bool> init)
    {
        assign(init.begin(), init.end());
    }

    /**
     * @brief Sets all currently stored elements to `value`.
     *
     * @param[in] value: The boolean value to fill with.
     */
    void fill(bool value) noexcept
    {
        if (mSize > 0) {
            std::fill_n(mData.get(), mSize, value);
        }
    }

    /**
     * @brief Resizes the vector to contain `count` elements.
     *
     * If `count > size()`, the newly added elements are initialized to `value`.
     *
     * @param[in] count: The new size of the vector.
     * @param[in] value: The value used to initialize newly appended elements
     * (default: `false`).
     */
    void resize(std::size_t count, bool value = false)
    {
        if (count > mCapacity) {
            reserve(grownCapacity(mCapacity, count));
        }
        if (count > mSize) {
            std::fill_n(mData.get() + mSize, count - mSize, value);
        }
        mSize = count;
    }

    /**
     * @brief Appends `value` to the end of the vector.
     *
     * @param[in] value: The boolean value to append.
     */
    void push_back(bool value)
    {
        if (mSize == mCapacity) {
            reserve(grownCapacity(mCapacity, mSize + 1));
        }
        mData[mSize++] = value;
    }

    /**
     * @brief Alias for `push_back(bool)`.
     */
    void pushBack(bool value) { push_back(value); }

    /**
     * @brief Appends a boolean value to the end of the vector and returns a
     * reference to the inserted element.
     *
     * @param[in] value: The boolean value to append (default: `false`).
     * @return Reference to the newly appended element.
     */
    reference emplace_back(bool value = false)
    {
        push_back(value);
        return mData[mSize - 1];
    }

    /**
     * @brief Removes the last element of the vector.
     */
    void pop_back() noexcept
    {
        assert(mSize > 0);
        --mSize;
    }

    /**
     * @brief Alias for `pop_back()`.
     */
    void popBack() noexcept { pop_back(); }

    /**
     * @brief Swaps the contents of this vector with `other` in O(1) time.
     *
     * @param[in,out] other: The ContiguousBoolVector to swap with.
     */
    void swap(ContiguousBoolVector& other) noexcept
    {
        using std::swap;
        swap(mData, other.mData);
        swap(mSize, other.mSize);
        swap(mCapacity, other.mCapacity);
    }

    /**
     * @brief Swaps two ContiguousBoolVector instances in O(1) time.
     */
    friend void swap(
        ContiguousBoolVector& a,
        ContiguousBoolVector& b) noexcept
    {
        a.swap(b);
    }

    /* Serialization */

    /**
     * @brief Serializes the vector to a binary output stream.
     *
     * Uses the same wire layout as `vcl::serialize(os, std::vector<bool>)`
     * (element count followed by each boolean element).
     *
     * @param[out] os: Output stream.
     */
    void serialize(std::ostream& os) const
    {
        vcl::serialize(os, mSize);
        if (mSize > 0) {
            vcl::serializeN(os, mData.get(), mSize);
        }
    }

    /**
     * @brief Deserializes the vector from a binary input stream.
     *
     * @param[in] is: Input stream.
     */
    void deserialize(std::istream& is)
    {
        std::size_t count = 0;
        vcl::deserialize(is, count);
        resize(count);
        if (count > 0) {
            vcl::deserializeN(is, mData.get(), count);
        }
    }

    /* Comparisons */

    bool operator==(const ContiguousBoolVector& other) const noexcept
    {
        return mSize == other.mSize &&
               std::equal(begin(), end(), other.begin());
    }

    auto operator<=>(const ContiguousBoolVector& other) const noexcept
    {
        return std::lexicographical_compare_three_way(
            begin(), end(), other.begin(), other.end());
    }
};

/**
 * @brief Compacts a ContiguousBoolVector according to `newIndices`.
 *
 * Follows the same semantics as `vcl::compactVector(std::vector<T>&, ...)`:
 * entries whose mapped index is `NULL_INDEX<Index>` are discarded, surviving
 * elements are moved to their new positions, and the vector is resized to the
 * compacted length.
 *
 * @tparam Index: Unsigned index type.
 * @param[in,out] vec: The ContiguousBoolVector to compact.
 * @param[in] newIndices: Mapping from old indices to new indices (or
 * `NULL_INDEX<Index>` for deleted entries).
 *
 * @ingroup space_core
 */
template<std::unsigned_integral Index = uint>
void compactVector(
    ContiguousBoolVector&     vec,
    const std::vector<Index>& newIndices)
{
    assert(vec.size() == newIndices.size());
    std::size_t newSize = 0;
    for (std::size_t i = 0; i < newIndices.size(); ++i) {
        if (newIndices[i] != NULL_INDEX<Index>) {
            ++newSize;
            if (newIndices[i] != i) {
                vec[newIndices[i]] = vec[i];
            }
        }
    }
    vec.resize(newSize);
}

/**
 * @brief Permutes the elements of a ContiguousBoolVector in place according to
 * `newIndices`.
 *
 * Follows the same semantics as `vcl::permuteInPlace(std::vector<T>&, ...)`:
 * after the call, `vec[newIndices[i]]` holds the original value of `vec[i]`.
 *
 * @tparam Index: Unsigned index type.
 * @param[in,out] vec: The ContiguousBoolVector to permute.
 * @param[in] newIndices: Permutation mapping from old indices to new indices.
 *
 * @ingroup space_core
 */
template<std::unsigned_integral Index = uint>
void permuteInPlace(
    ContiguousBoolVector&     vec,
    const std::vector<Index>& newIndices)
{
    using std::swap;

    assert(vec.size() == newIndices.size());

    std::vector<bool> visited(vec.size(), false);

    for (std::size_t i = 0; i < vec.size(); ++i) {
        if (visited[i] || newIndices[i] == i) {
            continue;
        }

        std::size_t current = i;
        bool        temp    = vec[i];

        while (!visited[current]) {
            visited[current] = true;
            std::size_t next = newIndices[current];
            swap(temp, vec[next]);
            current = next;
        }
    }
}

} // namespace vcl

#endif // VCL_SPACE_CORE_VECTOR_CONTIGUOUS_BOOL_VECTOR_H
