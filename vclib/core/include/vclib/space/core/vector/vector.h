// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_VECTOR_VECTOR_H
#define VCL_SPACE_CORE_VECTOR_VECTOR_H

#include "small_vector.h"

#include <vclib/base.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace vcl {

/**
 * @brief The Vector class is a generic container of objects of type `T`, that
 * could have fixed or dynamic size, depending on the templated size `N`.
 *
 * The Vector class is a container that can hold objects of type `T`. The size
 * of the container can be either fixed or dynamic, depending on the value of
 * the template parameter `N`. If `N` is greater than or equal to zero, the
 * container will have a fixed size of N elements, and it will use an array to
 * store the elements. If `N` is less than zero, the container will have a
 * dynamic size, and it will use a vector to store the elements. The Vector
 * class provides several member functions to manipulate the elements of the
 * container, such as getting and setting individual elements, filling the
 * container with a value, checking if the container contains a certain element,
 * and finding the index of a certain element.
 *
 * @tparam T: the type of the objects stored in the container.
 * @tparam N: the size of the container. If `N` is greater than or equal to
 * zero, the container will have a fixed size of `N` elements, and it will use
 * an array to store the elements. If `N` is less than zero, the container will
 * have a dynamic size, and it will use either `std::vector` (when
 * `SMALL_SIZE == 0`) or `vcl::SmallVector<T, SMALL_SIZE>` (when
 * `SMALL_SIZE > 0`) to store the elements.
 * @tparam SMALL_SIZE: optional minimum inline capacity for dynamic vectors
 * (`N < 0`). When `0` (default), dynamic storage uses `std::vector<T>`. When
 * greater than `0`, dynamic storage uses `vcl::SmallVector<T, SMALL_SIZE>`.
 * Ignored when `N >= 0`.
 *
 * @ingroup space_core
 */
template<typename T, int N, std::size_t SMALL_SIZE = 0>
class Vector
{
    // if we use dynamic storage, the size of the array will be 0
    // actually the array will never be used and will not use memory, it's just
    // for declaration
    static constexpr int ARRAY_SIZE = N >= 0 ? N : 0;

    static constexpr bool USE_SMALL_VECTOR = (N < 0 && SMALL_SIZE > 0);

    // dummy size 1 when SmallVector is not selected, just to keep the
    // template argument valid inside std::conditional_t
    static constexpr std::size_t SMALL_CAP = USE_SMALL_VECTOR ? SMALL_SIZE : 1;

    // the Container type will be std::array, SmallVector, or std::vector
    using Container = std::conditional_t<
        (N >= 0),
        std::array<T, ARRAY_SIZE>,
        std::conditional_t<
            USE_SMALL_VECTOR,
            SmallVector<T, SMALL_CAP>,
            std::vector<T>>>;

protected:
    Container mContainer;

public:
    /** @brief The type of the elements stored in the Vector. */
    using ValueType = std::ranges::range_value_t<Container>;

    /**
     * @brief A const reference to the type of the elements stored in the
     * Vector.
     */
    using ConstReference = std::ranges::range_reference_t<const Container>;

    /** @brief A reference to the type of the elements stored in the Vector. */
    using Reference = std::ranges::range_reference_t<Container>;

    /**
     * @brief A const pointer to the type of the elements stored in the Vector.
     */
    using ConstPointer = const T*;

    /** @brief A pointer to the type of the elements stored in the Vector. */
    using Pointer = T*;

    /** @brief An iterator to the elements of the Vector. */
    using Iterator = std::ranges::iterator_t<Container>;

    /** @brief A const iterator to the elements of the Vector. */
    using ConstIterator = std::ranges::iterator_t<const Container>;

    /**
     * @brief Size of the vector at compile time. It will be -1 if the Vector
     * has dynamic size.
     */
    static const int SIZE = N;

    /**
     * @brief Creates an empty Vector object.
     *
     * If the container is dynamic, its size is 0. When the container is static,
     * the size is N and its elements are initialized with their empty
     * constructor.
     */
    Vector() = default;

    /**
     * @brief Creates a Vector object with the specified size.
     *
     * If the container is dynamic, its size is set to `size`.
     * When the container is static, the given size must be equal to N.
     * The elements are initialized with their empty constructor if the argument
     * `value` is not specified. Otherwise, the elements are initialized with
     * the given value.
     *
     * @throws WrongSizeException if the given size is not equal to N and the
     * container is static.
     *
     * @param[in] size: the size of the container.
     * @param[in] value: the value to initialize the elements with.
     */
    Vector(std::size_t size, const T& value = T())
    {
        if constexpr (N >= 0) {
            if (size != static_cast<std::size_t>(N)) {
                throw WrongSizeException(
                    "Vector must have " + std::to_string(N) + " size.");
            }
            fill(value);
        }
        else {
            mContainer.resize(size, value);
        }
    }

