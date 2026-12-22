// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BINDINGS_UTILS_H
#define VCL_BINDINGS_UTILS_H

#include <vclib/meshes.h>

#include <pybind11/numpy.h>
#include <pybind11/operators.h>
#include <pybind11/pybind11.h>

#include <cstdint>
#include <cstring>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>

namespace vcl::bind {

namespace detail {

template<typename It, typename ElemType>
struct NullableElementIterator
{
    using iterator_category = std::forward_iterator_tag;
    using value_type        = std::optional<ElemType>;
    using difference_type   = std::ptrdiff_t;
    using pointer           = const std::optional<ElemType>*;
    using reference         = std::optional<ElemType>;

    It current;

    reference operator*() const
    {
        auto e = *current;
        if (!e.isValid()) {
            return std::nullopt;
        }
        return e;
    }

    NullableElementIterator& operator++()
    {
        ++current;
        return *this;
    }

    NullableElementIterator operator++(int)
    {
        NullableElementIterator tmp = *this;
        ++(*this);
        return tmp;
    }

    bool operator==(const NullableElementIterator& other) const
    {
        return current == other.current;
    }
};

} // namespace detail

using RegisteredTypesSet = std::set<std::type_index>;

inline RegisteredTypesSet registeredTypes;

inline RandomConfig toRConfig(std::optional<uint> seed)
{
    if (seed.has_value())
        return seed.value();
    else
        return std::monostate();
}

template<typename Class, typename... Options>
void defCopy(pybind11::class_<Class, Options...>& c)
{
    using namespace pybind11::literals;

    c.def("copy", [](const Class& self) { return Class(self); });
    c.def("__copy__", [](const Class& self) { return Class(self); });
    c.def(
        "__deepcopy__",
        [](const Class& self, pybind11::dict) { return Class(self); },
        "memo"_a);
}

template<typename Class, typename... Options>
void defRepr(pybind11::class_<Class, Options...>& c)
{
    c.def("__repr__", [](const Class& self) {
        std::stringstream ss;
        ss << self;
        return ss.str();
    });
}

template<typename Class, typename... Options>
void defComparisonOperators(pybind11::class_<Class, Options...>& c)
{
    namespace py = pybind11;

    c.def(py::self == py::self);
    c.def(py::self != py::self);
    c.def(py::self < py::self);
    c.def(py::self <= py::self);
    c.def(py::self > py::self);
    c.def(py::self >= py::self);
}

template<typename Class, typename... Options>
void defArithmeticOperators(pybind11::class_<Class, Options...>& c)
{
    namespace py = pybind11;

    c.def( // -a
        "__neg__",
        [](Class& a) -> Class& {
            a = -a;
            return a;
        },
        py::is_operator());

    c.def( // a+b
        "__add__",
        [](const Class& a, const Class& b) -> Class {
            return a + b;
        },
        py::is_operator());

    c.def( // a+b
        "__add__",
        [](const Class& a, double b) -> Class {
            return a + b;
        },
        py::is_operator());

    c.def( // a-b
        "__sub__",
        [](const Class& a, const Class& b) -> Class {
            return a - b;
        },
        py::is_operator());

    c.def( // a-b
        "__sub__",
        [](const Class& a, double b) -> Class {
            return a - b;
        },
        py::is_operator());

    c.def( // a*b
        "__mul__",
        [](const Class& a, double b) -> Class {
            return a * b;
        },
        py::is_operator());

    c.def( // b*a
        "__rmul__",
        [](const Class& b, double a) -> Class {
            return a * b;
        },
        py::is_operator());

    c.def( // a/b
        "__truediv__",
        [](const Class& a, double b) -> Class {
            return a / b;
        },
        py::is_operator());

    c.def( // a+=b
        "__iadd__",
        [](Class& a, const Class& b) -> Class& {
            a += b;
            return a;
        },
        py::is_operator());

    c.def( // a+=b
        "__iadd__",
        [](Class& a, double b) -> Class& {
            a += b;
            return a;
        },
        py::is_operator());

    c.def( // a-=b
        "__isub__",
        [](Class& a, const Class& b) -> Class& {
            a -= b;
            return a;
        },
        py::is_operator());

    c.def( // a-=b
        "__isub__",
        [](Class& a, double b) -> Class& {
            a -= b;
            return a;
        },
        py::is_operator());

    c.def( // a*=b
        "__imul__",
        [](Class& a, double b) -> Class& {
            a *= b;
            return a;
        },
        py::is_operator());

    c.def( // a/=b
        "__itruediv__",
        [](Class& a, double b) -> Class& {
            a /= b;
            return a;
        },
        py::is_operator());
}

namespace detail {

template<typename T, uint R, uint C>
Eigen::Matrix<double, R, C, Eigen::RowMajor> readStridedBuffer(
    const pybind11::buffer_info& info)
{
    Eigen::Matrix<double, R, C, Eigen::RowMajor> res;
    const auto* base = static_cast<const char*>(info.ptr);

    if constexpr (R == 1 || C == 1) {
        constexpr uint          DIM    = (R == 1) ? C : R;
        const pybind11::ssize_t stride = info.strides[0];
        for (uint i = 0; i < DIM; ++i) {
            T val;
            std::memcpy(
                &val,
                base + static_cast<pybind11::ssize_t>(i) * stride,
                sizeof(T));
            res(i) = static_cast<double>(val);
        }
    }
    else {
        const pybind11::ssize_t rowStride = info.strides[0];
        const pybind11::ssize_t colStride = info.strides[1];
        for (uint i = 0; i < R; ++i) {
            const char* rowPtr =
                base + static_cast<pybind11::ssize_t>(i) * rowStride;
            for (uint j = 0; j < C; ++j) {
                T val;
                std::memcpy(
                    &val,
                    rowPtr + static_cast<pybind11::ssize_t>(j) * colStride,
                    sizeof(T));
                res(i, j) = static_cast<double>(val);
            }
        }
    }

    return res;
}

} // namespace detail

template<uint R, uint C>
Eigen::Matrix<double, R, C, Eigen::RowMajor> pyBufferToEigen(
    const pybind11::buffer& b)
{
    auto info = b.request();
    if constexpr (R == 1 || C == 1) {
        constexpr uint DIM = (R == 1) ? C : R;
        if (info.ndim != 1 || info.shape[0] != DIM) {
            throw std::invalid_argument(
                "Buffer must have shape (" + std::to_string(DIM) + ")");
        }
    }
    else {
        if (info.ndim != 2 || info.shape[0] != R || info.shape[1] != C) {
            throw std::invalid_argument(
                "Buffer must have shape (" + std::to_string(R) + ", " +
                std::to_string(C) + ")");
        }
    }

    if (!info.ptr ||
        info.strides.size() != static_cast<std::size_t>(info.ndim)) {
        throw std::invalid_argument("Invalid buffer");
    }

    if (info.format == pybind11::format_descriptor<std::int32_t>::format()) {
        return detail::readStridedBuffer<std::int32_t, R, C>(info);
    }
    else if (
        info.format == pybind11::format_descriptor<std::int64_t>::format()) {
        return detail::readStridedBuffer<std::int64_t, R, C>(info);
    }
    else if (info.format == pybind11::format_descriptor<long>::format()) {
        return detail::readStridedBuffer<long, R, C>(info);
    }
    else if (info.format == pybind11::format_descriptor<long long>::format()) {
        return detail::readStridedBuffer<long long, R, C>(info);
    }
    else if (info.format == pybind11::format_descriptor<float>::format()) {
        return detail::readStridedBuffer<float, R, C>(info);
    }
    else if (info.format == pybind11::format_descriptor<double>::format()) {
        return detail::readStridedBuffer<double, R, C>(info);
    }
    else {
        throw std::invalid_argument(
            "Buffer type not supported (supported types are: int32, int64, "
            "float32, float64)");
    }
}

/**
 * @brief Central list of all mesh types exposed in the Python bindings.
 */
using BindedMeshTypes = TypeWrapper<
    vcl::PointCloud,
    vcl::EdgeMesh,
    vcl::PolyMesh,
    vcl::PolyEdgeMesh,
    vcl::TriMesh,
    vcl::TriEdgeMesh>;

namespace detail {

template<typename FirstArg, typename... MeshTypes>
void defForMeshTypesImpl(
    FirstArg& firstArg,
    auto&&    function,
    TypeWrapper<MeshTypes...>)
{
    using FType = decltype(function);
    auto call   = [&]<MeshConcept MeshType>() {
        if constexpr (std::invocable<FType, FirstArg&, MeshType>) {
            function.template operator()<MeshType>(firstArg);
        }
    };
    (call.template operator()<MeshTypes>(), ...);
}

template<ElemId ELEM_ID, typename... MeshTypes>
void defForElemTypesImpl(
    pybind11::module_& pymod,
    auto&&             function,
    TypeWrapper<MeshTypes...>)
{
    using FType = decltype(function);
    auto call   = [&]<MeshConcept MeshType>() {
        if constexpr (MeshType::template hasContainerOf<ELEM_ID>()) {
            using ElemType = typename MeshType::template ElementType<ELEM_ID>;
            if constexpr (std::invocable<FType, pybind11::module&, ElemType>) {
                function.template operator()<ElemType>(pymod);
            }
        }
    };
    (call.template operator()<MeshTypes>(), ...);
}

} // namespace detail

/**
 * @brief calls a function for all mesh types, if the function is callable for
 * the specific mesh type. The function takes as a first argument a
 * pybind11::module_ object.
 *
 * The function should be defined in the following way:
 *
 * @code{.cpp}
 * pybind11::module_ m;
 *
 * auto fun = []<MeshConcept MeshType>(
 *                pybind11::module_& m, MeshType = MeshType()) {
 *
 *      // add the function that uses MeshType to the module object
 * };
 *
 * defForAllMeshTypes(m, fun);
 * @endcode
 *
 * The second MeshType argument is there to allow the compiler to deduce the
 * type of the mesh. It must not be used in the lambda body.
 * You can decide for which type of mesh the function should be defined by
 * using the MeshConcept concepts (e.g. if you want to define the function for
 * all mesh types that are FaceMeshConcept, you can use FaceMeshConcept as
 * template argument).
 *
 * @note If the function is defined in a different way, the compiler won't
 * give any error. The function will just not be defined for the specific mesh
 * type.
 *
 * @param pymod
 * @param function
 */
void defForAllMeshTypes(pybind11::module_& pymod, auto&& function)
{
    detail::defForMeshTypesImpl(pymod, function, BindedMeshTypes {});
}

/**
 * @brief calls a function for all mesh types, if the function is callable for
 * the specific mesh type. The function takes as a first argument a
 * pybind11::class_ object.
 *
 * The function should be defined in the following way:
 *
 * @code{.cpp}
 * pybind11::class_<MyClass> c;
 *
 * auto fun = []<MeshConcept MeshType>(
 *                pybind11::class_<MyClass>& c, MeshType = MeshType()) {
 *
 *      // add the function that uses MeshType to the class_ object
 * };
 *
 * defForAllMeshTypes(c, fun);
 * @endcode
 *
 * The second MeshType argument is there to allow the compiler to deduce the
 * type of the mesh. It must not be used in the lambda body.
 * You can decide for which type of mesh the function should be defined by
 * using the MeshConcept concepts (e.g. if you want to define the function for
 * all mesh types that are FaceMeshConcept, you can use FaceMeshConcept as
 * template argument).
 *
 * @note If the function is defined in a different way, the compiler won't
 * give any error. The function will just not be defined for the specific mesh
 * type.
 *
 * @param pyclass
 * @param function
 */
template<typename C, typename... Options>
void defForAllMeshTypes(
    pybind11::class_<C, Options...>& pyclass,
    auto&&                           function)
{
    detail::defForMeshTypesImpl(pyclass, function, BindedMeshTypes {});
}

/**
 * @brief calls a function for all Vertex types, if the function is callable for
 * the specific Vertex type. The function takes as a first argument a
 * pybind11::module_ object.
 *
 * The function should be defined in the following way:
 *
 * @code{.cpp}
 * pybind11::module_ m;
 *
 * auto fun = []<VertexConcept VertexType>(
 *                pybind11::module_& m, VertexType = VertexType()) {
 *
 *      // add the function that uses VertexType to the module object
 * };
 *
 * defForAllVertexTypes(m, fun);
 * @endcode
 *
 * The second VertexType argument is there to allow the compiler to deduce the
 * type of the Vertex. It must not be used in the lambda body.
 * You can decide for which type of mesh the function should be defined by
 * constraining the VertexConcept concepts.
 *
 * @note If the function is defined in a different way, the compiler won't
 * give any error. The function will just not be defined for the specific mesh
 * type.
 *
 * @param pymod
 * @param function
 */
void defForAllVertexTypes(pybind11::module_& pymod, auto&& function)
{
    detail::defForElemTypesImpl<ElemId::VERTEX>(
        pymod, function, BindedMeshTypes {});
}

/**
 * @brief calls a function for all Face types, if the function is callable for
 * the specific Face type. The function takes as a first argument a
 * pybind11::module_ object.
 *
 * The function should be defined in the following way:
 *
 * @code{.cpp}
 * pybind11::module_ m;
 *
 * auto fun = []<FaceConcept FaceType>(
 *                pybind11::module_& m, FaceType = FaceType()) {
 *
 *      // add the function that uses FaceType to the module object
 * };
 *
 * defForAllFaceTypes(m, fun);
 * @endcode
 *
 * The second FaceType argument is there to allow the compiler to deduce the
 * type of the Face. It must not be used in the lambda body.
 * You can decide for which type of mesh the function should be defined by
 * constraining the FaceConcept concepts.
 *
 * @note If the function is defined in a different way, the compiler won't
 * give any error. The function will just not be defined for the specific mesh
 * type.
 *
 * @param pymod
 * @param function
 */
void defForAllFaceTypes(pybind11::module_& pymod, auto&& function)
{
    detail::defForElemTypesImpl<ElemId::FACE>(
        pymod, function, BindedMeshTypes {});
}

/**
 * @brief calls a function for all Edge types, if the function is callable for
 * the specific Edge type. The function takes as a first argument a
 * pybind11::module_ object.
 *
 * The function should be defined in the following way:
 *
 * @code{.cpp}
 * pybind11::module_ m;
 *
 * auto fun = []<EdgeConcept EdgeType>(
 *                pybind11::module_& m, EdgeType = EdgeType()) {
 *
 *      // add the function that uses EdgeType to the module object
 * };
 *
 * defForAllEdgeTypes(m, fun);
 * @endcode
 *
 * The second EdgeType argument is there to allow the compiler to deduce the
 * type of the Edge. It must not be used in the lambda body.
 * You can decide for which type of mesh the function should be defined by
 * constraining the EdgeConcept concepts.
 *
 * @note If the function is defined in a different way, the compiler won't
 * give any error. The function will just not be defined for the specific mesh
 * type.
 *
 * @param pymod
 * @param function
 */
void defForAllEdgeTypes(pybind11::module_& pymod, auto&& function)
{
    detail::defForElemTypesImpl<ElemId::EDGE>(
        pymod, function, BindedMeshTypes {});
}

/**
 * @brief Converts a (N, DIM) NumPy array or Python sequence of
 * Points/coordinates into a std::vector<Point<double, DIM>>.
 */
template<uint DIM>
std::vector<Point<double, DIM>> pyToPointVector(pybind11::handle obj)
{
    namespace py = pybind11;
    using P      = Point<double, DIM>;

    if (py::isinstance<py::array>(obj)) {
        auto arr = py::reinterpret_borrow<py::array>(obj);
        if (arr.ndim() != 2 || static_cast<uint>(arr.shape(1)) != DIM) {
            throw std::invalid_argument(
                "Expected a 2D array of shape (N, " + std::to_string(DIM) +
                ").");
        }
        char kind = arr.dtype().kind();
        if (kind != 'f' && kind != 'i' && kind != 'u') {
            throw std::invalid_argument(
                "Expected a numeric array for point coordinates.");
        }
        auto typed =
            py::array_t<double, py::array::c_style | py::array::forcecast>::
                ensure(arr);
        if (!typed) {
            throw std::invalid_argument("Failed to convert point array.");
        }
        auto           r = typed.template unchecked<2>();
        std::size_t    n = static_cast<std::size_t>(typed.shape(0));
        std::vector<P> pts(n);
        for (std::size_t i = 0; i < n; ++i) {
            for (uint d = 0; d < DIM; ++d) {
                pts[i](d) = r(i, d);
            }
        }
        return pts;
    }

    if (py::isinstance<py::sequence>(obj) && !py::isinstance<py::str>(obj) &&
        !py::isinstance<py::bytes>(obj)) {
        py::sequence   seq = obj.cast<py::sequence>();
        std::size_t    n   = seq.size();
        std::vector<P> pts;
        pts.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            py::handle item = seq[i];
            if (py::isinstance<P>(item)) {
                pts.push_back(item.cast<P>());
            }
            else if (py::isinstance<py::buffer>(item)) {
                pts.emplace_back(
                    pyBufferToEigen<1, DIM>(item.cast<py::buffer>())
                        .transpose());
            }
            else if (
                py::isinstance<py::sequence>(item) &&
                !py::isinstance<py::str>(item) &&
                !py::isinstance<py::bytes>(item)) {
                py::sequence s = item.cast<py::sequence>();
                if (s.size() != DIM) {
                    throw std::invalid_argument(
                        "Expected point sequence of length " +
                        std::to_string(DIM) + ".");
                }
                P p;
                for (uint d = 0; d < DIM; ++d) {
                    p(d) = s[d].cast<double>();
                }
                pts.push_back(p);
            }
            else {
                throw std::invalid_argument(
                    "Expected Point" + std::to_string(DIM) +
                    " or coordinate sequence.");
            }
        }
        return pts;
    }

    throw std::invalid_argument(
        "Expected a (N, " + std::to_string(DIM) +
        ") array or sequence of points.");
}

} // namespace vcl::bind

#endif // VCL_BINDINGS_UTILS_H
