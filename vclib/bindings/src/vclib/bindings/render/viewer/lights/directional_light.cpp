// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/viewer/lights/directional_light.h>
#include <vclib/bindings/utils.h>
#include <vclib/render/viewer/lights/directional_light.h>

namespace vcl::bind {

void initDirectionalLight(pybind11::module& m)
{
    namespace py = pybind11;

    using Scalar    = double;
    using LightType = DirectionalLight<Scalar>;
    using PointType = typename LightType::PointType;

    py::class_<LightType> c(m, "DirectionalLight");
    c.def(py::init<>());
    c.def(
        py::init<const PointType&, const Color&>(),
        py::arg("direction"),
        py::arg("color") = Color(Color::White));
    defCopy(c);

    c.def("direction", [](const LightType& l) { return l.direction(); });
    c.def(
        "set_direction",
        [](LightType& l, const PointType& dir) { l.direction() = dir; },
        py::arg("direction"));

    c.def("color", [](const LightType& l) { return l.color(); });
    c.def(
        "set_color",
        [](LightType& l, const Color& col) { l.color() = col; },
        py::arg("color"));

    c.def("reset", &LightType::reset);
}

} // namespace vcl::bind