    /**
     * @brief Constructs the container with the contents of the range [first,
     * last).
     *
     * If the container is dynamic, the size of the container is determined by
     * the number of elements in the range [first, last). If the container is
     * static, the elements are initialized with the contents of the first N
     * elements of the range [first, last). If the range contains less than N
     * elements, the remaining elements are initialized with their empty
     * constructor.
     *
     * @tparam ItType: The type of the iterators used to access the elements in
     * the range.
     *
     * @param[in] first: The beginning of the range.
     * @param[in] last: The end of the range.
     */
    template<typename ItType>
    Vector(ItType first, ItType last)
    {
        set(View(first, last));
    }

    /**
     * @brief Constructs the container with the contents of the range rng.
     *
     * If the container is dynamic, the size of the container is determined by
     * the number of elements in the input range. If the container is static,
     * the elements are initialized with the contents of the first N elements of
     * the range. If the range contains less than N elements, the remaining
     * elements are initialized with their empty constructor.
     *
     * @tparam RangeType: The type of the range used to access the elements in
     * the range. It must satisfy the vcl::Range concept.
     *
     * @param[in] rng: a range of T elements.
     */
    template<Range RangeType>
    Vector(RangeType&& rng)
    {
        set(rng);
    }

    /**
     * @brief Constructs the container with the contents of the initializer list
     * `list`.
     *
     * If the container is dynamic, the size of the container is determined by
     * the number of elements in the initializer list `list`. If the container
     * is static, the elements are initialized with the contents of the first N
     * elements of the initializer list `list`. If the initializer list contains
     * less than N elements, the remaining elements are initialized with their
     * empty constructor.
     *
     * @param[in] list: The initializer list to initialize the elements of the
     * container with.
     */
    explicit Vector(std::initializer_list<T> list)
    {
        set(View(std::begin(list), std::end(list)));
    }

    /**
     * @brief Returns the size of the container.
     *
     * If the container is static, the size is N. If the container is dynamic,
     * the size is determined by the number of elements currently stored.
     *
     * @return The size of the container.
     */
    std::size_t size() const
    {
        if constexpr (N >= 0) {
            return N;
        }
        else {
            return mContainer.size();
        }
    }

    /**
     * @brief Access the specified element with bounds checking.
     *
     * Returns a reference to the element at position `i` in the Vector, with
     * bounds checking. If `i` is not within the range of valid indices for the
     * Vector, an `std::out_of_range` exception is thrown.
     *
     * @param[in] i: The position of the element.
     * @return A reference to the element at position `i`.
     *
     * @throws std::out_of_range If `i` is not within the range of valid indices
     * for the Vector.
     */
    decltype(auto) at(this auto&& self, std::size_t i)
    {
        return self.mContainer.at(i);
    }

    /**
     * @brief Access the specified element, computing first the module of the
     * position w.r.t. the size of the container.
     *
     * Takes into account negative indices: atMod(-1) will access to the last
     * element of the container.
     *
     * @param[in] i: The position of the element.
     * @return A reference to the element at position i % size().
     */
    decltype(auto) atMod(this auto&& self, std::ptrdiff_t i)
    {
        assert(!self.empty());
        std::ptrdiff_t n = static_cast<std::ptrdiff_t>(self.size());
        return self.mContainer[static_cast<std::size_t>(((i % n) + n) % n)];
    }

    /**
     * @brief Access the first element of the Vector.
     *
     * Returns a reference to the first element of the Vector. If  the Vector is
     * empty, the behavior is undefined.
     *
     * @return A reference to the first element.
     */
    decltype(auto) front(this auto&& self) { return self.mContainer.front(); }

    /**
     * @brief Access the last element of the Vector.
     *
     * Returns a reference to the last element of the Vector. If the Vector is
     * empty, the behavior is undefined.
     *
     * @return A reference to the last element.
     */
    decltype(auto) back(this auto&& self) { return self.mContainer.back(); }

