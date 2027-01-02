// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BINDINGS_RENDER_MESH_VIEWER_COMMON_H
#define VCL_BINDINGS_RENDER_MESH_VIEWER_COMMON_H

#include <vclib/render/drawable/drawable_object.h>
#include <vclib/render/settings/viewer_settings.h>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <memory>
#include <vector>

namespace vcl::bind {

/**
 * @brief Registers bindings shared by MeshViewer and HeadlessMeshViewer.
 * @param[in,out] c: The pybind11 class binding object to populate.
 */
template<typename ViewerT, typename... Options>
void populateCommonMeshViewerBindings(pybind11::class_<ViewerT, Options...>& c)
{
    namespace py = pybind11;

    c.def(
        "push_drawable_object",
        [](ViewerT&                        self,
           std::shared_ptr<DrawableObject> obj,
           bool                            applyDefaultRenderSettings) {
            return self.pushDrawableObject(
                std::move(obj), applyDefaultRenderSettings);
        },
        py::arg("obj"),
        py::arg("apply_default_render_settings") = true);
    c.def(
        "push_drawable_objects",
        [](ViewerT&                                     self,
           std::vector<std::shared_ptr<DrawableObject>> objs,
           bool applyDefaultRenderSettings) {
            return self.pushDrawableObjects(
                std::move(objs), applyDefaultRenderSettings);
        },
        py::arg("objs"),
        py::arg("apply_default_render_settings") = true);
    c.def(
        "insert_drawable_object",
        [](ViewerT&                        self,
           uint                            pos,
           std::shared_ptr<DrawableObject> obj,
           bool                            applyDefaultRenderSettings) {
            return self.insertDrawableObject(
                pos, std::move(obj), applyDefaultRenderSettings);
        },
        py::arg("pos"),
        py::arg("obj"),
        py::arg("apply_default_render_settings") = true);
    c.def(
        "remove_drawable_object",
        &ViewerT::removeDrawableObject,
        py::arg("id"));
    c.def("clear_drawable_objects", &ViewerT::clearDrawableObjects);
    c.def("selected_drawable_object", &ViewerT::selectedDrawableObject);

    c.def(
        "drawable_object",
        py::overload_cast<uint>(&ViewerT::drawableObject),
        py::arg("i"));
    c.def("drawable_objects_count", &ViewerT::drawableObjectsCount);

    c.def("__len__", &ViewerT::drawableObjectsCount);
    c.def("__getitem__", [](ViewerT& self, int i) {
        if (i < 0) {
            i += self.drawableObjectsCount();
        }
        if (i < 0 || i >= (int) self.drawableObjectsCount()) {
            throw py::index_error();
        }
        return self.drawableObject(i);
    });

    c.def("update_gui", &ViewerT::updateGUI);
    c.def("refresh_editors", &ViewerT::refreshEditors);

    c.def_property(
        "camera",
        [](const ViewerT& self) {
            return self.camera().template cast<double>();
        },
        [](ViewerT& self, const Camera<double>& camera) {
            self.setCamera(camera.cast<float>());
        });
    c.def_property(
        "viewer_settings",
        [](const ViewerT& self) {
            return ViewerSettings(self.viewerSettings());
        },
        &ViewerT::setViewerSettings);
    c.def("fit_scene", &ViewerT::fitScene);
    c.def("fit_view", &ViewerT::fitView);
    c.def("trackball_zoom", &ViewerT::trackballZoom, py::arg("factor"));
    c.def(
        "trackball_pan",
        [](ViewerT& self, const Point3d& translation) {
            self.trackballPan(translation.cast<float>());
        },
        py::arg("translation"));
    c.def(
        "trackball_rotate",
        [](ViewerT& self, const Point3d& axis, float angle_rad) {
            self.trackballRotate(axis.cast<float>(), angle_rad);
        },
        py::arg("axis"),
        py::arg("angle_rad"));
    c.def("trackball_roll", &ViewerT::trackballRoll, py::arg("angle_rad"));
    c.def("show_maximized", &ViewerT::showMaximized);
}

} // namespace vcl::bind

#endif // VCL_BINDINGS_RENDER_MESH_VIEWER_COMMON_H
