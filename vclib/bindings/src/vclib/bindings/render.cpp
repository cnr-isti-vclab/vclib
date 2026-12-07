// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/application.h>
#include <vclib/bindings/render/drawable/abstract_mesh.h>
#include <vclib/bindings/render/drawable/mesh.h>
#include <vclib/bindings/render/drawable/object.h>
#include <vclib/bindings/render/headless_mesh_viewer.h>
#include <vclib/bindings/render/input.h>
#include <vclib/bindings/render/mesh_viewer.h>
#include <vclib/bindings/render/settings/viewer_settings.h>
#include <vclib/bindings/render/viewer/lights/directional_light.h>

#include <vclib/base.h>

#include <pybind11/pybind11.h>

namespace vcl::bind {

// creation of a python module
PYBIND11_MODULE(render, m)
{
    // import the bindings
    using namespace vcl::bind;

    initApplication(m);
    initInput(m);
    initDrawableObject(m);
    initAbstractDrawableMesh(m);
    initDrawableMeshes(m);
    initViewerSettings(m);
    initDirectionalLight(m);
    initMeshViewer(m);
    initHeadlessMeshViewer(m);

    // Release the module-level headless context lease on interpreter exit.
    // If no Python objects still hold a RenderContextState, this shuts down
    // Context immediately; otherwise shutdown happens automatically when the
    // last object is destroyed.
    pybind11::module_::import("atexit").attr("register")(
        pybind11::cpp_function([]() { releaseModuleContextLease(); }));

    // Fallback release on module teardown.
    m.add_object("_context_cleanup", pybind11::capsule([]() {
                     releaseModuleContextLease();
                 }));
}

} // namespace vcl::bind
