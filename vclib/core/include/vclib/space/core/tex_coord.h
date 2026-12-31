// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_TEX_COORD_H
#define VCL_SPACE_CORE_TEX_COORD_H

#include "point.h"

namespace vcl {

/**
 * @brief The TexCoord class represents a 2-dimensional texture coordinate
 * containing two scalar values.
 *
 * The TexCoord class template represents a 2-dimensional texture coordinate
 * containing two scalar values. The scalar type of the texture coordinates is a
 * template parameter of the class.
 *
 * The class is a specialization of the Point2 class template, where the two
 * components of the texture coordinate are named `u` and `v`. The class adds
 * setter member functions for setting the `u` and `v` components of the texture
 * coordinate, with an additional assert that the values are in the range [0,
 * 1].
 *
 * Texture coordinates use the bottom-left convention: `(0, 0)` is the
 * bottom-left corner of the image, `u` grows to the right and `v` grows up, so
 * that (u, v, n) is a right-handed frame. This is the convention of every
 * texture coordinate in VCLib. Renderers adapt to it, and the I/O functions of
 * formats with a different convention convert on load and save (e.g. glTF
 * flips `v`).
 *
 * @tparam Scalar: The scalar type of the texture coordinate components.
 *
 * @ingroup space_core
 */
// TODO: TexCoord should inherit from Point2
template<typename Scalar>
class TexCoord
{
    template<typename S>
    friend class TexCoord;

    Point2<Scalar> mCoord;

public:
    using ScalarType = Scalar;

    TexCoord() = default;

    TexCoord(const Scalar& s1, const Scalar& s2) : mCoord(s1, s2) {}

    TexCoord(const Point2<Scalar>& p) : mCoord(p) {}

    template<typename S>
    auto cast() const
    {
        if constexpr (std::is_same<Scalar, S>::value) {
            return *this;
        }
        else {
            TexCoord<S> tmp;
            tmp.mCoord = mCoord.template cast<S>();
            return tmp;
        }
    }

    decltype(auto) u(this auto&& self) { return self.mCoord.x(); }

    decltype(auto) v(this auto&& self) { return self.mCoord.y(); }

    /**
     * @brief Returns a pointer to the underlying contiguous scalar array
     * storing `[u, v]`.
     */
    decltype(auto) data(this auto&& self) { return self.mCoord.data(); }

    void setU(Scalar s)
    {
        assert(s >= 0 && s <= 1);
        mCoord.x() = s;
    }

    void setV(Scalar s)
    {
        assert(s >= 0 && s <= 1);
        mCoord.y() = s;
    }

    void set(Scalar u, Scalar v)
    {
        setU(u);
        setV(v);
    }

    void serialize(std::ostream& os) const { mCoord.serialize(os); }

    void deserialize(std::istream& is) { mCoord.deserialize(is); }

    // operators
    decltype(auto) operator()(this auto&& self, uint i)
    {
        return self.mCoord[i];
    }

    decltype(auto) operator[](this auto&& self, uint i)
    {
        return self.mCoord[i];
    }

    auto operator<=>(const TexCoord& t1) const = default;
};

/* Specialization Aliases */

using TexCoordi = TexCoord<int>;
using TexCoordf = TexCoord<float>;
using TexCoordd = TexCoord<double>;

/* Concepts */

/**
 * @brief A concept representing a TexCoord
 *
 * The concept is satisfied when `T` is a class that instantiates or derives
 * from a TexCoord class of any scalar type.
 *
 * @tparam T: The type to be tested for conformity to the TexCoordConcept.
 *
 * @ingroup space_core
 */
template<typename T>
concept TexCoordConcept = std::derived_from< // same type or derived type
    std::remove_cvref_t<T>,
    TexCoord<typename RemoveRef<T>::ScalarType>>;

} // namespace vcl

#endif // VCL_SPACE_CORE_TEX_COORD_H
