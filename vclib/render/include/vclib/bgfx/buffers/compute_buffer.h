// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_BUFFERS_COMPUTE_BUFFER_H
#define VCL_BGFX_BUFFERS_COMPUTE_BUFFER_H

#include <vclib/base.h>
#include <vclib/bgfx/context.h>

#include <bgfx/bgfx.h>

#include <concepts>
#include <type_traits>
#include <utility>
#include <variant>

namespace vcl {

/**
 * @brief Concept satisfied by the bgfx handle types supported by
 * @ref ComputeBuffer.
 */
template<typename T>
concept ComputeBufferHandleConcept =
    std::same_as<T, bgfx::IndexBufferHandle> ||
    std::same_as<T, bgfx::VertexBufferHandle> ||
    std::same_as<T, bgfx::DynamicIndexBufferHandle> ||
    std::same_as<T, bgfx::DynamicVertexBufferHandle>;

/**
 * @brief The ComputeBuffer is the base class for all bgfx buffers that can be
 * bound to compute shaders or read in vertex/fragment shaders via
 * `bgfx::setBuffer` (e.g., RawBuffer, VertexBuffer, IndexBuffer,
 * DynamicVertexBuffer, DynamicIndexBuffer).
 *
 * It manages the lifetime of the underlying bgfx buffer handle (stored as a
 * `std::variant` of the supported handle types) and exposes `isValid()`,
 * `destroy()`, and `bindCompute()`.
 *
 * @note A ComputeBuffer cannot be instantiated directly, copied, or swapped
 * across different derived types. Derived classes expose their own typed
 * `create()`, `bind()`, and `swap()` methods.
 */
class ComputeBuffer
{
protected:
    using HandleVariant = std::variant<
        bgfx::IndexBufferHandle,
        bgfx::VertexBufferHandle,
        bgfx::DynamicIndexBufferHandle,
        bgfx::DynamicVertexBufferHandle>;

    HandleVariant mHandle       = bgfx::IndexBufferHandle BGFX_INVALID_HANDLE;
    uint16_t      mComputeFlags = BGFX_BUFFER_NONE;

public:
    /**
     * @brief Check if the Buffer is valid.
     *
     * @return true if the Buffer is valid, false otherwise.
     */
    bool isValid() const
    {
        return std::visit(
            [](const auto& handle) { return bgfx::isValid(handle); }, mHandle);
    }

    /**
     * @brief Check if the buffer is valid and was created with
     * `BGFX_BUFFER_COMPUTE_READ`.
     *
     * @return true if the buffer can be read by shaders, false otherwise.
     */
    bool canComputeRead() const
    {
        return isValid() && (mComputeFlags & BGFX_BUFFER_COMPUTE_READ) != 0;
    }

    /**
     * @brief Check if the buffer is valid and was created with
     * `BGFX_BUFFER_COMPUTE_WRITE`.
     *
     * @return true if the buffer can be written by shaders, false otherwise.
     */
    bool canComputeWrite() const
    {
        return isValid() && (mComputeFlags & BGFX_BUFFER_COMPUTE_WRITE) != 0;
    }

    /**
     * @brief Check if the buffer is valid and supports the requested compute
     * access mode.
     *
     * @param[in] access: the compute access mode to check.
     * @return true if the buffer supports `access`, false otherwise.
     */
    bool supportsComputeAccess(bgfx::Access::Enum access) const
    {
        if (!isValid())
            return false;
        const uint64_t required = flagsForAccess(access);
        return required != BGFX_BUFFER_NONE &&
               (mComputeFlags & required) == required;
    }

    /**
     * @brief Destroy the Buffer.
     *
     * It never creates the bgfx context: if the context has already been shut
     * down, the buffer is just invalidated. The active handle type in the
     * variant is preserved.
     */
    void destroy()
    {
        std::visit(
            [](auto& handle) {
                if (bgfx::isValid(handle)) {
                    // after the context shutdown, bgfx has already freed it
                    if (Context::isInitialized())
                        bgfx::destroy(handle);
                    handle = BGFX_INVALID_HANDLE;
                }
            },
            mHandle);
        mComputeFlags = BGFX_BUFFER_NONE;
    }

    /**
     * @brief Bind the buffer to a compute or shader stage via
     * `bgfx::setBuffer`.
     *
     * If the buffer is invalid, it is not bound.
     *
     * @param[in] stage: the stage to which the buffer is bound.
     * @param[in] access: the access type for the buffer.
     */
    void bindCompute(uint stage, bgfx::Access::Enum access = bgfx::Access::Read)
        const
    {
        if (isValid()) {
            assert(supportsComputeAccess(access));
            if (supportsComputeAccess(access)) {
                std::visit(
                    [stage, access](const auto& handle) {
                        bgfx::setBuffer(stage, handle, access);
                    },
                    mHandle);
            }
        }
    }

protected:
    ComputeBuffer() = default;