    /**
     * @brief Returns a pointer to the underlying array serving as element
     * storage. The pointer is such that range [data(), data() + size()) is
     * always a valid range, even if the container is empty (data() is not
     * dereferenceable in that case).
     *
     * @return A pointer to the underlying element storage. For non-empty
     * containers, the returned pointer compares equal to the address of the
     * first element.
     */
    decltype(auto) data(this auto&& self) { return self.mContainer.data(); }

    /**
     * @brief Set the value of the element at the specified position.
     *
     * Sets the value of the element at position `i` in the Vector to the
     * specified value `e`.
     *
     * @param[in] i: The position of the element.
     * @param[in] e: The new value of the element.
     */
    void set(std::size_t i, const T& e)
    {
        assert(i < size());
        mContainer[i] = e;
    }

    /**
     * @brief Set the value of the element at the specified position.
     *
     * Sets the value of the element at position `i` in the Vector by moving the
     * specified value `e`.
     *
     * @param[in] i: The position of the element.
     * @param[in] e: The new value of the element.
     */
    void set(std::size_t i, T&& e)
    {
        assert(i < size());
        mContainer[i] = std::move(e);
    }

    /**
     * @brief Set the value of the element at the specified position.
     *
     * Sets the value of the element at position `it` in the Vector to the
     * specified value `e`.
     *
     * @param[in] it: The iterator pointing to the position of the element.
     * @param[in] e: The new value of the element.
     */
    void set(ConstIterator it, const T& e)
    {
        assert(it < end());
        mContainer[static_cast<std::size_t>(it - begin())] = e;
    }

    /**
     * @brief Set the value of the element at the specified position.
     *
     * Sets the value of the element at position `it` in the Vector by moving
     * the specified value `e`.
     *
     * @param[in] it: The iterator pointing to the position of the element.
     * @param[in] e: The new value of the element.
     */
    void set(ConstIterator it, T&& e)
    {
        assert(it < end());
        mContainer[static_cast<std::size_t>(it - begin())] = std::move(e);
    }

    /**
     * @brief Set the elements of the Vector using the values from a range.
     *
     * Sets the elements of the Vector to the values from the range `r`. If the
     * size of the Vector is known at compile-time and is not negative, the
     * first N elements from the range `r` (or all of them, if they are less
     * than N) are copied into the Vector using `std::copy_n()`. If the size of
     * the Vector is negative or not known at compile-time, the elements of the
     * Vector are replaced by the ones of the range `r`.
     *
     * The range `r` can be a view of this Vector.
     *
     * @tparam Rng: The type of the range, it must satisfy the Range concept and
     * the value type of the range must be convertible to T.
     *
     * @param[in] r: The range of values to set the elements of the Vector to.
     */
    template<Range Rng>
    void set(Rng&& r) requires InputRange<Rng, T>
    {
        // r can be a view of mContainer: do not write there while reading r
        if constexpr (N >= 0) {
            Container   c {};
            std::size_t n = std::min(
                static_cast<std::size_t>(N),
                static_cast<std::size_t>(
                    std::distance(std::ranges::begin(r), std::ranges::end(r))));
            auto last = std::copy_n(std::ranges::begin(r), n, c.begin());
            std::move(c.begin(), last, mContainer.begin());
        }
        else {
            mContainer = Container(std::ranges::begin(r), std::ranges::end(r));
        }
    }

    /**
     * @brief Fill all elements of the Vector with the specified value.
     *
     * Sets all elements of the Vector to the value specified by `e`, using the
     * `std::fill()` algorithm.
     *
     * @param[in] e: The value to fill the Vector with.
     */
    void fill(const T& e)
    {
        std::fill(mContainer.begin(), mContainer.end(), e);
    }

    /**
     * @brief Check if the Vector contains the specified element.
     *
     * Checks if the Vector contains the element specified by `e`, using the
     * `std::find()` algorithm.
     *
     * @param[in] e: The element to search for in the Vector.
     * @return `true` if the element is found in the Vector, `false` otherwise.
     */
    bool contains(const MakeConstPointerT<T>& e) const
    {
        return std::find(mContainer.begin(), mContainer.end(), e) !=
               mContainer.end();
    }

    /**
     * @brief Find the first occurrence of the specified element in the Vector.
     *
     * Finds the first occurrence of the element specified by `e` in the Vector,
     * using the `std::find()` algorithm.
     *
     * @param[in] e: The element to search for in the Vector.
     * @return An iterator to the first occurrence of the element in the Vector,
     * or `end()` if the element is not found.
     */
    auto find(this auto&& self, const MakeConstPointerT<T>& e)
    {
        return std::find(self.mContainer.begin(), self.mContainer.end(), e);
    }

