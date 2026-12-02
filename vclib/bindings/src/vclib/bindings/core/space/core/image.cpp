// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/space/core/image.h>
#include <vclib/bindings/utils.h>

#include <vclib/space/core.h>

#include <pybind11/numpy.h>

namespace vcl::bind {

void initImage(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<Image> c(m, "Image", py::buffer_protocol());

    using enum Image::ColorSpace;
    py::enum_<Image::ColorSpace> cs(c, "ColorSpace");
    cs.value("UNKNOWN", UNKNOWN);
    cs.value("LINEAR", LINEAR);
    cs.value("SRGB", SRGB);
    cs.export_values();

    c.def(py::init<>());
    defCopy(c);

    auto bufferGetter = [](const Image& img) -> py::buffer_info {
        void*       ptr      = (img.isNull() || img.data() == nullptr) ?
                                   nullptr :
                                   const_cast<unsigned char*>(img.data());
        py::ssize_t h        = img.height();
        py::ssize_t w        = img.width();
        py::ssize_t elemSize = sizeof(uint8_t);
        return py::buffer_info(
            ptr,
            elemSize,
            py::format_descriptor<uint8_t>::format(),
            3,
            {h, w, py::ssize_t(4)},
            {w * py::ssize_t(4) * elemSize,
             py::ssize_t(4) * elemSize,
             elemSize},
            true);
    };

    c.def_buffer(bufferGetter);

    c.def(
        "__array__",
        [bufferGetter](
            py::object self, py::object /*dtype*/, py::object /*copy*/) {
            const auto&     img  = self.cast<const Image&>();
            py::buffer_info info = bufferGetter(img);
            return py::array(info, self);
        },
        py::arg("dtype") = py::none(),
        py::arg("copy")  = py::none());

    c.def("to_numpy", [bufferGetter](py::object self) {
        const auto&     img  = self.cast<const Image&>();
        py::buffer_info info = bufferGetter(img);
        return py::array(info, self);
    });

    c.def("is_null", &Image::isNull);
    c.def("height", &Image::height);
    c.def("width", &Image::width);
    c.def("size_in_bytes", &Image::sizeInBytes);
    c.def_property(
        "color_space",
        py::overload_cast<>(&Image::colorSpace, py::const_),
        [](Image& img, Image::ColorSpace space) { img.colorSpace() = space; });
    c.def("pixel", &Image::pixel, py::arg("i"), py::arg("j"));
    c.def(
        "mirror",
        &Image::mirror,
        py::arg("horizontal") = false,
        py::arg("vertical")   = true);
    c.def(
        "is_almost_equal",
        &Image::isAlmostEqual,
        py::arg("other"),
        py::arg("color_tolerance")                   = 0,
        py::arg("failed_pixel_tolerance_percentage") = 0.0f);
}

} // namespace vcl::bind
