// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_VECTOR_SMALL_VECTOR_H
#define VCL_SPACE_CORE_VECTOR_SMALL_VECTOR_H

#include <vclib/base.h>

#include <algorithm>
#include <cassert>
#include <climits>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <istream>
#include <iterator>
#include <limits>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace vcl {

/**
 * @brief The SmallVector class is a dynamic, contiguous container with Small
 * Buffer Optimization (SBO).
 *
 * `SmallVector<T, K>` stores up to `INLINE_CAPACITY` (at least `K`) elements
 * directly inside the object with zero heap allocations. Whenever the number of
 * stored elements exceeds `INLINE_CAPACITY`, storage automatically spills to a
 * dynamically allocated contiguous heap buffer, growing geometrically just like
 * `std::vector<T>`.
 *
 * Internally, the container uses a compact bit-field header (`std::size_t` size
 * + 1-bit heap flag) paired with a private union overlapping the heap
 * descriptor (`{T*, std::size_t}`) and the inline array storage. As a result,
 * when `sizeof(T)` is small (e.g., `uint32_t` with `K = 4`),
 * `sizeof(SmallVector)` matches `sizeof(std::vector)` (24 bytes on 64-bit
 * platforms) while avoiding per-instance heap allocations and pointer chasing
 * for small sizes.
 *
 * @note **SmallVector vs. `std::vector` vs. `vcl::Vector`**:
 * - Use `SmallVector<T, K>` when a dynamic sequence is almost always short
 *   (e.g., polygon face vertex lists or vertex 1-ring adjacencies) and avoiding
 *   heap allocations improves memory footprint and cache locality.
 * - Unlike `std::vector`, moving or swapping a `SmallVector` while it is stored
 *   inline moves the inline elements (`O(size())`) and invalidates pointers,
 *   references, and iterators pointing into the inline buffer.
 * - Use `vcl::Vector<T, N, SMALL_SIZE>` when you need a unified interface that
 *   can select between compile-time fixed-size (`std::array<T, N>` for
 *   `N >= 0`) and dynamic storage (`std::vector<T>` or `SmallVector`).
 *
 * @tparam T: The type of elements stored in the container.
 * @tparam K: Minimum number of elements stored inline before spilling to the
 * heap. Must be strictly greater than zero.
 *
 * @ingroup space_core
 */
template<typename T, std::size_t K>
requires (K > 0)
class SmallVector
{
    struct HeapStorage
    {
        T*          ptr;
        std::size_t cap;
    };

    template<typename Self>
    using SelfPtr = std::conditional_t<
        std::is_const_v<std::remove_reference_t<Self>>,
        const T*,
        T*>;

    static constexpr std::size_t SIZE_BITS = sizeof(std::size_t) * CHAR_BIT - 1;

public:
    /**
     * @brief Minimum inline capacity requested via the template parameter `K`.
     */
    static constexpr std::size_t MIN_INLINE_CAPACITY = K;

    /**
     * @brief Actual number of elements stored inline before spilling to the
     * heap.
     *
     * Guaranteed to be at least `K`, and automatically expanded to fill the
     * union's `HeapStorage` footprint whenever `K * sizeof(T) <
     * sizeof(HeapStorage)`.
     */
    static constexpr std::size_t INLINE_CAPACITY =
        std::max<std::size_t>(K, sizeof(HeapStorage) / sizeof(T));

    /** @brief The type of the elements stored in the SmallVector. */
    using ValueType = T;

    /** @brief A const reference to the element type. */
    using ConstReference = const T&;

    /** @brief A reference to the element type. */
    using Reference = T&;

    /** @brief A const pointer to the element type. */
    using ConstPointer = const T*;

    /** @brief A pointer to the element type. */
    using Pointer = T*;

    /** @brief A contiguous iterator to the elements of the SmallVector. */
    using Iterator = T*;

