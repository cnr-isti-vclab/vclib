// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_SCREENSPACE_PRIMITIVES_SCREENSPACE_LINES_H
#define VCL_BGFX_SCREENSPACE_PRIMITIVES_SCREENSPACE_LINES_H

#include <vclib/bgfx/buffers.h>
#include <vclib/bgfx/primitives/detail/buffers.h>

namespace vcl {

/**
 * @brief Renders a set of 2D lines as screen-space line segments (1px width).
 *
 * Each line segment is rendered directly using bgfx's line primitive.
 *
 * Lines are rendered using either consecutive vertex pairs or a strip topology.
 * Optional indices can be provided to define the vertex order; if omitted,
 * vertices are used in declaration order.
 */
class ScreenSpaceLines
{
public:
    /**
     * @brief Specifies how line colors are determined during rendering.
     */
    enum class ColorSetting {
        PER_VERTEX = 0, ///< Each vertex uses color from per-vertex color buffer
        PER_LINE   = 1, ///< Each line uses color from per-line color buffer
        GENERAL    = 2  ///< All vertices use a single general color
    };

    /** @brief Specifies the topology used for rendering lines.
     *
     * - LINES: Lines are defined by consecutive pairs of vertices in the vertex
     *     buffer. (vertices 0-1 form line 1, vertices 2-3 form line 2, etc.)
     * - LINE_STRIP: Lines are defined by a strip of vertices, where each vertex
     *     after the first forms a line segment with the previous vertex.
     *     (vertices 0-1 form line 1, vertices 1-2 form line 2, etc.)
     *
     * The topology determines how the vertex data is interpreted to form lines.
     * The default is LINES.
     */
    enum class Topology { LINES = 0, LINE_STRIP = 1 };

private:
    uint mVerPosCount    = 0;
    uint mIndexCount     = 0;
    uint mVerColCount    = 0;
    uint mLineColorCount = 0;

    float        mWidth        = 1.0f;
    Topology     mTopology     = Topology::LINES;
    ColorSetting mColorSetting = ColorSetting::GENERAL;
    Color        mGeneralColor = Color::Black;

    OwnedOrRefBuffer<VertexBuffer> mVertexPositions;
    OwnedOrRefBuffer<VertexBuffer> mVertexColors;

    OwnedOrRefBuffer<IndexBuffer> mIndices;
    OwnedOrRefBuffer<IndexBuffer> mLineColors;

    mutable bool                mIsUpdateProgramNeeded = true;
    mutable bgfx::ProgramHandle mProgram               = BGFX_INVALID_HANDLE;

public:
    /**
     * @brief Default constructor — creates an empty line set with no lines.
     */
    ScreenSpaceLines() = default;

    /**
     * @brief Constructs a line set from ranges of 2D coordinates and per-vertex
     * colors.
     *
     * @param[in] verts: Range of elements convertible to Point2 (must
     * provide x() and y()).
     *
     * @note This constructor creates an owned buffer copy of the input data.
     * The original ranges are not referenced after construction.
     */
    template<Range RV>
    requires Point2Concept<std::ranges::range_value_t<RV>>
    ScreenSpaceLines(RV&& verts)
    {
        setVertices(verts);
    }

    /**
     * @brief Constructs a line set from an existing VertexBuffer.
     *
     * @param[in] vertexCount: Number of vertices.
     * @param[in] verts: VertexBuffer containing vertex positions, with the
     * layout described in setVertices(uint, const VertexBuffer&).
     *
     * @note A temporary buffer is moved into this object, any other buffer is
     * referenced and must remain valid for the lifetime of this object.
     */
    ScreenSpaceLines(uint vertexCount, OwnedOrRefBuffer<VertexBuffer> verts);

    /**
     * @brief Returns the width of line segments.
     *
     * @return The width of the line segments in pixels.
     */
    float width() const { return mWidth; }

    /**
     * @brief Returns whether the line set has valid vertex positions.
     *
     * @return True if vertex positions are valid; false otherwise.
     */
    bool hasPositions() const { return mVertexPositions.isValid(); }

    /**
     * @brief Returns whether the line set has valid indices.
     *
     * @return True if indices are valid; false otherwise.
     */
    bool hasIndices() const { return mIndices.isValid(); }

