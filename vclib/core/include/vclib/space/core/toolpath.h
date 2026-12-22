// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_SPACE_CORE_TOOLPATH_H
#define VCL_SPACE_CORE_TOOLPATH_H

#include "box.h"
#include "color.h"
#include "point.h"

#include <vclib/base.h>

#include <algorithm>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace vcl {

/**
 * @brief Represents a 3D printing toolpath as a flat sequence of segments
 * grouped by layers and filaments.
 *
 * Segments are stored contiguously in print order so they can be uploaded
 * directly to GPU buffers, while each `Layer` records a `[firstSegment,
 * firstSegment + segmentCount)` slice into the flat segment array.
 *
 * @tparam Scalar: The scalar type used for 3D coordinates and layer heights.
 *
 * @ingroup space_core
 */
template<typename Scalar = float>
class Toolpath
{
public:
    using ScalarType = Scalar;
    using PointType  = Point3<Scalar>;
    using BoxType    = Box3<Scalar>;

    /**
     * @brief Semantic role of a toolpath segment, matching slicer feature
     * classifications (e.g. Bambu Studio / OrcaSlicer / PrusaSlicer).
     */
    enum class FeatureType : uint8_t {
        UNKNOWN = 0,
        TRAVEL,
        OUTER_WALL,
        INNER_WALL,
        OVERHANG_WALL,
        SPARSE_INFILL,
        INTERNAL_SOLID_INFILL,
        TOP_SURFACE,
        BOTTOM_SURFACE,
        BRIDGE,
        SUPPORT,
        SUPPORT_INTERFACE,
        SKIRT,
        BRIM,
        PRIME_TOWER,
        WIPE,
        CUSTOM,
        COUNT
    };

    /**
     * @brief A single linear toolpath move between two 3D points.
     */
    struct Segment
    {
        PointType   p0;
        PointType   p1;
        float       width      = 0.42f; // mm
        float       height     = 0.20f; // mm
        float       feedrate   = 0.0f;  // mm/min
        uint32_t    layerIndex = 0;
        FeatureType feature    = FeatureType::UNKNOWN;
        uint8_t     filamentId = 0;
        bool        isWipe     = false;

        bool isTravel() const { return feature == FeatureType::TRAVEL; }

        bool isExtrusion() const { return !isTravel(); }

        Scalar length() const { return (p1 - p0).norm(); }

        bool operator==(const Segment& other) const = default;
    };

    /**
     * @brief Metadata for a single print layer referencing a contiguous slice
     * of segments.
     */
    struct Layer
    {
        Scalar   z            = 0;
        Scalar   height       = 0;
        uint32_t firstSegment = 0;
        uint32_t segmentCount = 0;

        bool operator==(const Layer& other) const = default;
    };

    /**
     * @brief Metadata for a filament slot (e.g. multi-material / AMS).
     */
    struct Filament
    {
        Color       color = Color::LightGray;
        std::string type;

        bool operator==(const Filament& other) const = default;
    };

private:
    std::vector<Segment>  mSegments;
    std::vector<Layer>    mLayers;
    std::vector<Filament> mFilaments;
    BoxType               mBoundingBox;

public:
    Toolpath() = default;

    /**
     * @brief Returns true if the toolpath contains no segments.
     */
    bool empty() const { return mSegments.empty(); }

    /**
     * @brief Clears all segments, layers, filaments, and resets the bounding
     * box.
     */
    void clear()
    {
        mSegments.clear();
        mLayers.clear();
        mFilaments.clear();
        mBoundingBox.setNull();
    }

    /**
     * @brief Reserves storage for at least `n` segments.
     */
    void reserveSegments(std::size_t n) { mSegments.reserve(n); }

    /**
     * @brief Reserves storage for at least `n` layers.
     */
    void reserveLayers(std::size_t n) { mLayers.reserve(n); }

    /**
     * @brief Returns the number of segments in the toolpath.
     */
    std::size_t segmentCount() const { return mSegments.size(); }

    /**
     * @brief Returns the number of layers in the toolpath.
     */
    std::size_t layerCount() const { return mLayers.size(); }

    /**
     * @brief Returns the number of filaments declared in the toolpath.
     */
    std::size_t filamentCount() const { return mFilaments.size(); }

    /**
     * @brief Returns a reference to the flat vector of segments.
     */
    decltype(auto) segments(this auto&& self) { return (self.mSegments); }

    /**
     * @brief Returns a reference to the `i`-th segment.
     */
    decltype(auto) segment(this auto&& self, std::size_t i)
    {
        return (self.mSegments[i]);
    }

    /**
     * @brief Returns a reference to the vector of layers.
     */
    decltype(auto) layers(this auto&& self) { return (self.mLayers); }

    /**
     * @brief Returns a reference to the `i`-th layer.
     */
    decltype(auto) layer(this auto&& self, std::size_t i)
    {
        return (self.mLayers[i]);
    }

    /**
     * @brief Returns a reference to the vector of filaments.
     */
    decltype(auto) filaments(this auto&& self) { return (self.mFilaments); }

    /**
     * @brief Returns a reference to the `i`-th filament.
     */
    decltype(auto) filament(this auto&& self, std::size_t i)
    {
        return (self.mFilaments[i]);
    }