    /** @brief A const contiguous iterator to the elements of the SmallVector.
     */
    using ConstIterator = const T*;

private:
    union Storage
    {
        HeapStorage heap;
        T           inlineBuf[INLINE_CAPACITY];

        Storage() noexcept {}

        ~Storage() noexcept {}
    };

    std::size_t mSize : SIZE_BITS;
    // Same underlying type as mSize so MSVC packs both into one 8-byte unit.
    std::size_t mIsHeap : 1;
    Storage     mStorage;

public:
    /* Constructors & Rule of 5 */

    /**
     * @brief Creates an empty SmallVector stored inline with size 0.
     */
    SmallVector() noexcept : mSize(0), mIsHeap(0) {}

    /**
     * @brief Creates a SmallVector with `size` default-inserted elements.
     *
     * If `size <= INLINE_CAPACITY`, elements are stored inline with no heap
     * allocation. Otherwise, a contiguous heap buffer of capacity `size` is
     * allocated.
     *
     * @param[in] size: The initial number of elements.
     */
    explicit SmallVector(std::size_t size) : mSize(0), mIsHeap(0)
    {
        initStorage(size, [size](T* dst) {
            std::uninitialized_value_construct_n(dst, size);
        });
    }

    /**
     * @brief Creates a SmallVector with `size` copies of `value`.
     *
     * If `size <= INLINE_CAPACITY`, elements are stored inline with no heap
     * allocation. Otherwise, a contiguous heap buffer of capacity `size` is
     * allocated.
     *
     * @param[in] size: The initial number of elements.
     * @param[in] value: The value to copy into each element.
     */
    SmallVector(std::size_t size, const T& value) : mSize(0), mIsHeap(0)
    {
        initStorage(size, [size, &value](T* dst) {
            std::uninitialized_fill_n(dst, size, value);
        });
    }

    /**
     * @brief Constructs the SmallVector with the contents of the range
     * `[first, last)`.
     *
     * @tparam InputIt: An input iterator type dereferencing to a value
     * convertible to `T`.
     * @param[in] first: Iterator to the beginning of the range.
     * @param[in] last: Iterator to the end of the range.
     */
    template<std::input_iterator InputIt>
    SmallVector(InputIt first, InputIt last) : mSize(0), mIsHeap(0)
    {
        try {
            assign(first, last);
        }
        catch (...) {
            destroyAndFree();
            throw;
        }
    }

    /**
     * @brief Constructs the SmallVector with the contents of the initializer
     * list `init`.
     *
     * @param[in] init: The initializer list of elements.
     */
    SmallVector(std::initializer_list<T> init) :
            SmallVector(init.begin(), init.end())
    {
    }

    /**
     * @brief Destroys all stored elements and releases heap storage if used.
     */
    ~SmallVector() noexcept { destroyAndFree(); }

    /**
     * @brief Copy constructor. Performs a deep copy of `other`.
     *
     * If `other.size() <= INLINE_CAPACITY`, the new SmallVector stores its
     * elements inline even if `other` was previously allocated on the heap.
     *
     * @param[in] other: The SmallVector to copy from.
     */
    SmallVector(const SmallVector& other)
        requires std::is_copy_constructible_v<T>
            : SmallVector(other.begin(), other.end())
    {
    }

    /**
     * @brief Move constructor.
     *
     * If `other` is on the heap, transfers ownership of the heap buffer in
     * O(1) time. If `other` is inline, moves its inline elements into `*this`.
     * In both cases, `other` is left empty and inline.
     *
     * @param[in,out] other: The SmallVector to move from.
     */
    SmallVector(SmallVector&& other) noexcept(
        std::is_nothrow_move_constructible_v<T>) : mSize(0), mIsHeap(0)
    {
        if (other.mIsHeap) {
            std::construct_at(&mStorage.heap, other.mStorage.heap);
            mSize         = other.mSize;
            mIsHeap       = 1;
            other.mSize   = 0;
            other.mIsHeap = 0;
        }
        else if (other.mSize > 0) {
            const std::size_t count =
                std::min<std::size_t>(other.mSize, INLINE_CAPACITY);
            relocateElements(
                other.mStorage.inlineBuf, count, mStorage.inlineBuf);
            mSize = count;
            destroyRange(other.mStorage.inlineBuf, count);
            other.mSize = 0;
        }
    }

