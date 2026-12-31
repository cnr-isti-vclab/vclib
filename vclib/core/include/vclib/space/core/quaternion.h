// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_QUATERNION_H
#define VCL_SPACE_CORE_QUATERNION_H

#include "matrix.h"
#include "point.h"

namespace vcl {

/**
 * @brief Quaternion class.
 *
 * This class represents a quaternion, `w + xi + yj + zk` vector with a scalar
 * part and a vector part.
 *
 * Note that the scalar part is stored in the `w` component, while the vector
 * part is stored in the `x`, `y` and `z` components.
 *
 * @note Internally (e.g., via `coeffs()` or when constructing from a raw
 * `const Scalar*` buffer or 4D vector), the coefficients are stored in
 * `[x, y, z, w]` order: index `0` is `x` and index `3` is `w`.
 *
 * @warning Conversely, the 4-scalar constructor `Quaternion(w, x, y, z)`
 * (inherited from `Eigen::Quaternion`) and `set(w, x, y, z)` take the scalar
 * `w` component **first**, in `(w, x, y, z)` order.
 *
 * @tparam Scalar: the scalar used to represent the quaternion.
 *
 * @ingroup space_core
 */
template<typename Scalar>
class Quaternion : public Eigen::Quaternion<Scalar>
{
    using Base = Eigen::Quaternion<Scalar>;

public:
    // inherit Base constructors
    using Base::Base;

    // inherit Base operators
    using Base::operator*;
    using Base::operator*=;

    /**
     * @brief The Scalar type of the Quaternion.
     */
    using ScalarType = Scalar;

    /**
     * @brief Constructs a quaternion representing the identity rotation
     * (w = 1, 0, 0, 0).
     */
    Quaternion() : Base(1, 0, 0, 0) {}

    template<typename S, int Options>
    Quaternion(const Eigen::Quaternion<S, Options>& q) : Base(q)
    {
    }

    Quaternion(const Scalar& angle, const Point3<Scalar>& axis) :
            Base(Eigen::AngleAxis<Scalar>(angle, axis))
    {
    }

    Quaternion(const Matrix44<Scalar>& rotMatrix) :
            Base(Matrix33<Scalar>(rotMatrix.block(0, 0, 3, 3)))
    {
    }

    /**
     * @brief Constructs the quaternion that will represent the rotation between
     * the two arbitrary vectors a and b.
     *
     * In other words, the built rotation represent a rotation sending the line
     * of direction a to the line of direction b, both lines passing through the
     * origin.
     *
     * @param[in] a: first input vector.
     * @param[in] b: second input vector.
     */
    Quaternion(const Point3<Scalar>& a, const Point3<Scalar>& b)
    {
        Base::setFromTwoVectors(a, b);
    }

    /**
     * @brief Casts the Quaternion object to a different scalar type.
     *
     * The function returns a new Quaternion object with each scalar value
     * casted to a different type.
     *
     * @tparam S: The scalar type to cast to.
     *
     * @return A new Quaternion object with each scalar value casted to a
     * different type.
     */
    template<typename S>
    auto cast() const
    {
        if constexpr (std::is_same_v<Scalar, S>) {
            return *this;
        }
        else {
            return Quaternion<S>(Base::template cast<S>());
        }
    }

    constexpr uint size() const { return 4; }

    // void setIdentity() { mQ.setIdentity(); }

    void set(const Scalar& w, const Scalar& x, const Scalar& y, const Scalar& z)
    {
        Base::w() = w;
        Base::x() = x;
        Base::y() = y;
        Base::z() = z;
    }

    void setFromAngleAxis(const Scalar& angle, const Point3<Scalar>& axis)
    {
        *this = Base(Eigen::AngleAxis<Scalar>(angle, axis));
    }

    /**
     * @brief Serializes the quaternion to the given output stream.
     * @param[in] os: The output stream.
     */
    void serialize(std::ostream& os) const
    {
        vcl::serializeN(os, Base::coeffs().data(), 4);
    }

    /**
     * @brief Deserializes the quaternion from the given input stream.
     * @param[in] is: The input stream.
     */
    void deserialize(std::istream& is)
    {
        vcl::deserializeN(is, Base::coeffs().data(), 4);
    }

    /**
     * @brief Computes the hash value of the quaternion.
     *
     * This function computes a hash value of the quaternion, which can be used
     * for hashing and comparison purposes.
     *
     * @return The hash value of the quaternion.
     */
    std::size_t hash() const
    {
        std::size_t h = 0;
        for (size_t i = 0; i < 4; ++i)
            hashCombine(h, Base::coeffs()(i));
        return h;
    }

    /**
     * @brief Quaternion-Vector multiplication.
     *
     * Corresponds to the operation q * v * q^{-1} where q is the quaternion and
     * v is the vector.
     *
     * @param[in] p: The vector to rotate.
     * @return The rotated vector.
     */
    Point3<Scalar> operator*(const Point3<Scalar>& p) const
    {
        Eigen::Matrix<Scalar, 3, 1> fc = Base::vec().cross(p);

        Eigen::Matrix<Scalar, 3, 1> fd = p * Base::w();

        Eigen::Matrix<Scalar, 3, 1> s = fc + fd;

        Eigen::Matrix<Scalar, 3, 1> sc = Base::vec().cross(s);

        return Point3<Scalar>(p + sc * 2.0);
    }
};

/**
 * @brief A convenience alias for Quaternion with floating-point components.
 *
 * The Quaternionf alias is a shorthand for a Quaternion class template
 * specialization with floating-point components.
 *
 * @ingroup space_core
 */
using Quaternionf = Quaternion<float>;

/**
 * @brief A convenience alias for Quaternion with double-precision
 * floating-point components.
 *
 * The Quaterniond alias is a shorthand for a Quaternion class template
 * specialization with double-precision floating-point components.
 *
 * @ingroup space_core
 */
using Quaterniond = Quaternion<double>;

} // namespace vcl

#endif // VCL_SPACE_CORE_QUATERNION_H
