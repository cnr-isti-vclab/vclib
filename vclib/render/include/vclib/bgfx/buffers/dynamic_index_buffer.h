// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_BUFFERS_DYNAMIC_INDEX_BUFFER_H
#define VCL_BGFX_BUFFERS_DYNAMIC_INDEX_BUFFER_H

#include "compute_buffer.h"

namespace vcl {

/**
 * @brief The DynamicIndexBuffer manages the lifetime of a
 * bgfx::DynamicIndexBufferHandle.
 *
 * It provides an interface to set the dynamic index buffer data and bind it to
 * the rendering pipeline. The dynamic index buffer can be used for rendering
 * or for compute shaders.
 *
 * @todo provide here the differences between a index buffer and a dynamic
 * index buffer.
 *
 * @note A DynamicIndexBuffer can be moved but not copied (a copy would require
 * to create a new bgfx::DynamicIndexBufferHandle, that can be done only having
 * access to the data). Any class that contains a DynamicIndexBuffer should
 * implement the copy constructor and the copy assignment operator.
 */
class DynamicIndexBuffer : public ComputeBuffer
{
public:
    /**
     * @brief Empty constructor.
     *
     * It creates an invalid DynamicIndexBuffer object.
     */
    DynamicIndexBuffer() :
            ComputeBuffer(bgfx::DynamicIndexBufferHandle BGFX_INVALID_HANDLE)
    {
    }

    DynamicIndexBuffer(const DynamicIndexBuffer& other) = delete;

    DynamicIndexBuffer(DynamicIndexBuffer&& other) noexcept = default;

    DynamicIndexBuffer& operator=(const DynamicIndexBuffer& other) = delete;

    DynamicIndexBuffer& operator=(DynamicIndexBuffer&& other) noexcept =
        default;

    /**
     * @brief Swap the content of this object with another DynamicIndexBuffer
     * object.
     *
     * @param[in] other: the other DynamicIndexBuffer object.
     */
    void swap(DynamicIndexBuffer& other) { ComputeBuffer::swap(other); }

    friend void swap(DynamicIndexBuffer& a, DynamicIndexBuffer& b)
    {
        a.swap(b);
    }

    void create(uint size, ushort flags = BGFX_BUFFER_NONE)
    {
        destroy();
        if (size != 0) {
            Context::instance(); // creates the context, if not done yet
            mHandle = bgfx::createDynamicIndexBuffer(size, flags);
        }
    }

    void update(uint startIndex, const bgfx::Memory* data)
    {
        const auto& handle = std::get<bgfx::DynamicIndexBufferHandle>(mHandle);
        if (bgfx::isValid(handle)) {
            bgfx::update(handle, startIndex, data);
        }
    }

    /**
     * @brief Bind the dynamic index buffer to the rendering pipeline.
     */
    void bind() const
    {
        const auto& handle = std::get<bgfx::DynamicIndexBufferHandle>(mHandle);
        if (bgfx::isValid(handle)) {
            bgfx::setIndexBuffer(handle);
        }
    }
};

} // namespace vcl

#endif // VCL_BGFX_BUFFERS_DYNAMIC_INDEX_BUFFER_H