    template<ComputeBufferHandleConcept HandleType>
    explicit ComputeBuffer(HandleType handle) noexcept : mHandle(handle)
    {
    }

    // Copying a ComputeBuffer is not allowed
    ComputeBuffer(const ComputeBuffer& other) = delete;

    /**
     * @brief Move constructor.
     *
     * Moves the handle from `other` into this object, invalidating `other`'s
     * handle in-place while preserving `other`'s active variant alternative.
     *
     * @param[in] other: the other ComputeBuffer object.
     */
    ComputeBuffer(ComputeBuffer&& other) noexcept :
            mHandle(other.mHandle), mComputeFlags(other.mComputeFlags)
    {
        other.invalidateInPlace();
    }

    /**
     * @brief Destructor.
     *
     * If the ComputeBuffer is valid, the bgfx Buffer Handle is destroyed.
     */
    ~ComputeBuffer() { destroy(); }

    // Copying a ComputeBuffer is not allowed
    ComputeBuffer& operator=(const ComputeBuffer& other) = delete;

    /**
     * @brief Move assignment operator.
     *
     * Destroys the current handle if valid, then moves the handle from `other`,
     * invalidating `other`'s handle in-place while preserving `other`'s active
     * variant alternative.
     *
     * @param[in] other: the other ComputeBuffer object.
     * @return a reference to this object.
     */
    ComputeBuffer& operator=(ComputeBuffer&& other) noexcept
    {
        if (this != &other) {
            destroy();
            mHandle       = other.mHandle;
            mComputeFlags = other.mComputeFlags;
            other.invalidateInPlace();
        }
        return *this;
    }

    /**
     * @brief Swap the content of this object with another ComputeBuffer of
     * the same derived type.
     *
     * Kept protected so different derived types cannot be swapped with each
     * other.
     *
     * @param[in] other: the other ComputeBuffer object.
     */
    void swap(ComputeBuffer& other)
    {
        using std::swap;
        swap(mHandle, other.mHandle);
        swap(mComputeFlags, other.mComputeFlags);
    }

    template<ComputeBufferHandleConcept HandleType>
    void setHandle(HandleType handle, uint64_t flags) noexcept
    {
        mHandle       = handle;
        mComputeFlags = bgfx::isValid(handle)
                            ? static_cast<uint16_t>(
                                  flags & BGFX_BUFFER_COMPUTE_READ_WRITE)
                            : BGFX_BUFFER_NONE;
    }

    static uint64_t flagsForAccess(bgfx::Access::Enum access)
    {
        switch (access) {
        case bgfx::Access::Read: return BGFX_BUFFER_COMPUTE_READ;
        case bgfx::Access::Write: return BGFX_BUFFER_COMPUTE_WRITE;
        case bgfx::Access::ReadWrite: return BGFX_BUFFER_COMPUTE_READ_WRITE;
        default: return BGFX_BUFFER_NONE;
        }
    }

    static bgfx::AttribType::Enum attributeType(PrimitiveType type)
    {
        switch (type) {
        case PrimitiveType::CHAR:
        case PrimitiveType::UCHAR: return bgfx::AttribType::Uint8;
        case PrimitiveType::SHORT:
        case PrimitiveType::USHORT: return bgfx::AttribType::Int16;
        case PrimitiveType::FLOAT: return bgfx::AttribType::Float;
        default:
            assert(0); // not supported
            return bgfx::AttribType::Count;
        }
    }

    static uint64_t flagsForType(PrimitiveType type)
    {
        using enum PrimitiveType;

        uint64_t flags = BGFX_BUFFER_NONE;

        if (type == DOUBLE) {
            assert(0); // not supported
            return flags;
        }

        // for index buffers
        if (type == INT || type == UINT)
            flags |= BGFX_BUFFER_INDEX32;

        return flags;
    }

private:
    void invalidateInPlace() noexcept
    {
        std::visit(
            [](auto& handle) { handle = BGFX_INVALID_HANDLE; }, mHandle);
        mComputeFlags = BGFX_BUFFER_NONE;
    }
};

/**
 * @brief Concept satisfied by non-const, non-reference concrete types derived
 * from @ref ComputeBuffer (excluding ComputeBuffer itself).
 */
template<typename T>
concept ComputeBufferConcept =
    std::same_as<T, std::remove_cvref_t<T>> &&
    std::derived_from<T, ComputeBuffer> && (!std::same_as<T, ComputeBuffer>);

} // namespace vcl

#endif // VCL_BGFX_BUFFERS_COMPUTE_BUFFER_H