    /**
     * @brief Copy and move assignment operator (copy-and-swap idiom).
     *
     * @param[in] other: The SmallVector to copy or move from.
     * @return Reference to `*this`.
     */
    SmallVector& operator=(SmallVector other) noexcept(
        std::is_nothrow_move_constructible_v<T> &&
        std::is_nothrow_swappable_v<T>)
    {
        swap(other);
        return *this;
    }

    /* Capacity */

    /**
     * @brief Returns the number of elements currently stored in the
     * SmallVector.
     *
     * @return The number of elements stored.
     */
    std::size_t size() const noexcept { return mSize; }

    /**
     * @brief Returns the number of elements that can be held without
     * reallocating.
     *
     * Always at least `INLINE_CAPACITY`.
     *
     * @return Current capacity of the container.
     */
    std::size_t capacity() const noexcept
    {
        return mIsHeap ? mStorage.heap.cap : INLINE_CAPACITY;
    }

    /**
     * @brief Returns whether the SmallVector is empty (`size() == 0`).
     *
     * @return `true` if the container holds no elements, `false` otherwise.
     */
    bool empty() const noexcept { return mSize == 0; }

    /**
     * @brief Returns whether the elements are currently stored inline with no
     * active heap allocation.
     *
     * @return `true` if stored inline, `false` if spilled to the heap.
     */
    bool isInline() const noexcept { return mIsHeap == 0; }

    /**
     * @brief Increases the capacity of the SmallVector to at least `newCap`.
     *
     * If `newCap <= capacity()`, this function does nothing.
     *
     * @param[in] newCap: The new minimum capacity.
     */
    void reserve(std::size_t newCap)
    {
        if (newCap <= capacity()) {
            return;
        }
        reallocateToHeap(newCap);
    }

    /**
     * @brief Reduces memory usage to fit the current `size()`.
     *
     * If the container is currently on the heap and `size() <=
     * INLINE_CAPACITY`, moves the elements back into the inline buffer and
     * frees the heap memory. Otherwise, if `size() < capacity()`, reallocates
     * to exact capacity `size()`.
     */
    void shrinkToFit()
    {
        if (!mIsHeap) {
            return;
        }
        if (mSize <= INLINE_CAPACITY) {
            const HeapStorage oldHeap = mStorage.heap;
            const std::size_t count =
                std::min<std::size_t>(mSize, INLINE_CAPACITY);
            if (count > 0) {
                try {
                    relocateElements(oldHeap.ptr, count, mStorage.inlineBuf);
                }
                catch (...) {
                    std::construct_at(&mStorage.heap, oldHeap);
                    throw;
                }
                destroyRange(oldHeap.ptr, count);
            }
            deallocateHeap(oldHeap.ptr, oldHeap.cap);
            mIsHeap = 0;
        }
        else if (mSize < mStorage.heap.cap) {
            reallocateToHeap(mSize);
        }
    }

    /* Element access */

    /**
     * @brief Accesses the element at position `i` with bounds checking.
     *
     * @throws std::out_of_range If `i >= size()`.
     * @param[in] i: The position of the element.
     * @return A reference to the element at position `i`.
     */
    decltype(auto) at(this auto&& self, std::size_t i)
    {
        if (i >= self.mSize) {
            throw std::out_of_range("SmallVector::at: index out of range");
        }
        return self.data()[i];
    }

    /**
     * @brief Returns a reference to the first element.
     *
     * Behavior is undefined if the SmallVector is empty.
     *
     * @return A reference to the first element.
     */
    decltype(auto) front(this auto&& self) noexcept
    {
        assert(self.mSize > 0);
        return self.data()[0];
    }