    /**
     * @brief Returns whether the line set has valid vertex colors.
     *
     * @return True if vertex colors are valid; false otherwise.
     */
    bool hasVertexColors() const { return mVertexColors.isValid(); }

    /**
     * @brief Returns whether the line set has valid line colors.
     *
     * @return True if line colors are valid; false otherwise.
     */
    bool hasLineColors() const { return mLineColors.isValid(); }

    /**
     * @brief Returns the number of vertices in the set.
     *
     * @return The number of vertices in the set.
     */
    uint vertexCount() const { return mVerPosCount; }

    /**
     * @brief Returns the number of indices in the set.
     *
     * @return The number of indices in the set.
     */
    uint indexCount() const { return mIndexCount; }

    /**
     * @brief Returns the number of line segments in the set.
     *
     * @return The number of line segments in the set.
     */
    uint linesCount() const
    {
        uint nv = mIndices.isValid() ? mIndexCount : mVerPosCount;
        if (mTopology == Topology::LINES) {
            return nv / 2;
        }
        else if (mTopology == Topology::LINE_STRIP) {
            return nv > 1 ? nv - 1 : 0;
        }
        return 0;
    }

    /**
     * @brief Sets line coordinates from a range of 2D points.
     *
     * If no indices are set, the interpretation depends on the topology:
     * - For LINES topology, each pair of vertices defines one line segment.
     * - For LINE_STRIP topology, each vertex after the first forms a line
     *   segment with the previous vertex.
     *
     * @tparam R: Range whose value type satisfies Point2Concept (must provide
     * x() and y()).
     * @param[in] verts: Range of 2D points.
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires Point2Concept<std::ranges::range_value_t<R>>
    void setVertices(R&& verts)
    {
        setVertices(
            std::ranges::size(verts),
            detail::pointVertexBuffer(verts, bgfx::Attrib::Position));
    }

    /**
     * @brief Sets vertex positions by referencing an existing VertexBuffer.
     *
     * @param[in] vertexCount: Number of vertices in the VertexBuffer.
     * @param[in] verts: VertexBuffer containing vertex positions.
     * Expected layout: an array of `float` with 2 components per vertex (x, y),
     * stored as consecutive floats: [x0, y0, x1, y1, ..., xn-1, yn-1].
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setVertices(uint vertexCount, const VertexBuffer& verts);

    /**
     * @brief Sets vertex positions by taking ownership of an existing
     * VertexBuffer.
     *
     * @param[in] vertexCount: Number of vertices in the VertexBuffer.
     * @param[in] verts: VertexBuffer to move into this object, with the layout
     * described in setVertices(uint, const VertexBuffer&).
     */
    void setVertices(uint vertexCount, VertexBuffer&& verts);

    /**
     * @brief Sets line indices from a range of unsigned integers.
     *
     * @tparam R: Range whose value type is an integral type (e.g., uint).
     * @param[in] indices: Range of indices defining the vertex order for lines.
     * The interpretation of indices depends on the topology:
     * - For LINES topology, each pair of indices defines one line segment.
     * - For LINE_STRIP topology, each index after the first forms a line
     *   segment with the previous index.
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires std::integral<std::ranges::range_value_t<R>>
    void setIndices(R&& indices)
    {
        setIndices(
            std::ranges::size(indices), detail::uintIndexBuffer(indices));
    }

    /**
     * @brief Sets line indices by referencing an existing IndexBuffer.
     *
     * @param[in] indexCount: Number of indices in the IndexBuffer.
     * @param[in] indices: IndexBuffer to use for lines.
     * The interpretation of indices depends on the topology:
     * - For LINES topology, each pair of indices defines one line segment.
     * - For LINE_STRIP topology, each index after the first forms a line
     *   segment with the previous index.
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setIndices(uint indexCount, const IndexBuffer& indices);

    /**
     * @brief Sets line indices by taking ownership of an existing IndexBuffer.
     *
     * @param[in] indexCount: Number of indices in the IndexBuffer.
     * @param[in] indices: IndexBuffer to move into this object.
     */
    void setIndices(uint indexCount, IndexBuffer&& indices);

