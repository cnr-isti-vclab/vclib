// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_BUFFERS_GENERIC_BUFFER_H
#define VCL_BGFX_BUFFERS_GENERIC_BUFFER_H

#include "compute_buffer.h"

#include <vclib/base.h>
#include <vclib/bgfx/context.h>

#include <bgfx/bgfx.h>

#include <utility>

namespace vcl {

/**
 * @brief The GenericBuffer manages the lifetime of a bgfx BufferHandle.
 *
 * @note A bgfx Buffer can be moved but not copied (a copy would require to
 * create a new Buffer Handle, that can be done only having access
 * to the data). Any class that contains a GenericBuffer (or a derived class)
 * should implement the copy constructor and the copy assignment operator.
 */
template<typename BufferHandleType>
class GenericBuffer
{
protected:
    BufferHandleType mHandle = BGFX_INVALID_HANDLE;

public:
    /**
     * @brief Check if the Buffer is valid.
     *
     * @return true if the Buffer is valid, false otherwise.
     */
    bool isValid() const { return bgfx::isValid(mHandle); }

    /**
     * @brief Destroy the Buffer.
     *
     * It never creates the bgfx context: if the context has already been shut
     * down, the buffer is just invalidated.
     */
    void destroy()
    {
        if (bgfx::isValid(mHandle)) {
            // after the context shutdown, bgfx has already freed it
            if (Context::isInitialized())
                bgfx::destroy(mHandle);
            mHandle = BGFX_INVALID_HANDLE;
        }
    }

protected:
    /**
     * @brief Empty constructor.
     *
     * It creates an invalid GenericBuffer object.
     */
    GenericBuffer() = default;

    // Copying a GenericBuffer is not allowed
    GenericBuffer(const GenericBuffer& other) = delete;

    /**
     * @brief Move constructor.
     *
     * The other GenericBuffer is left in an invalid state.
     *
     * @param[in] other: the other GenericBuffer object.
     */
    GenericBuffer(GenericBuffer&& other) noexcept { swap(other); }

    /**
     * @brief Destructor.
     *
     * If the GenericBuffer is valid, the bgfx Buffer Handle is destroyed.
     */
    ~GenericBuffer() { destroy(); }

    // Copying a GenericBuffer is not allowed
    GenericBuffer& operator=(const GenericBuffer& other) = delete;

    /**
     * @brief Move assignment operator.
     *
     * The other GenericBuffer is left in an invalid state.
     *
     * @param[in] other: the other GenericBuffer object.
     * @return a reference to this object.
     */
    GenericBuffer& operator=(GenericBuffer&& other) noexcept
    {
        swap(other);
        return *this;
    }

    /**
     * @brief Swap the content of this object with another Buffer object.
     *
     * @param[in] other: the other Buffer object.
     */
    void swap(GenericBuffer& other)
    {
        using std::swap;
        swap(mHandle, other.mHandle);
    }

    friend void swap(GenericBuffer& a, GenericBuffer& b) { a.swap(b); }
};

/**
 * @brief Specialization of @ref GenericBuffer for compute-bindable bgfx buffer
 * handles.
 *
 * Inherits from @ref ComputeBuffer so all typed single-handle data buffers
 * (`VertexBuffer`, `IndexBuffer`, `DynamicVertexBuffer`, `DynamicIndexBuffer`)
 * share `ComputeBuffer`'s interface while keeping RAII lifetime management,
 * typed `swap()`, and typed `handle()` access without boilerplate.
 */
template<ComputeBufferHandleConcept BufferHandleType>
class GenericBuffer<BufferHandleType> : public ComputeBuffer
{
protected:
    GenericBuffer() noexcept :
            ComputeBuffer(BufferHandleType BGFX_INVALID_HANDLE)
    {
    }

    // Copying a GenericBuffer is not allowed
    GenericBuffer(const GenericBuffer& other) = delete;

    GenericBuffer(GenericBuffer&& other) noexcept = default;

    ~GenericBuffer() = default;

    // Copying a GenericBuffer is not allowed
    GenericBuffer& operator=(const GenericBuffer& other) = delete;

    GenericBuffer& operator=(GenericBuffer&& other) noexcept = default;

    void swap(GenericBuffer& other) { ComputeBuffer::swap(other); }

    friend void swap(GenericBuffer& a, GenericBuffer& b) { a.swap(b); }

    BufferHandleType& handle() { return std::get<BufferHandleType>(mHandle); }

    const BufferHandleType& handle() const
    {
        return std::get<BufferHandleType>(mHandle);
    }
};

} // namespace vcl

#endif // VCL_BGFX_BUFFERS_GENERIC_BUFFER_H
