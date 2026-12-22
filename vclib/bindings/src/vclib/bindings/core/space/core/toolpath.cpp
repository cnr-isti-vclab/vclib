// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/space/core/toolpath.h>
#include <vclib/bindings/utils.h>

#include <vclib/space/core.h>

#include <pybind11/operators.h>
#include <pybind11/stl.h>

namespace vcl::bind {

void initToolpath(pybind11::module& m)
{
    namespace py = pybind11;
    using namespace py::literals;

    using Scalar       = double;
    using ToolpathType = Toolpath<Scalar>;
    using PointType    = typename ToolpathType::PointType;
    using FeatureType  = typename ToolpathType::FeatureType;
    using SegmentType  = typename ToolpathType::Segment;
    using LayerType    = typename ToolpathType::Layer;
    using FilamentType = typename ToolpathType::Filament;

    py::class_<ToolpathType> c(m, "Toolpath");

    {
        using enum FeatureType;
        py::enum_<FeatureType> ft(c, "FeatureType");
        ft.value("UNKNOWN", UNKNOWN);
        ft.value("TRAVEL", TRAVEL);
        ft.value("OUTER_WALL", OUTER_WALL);
        ft.value("INNER_WALL", INNER_WALL);
        ft.value("OVERHANG_WALL", OVERHANG_WALL);
        ft.value("SPARSE_INFILL", SPARSE_INFILL);
        ft.value("INTERNAL_SOLID_INFILL", INTERNAL_SOLID_INFILL);
        ft.value("TOP_SURFACE", TOP_SURFACE);
        ft.value("BOTTOM_SURFACE", BOTTOM_SURFACE);
        ft.value("BRIDGE", BRIDGE);
        ft.value("SUPPORT", SUPPORT);
        ft.value("SUPPORT_INTERFACE", SUPPORT_INTERFACE);
        ft.value("SKIRT", SKIRT);
        ft.value("BRIM", BRIM);
        ft.value("PRIME_TOWER", PRIME_TOWER);
        ft.value("WIPE", WIPE);
        ft.value("CUSTOM", CUSTOM);
        ft.value("COUNT", COUNT);
        ft.export_values();
    }

    {
        py::class_<SegmentType> seg(c, "Segment");
        seg.def(py::init<>());
        seg.def(
            py::init([](const PointType& p0,
                        const PointType& p1,
                        float            width,
                        float            height,
                        float            feedrate,
                        uint32_t         layerIndex,
                        FeatureType      feature,
                        uint8_t          filamentId,
                        bool             isWipe) {
                return SegmentType {
                    .p0         = p0,
                    .p1         = p1,
                    .width      = width,
                    .height     = height,
                    .feedrate   = feedrate,
                    .layerIndex = layerIndex,
                    .feature    = feature,
                    .filamentId = filamentId,
                    .isWipe     = isWipe};
            }),
            "p0"_a          = PointType(),
            "p1"_a          = PointType(),
            "width"_a       = 0.42f,
            "height"_a      = 0.20f,
            "feedrate"_a    = 0.0f,
            "layer_index"_a = 0u,
            "feature"_a     = FeatureType::UNKNOWN,
            "filament_id"_a = uint8_t(0),
            "is_wipe"_a     = false);

        defCopy(seg);

        seg.def_readwrite("p0", &SegmentType::p0);
        seg.def_readwrite("p1", &SegmentType::p1);
        seg.def_readwrite("width", &SegmentType::width);
        seg.def_readwrite("height", &SegmentType::height);
        seg.def_readwrite("feedrate", &SegmentType::feedrate);
        seg.def_readwrite("layer_index", &SegmentType::layerIndex);
        seg.def_readwrite("feature", &SegmentType::feature);
        seg.def_readwrite("filament_id", &SegmentType::filamentId);
        seg.def_readwrite("is_wipe", &SegmentType::isWipe);

        seg.def("is_travel", &SegmentType::isTravel);
        seg.def("is_extrusion", &SegmentType::isExtrusion);
        seg.def("length", &SegmentType::length);

        seg.def(py::self == py::self);
        seg.def(py::self != py::self);
    }

    {
        py::class_<LayerType> lay(c, "Layer");
        lay.def(py::init<>());
        lay.def(
            py::init([](Scalar   z,
                        Scalar   height,
                        uint32_t firstSegment,
                        uint32_t segmentCount) {
                return LayerType {
                    .z            = z,
                    .height       = height,
                    .firstSegment = firstSegment,
                    .segmentCount = segmentCount};
            }),
            "z"_a             = Scalar(0),
            "height"_a        = Scalar(0),
            "first_segment"_a = 0u,
            "segment_count"_a = 0u);

        defCopy(lay);

        lay.def_readwrite("z", &LayerType::z);
        lay.def_readwrite("height", &LayerType::height);
        lay.def_readwrite("first_segment", &LayerType::firstSegment);
        lay.def_readwrite("segment_count", &LayerType::segmentCount);

        lay.def(py::self == py::self);
        lay.def(py::self != py::self);
    }

    {
        py::class_<FilamentType> fil(c, "Filament");
        fil.def(py::init<>());
        fil.def(
            py::init([](const Color& color, const std::string& type) {
                return FilamentType {.color = color, .type = type};
            }),
            "color"_a = Color(Color::LightGray),
            "type"_a  = std::string());

        defCopy(fil);

        fil.def_readwrite("color", &FilamentType::color);
        fil.def_readwrite("type", &FilamentType::type);

        fil.def(py::self == py::self);
        fil.def(py::self != py::self);
    }

    c.def(py::init<>());
    defCopy(c);

    c.def("empty", &ToolpathType::empty);
    c.def("clear", &ToolpathType::clear);
    c.def("reserve_segments", &ToolpathType::reserveSegments, "n"_a);
    c.def("reserve_layers", &ToolpathType::reserveLayers, "n"_a);

    c.def("segment_count", &ToolpathType::segmentCount);
    c.def("layer_count", &ToolpathType::layerCount);
    c.def("filament_count", &ToolpathType::filamentCount);

    c.def("segments", [](const ToolpathType& tp) { return tp.segments(); });
    c.def(
        "segment",
        [](const ToolpathType& tp, std::size_t i) {
            if (i >= tp.segmentCount()) {
                throw py::index_error("Segment index out of range");
            }
            return tp.segment(i);
        },
        "i"_a);
    c.def(
        "set_segment",
        [](ToolpathType& tp, std::size_t i, const SegmentType& seg) {
            if (i >= tp.segmentCount()) {
                throw py::index_error("Segment index out of range");
            }
            tp.segment(i) = seg;
        },
        "i"_a,
        "segment"_a);

    c.def("layers", [](const ToolpathType& tp) { return tp.layers(); });
    c.def(
        "layer",
        [](const ToolpathType& tp, std::size_t i) {
            if (i >= tp.layerCount()) {
                throw py::index_error("Layer index out of range");
            }
            return tp.layer(i);
        },
        "i"_a);
    c.def(
        "set_layer",
        [](ToolpathType& tp, std::size_t i, const LayerType& layer) {
            if (i >= tp.layerCount()) {
                throw py::index_error("Layer index out of range");
            }
            tp.layer(i) = layer;
        },
        "i"_a,
        "layer"_a);

    c.def("filaments", [](const ToolpathType& tp) { return tp.filaments(); });
    c.def(
        "filament",
        [](const ToolpathType& tp, std::size_t i) {
            if (i >= tp.filamentCount()) {
                throw py::index_error("Filament index out of range");
            }
            return tp.filament(i);
        },
        "i"_a);
    c.def(
        "set_filament",
        [](ToolpathType& tp, std::size_t i, const FilamentType& filament) {
            if (i >= tp.filamentCount()) {
                throw py::index_error("Filament index out of range");
            }
            tp.filament(i) = filament;
        },
        "i"_a,
        "filament"_a);

    c.def(
        "layer_segments",
        [](const ToolpathType& tp, std::size_t layerIdx) {
            if (layerIdx >= tp.layerCount()) {
                throw py::index_error("Layer index out of range");
            }
            auto segs = tp.layerSegments(layerIdx);
            return std::vector<SegmentType>(segs.begin(), segs.end());
        },
        "layer_idx"_a);

    c.def(
        "bounding_box", [](const ToolpathType& tp) { return tp.boundingBox(); });
    c.def("recompute_bounding_box", &ToolpathType::recomputeBoundingBox);

    c.def("push_segment", &ToolpathType::pushSegment, "segment"_a);
    c.def("push_layer", &ToolpathType::pushLayer, "layer"_a);
    c.def(
        "begin_layer",
        &ToolpathType::beginLayer,
        "z"_a,
        "height"_a = Scalar(0));
    c.def("end_layer", &ToolpathType::endLayer);
    c.def("push_filament", &ToolpathType::pushFilament, "filament"_a);
    c.def(
        "filament_color",
        &ToolpathType::filamentColor,
        "filament_id"_a,
        "fallback"_a = Color(Color::LightGray));

    c.def(py::self == py::self);
    c.def(py::self != py::self);
}

} // namespace vcl::bind
