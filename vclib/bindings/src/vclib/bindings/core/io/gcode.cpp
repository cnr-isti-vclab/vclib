// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/io/gcode.h>

#include <vclib/io/gcode/load.h>

#include <pybind11/stl.h>

namespace vcl::bind {

namespace {

GCodeLoadSettings makeGCodeLoadSettings(
    bool  includeTravel,
    bool  includeStartEndBlocks,
    float arcTessellationLength,
    uint  plateIndex,
    float defaultLineWidth,
    float defaultLayerHeight)
{
    GCodeLoadSettings settings;
    settings.includeTravel         = includeTravel;
    settings.includeStartEndBlocks = includeStartEndBlocks;
    settings.arcTessellationLength = arcTessellationLength;
    settings.plateIndex            = plateIndex;
    settings.defaultLineWidth      = defaultLineWidth;
    settings.defaultLayerHeight    = defaultLayerHeight;
    return settings;
}

} // namespace

void initIOGCode(pybind11::module& m)
{
    namespace py = pybind11;
    using namespace py::literals;

    using ToolpathType = Toolpath<double>;

    m.def("load_gcode_formats", []() {
        auto ff = vcl::loadGCodeFormats();
        return std::vector<FileFormat>(ff.begin(), ff.end());
    });

    m.def(
        "load_gcode",
        [](const std::string& filename,
           bool               includeTravel,
           bool               includeStartEndBlocks,
           float              arcTessellationLength,
           uint               plateIndex,
           float              defaultLineWidth,
           float              defaultLayerHeight,
           AbstractLogger&    log) {
            auto settings = makeGCodeLoadSettings(
                includeTravel,
                includeStartEndBlocks,
                arcTessellationLength,
                plateIndex,
                defaultLineWidth,
                defaultLayerHeight);
            return vcl::loadGCode<ToolpathType>(filename, settings, log);
        },
        "filename"_a,
        "include_travel"_a           = false,
        "include_start_end_blocks"_a = false,
        "arc_tessellation_length"_a  = 0.2f,
        "plate_index"_a              = 1u,
        "default_line_width"_a       = 0.42f,
        "default_layer_height"_a     = 0.20f,
        "log"_a                      = py::cast(&vcl::nullLogger));
}

} // namespace vcl::bind