    /**
     * @brief Returns a reference to the last element.
     *
     * Behavior is undefined if the SmallVector is empty.
     *
     * @return A reference to the last element.
     */
    decltype(auto) back(this auto&& self) noexcept
    {
        assert(self.mSize > 0);
        return self.data()[self.mSize - 1];
    }

    /**
     * @brief Returns a pointer to the underlying contiguous element storage.
     *
     * The range `[data(), data() + size())` is always valid, even when empty.
     *
     * @return A pointer to the underlying contiguous storage.
     */
    auto data(this auto&& self) noexcept
    {
        return static_cast<SelfPtr<decltype(self)>>(
            self.mIsHeap ? self.mStorage.heap.ptr : self.mStorage.inlineBuf);
    }

    /**
     * @brief Returns a reference to the element at position `i` (unchecked).
     *
     * @param[in] i: The position of the element (`i < size()`).
     * @return A reference to the requested element.
     */
    decltype(auto) operator[](this auto&& self, std::size_t i) noexcept
    {
        assert(i < self.mSize);
        return self.data()[i];
    }

    /* Modifiers */

    /**
     * @brief Removes all elements without releasing allocated capacity.
     */
    void clear() noexcept
    {
        if constexpr (std::is_trivially_destructible_v<T>) {
            mSize = 0;
        }
        else if (mSize > 0) {
            destroyRange(data(), mSize);
            mSize = 0;
        }
    }

    /**
     * @brief Replaces the contents with elements from the range `[first,
     * last)`.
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
                static_cast<std::size_t>(std::ranges::distance(first, last));
            if (count > capacity()) {
                allocateAndInstallHeap(count, count, [first, count](T* dst) {
                    constructFromRange(first, count, dst);
                });
                return;
            }
            clear();
            if (count > 0) {
                constructFromRange(first, count, data());
                mSize = count;
            }
        }
        else {
            clear();
            for (; first != last; ++first) {
                emplaceBack(*first);
            }
        }
    }

    /**
     * @brief Sets all currently stored elements to `value`.
     *
     * @param[in] value: The value to fill the SmallVector with.
     */
    void fill(const T& value)
    {
        if (mSize > 0) {
            std::fill_n(data(), mSize, value);
        }
    }

    /**
     * @brief Resizes the SmallVector to contain `count` elements.
     *
     * If `count > size()`, newly appended elements are default-inserted.
     *
     * @param[in] count: The new size of the SmallVector.
     */
    void resize(std::size_t count)
    {
        resizeImpl(count, [](T* dst, std::size_t n) {
            std::uninitialized_value_construct_n(dst, n);
        });
    }

    /**
     * @brief Resizes the SmallVector to contain `count` elements.
     *
     * If `count > size()`, newly appended elements are initialized as copies of
     * `value`.
     *
     * @param[in] count: The new size of the SmallVector.
     * @param[in] value: The value to copy into newly appended elements.
     */
    void resize(std::size_t count, const T& value)
    {
        resizeImpl(count, [&value](T* dst, std::size_t n) {
            std::uninitialized_fill_n(dst, n, value);
        });
    }

    /**
     * @brief Appends a default-constructed element to the end of the
     * SmallVector.
     */
    void pushBack() { emplaceBack(); }

    /**
     * @brief Appends a copy of `value` to the end of the SmallVector.
     *
     * @param[in] value: The value to append.
     */
    void pushBack(const T& value) { emplaceBack(value); }

    /**
     * @brief Moves `value` to the end of the SmallVector.
     *
     * @param[in] value: The value to move-append.
     */
    void pushBack(T&& value) { emplaceBack(std::move(value)); }

