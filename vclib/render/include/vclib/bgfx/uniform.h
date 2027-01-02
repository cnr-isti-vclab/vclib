// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_UNIFORM_H
#define VCL_BGFX_UNIFORM_H

#include <vclib/base.h>
#include <vclib/bgfx/context.h>

#include <bgfx/bgfx.h>

#include <string>

namespace vcl {

/**
 * @brief The Uniform class wraps a bgfx::UniformHandle and provides a simple
 * interface to set the uniform data.
 *
 * It manages the lifetime of the bgfx::UniformHandle: each instance of this
 * class creates a new bgfx::UniformHandle and destroys it when the instance
 * goes out of scope. This simplifies resource management for shader uniforms.
 */
class Uniform
{
    bgfx::UniformHandle     mUniformHandle = BGFX_INVALID_HANDLE;
    std::string             mUniformName;
    bgfx::UniformType::Enum mUniformType = bgfx::UniformType::Count;
    bgfx::UniformFreq::Enum mUniformFreq = bgfx::UniformFreq::Draw;
    uint16_t mArraySize = 1; // for array uniforms, the number of elements

public:
    /**
     * @brief Default constructor. Creates an invalid Uniform.
     */
    Uniform() = default;

    /**
     * @brief Creates a new shader uniform.
     * @param[in] name: The name of the uniform. It must match the name used in
     * the shader.
     * @param[in] type: The data type of the uniform.
     * @param[in] size: The number of elements for array uniforms (default is 1
     * for non-array uniforms).
     * @param[in] freq: How often the uniform changes: at each draw call (set it
     * with bind()) or at each view (set it with bindToView()).
     */
    Uniform(
        const std::string&      name,
        bgfx::UniformType::Enum type,
        uint16_t                size = 1,
        bgfx::UniformFreq::Enum freq = bgfx::UniformFreq::Draw) :
            mUniformName(name), mUniformType(type), mUniformFreq(freq),
            mArraySize(size)
    {
        Context::instance(); // creates the context, if not done yet
        mUniformHandle = bgfx::createUniform(name.c_str(), freq, type, size);
    }

    // Copying a Uniform is not allowed
    Uniform(const Uniform& oth) = delete;

    /**
     * @brief Move constructor.
     * @param[in] oth: The Uniform to move from.
     */
    Uniform(Uniform&& oth) { swap(oth); }

    /**
     * @brief Destructor. Destroys the underlying bgfx::UniformHandle.
     */
    ~Uniform() { destroy(); }

    /**
     * @brief Destroys the underlying bgfx::UniformHandle and invalidates it.
     * This is useful for clearing the uniform before Context shutdown.
     */
    void destroy()
    {
        if (bgfx::isValid(mUniformHandle)) {
            // after the context shutdown, bgfx has already freed it
            if (Context::isInitialized())
                bgfx::destroy(mUniformHandle);
            mUniformHandle = BGFX_INVALID_HANDLE;
        }
    }

    // Copying a Uniform is not allowed
    Uniform& operator=(const Uniform& oth) = delete;

    /**
     * @brief Move assignment operator.
     * @param[in] oth: The Uniform to move from.
     * @return A reference to this Uniform.
     */
    Uniform& operator=(Uniform&& oth)
    {
        swap(oth);
        return *this;
    }

    /**
     * @brief Swaps the content of this Uniform with another.
     * @param[in] oth: The other Uniform to swap with.
     */
    void swap(Uniform& oth)
    {
        using std::swap;
        swap(mUniformHandle, oth.mUniformHandle);
        swap(mUniformName, oth.mUniformName);
        swap(mUniformType, oth.mUniformType);
        swap(mUniformFreq, oth.mUniformFreq);
        swap(mArraySize, oth.mArraySize);
    }

    /**
     * @brief Swaps two Uniform objects.
     * @param[in] a: The first Uniform.
     * @param[in] b: The second Uniform.
     */
    friend void swap(Uniform& a, Uniform& b) { a.swap(b); }

    /**
     * @brief Checks if the Uniform is valid (i.e., if it has a valid
     * bgfx::UniformHandle).
     * @return true if the Uniform is valid, false otherwise.
     */
    bool isValid() const { return bgfx::isValid(mUniformHandle); }

    /**
     * @brief Returns the underlying bgfx::UniformHandle.
     * @return The handle to the uniform.
     */
    bgfx::UniformHandle handle() const { return mUniformHandle; }

    /**
     * @brief Returns the name of the uniform.
     * @return The uniform's name.
     */
    const std::string& name() const { return mUniformName; }

    /**
     * @brief Returns the type of the uniform.
     * @return The uniform's type.
     */
    bgfx::UniformType::Enum type() const { return mUniformType; }

    /**
     * @brief Returns the array size of the uniform (number of elements for
     * array uniforms, 1 for non-array uniforms).
     * @return The uniform's array size.
     */
    uint16_t arraySize() const { return mArraySize; }

    /**
     * @brief Sets the uniform data for the next draw call.
     *
     * Call it before the bgfx::submit() (or bgfx::dispatch()) that needs the
     * data. The data pointer must point to a memory block that matches the
     * uniform's type and size.
     *
     * The uniform must have been created with `bgfx::UniformFreq::Draw`.
     *
     * @param[in] data: A pointer to the uniform data.
     */
    void bind(const void* data) const
    {
        assert(mUniformFreq == bgfx::UniformFreq::Draw);
        bgfx::setUniform(mUniformHandle, data, mArraySize);
    }

    /**
     * @brief Sets the uniform data for the next draw call, specifying the
     * number of elements for array uniforms.
     *
     * Call it before the bgfx::submit() (or bgfx::dispatch()) that needs the
     * data. The data pointer must point to a memory block that matches the
     * uniform's type and the given number of elements (for non-array uniforms,
     * this should be 1).
     *
     * The uniform must have been created with `bgfx::UniformFreq::Draw`.
     *
     * @param[in] data: A pointer to the uniform data.
     * @param[in] numElements: The number of elements to set for array uniforms.
     */
    void bind(const void* data, uint16_t numElements) const
    {
        assert(mUniformFreq == bgfx::UniformFreq::Draw);
        assert(numElements <= mArraySize);
        bgfx::setUniform(mUniformHandle, data, numElements);
    }

    /**
     * @brief Sets the uniform data for all the draw calls of a view.
     *
     * Use it for the data shared by the draw calls of a view (e.g. the light of
     * a viewer). Data set once with bind() belongs only to the next draw call,
     * and reaches the others only if bgfx, which sorts them, draws them later.
     *
     * The uniform must have been created with `bgfx::UniformFreq::View`.
     *
     * @param[in] viewId: The view.
     * @param[in] data: A pointer to the uniform data.
     */
    void bindToView(bgfx::ViewId viewId, const void* data) const
    {
        assert(mUniformFreq == bgfx::UniformFreq::View);
        bgfx::setViewUniform(viewId, mUniformHandle, data, mArraySize);
    }
};

} // namespace vcl

#endif // VCL_BGFX_UNIFORM_H
