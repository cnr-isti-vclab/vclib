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
#include <vclib/bindings/render/mesh_viewer.h>
#include <vclib/bindings/render/settings/viewer_settings.h>
#include <vclib/bindings/render/viewer/lights/directional_light.h>

#include <vclib/base.h>
#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/bgfx/context.h>
#endif

#include <pybind11/pybind11.h>

namespace vcl::bind {

// creation of a python module
PYBIND11_MODULE(render, m)
{
    // import the bindings
    using namespace vcl::bind;

    initApplication(m);
    initDrawableObject(m);
    initAbstractDrawableMesh(m);
    initDrawableMeshes(m);
    initViewerSettings(m);
    initDirectionalLight(m);
    initMeshViewer(m);
    initHeadlessMeshViewer(m);

#ifdef VCLIB_RENDER_BACKEND_BGFX
    // Shut down Context cleanly on interpreter exit when no Application
    // manages its lifetime (e.g. standalone HeadlessMeshViewer or DrawableMesh
    // usage).
    pybind11::module_::import("atexit").attr("register")(
        pybind11::cpp_function([]() {
            if (!currentApplicationState() && vcl::Context::isInitialized()) {
                vcl::Context::shutdown();
            }
        }));

    // Fallback cleanup on module teardown if Context is still initialized.
    m.add_object("_context_cleanup", pybind11::capsule([]() {
                     if (vcl::Context::isInitialized()) {
                         vcl::Context::shutdown();
                     }
                 }));
#endif
}

} // namespace vcl::bind