    /**
     * @brief Constructs an element in-place at the end of the SmallVector.
     *
     * @tparam Args: Constructor argument types for `T`.
     * @param[in] args: Arguments forwarded to `T`'s constructor.
     * @return Reference to the newly constructed element.
     */
    template<typename... Args>
    Reference emplaceBack(Args&&... args)
    {
        const std::size_t oldSize = mSize;
        if (oldSize < capacity()) [[likely]] {
            T* res = std::construct_at(
                data() + oldSize, std::forward<Args>(args)...);
            mSize = oldSize + 1;
            return *res;
        }
        return emplaceBackSlow(std::forward<Args>(args)...);
    }

    /**
     * @brief Removes the last element from the SmallVector.
     */
    void popBack() noexcept
    {
        assert(mSize > 0);
        destroyRange(data() + (mSize - 1), 1);
        mSize = mSize - 1;
    }

    /**
     * @brief Inserts a default-constructed element at position `i`.
     *
     * @param[in] i: The index at which to insert (`i <= size()`).
     */
    void insert(std::size_t i) { emplace(i); }

    /**
     * @brief Inserts a copy of `value` at position `i`.
     *
     * @param[in] i: The index at which to insert (`i <= size()`).
     * @param[in] value: The value to insert.
     */
    void insert(std::size_t i, const T& value) { emplace(i, value); }

    /**
     * @brief Moves `value` into position `i`.
     *
     * @param[in] i: The index at which to insert (`i <= size()`).
     * @param[in] value: The value to move-insert.
     */
    void insert(std::size_t i, T&& value) { emplace(i, std::move(value)); }

    /**
     * @brief Constructs an element in-place at position `i`.
     *
     * @tparam Args: Constructor argument types for `T`.
     * @param[in] i: The index at which to construct (`i <= size()`).
     * @param[in] args: Arguments forwarded to `T`'s constructor.
     * @return Reference to the newly constructed element.
     */
    template<typename... Args>
    Reference emplace(std::size_t i, Args&&... args)
    {
        const std::size_t oldSize = mSize;
        assert(i <= oldSize);

        if (oldSize < capacity()) {
            if (i == oldSize) {
                T* res = std::construct_at(
                    data() + oldSize, std::forward<Args>(args)...);
                mSize = oldSize + 1;
                return *res;
            }
            // Construct tmp first in case args alias an element in [i,
            // oldSize).
            T  tmp(std::forward<Args>(args)...);
            T* base = data();
            std::construct_at(base + oldSize, std::move(base[oldSize - 1]));
            mSize = oldSize + 1;
            std::move_backward(base + i, base + oldSize - 1, base + oldSize);
            base[i] = std::move(tmp);
            return base[i];
        }

        const std::size_t newCap = grownCapacity(capacity(), oldSize + 1);
        allocateAndInstallHeap(newCap, oldSize + 1, [&](T* dst) {
            // Construct new element first so args may alias *this.
            std::construct_at(dst + i, std::forward<Args>(args)...);
            std::size_t preOk = 0;
            try {
                T* oldPtr = data();
                relocateElements(oldPtr, std::min(i, newCap), dst);
                preOk = i;
                relocateElements(
                    oldPtr + i,
                    std::min(oldSize - i, newCap - i - 1),
                    dst + i + 1);
            }
            catch (...) {
                if (preOk > 0) {
                    destroyRange(dst, preOk);
                }
                destroyRange(dst + i, 1);
                throw;
            }
        });
        return mStorage.heap.ptr[i];
    }

    /**
     * @brief Removes the element at position `i`.
     *
     * @param[in] i: The index of the element to remove (`i < size()`).
     */
    void erase(std::size_t i)
    {
        assert(i < mSize);
        T* base = data();
        if (i + 1 < mSize) {
            std::move(base + i + 1, base + mSize, base + i);
        }
        destroyRange(base + (mSize - 1), 1);
        mSize = mSize - 1;
    }