    /**
     * @brief Get the index of the first occurrence of the specified element in
     * the Vector.
     *
     * Finds the first occurrence of the element specified by `e` in the Vector,
     * using the `std::find()` algorithm, and returns its index. If the element
     * is not found in the Vector, the member function returns
     * `NULL_INDEX<std::size_t>`.
     *
     * @param[in] e: The element to search for in the Vector.
     * @return The index of the first occurrence of the element in the Vector,
     * or `NULL_INDEX<std::size_t>` if the element is not found.
     */
    std::size_t indexOf(const MakeConstPointerT<T>& e) const
    {
        auto it = find(e);
        if (it == end())
            return NULL_INDEX<std::size_t>;
        else
            return static_cast<std::size_t>(it - begin());
    }

    /**
     * @brief Swaps the contents of the container with those of other.
     * @param[in] other: Another Vector container of the same type.
     */
    void swap(Vector& other) noexcept(
        noexcept(mContainer.swap(other.mContainer)))
    {
        mContainer.swap(other.mContainer);
    }

    /**
     * Specializes the swap function to allow the swapping of two Vector
     * objects.
     *
     * Swaps the content of the two Vector objects. Calls `a.swap(b)`.
     * @param[in] a: The first Vector object.
     * @param[in] b: The second Vector object.
     */
    friend void swap(Vector& a, Vector& b) noexcept(noexcept(a.swap(b)))
    {
        a.swap(b);
    }

    /* Member functions specific for dynamic vector */

    /**
     * @brief Resize the Vector to the specified size.
     *
     * Resizes the Vector to the specified size `n` by resizing the underlying
     * dynamic container. This member function is only available if the size of
     * the Vector is not known at compile-time, as specified by the concept
     * requirement `requires (N < 0)`.
     *
     * @param[in] n: The new size of the Vector.
     * @param[in] v: The value to use to fill the new elements of the Vector.
     */
    void resize(std::size_t n, const T& v = T()) requires (N < 0)
    {
        mContainer.resize(n, v);
    }

    /**
     * @brief Add a default-constructed element to the end of the Vector.
     *
     * Appends a new element to the end of the Vector. This member function is
     * only available if the size of the Vector is not known at compile-time, as
     * specified by the concept requirement `requires (N < 0)`.
     */
    void pushBack() requires (N < 0)
    {
        if constexpr (USE_SMALL_VECTOR)
            mContainer.pushBack();
        else
            mContainer.emplace_back();
    }

    /**
     * @brief Add an element to the end of the Vector.
     *
     * Adds the element `v` to the end of the Vector. This member function is
     * only available if the size of the Vector is not known at compile-time, as
     * specified by the concept requirement `requires (N < 0)`.
     *
     * @param[in] v: The value to add to the end of the Vector.
     */
    void pushBack(const T& v) requires (N < 0)
    {
        if constexpr (USE_SMALL_VECTOR)
            mContainer.pushBack(v);
        else
            mContainer.push_back(v);
    }

    /**
     * @brief Add an element to the end of the Vector.
     *
     * Moves the element `v` to the end of the Vector. This member function is
     * only available if the size of the Vector is not known at compile-time, as
     * specified by the concept requirement `requires (N < 0)`.
     *
     * @param[in] v: The value to add to the end of the Vector.
     */
    void pushBack(T&& v) requires (N < 0)
    {
        if constexpr (USE_SMALL_VECTOR)
            mContainer.pushBack(std::move(v));
        else
            mContainer.push_back(std::move(v));
    }

    /**
     * @brief Insert a default-constructed element at the specified position in
     * the Vector.
     *
     * Inserts a new element at the position specified by `i` in the Vector.
     * This member function is only available if the size of the Vector is not
     * known at compile-time, as specified by the concept requirement `requires
     * (N < 0)`.
     *
     * @param[in] i: The index at which to insert the element.
     */
    void insert(std::size_t i) requires (N < 0)
    {
        assert(i < size() + 1);
        if constexpr (USE_SMALL_VECTOR)
            mContainer.insert(i);
        else
            mContainer.emplace(
                mContainer.begin() + static_cast<std::ptrdiff_t>(i));
    }

