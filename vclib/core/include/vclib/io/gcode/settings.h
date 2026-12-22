// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_GCODE_SETTINGS_H
#define VCL_IO_GCODE_SETTINGS_H

#include <vclib/base.h>

namespace vcl {

/**
 * @brief The GCodeLoadSettings structure contains settings used when loading a
 * G-code toolpath from a stream or file.
 */
struct GCodeLoadSettings
{
    /**
     * @brief If true, non-extruding travel moves (delta E <= 0) are stored in
     * the toolpath with `FeatureType::TRAVEL`.
     */
    bool includeTravel = false;

    /**
     * @brief If true, moves outside `EXECUTABLE_BLOCK_START` /
     * `EXECUTABLE_BLOCK_END` (e.g. machine start/end G-code) are included.
     */
    bool includeStartEndBlocks = false;

    /**
     * @brief Maximum chord length (in mm) used to tessellate `G2`/`G3` circular
     * arcs into linear segments.
     */
    float arcTessellationLength = 0.2f;

    /**
     * @brief 1-based plate index to extract when loading a `.gcode.3mf`
     * archive (e.g. 1 -> `Metadata/plate_1.gcode`).
     */
    uint plateIndex = 1;

    /**
     * @brief Default extrusion width (in mm) used when no `LINE_WIDTH` /
     * `WIDTH` metadata is present.
     */
    float defaultLineWidth = 0.42f;

    /**
     * @brief Default layer height (in mm) used when no `LAYER_HEIGHT` /
     * `HEIGHT` metadata is present.
     */
    float defaultLayerHeight = 0.20f;
};

} // namespace vcl

#endif // VCL_IO_GCODE_SETTINGS_H
