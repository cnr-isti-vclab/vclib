// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_GCODE_DETAIL_COMMENTS_H
#define VCL_IO_GCODE_DETAIL_COMMENTS_H

#include <vclib/base/string.h>
#include <vclib/io/gcode/settings.h>
#include <vclib/space/core/color.h>
#include <vclib/space/core/toolpath.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace vcl::detail {

inline bool parseHexByte(std::string_view sv, uint8_t& out)
{
    if (sv.size() != 2)
        return false;
    auto hexDigit = [](char c) -> int {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F')
            return 10 + (c - 'A');
        return -1;
    };
    const int hi = hexDigit(sv[0]);
    const int lo = hexDigit(sv[1]);
    if (hi < 0 || lo < 0)
        return false;
    out = static_cast<uint8_t>((hi << 4) | lo);
    return true;
}

inline bool parseHexColor(std::string_view sv, Color& out)
{
    sv = trim(sv, " \t\r\n\"'");
    if (!sv.empty() && sv.front() == '#')
        sv.remove_prefix(1);
    if (sv.size() != 6 && sv.size() != 8)
        return false;

    uint8_t r = 0, g = 0, b = 0, a = 255;
    if (!parseHexByte(sv.substr(0, 2), r) ||
        !parseHexByte(sv.substr(2, 2), g) ||
        !parseHexByte(sv.substr(4, 2), b)) {
        return false;
    }
    if (sv.size() == 8 && !parseHexByte(sv.substr(6, 2), a))
        return false;

    out = Color(r, g, b, a);
    return true;
}

template<typename FeatureType>
FeatureType parseGCodeFeatureType(std::string_view name)
{
    name = trim(name);

    if (equalsCaseInsensitive(name, "Outer wall") ||
        equalsCaseInsensitive(name, "External perimeter") ||
        equalsCaseInsensitive(name, "Outer perimeter")) {
        return FeatureType::OUTER_WALL;
    }
    if (equalsCaseInsensitive(name, "Inner wall") ||
        equalsCaseInsensitive(name, "Perimeter") ||
        equalsCaseInsensitive(name, "Inner perimeter")) {
        return FeatureType::INNER_WALL;
    }
    if (equalsCaseInsensitive(name, "Overhang wall") ||
        equalsCaseInsensitive(name, "Overhang perimeter") ||
        equalsCaseInsensitive(name, "Floating vertical shell")) {
        return FeatureType::OVERHANG_WALL;
    }
    if (equalsCaseInsensitive(name, "Sparse infill") ||
        equalsCaseInsensitive(name, "Internal infill") ||
        equalsCaseInsensitive(name, "Infill")) {
        return FeatureType::SPARSE_INFILL;
    }
    if (equalsCaseInsensitive(name, "Internal solid infill") ||
        equalsCaseInsensitive(name, "Solid infill") ||
        equalsCaseInsensitive(name, "Solid layer") ||
        equalsCaseInsensitive(name, "Gap infill") ||
        equalsCaseInsensitive(name, "Gap fill")) {
        return FeatureType::INTERNAL_SOLID_INFILL;
    }
    if (equalsCaseInsensitive(name, "Top surface") ||
        equalsCaseInsensitive(name, "Top solid infill")) {
        return FeatureType::TOP_SURFACE;
    }
    if (equalsCaseInsensitive(name, "Bottom surface") ||
        equalsCaseInsensitive(name, "Bottom solid infill")) {
        return FeatureType::BOTTOM_SURFACE;
    }
    if (equalsCaseInsensitive(name, "Bridge") ||
        equalsCaseInsensitive(name, "Bridge infill")) {
        return FeatureType::BRIDGE;
    }
    if (equalsCaseInsensitive(name, "Support") ||
        equalsCaseInsensitive(name, "Support material")) {
        return FeatureType::SUPPORT;
    }
    if (equalsCaseInsensitive(name, "Support interface") ||
        equalsCaseInsensitive(name, "Support material interface") ||
        equalsCaseInsensitive(name, "Support transition")) {
        return FeatureType::SUPPORT_INTERFACE;
    }
    if (equalsCaseInsensitive(name, "Skirt") ||
        equalsCaseInsensitive(name, "Skirt/Brim")) {
        return FeatureType::SKIRT;
    }
    if (equalsCaseInsensitive(name, "Brim")) {
        return FeatureType::BRIM;
    }
    if (equalsCaseInsensitive(name, "Prime tower") ||
        equalsCaseInsensitive(name, "Wipe tower")) {
        return FeatureType::PRIME_TOWER;
    }
    if (equalsCaseInsensitive(name, "Custom")) {
        return FeatureType::CUSTOM;
    }

    return FeatureType::UNKNOWN;
}

