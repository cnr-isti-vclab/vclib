// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/bindings/render/mesh_viewer.h>
#include <vclib/bindings/render/mesh_viewer_common.h>
#include <vclib/render/mesh_viewer.h>

#include <stdexcept>

namespace vcl::bind {

void initMeshViewer(pybind11::module& m)
{
    namespace py = pybind11;

    py::class_<MeshViewer, std::shared_ptr<MeshViewer>> c(m, "MeshViewer");

    c.def(py::init([]() {
        auto state = currentApplicationContextState();
        if (!state) {
            throw std::runtime_error(
                "An Application instance must be created before MeshViewer.");
        }

        return std::shared_ptr<MeshViewer>(
            new MeshViewer,
            [state = std::move(state)](MeshViewer* viewer) { delete viewer; });
    }));

    c.def("push_default_editors", [](MeshViewer& self) {
        vcl::pushDefaultEditors(self);
    });

    populateCommonMeshViewerBindings(c);

    c.def(
        "logger",
        [](MeshViewer& self) -> AbstractLogger& { return self.logger(); },
        py::return_value_policy::reference_internal);
    c.def("load_camera_view", &MeshViewer::loadCameraView);
    c.def("save_camera_view", &MeshViewer::saveCameraView);
    c.def("show", &MeshViewer::show);
}

} // namespace vcl::bind