    /**
     * @brief Swaps the contents of this SmallVector with `other`.
     *
     * Takes O(1) time if both containers are on the heap, and O(max(size()))
     * element moves/swaps if at least one container is stored inline.
     *
     * @param[in,out] other: The SmallVector to swap with.
     */
    void swap(SmallVector& other) noexcept(
        std::is_nothrow_move_constructible_v<T> &&
        std::is_nothrow_swappable_v<T>)
    {
        if (this == &other) {
            return;
        }

        if (mIsHeap && other.mIsHeap) {
            std::swap(mStorage.heap, other.mStorage.heap);
            const std::size_t tmpSize = mSize;
            mSize                     = other.mSize;
            other.mSize               = tmpSize;
        }
        else if (!mIsHeap && !other.mIsHeap) {
            swapInlineWithInline(*this, other);
        }
        else if (!mIsHeap && other.mIsHeap) {
            swapInlineWithHeap(*this, other);
        }
        else {
            swapInlineWithHeap(other, *this);
        }
    }

    /**
     * @brief Swaps two SmallVector instances.
     *
     * @param[in,out] a: The first SmallVector.
     * @param[in,out] b: The second SmallVector.
     */
    friend void swap(SmallVector& a, SmallVector& b) noexcept(
        noexcept(a.swap(b)))
    {
        a.swap(b);
    }

    /* Iterators */

    /**
     * @brief Returns an iterator pointing to the beginning of the SmallVector.
     */
    auto begin(this auto&& self) noexcept { return self.data(); }

    /**
     * @brief Returns an iterator pointing to the end of the SmallVector.
     */
    auto end(this auto&& self) noexcept { return self.data() + self.mSize; }

    /* Serialization */

    /**
     * @brief Serializes the SmallVector to a binary output stream.
     *
     * @param[out] os: Output stream.
     */
    void serialize(std::ostream& os) const requires CanSerialize<T>
    {
        const std::size_t count = mSize;
        vcl::serialize(os, count);
        for (const T& e : *this) {
            vcl::serialize(os, e);
        }
    }

    /**
     * @brief Deserializes the SmallVector from a binary input stream.
     *
     * @param[in] is: Input stream.
     */
    void deserialize(std::istream& is)
        requires (CanDeserialize<T> && std::default_initializable<T>)
    {
        std::size_t count = 0;
        vcl::deserialize(is, count);
        resize(count);
        for (T& e : *this) {
            vcl::deserialize(is, e);
        }
    }

    /* Comparisons */

    /**
     * @brief Checks element-wise equality with `other`.
     */
    bool operator==(const SmallVector& other) const
        requires std::equality_comparable<T>
    {
        return mSize == other.mSize &&
               std::equal(begin(), end(), other.begin());
    }

    /**
     * @brief Performs lexicographical three-way comparison with `other`.
     */
    auto operator<=>(const SmallVector& other) const
        requires std::three_way_comparable<T>
    {
        return std::lexicographical_compare_three_way(
            begin(), end(), other.begin(), other.end());
    }

private:
    static constexpr std::size_t maxSize() noexcept
    {
        constexpr std::size_t BIT_MAX =
            (std::size_t(1) << SIZE_BITS) - std::size_t(1);
        constexpr std::size_t DIFF_MAX =
            static_cast<std::size_t>(
                std::numeric_limits<std::ptrdiff_t>::max()) /
            sizeof(T);
        return std::min(BIT_MAX, DIFF_MAX);
    }

    static constexpr std::size_t grownCapacity(
        std::size_t currentCap,
        std::size_t minCap) noexcept
    {
        constexpr std::size_t MAX_S = maxSize();
        if (currentCap > MAX_S / 2) {
            return minCap;
        }
        return std::max(minCap, currentCap * 2);
    }

    static T* allocateHeap(std::size_t n)
    {
        if (n > maxSize()) {
            throw std::length_error(
                "SmallVector: requested capacity exceeds maximum size");
        }
        return std::allocator<T> {}.allocate(n);
    }

    static void deallocateHeap(T* ptr, std::size_t n) noexcept
    {
        if (ptr != nullptr) {
            std::allocator<T> {}.deallocate(ptr, n);
        }
    }