template<ToolpathConcept ToolpathType>
void parseFilamentColoursList(ToolpathType& tp, std::string_view value)
{
    std::size_t idx = 0;
    while (!value.empty()) {
        const std::size_t sep = value.find_first_of(";,");
        std::string_view  item =
            (sep == std::string_view::npos) ? value : value.substr(0, sep);
        if (sep == std::string_view::npos)
            value = {};
        else
            value.remove_prefix(sep + 1);

        Color col;
        if (parseHexColor(item, col)) {
            while (tp.filamentCount() <= idx) {
                tp.pushFilament({});
            }
            tp.filament(idx).color = col;
        }
        ++idx;
    }
}

template<ToolpathConcept ToolpathType>
void parseFilamentTypesList(ToolpathType& tp, std::string_view value)
{
    std::size_t idx = 0;
    while (!value.empty()) {
        const std::size_t sep = value.find_first_of(";,");
        std::string_view  item =
            (sep == std::string_view::npos) ? value : value.substr(0, sep);
        if (sep == std::string_view::npos)
            value = {};
        else
            value.remove_prefix(sep + 1);

        item = trim(item, " \t\r\n\"'");
        if (!item.empty()) {
            while (tp.filamentCount() <= idx) {
                tp.pushFilament({});
            }
            tp.filament(idx).type = std::string(item);
        }
        ++idx;
    }
}

