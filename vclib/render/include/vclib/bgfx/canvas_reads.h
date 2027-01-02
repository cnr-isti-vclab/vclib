// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_CANVAS_READS_H
#define VCL_BGFX_CANVAS_READS_H

#include <vclib/bgfx/context.h>
#include <vclib/bgfx/read_from_gpu_buffer.h>
#include <vclib/io/image.h>
#include <vclib/render/read_buffer_types.h>

#include <memory>
#include <optional>

namespace vcl::detail {

/**
 * @brief What has been asked to read from a canvas: a depth, an id or an image.
 *
 * One request at a time: the content of the canvas is drawn in the frame buffer
 * of the request, and the callback is called some frames later.
 */
class CanvasReadsBGFX
{
    std::optional<ReadFromGPUBuffer> mRequest;
    bgfx::ViewId                     mViewId = BGFX_INVALID_VIEW;

public:
    using Target             = ReadFromGPUBuffer::Target;
    using CallbackReadBuffer = ReadBufferTypes::CallbackReadBuffer;
    using CallbackImage      = ReadBufferTypes::CallbackImage;

    bool request(
        Target              target,
        const Point2<uint>& size,
        const Color&        clearColor,
        const Point2i&      point,
        CallbackReadBuffer  callback,
        uint                radius = 0)
    {
        if (mRequest || size.x() == 0 || size.y() == 0)
            return false;

        mRequest.emplace(target, size, clearColor);
        return mRequest->setPendingRead(point, std::move(callback), radius);
    }

    bool requestImage(
        const Point2<uint>& size,
        const Color&        clearColor,
        CallbackImage       callback)
    {
        auto toImage = [this, callback](const ReadBufferTypes::ReadData& data) {
            const auto& bytes = std::get<ReadBufferTypes::ByteData>(data);
            const auto  s     = mRequest->size();
            // bgfx reads back RGBA bytes, that are ABGR as uint32_t
            callback(
                Image(bytes.data(), s.x(), s.y(), false, Color::Format::ABGR));
        };
        return request(Target::COLOR, size, clearColor, {}, toImage);
    }

    bool isPending() const { return mRequest && mRequest->isPending(); }

    const ReadFromGPUBuffer& current() const { return *mRequest; }

    /**
     * @brief Prepares the views, and returns the one where to draw.
     */
    bgfx::ViewId begin()
    {
        // high priority, so a low id: it is drawn before the blit
        if (mViewId == BGFX_INVALID_VIEW)
            mViewId = Context::instance().requestViewId(true);

        // the view mode depends on the request (e.g. sequential for the ids)
        bgfx::setViewMode(mViewId, mRequest->preferredViewMode());

        // the view of the request comes last: it must not clear
        bgfx::setViewClear(mRequest->viewId(), BGFX_CLEAR_NONE);
        bgfx::setViewFrameBuffer(mRequest->viewId(), mRequest->frameBuffer());
        bgfx::touch(mRequest->viewId());
        return mViewId;
    }

    bool submit() { return mRequest->submit(); }

    /**
     * @brief Calls the callback if the data has arrived.
     * @return true if there was something to wait for.
     */
    bool complete(uint32_t lastFrame)
    {
        if (!mRequest || !mRequest->isSubmitted())
            return false;
        if (mRequest->performRead(lastFrame))
            mRequest.reset();
        return true;
    }

    /**
     * @brief Gives up the request. The context keeps what the GPU may still be
     * using, for as long as needed.
     */
    void close()
    {
        auto& ctx = Context::instance();
        if (mRequest && mRequest->isSubmitted()) {
            mRequest->clearCallback();
            ctx.releaseReadbackAfterFrame(
                std::make_unique<ReadFromGPUBuffer>(std::move(*mRequest)));
        }
        mRequest.reset();
        if (mViewId != BGFX_INVALID_VIEW)
            ctx.releaseViewId(std::exchange(mViewId, BGFX_INVALID_VIEW));
    }
};

} // namespace vcl::detail

#endif // VCL_BGFX_CANVAS_READS_H
