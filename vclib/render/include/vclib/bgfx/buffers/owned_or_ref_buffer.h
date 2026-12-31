// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_BUFFERS_OWNED_OR_REF_BUFFER_H
#define VCL_BGFX_BUFFERS_OWNED_OR_REF_BUFFER_H

#include <concepts>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace vcl {

namespace detail {

template<typename U, typename OwnedT, typename WrapperT>
concept MovableIntoOwnedBuffer =
    std::same_as<U, std::remove_cvref_t<U>> &&
    (!std::same_as<U, WrapperT>) && (!std::same_as<U, OwnedT>) &&
    std::constructible_from<OwnedT, U&&>;

} // namespace detail

/**
 * @brief A class template to manage a buffer that can be either owned
 * (`OwnedT`) or referenced (`const RefT*`).
 *
 * This class wraps a `std::variant<OwnedT, const RefT*>` and provides a unified
 * interface for both cases. Copy constructor and assignment are deleted to
 * match the semantics of other buffers in the library.
 *
 * @tparam OwnedT The type stored when the buffer is owned (e.g., `RawBuffer`,
 * `BooleanBuffer`).
 * @tparam RefT The base type stored by pointer when the buffer is referenced
 * (defaults to `OwnedT`; e.g., `ComputeBuffer` when `OwnedT` is `RawBuffer`).
 */
template<typename OwnedT, typename RefT = OwnedT>
requires std::derived_from<OwnedT, RefT>
class OwnedOrRefBuffer
{
    std::variant<OwnedT, const RefT*> mBuffer;

public:
    /// Default constructor creates an empty (invalid) buffer.
    OwnedOrRefBuffer() = default;

    // Copy operations are deleted
    OwnedOrRefBuffer(const OwnedOrRefBuffer&) = delete;

    // Move operations are allowed
    OwnedOrRefBuffer(OwnedOrRefBuffer&& other) noexcept = default;

    ~OwnedOrRefBuffer() = default;

    OwnedOrRefBuffer& operator=(const OwnedOrRefBuffer&) = delete;

    OwnedOrRefBuffer& operator=(OwnedOrRefBuffer&& other) noexcept = default;

    /**
     * @brief Construct with an owned buffer, moved from a temporary.
     *
     * This constructor and the one that takes a const reference are implicit: a
     * function that takes an OwnedOrRefBuffer by value owns the temporaries and
     * references the other buffers.
     */
    OwnedOrRefBuffer(OwnedT&& owned) : mBuffer(std::move(owned)) {}

    /**
     * @brief Construct with an owned buffer, move-converted from a temporary
     * of another compatible type (e.g., `VertexBuffer&&` into `RawBuffer`).
     */
    template<typename U>
    requires detail::MovableIntoOwnedBuffer<U, OwnedT, OwnedOrRefBuffer>
    OwnedOrRefBuffer(U&& owned) : mBuffer(OwnedT(std::move(owned)))
    {
    }

    /**
     * @brief Construct with a referenced (non-owned) buffer, that must outlive
     * this object.
     */
    OwnedOrRefBuffer(const RefT& ref) : mBuffer(&ref) {}

    // Forbid binding a const rvalue as a non-owning reference (would dangle)
    OwnedOrRefBuffer(const RefT&&) = delete;

    /**
     * @brief Get a const reference to the underlying buffer.
     * @return A const reference to the buffer (dereferenced if referenced).
     * @throws std::runtime_error if the buffer is not valid.
     */
    const RefT& operator()() const
    {
        if (std::holds_alternative<OwnedT>(mBuffer)) {
            return std::get<OwnedT>(mBuffer);
        }
        else {
            const RefT* ptr = std::get<const RefT*>(mBuffer);
            if (!ptr) {
                throw std::runtime_error {"OwnedOrRefBuffer: buffer is null"};
            }
            return *ptr;
        }
    }

    /**
     * @brief Get a const reference to the underlying buffer.
     * @return A const reference to the buffer (dereferenced if referenced).
     * @throws std::runtime_error if the buffer is not valid.
     */
    const RefT& get() const { return operator()(); }

    /**
     * @brief Check if the buffer is currently valid (either owned or referenced
     * with non-null pointer).
     */
    explicit operator bool() const { return isValid(); }

    /**
     * @brief Check if the buffer is currently owned (as a value).
     */
    bool isOwned() const { return std::holds_alternative<OwnedT>(mBuffer); }

    /**
     * @brief Check if the buffer is currently referenced.
     */
    bool isReferenced() const
    {
        return std::holds_alternative<const RefT*>(mBuffer);
    }

    /**
     * @brief Set as owned.
     */
    void setOwned(OwnedT&& val = OwnedT()) { mBuffer = std::move(val); }

    /**
     * @brief Set as referenced.
     */
    void setReferenced(const RefT* ptr) { mBuffer = ptr; }

    /**
     * @brief Check if the buffer is valid (either owned and valid, or
     * referenced with non-null pointer that is valid).
     * @return true if the buffer is valid, false otherwise.
     */
    bool isValid() const
    {
        if (std::holds_alternative<OwnedT>(mBuffer)) {
            return std::get<OwnedT>(mBuffer).isValid();
        }
        else {
            const RefT* ptr = std::get<const RefT*>(mBuffer);
            if (ptr)
                return ptr->isValid();
            return false;
        }
    }
};

} // namespace vcl

#endif // VCL_BGFX_BUFFERS_OWNED_OR_REF_BUFFER_H