template<ToolpathConcept ToolpathType, typename StateType>
void processGCodeComment(
    ToolpathType&    tp,
    StateType&       state,
    std::string_view rawComment)
{
    using Scalar      = typename ToolpathType::ScalarType;
    using FeatureType = typename ToolpathType::FeatureType;

    const std::string_view comment = trim(rawComment);
    if (comment.empty())
        return;

    // Block markers (Bambu Studio / OrcaSlicer)
    if (equalsCaseInsensitive(comment, "EXECUTABLE_BLOCK_START")) {
        state.sawExecutableBlockStart = true;
        return;
    }
    if (equalsCaseInsensitive(comment, "EXECUTABLE_BLOCK_END") ||
        equalsCaseInsensitive(comment, "MACHINE_END_GCODE_START")) {
        state.inEndBlock = true;
        return;
    }
    if (equalsCaseInsensitive(comment, "MACHINE_START_GCODE_START")) {
        state.inStartBlock = true;
        return;
    }
    if (equalsCaseInsensitive(comment, "MACHINE_START_GCODE_END")) {
        state.inStartBlock = false;
        return;
    }

    // Wipe markers
    if (equalsCaseInsensitive(comment, "WIPE_START")) {
        state.isWipe = true;
        return;
    }
    if (equalsCaseInsensitive(comment, "WIPE_END")) {
        state.isWipe = false;
        return;
    }

    // Layer change markers (Bambu Studio / OrcaSlicer / PrusaSlicer)
    if (equalsCaseInsensitive(comment, "CHANGE_LAYER") ||
        equalsCaseInsensitive(comment, "LAYER_CHANGE")) {
        state.inStartBlock       = false;
        state.pendingLayerChange = true;
        state.hasPendingLayerZ   = false;
        return;
    }

    // Feature / Type classification
    if (startsWithCaseInsensitive(comment, "FEATURE:")) {
        const FeatureType ft =
            parseGCodeFeatureType<FeatureType>(comment.substr(8));
        state.feature = ft;
        if (ft == FeatureType::CUSTOM && state.sawExecutableBlockStart &&
            !state.hasExtruded) {
            state.inStartBlock = true;
        }
        else if (ft != FeatureType::CUSTOM) {
            state.inStartBlock = false;
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "TYPE:")) {
        const FeatureType ft =
            parseGCodeFeatureType<FeatureType>(comment.substr(5));
        state.feature = ft;
        if (ft != FeatureType::CUSTOM)
            state.inStartBlock = false;
        return;
    }

    // Z height / Layer height / Line width metadata
    if (startsWithCaseInsensitive(comment, "Z_HEIGHT:")) {
        double v = 0.0;
        if (parseNumber(trim(comment.substr(9)), v)) {
            state.pendingLayerZ    = static_cast<Scalar>(v);
            state.hasPendingLayerZ = true;
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "Z:")) {
        double v = 0.0;
        if (parseNumber(trim(comment.substr(2)), v)) {
            state.pendingLayerZ    = static_cast<Scalar>(v);
            state.hasPendingLayerZ = true;
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "LAYER_HEIGHT:")) {
        double v = 0.0;
        if (parseNumber(trim(comment.substr(13)), v) && v > 0.0) {
            state.layerHeight = static_cast<float>(v);
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "HEIGHT:")) {
        double v = 0.0;
        if (parseNumber(trim(comment.substr(7)), v) && v > 0.0) {
            state.layerHeight = static_cast<float>(v);
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "LINE_WIDTH:")) {
        double v = 0.0;
        if (parseNumber(trim(comment.substr(11)), v) && v > 0.0) {
            state.lineWidth = static_cast<float>(v);
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "WIDTH:")) {
        double v = 0.0;
        if (parseNumber(trim(comment.substr(6)), v) && v > 0.0) {
            state.lineWidth = static_cast<float>(v);
        }
        return;
    }

    // Config key = value entries (Bambu Studio / OrcaSlicer / PrusaSlicer)
    if (const std::size_t eq = comment.find('=');
        eq != std::string_view::npos) {
        const std::string_view key = trim(comment.substr(0, eq));
        const std::string_view val = trim(comment.substr(eq + 1));

        if (equalsCaseInsensitive(key, "filament_colour") ||
            equalsCaseInsensitive(key, "filament_color")) {
            parseFilamentColoursList(tp, val);
            return;
        }
        if (equalsCaseInsensitive(key, "filament_type")) {
            parseFilamentTypesList(tp, val);
            return;
        }
    }

    // Simplify3D tool / layer / feature comments
    if (startsWithCaseInsensitive(comment, "tool ")) {
        std::string_view rest = comment.substr(5);
        while (!rest.empty()) {
            const std::string_view tok = nextToken(rest);
            if (tok.size() < 2)
                continue;
            const char letter = toUpper(tok.front());
            double     v      = 0.0;
            if (!parseNumber(tok.substr(1), v) || v <= 0.0)
                continue;
            if (letter == 'H')
                state.layerHeight = static_cast<float>(v);
            else if (letter == 'W')
                state.lineWidth = static_cast<float>(v);
        }
        return;
    }
    if (startsWithCaseInsensitive(comment, "layer ")) {
        const std::size_t zPos = comment.find("Z =");
        if (zPos != std::string_view::npos) {
            double v = 0.0;
            if (parseNumber(trim(comment.substr(zPos + 3)), v)) {
                state.pendingLayerChange = true;
                state.pendingLayerZ      = static_cast<Scalar>(v);
                state.hasPendingLayerZ   = true;
            }
        }
        return;
    }

    const FeatureType s3dFeature = parseGCodeFeatureType<FeatureType>(comment);
    if (s3dFeature != FeatureType::UNKNOWN &&
        s3dFeature != FeatureType::CUSTOM) {
        state.feature = s3dFeature;
    }
}

} // namespace vcl::detail

#endif // VCL_IO_GCODE_DETAIL_COMMENTS_H
