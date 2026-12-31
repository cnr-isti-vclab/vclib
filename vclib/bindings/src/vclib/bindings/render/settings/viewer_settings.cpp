// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/render/settings/viewer_settings.h>
#include <vclib/render/settings/viewer_settings.h>

namespace vcl::bind {

void initViewerSettings(pybind11::module& m)
{
    namespace py = pybind11;

    py::enum_<RenderMode>(m, "RenderMode")
        .value("CLASSIC", RenderMode::CLASSIC)
        .value("PBR", RenderMode::PBR)
        .value("GAUSSIAN_SPLAT", RenderMode::GAUSSIAN_SPLAT)
        .export_values();

    py::class_<ViewerSettings> c(m, "ViewerSettings");

    py::enum_<ViewerSettings::ToneMapping>(c, "ToneMapping")
        .value("NONE", ViewerSettings::ToneMapping::NONE)
        .value("BASIC", ViewerSettings::ToneMapping::BASIC)
        .value("ACES_HILL", ViewerSettings::ToneMapping::ACES_HILL)
        .value(
            "ACES_HILL_EXPOSURE_BOOST",
            ViewerSettings::ToneMapping::ACES_HILL_EXPOSURE_BOOST)
        .value("ACES_NARKOWICZ", ViewerSettings::ToneMapping::ACES_NARKOWICZ)
        .value(
            "KHRONOS_PBR_NEUTRAL",
            ViewerSettings::ToneMapping::KHRONOS_PBR_NEUTRAL)
        .export_values();

    c.def(py::init<>());
    c.def("reset_defaults", &ViewerSettings::resetDefaults);

    c.def_readwrite("render_mode", &ViewerSettings::renderMode);
    c.def_readwrite(
        "image_based_lighting", &ViewerSettings::imageBasedLighting);
    c.def_readwrite(
        "render_background_panorama",
        &ViewerSettings::renderBackgroundPanorama);
    c.def_readwrite("exposure", &ViewerSettings::exposure);
    c.def_readwrite("tone_mapping", &ViewerSettings::toneMapping);
    c.def_readwrite("background_color", &ViewerSettings::backgroundColor);
    c.def_readwrite("panorama_path", &ViewerSettings::panoramaPath);
}

} // namespace vcl::bind
