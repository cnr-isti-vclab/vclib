// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/bindings/render/mesh_viewer.h>
#include <vclib/render/mesh_viewer.h>

#include <pybind11/stl.h>

#include <stdexcept>

namespace vcl::bind {

void initMeshViewer(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<MeshViewer, std::shared_ptr<MeshViewer>> c(m, "MeshViewer");

    c.def(py::init([]() {
        auto appState = currentApplicationState();
        if (!appState) {
            throw std::runtime_error(
                "An Application instance must be created before MeshViewer.");
        }

        return std::shared_ptr<MeshViewer>(
            new MeshViewer, [appState](MeshViewer* viewer) { delete viewer; });
    }));

    c.def("push_default_editors", [](MeshViewer& self) {
        vcl::pushDefaultEditors(self);
    });

    c.def(
        "push_drawable_object",
        [](MeshViewer& self, std::shared_ptr<DrawableObject> obj) {
            return self.pushDrawableObject(std::move(obj));
        },
        py::arg("obj"));
    c.def(
        "push_drawable_objects",
        [](MeshViewer&                                  self,
           std::vector<std::shared_ptr<DrawableObject>> objs) {
            return self.pushDrawableObjects(std::move(objs));
        },
        py::arg("objs"));
    c.def(
        "insert_drawable_object",
        [](MeshViewer& self, uint pos, std::shared_ptr<DrawableObject> obj) {
            return self.insertDrawableObject(pos, std::move(obj));
        },
        py::arg("pos"),
        py::arg("obj"));
    c.def(
        "remove_drawable_object",
        &MeshViewer::removeDrawableObject,
        py::arg("id"));
    c.def("clear_drawable_objects", &MeshViewer::clearDrawableObjects);
    c.def("selected_drawable_object", &MeshViewer::selectedDrawableObject);

    c.def(
        "drawable_object",
        py::overload_cast<uint>(&MeshViewer::drawableObject),
        py::arg("i"));
    c.def("drawable_objects_count", &MeshViewer::drawableObjectsCount);

    c.def("__len__", &MeshViewer::drawableObjectsCount);
    c.def("__getitem__", [](MeshViewer& self, int i) {
        if (i < 0) {
            i += self.drawableObjectsCount();
        }
        if (i < 0 || i >= (int) self.drawableObjectsCount()) {
            throw py::index_error();
        }
        return self.drawableObject(i);
    });

    c.def("update_gui", &MeshViewer::updateGUI);
    c.def("refresh_editors", &MeshViewer::refreshEditors);
    c.def(
        "logger",
        [](MeshViewer& self) -> AbstractLogger& { return self.logger(); },
        py::return_value_policy::reference_internal);
    c.def_property(
        "camera",
        [](const MeshViewer& self) { return self.camera().cast<double>(); },
        [](MeshViewer& self, const Camera<double>& camera) {
            self.setCamera(camera.cast<float>());
        });
    c.def("load_camera_view", &MeshViewer::loadCameraView);
    c.def("save_camera_view", &MeshViewer::saveCameraView);
    c.def_property(
        "viewer_settings",
        [](const MeshViewer& self) {
            return ViewerSettings(self.viewerSettings());
        },
        &MeshViewer::setViewerSettings);
    c.def("fit_scene", &MeshViewer::fitScene);
    c.def("fit_view", &MeshViewer::fitView);
    c.def("trackball_zoom", &MeshViewer::trackballZoom, py::arg("factor"));
    c.def(
        "trackball_pan",
        [](MeshViewer& self, const Point3d& translation) {
            self.trackballPan(translation.cast<float>());
        },
        py::arg("translation"));
    c.def(
        "trackball_rotate",
        [](MeshViewer& self, const Point3d& axis, float angle_rad) {
            self.trackballRotate(axis.cast<float>(), angle_rad);
        },
        py::arg("axis"),
        py::arg("angle_rad"));
    c.def("trackball_roll", &MeshViewer::trackballRoll, py::arg("angle_rad"));
    c.def("show", &MeshViewer::show);
    c.def("show_maximized", &MeshViewer::showMaximized);
}

} // namespace vcl::bind
