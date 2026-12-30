// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_BUFFERS_DYNAMIC_VERTEX_BUFFER_H
#define VCL_BGFX_BUFFERS_DYNAMIC_VERTEX_BUFFER_H

#include "compute_buffer.h"

namespace vcl {

/**
 * @brief The DynamicVertexBuffer manages the lifetime of a
 * bgfx::DynamicVertexBufferHandle.
 *
 * It provides an interface to set the dynamic vertex buffer data and bind it to
 * the rendering pipeline. The dynamic vertex buffer can be used for rendering
 * or for compute shaders.
 *
 * @todo provide here the differences between a vertex buffer and a dynamic
 * vertex buffer.
 *
 * @note A DynamicVertexBuffer can be moved but not copied (a copy would require
 * to create a new bgfx::DynamicVertexBufferHandle, that can be done only having
 * access to the data). Any class that contains a DynamicVertexBuffer should
 * implement the copy constructor and the copy assignment operator.
 */
class DynamicVertexBuffer : public ComputeBuffer
{
public:
    /**
     * @brief Empty constructor.
     *
     * It creates an invalid DynamicVertexBuffer object.
     */
    DynamicVertexBuffer() :
            ComputeBuffer(bgfx::DynamicVertexBufferHandle BGFX_INVALID_HANDLE)
    {
    }

    DynamicVertexBuffer(const DynamicVertexBuffer& other) = delete;

    DynamicVertexBuffer(DynamicVertexBuffer&& other) noexcept = default;

    DynamicVertexBuffer& operator=(const DynamicVertexBuffer& other) = delete;

    DynamicVertexBuffer& operator=(DynamicVertexBuffer&& other) noexcept =
        default;

    /**
     * @brief Swap the content of this object with another DynamicVertexBuffer
     * object.
     *
     * @param[in] other: the other DynamicVertexBuffer object.
     */
    void swap(DynamicVertexBuffer& other) { ComputeBuffer::swap(other); }

    friend void swap(DynamicVertexBuffer& a, DynamicVertexBuffer& b)
    {
        a.swap(b);
    }

    /**
     * @brief Creates the dynamic vertex buffer data for rendering, with the
     * layout given by the vertex attributes and without any data.
     *
     * If the buffer is already created (@ref isValid() returns `true`), it is
     * destroyed and a new one is created.
     *
     * @param[in] vertNum: the number of vertices in the buffer.
     * @param[in] attrib: the attribute to which the data of the buffer refers.
     * @param[in] attribNumPerVertex: the number of attributes per vertex.
     * @param[in] attribType: the type of the attributes.
     * @param[in] normalize: if true, the data is normalized.
     * @param[in] allowResize: if true, the buffer can be resized.
     */
    void create(
        uint               vertNum,
        bgfx::Attrib::Enum attrib,
        uint               attribNumPerVertex,
        PrimitiveType      attribType,
        bool               normalize   = false,
        bool               allowResize = true)
    {
        uint64_t flags =
            allowResize ? BGFX_BUFFER_ALLOW_RESIZE : BGFX_BUFFER_NONE;

        bgfx::VertexLayout layout;
        layout.begin()
            .add(
                attrib,
                attribNumPerVertex,
                attributeType(attribType),
                normalize)
            .end();

        create(vertNum, layout, flags);
    }

    /**
     * @brief Creates the dynamic vertex buffer data for rendering, with the
     * layout given by the vertex attributes and with the given data.
     *
     * If the buffer is already created (@ref isValid() returns `true`), it is
     * destroyed and a new one is created.
     *
     * @param[in] bufferData: the data to be copied in the vertex buffer.
     * @param[in] vertNum: the number of vertices in the buffer.
     * @param[in] attrib: the attribute to which the data of the buffer refers.
     * @param[in] attribNumPerVertex: the number of attributes per vertex.
     * @param[in] attribType: the type of the attributes.
     * @param[in] normalize: if true, the data is normalized.
     * @param[in] releaseFn: the release function to be called when the data is
     * no longer needed.
     * @param[in] allowResize: if true, the buffer can be resized.
     */
    void create(
        const void*        bufferData,
        uint               vertNum,
        bgfx::Attrib::Enum attrib,
        uint               attribNumPerVertex,
        PrimitiveType      attribType,
        bool               normalize   = false,
        bgfx::ReleaseFn    releaseFn   = nullptr,
        bool               allowResize = true)
    {
        uint64_t flags =
            allowResize ? BGFX_BUFFER_ALLOW_RESIZE : BGFX_BUFFER_NONE;

        bgfx::VertexLayout layout;
        layout.begin()
            .add(
                attrib,
                attribNumPerVertex,
                attributeType(attribType),
                normalize)
            .end();

        create(vertNum, layout, flags);
        update(
            bufferData, vertNum, attribNumPerVertex, attribType, 0, releaseFn);
    }

    /**
     * @brief Creates the dynamic vertex buffer data for rendering, with the
     * given layout and without any data.
     *
     * @param[in] vertNum: the number of vertices in the buffer.
     * @param[in] layout: the vertex layout.
     * @param[in] flags: the flags for the buffer.
     */
    void create(
        uint                      vertNum,
        const bgfx::VertexLayout& layout,
        uint64_t                  flags = BGFX_BUFFER_NONE)
    {
        destroy();

        if (vertNum != 0) {
            Context::instance(); // creates the context, if not done yet
            mHandle = bgfx::createDynamicVertexBuffer(vertNum, layout, flags);
        }
    }

    /**
     * @brief Updates the dynamic vertex buffer with the given data.
     *
     * If the buffer is not valid, the data is not updated.
     * If the buffer was created with the allowResize flag set to true, the
     * buffer can be resized to fit the new data. Otherwise, only the data that
     * fits the buffer is updated.
     *
     * @param[in] bufferData: the data to be copied in the vertex buffer.
     * @param[in] vertNum: the number of vertices in the buffer.
     * @param[in] attribNumPerVertex: the number of attributes per vertex.
     * @param[in] attribType: the type of the attributes.
     * @param[in] startIndex: the index of the first vertex to be updated.
     * @param[in] releaseFn: the release function to be called when the data is
     * no longer needed.
     */
    void update(
        const void*     bufferData,
        uint            vertNum,
        uint            attribNumPerVertex,
        PrimitiveType   attribType,
        uint            startIndex = 0,
        bgfx::ReleaseFn releaseFn  = nullptr)
    {
        if (vertNum != 0) {
            Context::instance(); // creates the context, if not done yet
            const bgfx::Memory* data = bgfx::makeRef(
                bufferData,
                vertNum * attribNumPerVertex * sizeOf(attribType),
                releaseFn);

            update(startIndex, data);
        }
        else {
            if (releaseFn)
                releaseFn((void*) bufferData, nullptr);
        }
    }

    void update(uint startIndex, const bgfx::Memory* data)
    {
        const auto& handle =
            std::get<bgfx::DynamicVertexBufferHandle>(mHandle);
        if (bgfx::isValid(handle)) {
            bgfx::update(handle, startIndex, data);
        }
    }

    /**
     * @brief Bind the dynamic vertex buffer to the rendering pipeline.
     *
     * @param[in] stream: the stream to which the dynamic vertex buffer is
     * bound.
     */
    void bind(uint stream) const
    {
        const auto& handle =
            std::get<bgfx::DynamicVertexBufferHandle>(mHandle);
        if (bgfx::isValid(handle)) {
            bgfx::setVertexBuffer(stream, handle);
        }
    }
};

} // namespace vcl

#endif // VCL_BGFX_BUFFERS_DYNAMIC_VERTEX_BUFFER_H
