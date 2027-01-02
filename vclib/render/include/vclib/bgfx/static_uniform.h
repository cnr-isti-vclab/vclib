// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_STATIC_UNIFORM_H
#define VCL_BGFX_STATIC_UNIFORM_H

#include <vclib/bgfx/context.h>
#include <vclib/bgfx/uniform.h>

#include <string>

namespace vcl {

/**
 * @brief The StaticUniform class wraps a vcl::Uniform to be used as a static
 * variable, shared by all the objects that need it.
 *
 * A static variable outlives bgfx, which is shut down with the Context. So the
 * bgfx uniform is created at the first use and registered in the Context, which
 * destroys it just before the shutdown.
 *
 * Without the registration, the uniform would keep its handle:
 *
 * - at the shutdown, bgfx would report a leak, or abort in debug builds if the
 *   uniform is set per view;
 * - in another Context (e.g. of a second application in the same program), the
 *   handle would look valid, so the uniform would not be created again. But
 *   that handle does not exist there, or belongs to another uniform.
 *
 * @warning Use this class only for static or global variables: the Context
 * keeps a reference to the uniform until the shutdown. Objects that own their
 * uniforms use vcl::Uniform.
 *
 * @warning The first use is not thread-safe: do it in the main thread, or
 * synchronize it externally.
 */
class StaticUniform
{
    vcl::Uniform            mUniform;
    std::string             mName;
    bgfx::UniformType::Enum mType;
    uint16_t                mSize;
    bgfx::UniformFreq::Enum mFreq;

public:
    /**
     * @brief Creates the variable only: the bgfx uniform is created at the
     * first use.
     * @param[in] name: The name of the uniform.
     * @param[in] type: The data type of the uniform.
     * @param[in] size: The number of elements for array uniforms.
     * @param[in] freq: How often the uniform changes (see vcl::Uniform).
     */
    StaticUniform(
        std::string             name,
        bgfx::UniformType::Enum type,
        uint16_t                size = 1,
        bgfx::UniformFreq::Enum freq = bgfx::UniformFreq::Draw) :
            mName(std::move(name)), mType(type), mSize(size), mFreq(freq)
    {
    }

    // Copying and moving a StaticUniform is not allowed: the Context keeps a
    // reference to its uniform
    StaticUniform(const StaticUniform&)            = delete;
    StaticUniform& operator=(const StaticUniform&) = delete;

    /**
     * @brief Returns the underlying vcl::Uniform. If it does not exist in the
     * current Context, it is created and registered.
     * @return A reference to the uniform.
     */
    const vcl::Uniform& get()
    {
        if (!mUniform.isValid()) {
            mUniform = vcl::Uniform(mName, mType, mSize, mFreq);
            Context::instance().registerStaticUniform(mUniform);
        }
        return mUniform;
    }

    /**
     * @brief Checks if the underlying uniform exists: it does from its first
     * use to the shutdown of the Context.
     * @return true if the uniform exists, false otherwise.
     */
    bool isValid() const { return mUniform.isValid(); }

    /**
     * @brief Sets the uniform data for the next draw call.
     * @param[in] data: A pointer to the uniform data.
     */
    void bind(const void* data) { get().bind(data); }

    /**
     * @brief Sets the uniform data for the next draw call, specifying the
     * number of elements for array uniforms.
     * @param[in] data: A pointer to the uniform data.
     * @param[in] numElements: The number of elements to set.
     */
    void bind(const void* data, uint16_t numElements)
    {
        get().bind(data, numElements);
    }

    /**
     * @brief Sets the uniform data for all the draw calls of a view (see
     * vcl::Uniform::bindToView()).
     * @param[in] viewId: The view.
     * @param[in] data: A pointer to the uniform data.
     */
    void bindToView(bgfx::ViewId viewId, const void* data)
    {
        get().bindToView(viewId, data);
    }
};

} // namespace vcl

#endif // VCL_BGFX_STATIC_UNIFORM_H
