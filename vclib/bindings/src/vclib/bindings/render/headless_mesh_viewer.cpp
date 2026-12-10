// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/bindings/render/headless_mesh_viewer.h>
#include <vclib/bindings/render/mesh_viewer_common.h>
#include <vclib/render/headless_mesh_viewer.h>
#include <vclib/render/mesh_viewer.h>

#include <pybind11/stl.h>

#include <memory>
#include <vector>

namespace vcl::bind {

void initHeadlessMeshViewer(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<HeadlessMeshViewer, std::shared_ptr<HeadlessMeshViewer>> c(
        m, "HeadlessMeshViewer");

    c.def(
        py::init([](const std::string& title, uint width, uint height) {
            return makeContextBoundShared<HeadlessMeshViewer>(
                title, width, height);
        }),
        py::arg("title")  = "VCLib Headless Mesh Viewer",
        py::arg("width")  = 1024,
        py::arg("height") = 768);

    c.def(
        "resize",
        &HeadlessMeshViewer::resize,
        py::arg("width"),
        py::arg("height"));
    c.def("width", &HeadlessMeshViewer::width);
    c.def("height", &HeadlessMeshViewer::height);

    c.def(
        "screenshot",
        [](HeadlessMeshViewer& self,
           const std::string&  filename,
           uint multiplier) { return self.screenshot(filename, multiplier); },
        py::arg("filename"),
        py::arg("multiplier") = 1,
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "screenshot",
        [](HeadlessMeshViewer& self, vcl::Image& image, uint multiplier) {
            return self.screenshot(image, multiplier);
        },
        py::arg("image"),
        py::arg("multiplier") = 1,
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "screenshot",
        [](HeadlessMeshViewer& self, uint multiplier) {
            return self.screenshot(multiplier);
        },
        py::arg("multiplier") = 1,
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "screenshot_image",
        [](HeadlessMeshViewer& self, uint multiplier) {
            return self.screenshot(multiplier);
        },
        py::arg("multiplier") = 1,
        py::call_guard<py::gil_scoped_release>());

    c.def("push_default_editors", [](HeadlessMeshViewer& self) {
        vcl::pushDefaultEditors(self);
    });

    populateCommonMeshViewerBindings(c);

    c.def("reset_camera", &HeadlessMeshViewer::resetCamera);
    c.def_property(
        "background_color",
        [](const HeadlessMeshViewer& self) {
            return Color(self.backgroundColor());
        },
        &HeadlessMeshViewer::setBackgroundColor);
    c.def(
        "set_panorama", &HeadlessMeshViewer::setPanorama, py::arg("panorama"));
    c.def("light", [](const HeadlessMeshViewer& self) {
        auto l = self.light();
        return DirectionalLight<double>(
            l.direction().cast<double>(), l.color());
    });
    c.def_property(
        "light_direction",
        [](const HeadlessMeshViewer& self) {
            return self.light().direction().cast<double>();
        },
        [](HeadlessMeshViewer& self, const Point3d& direction) {
            self.setLightDirection(direction.cast<float>());
        });
    c.def(
        "trackball_rotate_light",
        [](HeadlessMeshViewer& self, const Point3d& axis, float angle_rad) {
            self.trackballRotateLight(axis.cast<float>(), angle_rad);
        },
        py::arg("axis"),
        py::arg("angle_rad"));
    c.def(
        "reset_directional_light", &HeadlessMeshViewer::resetDirectionalLight);

    c.def(
        "show",
        &HeadlessMeshViewer::show,
        py::call_guard<py::gil_scoped_release>());

    c.def(
        "simulate_key_press",
        &HeadlessMeshViewer::simulateKeyPress,
        py::arg("key"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_key_release",
        &HeadlessMeshViewer::simulateKeyRelease,
        py::arg("key"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_mouse_move",
        &HeadlessMeshViewer::simulateMouseMove,
        py::arg("x"),
        py::arg("y"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_mouse_press",
        &HeadlessMeshViewer::simulateMousePress,
        py::arg("button"),
        py::arg("x"),
        py::arg("y"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_mouse_release",
        &HeadlessMeshViewer::simulateMouseRelease,
        py::arg("button"),
        py::arg("x"),
        py::arg("y"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_mouse_double_click",
        &HeadlessMeshViewer::simulateMouseDoubleClick,
        py::arg("button"),
        py::arg("x"),
        py::arg("y"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_mouse_scroll",
        &HeadlessMeshViewer::simulateMouseScroll,
        py::arg("x"),
        py::arg("y"),
        py::call_guard<py::gil_scoped_release>());
    c.def(
        "simulate_set_modifiers",
        [](HeadlessMeshViewer&                   self,
           const std::vector<KeyModifier::Enum>& modifiers) {
            KeyModifiers mods;
            for (auto mod : modifiers) {
                mods[mod] = true;
            }
            self.simulateSetModifiers(mods);
        },
        py::arg("modifiers"),
        py::call_guard<py::gil_scoped_release>());
}

} // namespace vcl::bind