    static void destroyRange(T* ptr, std::size_t count) noexcept
    {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            std::destroy_n(ptr, count);
        }
    }

    static void relocateElements(T* src, std::size_t count, T* dst) noexcept(
        std::is_nothrow_move_constructible_v<T>)
    {
        if (count == 0) {
            return;
        }
        if constexpr (std::is_trivially_copyable_v<T>) {
            std::memcpy(dst, src, count * sizeof(T));
        }
        else if constexpr (std::is_nothrow_move_constructible_v<T>) {
            for (std::size_t i = 0; i < count; ++i) {
                std::construct_at(dst + i, std::move(src[i]));
            }
        }
        else {
            constexpr bool USE_MOVE    = !std::is_copy_constructible_v<T>;
            std::size_t    constructed = 0;
            try {
                for (; constructed < count; ++constructed) {
                    if constexpr (USE_MOVE) {
                        std::construct_at(
                            dst + constructed, std::move(src[constructed]));
                    }
                    else {
                        std::construct_at(dst + constructed, src[constructed]);
                    }
                }
            }
            catch (...) {
                destroyRange(dst, constructed);
                throw;
            }
        }
    }

    template<std::input_iterator InputIt>
    static void constructFromRange(InputIt first, std::size_t count, T* dst)
    {
        if constexpr (
            std::is_trivially_copyable_v<T> && std::is_pointer_v<InputIt> &&
            !std::is_volatile_v<std::remove_pointer_t<InputIt>> &&
            std::same_as<std::remove_cv_t<std::remove_pointer_t<InputIt>>, T>) {
            if (count > 0) {
                std::memcpy(dst, first, count * sizeof(T));
            }
        }
        else {
            std::size_t constructed = 0;
            try {
                for (; constructed < count; ++constructed, ++first) {
                    std::construct_at(dst + constructed, *first);
                }
            }
            catch (...) {
                destroyRange(dst, constructed);
                throw;
            }
        }
    }

    // Precondition: mSize == 0 && mIsHeap == 0
    void initStorage(std::size_t count, auto&& initFn)
    {
        if (count == 0) {
            return;
        }
        T* dst = mStorage.inlineBuf;
        if (count > INLINE_CAPACITY) {
            dst = allocateHeap(count);
            std::construct_at(&mStorage.heap, HeapStorage {dst, count});
            mIsHeap = 1;
        }
        try {
            initFn(dst);
        }
        catch (...) {
            if (mIsHeap) {
                deallocateHeap(mStorage.heap.ptr, mStorage.heap.cap);
                mIsHeap = 0;
            }
            throw;
        }
        mSize = count;
    }

    void destroyAndFree() noexcept
    {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            if (mSize > 0) {
                destroyRange(data(), mSize);
            }
        }
        if (mIsHeap) {
            deallocateHeap(mStorage.heap.ptr, mStorage.heap.cap);
            mIsHeap = 0;
        }
        mSize = 0;
    }

    template<typename... Args>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#elif defined(_MSC_VER)
    __declspec(noinline)