    /**
     * @brief Insert an element at the specified position in the Vector.
     *
     * Inserts the element `v` at the position specified by `i` in the Vector.
     * This member function is only available if the size of the Vector is not
     * known at compile-time, as specified by the concept requirement `requires
     * (N < 0)`.
     *
     * @param[in] i: The index at which to insert the element.
     * @param[in] v: The value to insert into the Vector.
     */
    void insert(std::size_t i, const T& v) requires (N < 0)
    {
        assert(i < size() + 1);
        if constexpr (USE_SMALL_VECTOR)
            mContainer.insert(i, v);
        else
            mContainer.insert(
                mContainer.begin() + static_cast<std::ptrdiff_t>(i), v);
    }

    /**
     * @brief Insert an element at the specified position in the Vector.
     *
     * Inserts the element `v` at the position specified by `i` in the Vector.
     * This member function is only available if the size of the Vector is not
     * known at compile-time, as specified by the concept requirement `requires
     * (N < 0)`.
     *
     * @param[in] i: The index at which to insert the element.
     * @param[in] v: The value to insert into the Vector.
     */
    void insert(std::size_t i, T&& v) requires (N < 0)
    {
        assert(i < size() + 1);
        if constexpr (USE_SMALL_VECTOR)
            mContainer.insert(i, std::move(v));
        else
            mContainer.insert(
                mContainer.begin() + static_cast<std::ptrdiff_t>(i),
                std::move(v));
    }

    /**
     * @brief Insert an element at the specified position in the Vector.
     *
     * Inserts the newly constructed element with the args at the position
     * specified by `i` in the Vector. This member function is only available
     * if the size of the Vector is not known at compile-time, as specified by
     * the concept requirement `requires (N < 0)`.
     *
     * @param[in] i: The index at which to insert the element.
     * @param[in] args: Arguments to forward to the constructor of the element.
     */
    template<typename... Args>
    void emplace(std::size_t i, Args&&... args) requires (N < 0)
    {
        assert(i < size() + 1);
        if constexpr (USE_SMALL_VECTOR)
            mContainer.emplace(i, std::forward<Args>(args)...);
        else
            mContainer.emplace(
                mContainer.begin() + static_cast<std::ptrdiff_t>(i),
                std::forward<Args>(args)...);
    }

    /**
     * @brief Returns whether the vector is empty (i.e. whether its size is 0).
     *
     * @return `true` if the container size is 0, `false` otherwise.
     */
    bool empty() const noexcept { return mContainer.empty(); }

    /**
     * @brief Remove the element at the specified index from the Vector.
     *
     * Removes the element at the position specified by `i` in the Vector. This
     * member function is only available if the size of the Vector is not known
     * at compile-time, as specified by the concept requirement `requires (N <
     * 0)`.
     *
     * @param[in] i: The index of the element to remove from the Vector.
     */
    void erase(std::size_t i) requires (N < 0)
    {
        assert(i < size());
        if constexpr (USE_SMALL_VECTOR)
            mContainer.erase(i);
        else
            mContainer.erase(
                mContainer.begin() + static_cast<std::ptrdiff_t>(i));
    }

    /**
     * @brief Remove all elements from the Vector.
     *
     * Removes all elements from the Vector by calling the `clear()` member
     * function of the underlying `std::vector`. This member function is only
     * available if the size of the Vector is not known at compile-time, as
     * specified by the concept requirement `requires (N < 0)`.
     */
    void clear() requires (N < 0) { mContainer.clear(); }

    void serialize(std::ostream& os) const { vcl::serialize(os, mContainer); }

    void deserialize(std::istream& is) { vcl::deserialize(is, mContainer); }

    /* Operators */

    /**
     * @brief Returns a reference to the element at specified location i. No
     * bounds checking is performed.
     * @param[in] i: Position of the element to return
     * @return A reference to the requested element.
     */
    decltype(auto) operator[](this auto&& self, std::size_t i)
    {
        return self.mContainer[i];
    }

    /**
     * @brief Returns a reference to the element at specified location i. No
     * bounds checking is performed.
     * @param[in] i: Position of the element to return
     * @return A reference to the requested element.
     */
    decltype(auto) operator()(this auto&& self, std::size_t i)
    {
        return self.mContainer[i];
    }

    /* Iterator member functions */

    /**
     * @brief Return an iterator pointing to the beginning of the Vector.
     *
     * @return An iterator pointing to the beginning of the Vector.
     */
    decltype(auto) begin(this auto&& self) { return self.mContainer.begin(); }

    /**
     * @brief Return an iterator pointing to the end of the Vector.
     *
     * @return An iterator pointing to the end of the Vector.
     */
    decltype(auto) end(this auto&& self) { return self.mContainer.end(); }
};

} // namespace vcl

#endif // VCL_SPACE_CORE_VECTOR_VECTOR_H
