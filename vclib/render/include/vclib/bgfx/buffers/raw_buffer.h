// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_BUFFERS_RAW_BUFFER_H
#define VCL_BGFX_BUFFERS_RAW_BUFFER_H

#include "compute_buffer.h"

#include <concepts>
#include <type_traits>

namespace vcl {

/**
 * @brief The RawBuffer manages a GPU buffer intended exclusively for raw or
 * compute shader access (e.g. vertex pulling, SSBOs, storage buffers), without
 * requiring a `bgfx::Attrib` or `bgfx::VertexLayout`.
 *
 * Internally, `create()` allocates a 32-bit `bgfx::IndexBufferHandle` with
 * `BGFX_BUFFER_INDEX32 | flagsForAccess(access)`.
 *
 * Unidirectional move-conversion from any other `ComputeBuffer` subclass
 * (such as `VertexBuffer` or `IndexBuffer`) is supported: the underlying
 * handle is transferred to the `RawBuffer` and destroyed appropriately on
 * destruction. The reverse conversion is not allowed.
 *
 * @note A RawBuffer can be moved but not copied.
 */
class RawBuffer : public ComputeBuffer
{
public:
    /**
     * @brief Empty constructor.
     *
     * It creates an invalid RawBuffer object.
     */
    RawBuffer() = default;

    RawBuffer(const RawBuffer& other) = delete;

    RawBuffer(RawBuffer&& other) noexcept = default;

    /**
     * @brief Unidirectional move-converting constructor from another
     * `ComputeBuffer` subclass (e.g. `VertexBuffer&&`, `IndexBuffer&&`).
     *
     * Transfers ownership of the underlying bgfx handle to this RawBuffer,
     * leaving `other` in an invalid state.
     */
    template<typename T>
    requires std::same_as<T, std::remove_cvref_t<T>> &&
             std::derived_from<T, ComputeBuffer> &&
             (!std::same_as<T, ComputeBuffer>) && (!std::same_as<T, RawBuffer>)
    RawBuffer(T&& other) noexcept : ComputeBuffer(std::move(other))
    {
    }

    RawBuffer& operator=(const RawBuffer& other) = delete;

    RawBuffer& operator=(RawBuffer&& other) noexcept = default;

    /**
     * @brief Unidirectional move-converting assignment from another
     * `ComputeBuffer` subclass (e.g. `VertexBuffer&&`, `IndexBuffer&&`).
     */
    template<typename T>
    requires std::same_as<T, std::remove_cvref_t<T>> &&
             std::derived_from<T, ComputeBuffer> &&
             (!std::same_as<T, ComputeBuffer>) && (!std::same_as<T, RawBuffer>)
    RawBuffer& operator=(T&& other) noexcept
    {
        ComputeBuffer::operator=(std::move(other));
        return *this;
    }

    /**
     * @brief Swap the content of this object with another RawBuffer object.
     *
     * @param[in] other: the other RawBuffer object.
     */
    void swap(RawBuffer& other) { ComputeBuffer::swap(other); }

    friend void swap(RawBuffer& a, RawBuffer& b) { a.swap(b); }

    /**
     * @brief Creates the raw buffer and sets the data for compute/raw shader
     * access.
     *
     * If the buffer is already created (@ref isValid() returns `true`), it is
     * destroyed and a new one is created.
     *
     * @note The total byte size (`elementNum * sizeOf(type)`) must be a
     * multiple of 4 bytes (required by `BGFX_BUFFER_INDEX32` and raw buffers).
     *
     * @note The data must be available for two bgfx::frame calls, then it is
     * safe to release the data. If you cannot guarantee this, you must provide
     * a release function that will be called automatically when the data is no
     * longer needed.
     *
     * @param[in] bufferData: the data to be copied in the raw buffer.
     * @param[in] elementNum: the number of elements in the buffer.
     * @param[in] type: the type of each element.
     * @param[in] access: the access type for the buffer.
     * @param[in] releaseFn: the release function to be called when the data is
     * no longer needed.
     */
    void create(
        const void*        bufferData,
        const uint         elementNum,
        PrimitiveType      type,
        bgfx::Access::Enum access    = bgfx::Access::Read,
        bgfx::ReleaseFn    releaseFn = nullptr)
    {
        if (elementNum != 0) {
            const uint sizeInBytes = elementNum * sizeOf(type);
            assert(sizeInBytes % 4 == 0);
            create(bgfx::makeRef(bufferData, sizeInBytes, releaseFn), access);
        }
        else {
            if (releaseFn)
                releaseFn((void*) bufferData, nullptr);
            destroy();
        }
    }

    /**
     * @brief Creates the raw buffer and sets the data for compute/raw shader
     * access.
     *
     * The access type is assumed to be Read.
     *
     * @param[in] bufferData: the data to be copied in the raw buffer.
     * @param[in] elementNum: the number of elements in the buffer.
     * @param[in] type: the type of each element.
     * @param[in] releaseFn: the release function to be called when the data is
     * no longer needed.
     */
    void create(
        const void*     bufferData,
        const uint      elementNum,
        PrimitiveType   type,
        bgfx::ReleaseFn releaseFn)
    {
        create(bufferData, elementNum, type, bgfx::Access::Read, releaseFn);
    }

    /**
     * @brief Creates the raw buffer and sets the data from a bgfx::Memory
     * block.
     *
     * Always sets `BGFX_BUFFER_INDEX32 | flagsForAccess(access)`.
     *
     * @param[in] data: the memory containing the data (size must be a multiple
     * of 4 bytes).
     * @param[in] access: the access type for the buffer.
     */
    void create(
        const bgfx::Memory* data,
        bgfx::Access::Enum  access = bgfx::Access::Read)
    {
        destroy();

        if (data && data->size != 0) {
            assert(data->size % 4 == 0);
            Context::instance(); // creates the context, if not done yet
            uint64_t flags = BGFX_BUFFER_INDEX32 | flagsForAccess(access);
            mHandle        = bgfx::createIndexBuffer(data, flags);
            assert(isValid());
        }
    }

    /**
     * @brief Bind the raw buffer to a compute or shader stage.
     *
     * Alias of @ref ComputeBuffer::bindCompute.
     *
     * @param[in] stage: the stage to which the buffer is bound.
     * @param[in] access: the access type for the buffer.
     */
    void bind(uint stage, bgfx::Access::Enum access = bgfx::Access::Read) const
    {
        bindCompute(stage, access);
    }
};

} // namespace vcl

#endif // VCL_BGFX_BUFFERS_RAW_BUFFER_H