#endif
    Reference
    emplaceBackSlow(Args&&... args)
    {
        const std::size_t oldSize = mSize;
        const std::size_t newCap  = grownCapacity(capacity(), oldSize + 1);
        allocateAndInstallHeap(newCap, oldSize + 1, [&](T* dst) {
            // Construct new element first so args may alias *this.
            std::construct_at(dst + oldSize, std::forward<Args>(args)...);
            try {
                relocateElements(data(), std::min(oldSize, newCap), dst);
            }
            catch (...) {
                destroyRange(dst + oldSize, 1);
                throw;
            }
        });
        return mStorage.heap.ptr[oldSize];
    }

    void allocateAndInstallHeap(
        std::size_t newCap,
        std::size_t newSize,
        auto&&      initFn)
    {
        T* newPtr = allocateHeap(newCap);
        try {
            initFn(newPtr);
        }
        catch (...) {
            deallocateHeap(newPtr, newCap);
            throw;
        }
        destroyAndFree();
        std::construct_at(&mStorage.heap, HeapStorage {newPtr, newCap});
        mSize   = newSize;
        mIsHeap = 1;
    }

    void resizeImpl(std::size_t count, auto&& initTailFn)
    {
        const std::size_t oldSize = mSize;
        if (count < oldSize) {
            destroyRange(data() + count, oldSize - count);
            mSize = count;
            return;
        }
        if (count == oldSize) {
            return;
        }
        const std::size_t toAdd = count - oldSize;
        if (count > capacity()) {
            const std::size_t newCap = grownCapacity(capacity(), count);
            allocateAndInstallHeap(newCap, count, [&](T* dst) {
                // Initialize new tail first so value may alias *this.
                initTailFn(dst + oldSize, toAdd);
                try {
                    relocateElements(data(), std::min(oldSize, newCap), dst);
                }
                catch (...) {
                    destroyRange(dst + oldSize, toAdd);
                    throw;
                }
            });
        }
        else {
            initTailFn(data() + oldSize, toAdd);
            mSize = count;
        }
    }

    void reallocateToHeap(std::size_t newCap)
    {
        assert(newCap > INLINE_CAPACITY && newCap >= mSize);
        const std::size_t count = std::min<std::size_t>(mSize, newCap);
        allocateAndInstallHeap(newCap, count, [this, count](T* dst) {
            relocateElements(data(), count, dst);
        });
    }

    static void swapInlineWithInline(SmallVector& a, SmallVector& b) noexcept(
        std::is_nothrow_move_constructible_v<T> &&
        std::is_nothrow_swappable_v<T>)
    {
        using std::swap;

        if (a.mSize < b.mSize) {
            swapInlineWithInline(b, a);
            return;
        }

        const std::size_t aSize =
            std::min<std::size_t>(a.mSize, INLINE_CAPACITY);
        const std::size_t bSize =
            std::min<std::size_t>(b.mSize, INLINE_CAPACITY);
        const std::size_t extra = aSize - bSize;

        T* aBuf = a.mStorage.inlineBuf;
        T* bBuf = b.mStorage.inlineBuf;

        for (std::size_t i = 0; i < bSize; ++i) {
            swap(aBuf[i], bBuf[i]);
        }

        if (extra > 0) {
            relocateElements(aBuf + bSize, extra, bBuf + bSize);
            destroyRange(aBuf + bSize, extra);
        }

        a.mSize = bSize;
        b.mSize = aSize;
    }

    // Precondition: !inl.mIsHeap && hp.mIsHeap
    static void swapInlineWithHeap(SmallVector& inl, SmallVector& hp) noexcept(
        std::is_nothrow_move_constructible_v<T>)
    {
        const HeapStorage savedHeap = hp.mStorage.heap;
        const std::size_t hpSize    = hp.mSize;
        const std::size_t inlSize =
            std::min<std::size_t>(inl.mSize, INLINE_CAPACITY);

        if (inlSize > 0) {
            if constexpr (std::is_nothrow_move_constructible_v<T>) {
                relocateElements(
                    inl.mStorage.inlineBuf, inlSize, hp.mStorage.inlineBuf);
            }
            else {
                try {
                    relocateElements(
                        inl.mStorage.inlineBuf, inlSize, hp.mStorage.inlineBuf);
                }
                catch (...) {
                    std::construct_at(&hp.mStorage.heap, savedHeap);
                    throw;
                }
            }
            destroyRange(inl.mStorage.inlineBuf, inlSize);
        }

        std::construct_at(&inl.mStorage.heap, savedHeap);
        inl.mSize   = hpSize;
        inl.mIsHeap = 1;

        hp.mSize   = inlSize;
        hp.mIsHeap = 0;
    }
};

} // namespace vcl

#endif // VCL_SPACE_CORE_VECTOR_SMALL_VECTOR_H