    /**
     * @brief Returns a contiguous view of the segments belonging to the given
     * layer.
     */
    std::span<const Segment> layerSegments(std::size_t layerIdx) const
    {
        const Layer& l = mLayers[layerIdx];
        if (l.firstSegment >= mSegments.size() || l.segmentCount == 0)
            return {};
        const std::size_t count = std::min<std::size_t>(
            l.segmentCount, mSegments.size() - l.firstSegment);
        return std::span<const Segment>(
            mSegments.data() + l.firstSegment, count);
    }

    /**
     * @brief Returns the axis-aligned bounding box of all segments.
     */
    const BoxType& boundingBox() const { return mBoundingBox; }

    /**
     * @brief Recomputes the bounding box from the current segments.
     */
    void recomputeBoundingBox()
    {
        mBoundingBox.setNull();
        for (const auto& seg : mSegments) {
            mBoundingBox.add(seg.p0);
            mBoundingBox.add(seg.p1);
        }
    }

    /**
     * @brief Appends a segment and updates the bounding box.
     */
    void pushSegment(const Segment& seg)
    {
        mSegments.push_back(seg);
        mBoundingBox.add(seg.p0);
        mBoundingBox.add(seg.p1);
    }

    /**
     * @brief Appends a layer entry directly.
     */
    void pushLayer(const Layer& layer) { mLayers.push_back(layer); }

    /**
     * @brief Finalizes the current open layer (if any) and begins a new layer
     * starting at the current segment count.
     *
     * @param[in] z: Z coordinate of the new layer.
     * @param[in] height: Layer height of the new layer.
     * @return The index of the newly created layer.
     */
    uint32_t beginLayer(Scalar z, Scalar height = 0)
    {
        endLayer();
        mLayers.push_back(
            Layer {
                .z            = z,
                .height       = height,
                .firstSegment = static_cast<uint32_t>(mSegments.size()),
                .segmentCount = 0});
        return static_cast<uint32_t>(mLayers.size() - 1);
    }

    /**
     * @brief Updates the segment count of the last layer to include all
     * segments appended since it began.
     */
    void endLayer()
    {
        if (!mLayers.empty()) {
            Layer& last = mLayers.back();
            if (mSegments.size() >= last.firstSegment) {
                last.segmentCount =
                    static_cast<uint32_t>(mSegments.size() - last.firstSegment);
            }
        }
    }

    /**
     * @brief Appends a filament entry.
     */
    void pushFilament(const Filament& filament)
    {
        mFilaments.push_back(filament);
    }

    /**
     * @brief Returns the color associated with the given filament slot, or
     * `fallback` if out of range.
     */
    Color filamentColor(
        uint8_t      filamentId,
        const Color& fallback = Color::LightGray) const
    {
        if (filamentId < mFilaments.size())
            return mFilaments[filamentId].color;
        return fallback;
    }

    /**
     * @brief Casts the Toolpath to a different scalar type.
     *
     * @tparam S: The target scalar type.
     * @return A Toolpath with coordinates and layer dimensions cast to `S`.
     */
    template<typename S>
    auto cast() const
    {
        if constexpr (std::is_same_v<Scalar, S>) {
            return *this;
        }
        else {
            Toolpath<S> res;
            res.reserveSegments(mSegments.size());
            res.reserveLayers(mLayers.size());

            for (const auto& seg : mSegments) {
                typename Toolpath<S>::Segment cseg;
                cseg.p0         = seg.p0.template cast<S>();
                cseg.p1         = seg.p1.template cast<S>();
                cseg.width      = seg.width;
                cseg.height     = seg.height;
                cseg.feedrate   = seg.feedrate;
                cseg.layerIndex = seg.layerIndex;
                cseg.feature =
                    static_cast<typename Toolpath<S>::FeatureType>(seg.feature);
                cseg.filamentId = seg.filamentId;
                cseg.isWipe     = seg.isWipe;
                res.pushSegment(cseg);
            }

            for (const auto& l : mLayers) {
                res.pushLayer(
                    typename Toolpath<S>::Layer {
                        .z            = static_cast<S>(l.z),
                        .height       = static_cast<S>(l.height),
                        .firstSegment = l.firstSegment,
                        .segmentCount = l.segmentCount});
            }

            for (const auto& f : mFilaments) {
                res.pushFilament(
                    typename Toolpath<S>::Filament {
                        .color = f.color, .type = f.type});
            }

            return res;
        }
    }

    bool operator==(const Toolpath& other) const = default;
};

/* Specialization Aliases */

using Toolpathf = Toolpath<float>;
using Toolpathd = Toolpath<double>;

/* Concepts */

/**
 * @brief A concept representing a Toolpath.
 *
 * The concept is satisfied when `T` is a class that instantiates or derives
 * from a Toolpath class having any scalar type.
 *
 * @tparam T: The type to be tested for conformity to the ToolpathConcept.
 *
 * @ingroup space_core
 */
template<typename T>
concept ToolpathConcept =
    requires { typename RemoveRef<T>::ScalarType; } &&
    std::derived_from< // same type or derived type
        std::remove_cvref_t<T>,
        Toolpath<typename RemoveRef<T>::ScalarType>>;

} // namespace vcl

#endif // VCL_SPACE_CORE_TOOLPATH_H
