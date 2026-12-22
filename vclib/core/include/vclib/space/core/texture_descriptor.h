// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_TEXTURE_DESCRIPTOR_H
#define VCL_SPACE_CORE_TEXTURE_DESCRIPTOR_H

#include <vclib/base.h>

#include <string>
#include <string_view>

namespace vcl {

/**
 * @class TextureDescriptor
 * @brief Describes the properties of a texture, such as its source path and
 * rendering parameters.
 *
 * This class encapsulates metadata for a texture, including its path (see
 * path()), minification and magnification filters, and texture coordinate
 * wrapping modes. The enum values for filters and wrap modes follow the
 * glTF 2.0 specification.
 * @ingroup space_core
 */
class TextureDescriptor
{
public:
    /**
     * @enum MinificationFilter
     * @brief Defines the texture minification filter modes, following the
     * glTF 2.0 specification. The minification filter is used when the pixel
     * being textured maps to an area greater than one texel.
     */
    enum class MinificationFilter {
        NONE    = -1,   ///< No filter specified.
        NEAREST = 9728, ///< Nearest neighbor filtering.
        LINEAR,         ///< Linear filtering.
        NEAREST_MIPMAP_NEAREST =
            9984, ///< Nearest neighbor filtering with the nearest mipmap level.
        LINEAR_MIPMAP_NEAREST, ///< Linear filtering with the nearest mipmap
                               ///< level.
        NEAREST_MIPMAP_LINEAR, ///< Nearest neighbor filtering with linear
                               ///< interpolation between mipmap levels.
        LINEAR_MIPMAP_LINEAR   ///< Linear filtering with linear interpolation
                               ///< between mipmap levels (trilinear filtering).
    };

    /**
     * @enum MagnificationFilter
     * @brief Defines the texture magnification filter modes, following the
     * glTF 2.0 specification. The magnification filter is used when the pixel
     * being textured maps to an area less than or equal to one texel.
     */
    enum class MagnificationFilter {
        NONE    = -1,   ///< No filter specified.
        NEAREST = 9728, ///< Nearest neighbor filtering.
        LINEAR          ///< Linear filtering.
    };

    /**
     * @enum WrapMode
     * @brief Defines the texture wrapping modes for S (U) and T (V)
     * coordinates, following the glTF 2.0 specification.
     */
    enum class WrapMode {
        REPEAT        = 10497,  ///< The texture repeats.
        CLAMP_TO_EDGE = 33071,  ///< The texture coordinates are clamped to the
                                ///< [0.0, 1.0] range.
        MIRRORED_REPEAT = 33648 ///< The texture repeats in a mirrored fashion.
    };

private:
    std::string        mPath; ///< The file path to the texture source.
    MinificationFilter mMinFilter =
        MinificationFilter::NONE; ///< The minification filter mode.
    MagnificationFilter mMagFilter =
        MagnificationFilter::NONE; ///< The magnification filter mode.
    WrapMode mWrapU =
        WrapMode::REPEAT; ///< The wrap mode for the U (S) texture coordinate.
    WrapMode mWrapV =
        WrapMode::REPEAT; ///< The wrap mode for the V (T) texture coordinate.

public:
    /**
     * @brief The prefix of the paths that identify an image embedded in a mesh
     * file.
     */
    static constexpr std::string_view EMBEDDED_PREFIX = "embedded:";

    /**
     * @brief Default constructor. Initializes with an empty path and default
     * filter/wrap modes.
     */
    TextureDescriptor() {}

    /**
     * @brief Constructs a TextureDescriptor from a path (see path()).
     *
     * Filter/wrap modes are initialized to default values.
     *
     * @param[in] path: The path of the texture.
     */
    TextureDescriptor(const std::string& path) : mPath(path) {}

    /**
     * @brief Checks whether the texture descriptor is null (i.e., has an empty
     * path).
     * @return true if the path is empty, false otherwise.
     */
    bool isNull() const { return mPath.empty(); }

    /**
     * @brief Gets a mutable reference to the path of the texture.
     *
     * It is the path of an image file, absolute or relative to the base path of
     * the mesh, or `embedded:<name>` for an image embedded in a mesh file
     * (e.g., glTF/GLB buffer view or data URI), which has no file on disk.
     *
     * @return A reference to the path of the texture.
     */
    decltype(auto) path(this auto&& self) { return (self.mPath); }

    /**
     * @brief Gets a mutable reference to the minification filter of the
     * texture.
     * @return A reference to the minification filter mode.
     */
    decltype(auto) minFilter(this auto&& self) { return (self.mMinFilter); }

    /**
     * @brief Gets a mutable reference to the magnification filter of the
     * texture.
     * @return A reference to the magnification filter mode.
     */
    decltype(auto) magFilter(this auto&& self) { return (self.mMagFilter); }

    /**
     * @brief Gets a mutable reference to the wrap mode for the U (S) texture
     * coordinate.
     * @return A reference to the U wrap mode.
     */
    decltype(auto) wrapU(this auto&& self) { return (self.mWrapU); }

    /**
     * @brief Gets a mutable reference to the wrap mode for the V (T) texture
     * coordinate.
     * @return A reference to the V wrap mode.
     */
    decltype(auto) wrapV(this auto&& self) { return (self.mWrapV); }

    /**
     * @brief Returns whether the path identifies an image embedded in a mesh
     * file, that is, whether it starts with EMBEDDED_PREFIX.
     * @return true if the image of the texture is embedded.
     */
    bool embedded() const { return mPath.starts_with(EMBEDDED_PREFIX); }

    /**
     * @brief Serializes the TextureDescriptor to an output stream.
     * @param[in/out] os: The output stream.
     */
    void serialize(std::ostream& os) const
    {
        vcl::serialize(os, mPath);
        vcl::serialize(os, mMinFilter, mMagFilter, mWrapU, mWrapV);
    }

    /**
     * @brief Deserializes the TextureDescriptor from an input stream.
     * @param[in/out] is: The input stream.
     */
    void deserialize(std::istream& is)
    {
        vcl::deserialize(is, mPath);
        vcl::deserialize(is, mMinFilter, mMagFilter, mWrapU, mWrapV);
    }

    /**
     * @brief Compares this TextureDescriptor with another for equality.
     * @param[in] other: The other TextureDescriptor to compare against.
     * @return true if all members are equal, false otherwise.
     */
    bool operator==(const TextureDescriptor& other) const = default;
};

/* Concepts */

/**
 * @brief A concept representing a TextureDescriptor.
 *
 * The concept is satisfied when `T` is a class that instantiates or derives
 * from a TextureDescriptor class.
 *
 * @tparam T: The type to be tested for conformity to the TextureConcept.
 *
 * @ingroup space_core
 */
template<typename T>
concept TextureDescriptorConcept =
    std::derived_from<std::remove_cvref_t<T>, TextureDescriptor>;

} // namespace vcl

#endif // VCL_SPACE_CORE_TEXTURE_DESCRIPTOR_H