    /**
     * @brief Sets per-vertex colors from a range of Color elements.
     *
     * @tparam R: Range whose value type satisfies ColorConcept.
     * @param[in] vertColors: Range of Color objects. Must have exactly
     * the vertexCount() size. Each color is converted to ABGR format (uint).
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires ColorConcept<std::ranges::range_value_t<R>>
    void setVertexColors(R&& vertColors)
    {
        setVertexColors(
            std::ranges::size(vertColors),
            detail::colorVertexBuffer(vertColors));
    }

    /**
     * @brief Sets per-vertex colors by referencing an existing VertexBuffer.
     *
     * @param[in] vColsCount: Number of vertex colors in the VertexBuffer.
     * @param[in] vertexColors: VertexBuffer containing per-vertex colors.
     * Expected layout: an array of `uint` with 4 channels per color in
     * ABGR order (A, B, G, R packed as a single 32-bit integer).
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setVertexColors(uint vColsCount, const VertexBuffer& vertexColors);

    /**
     * @brief Sets per-vertex colors by taking ownership of an existing
     * VertexBuffer.
     *
     * @param[in] vColsCount: Number of vertex colors in the VertexBuffer.
     * @param[in] vertexColors: VertexBuffer to move into this object, with the
     * layout described in setVertexColors(uint, const VertexBuffer&).
     */
    void setVertexColors(uint vColsCount, VertexBuffer&& vertexColors);

    /**
     * @brief Sets per-line colors from a range of Color elements.
     *
     * @tparam R: Range whose value type satisfies ColorConcept.
     * @param[in] linColors: Range of Color objects. Must have exactly
     * the linesCount() size. Each color is converted to ABGR format (uint).
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires ColorConcept<std::ranges::range_value_t<R>>
    void setLineColors(R&& linColors)
    {
        setLineColors(
            std::ranges::size(linColors), detail::colorIndexBuffer(linColors));
    }

    /**
     * @brief Sets per-line colors by referencing an existing IndexBuffer.
     *
     * @param[in] lColorCount: Number of line colors in the IndexBuffer.
     * @param[in] lineColors: IndexBuffer containing per-line colors.
     * Expected layout: an array of `uint` with 4 channels per color in
     * ABGR order (A, B, G, R packed as a single 32-bit integer).
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setLineColors(uint lColorCount, const IndexBuffer& lineColors);

    /**
     * @brief Sets per-line colors by taking ownership of an existing
     * IndexBuffer.
     *
     * @param[in] lColorCount: Number of line colors in the IndexBuffer.
     * @param[in] lineColors: IndexBuffer to move into this object.
     */
    void setLineColors(uint lColorCount, IndexBuffer&& lineColors);

    /**
     * @brief Sets the width of line segments (in screen-space pixels).
     * @param[in] width: The line width value.
     */
    void setWidth(float width) { mWidth = width; }

    /**
     * @brief Sets the topology used for rendering lines.
     * @param[in] topo: The desired line topology (LINES or LINE_STRIP).
     */
    void setTopology(Topology topo)
    {
        mTopology              = topo;
        mIsUpdateProgramNeeded = true;
    }

    /**
     * @brief Sets the color mode for line rendering.
     * @param[in] colorToUse: Whether to use per-vertex colors or a general
     * uniform color.
     */
    void setColorSetting(ColorSetting colorToUse)
    {
        mColorSetting          = colorToUse;
        mIsUpdateProgramNeeded = true;
    }

    /**
     * @brief Sets the general (uniform) color used when color mode is GENERAL.
     * @param[in] generalColor: The fallback color for all lines.
     */
    void setGeneralColor(const Color& generalColor)
    {
        mGeneralColor = generalColor;
    }

    void draw(bgfx::ViewId viewId) const;

private:
    static constexpr uint V_POS_STAGE = 0;
    static constexpr uint V_COL_STAGE = 1;

    static constexpr uint L_IND_STAGE = 2;
    static constexpr uint L_COL_STAGE = 3;

    void checkAndUpdateProgram() const;

    uint vertexPullingInstances() const;

    bgfx::ProgramHandle screenspaceLinesProgramSelector() const;
};

} // namespace vcl

#endif // VCL_BGFX_SCREENSPACE_PRIMITIVES_SCREENSPACE_LINES_H
