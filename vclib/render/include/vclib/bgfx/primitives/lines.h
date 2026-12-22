// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_PRIMITIVES_LINES_H
#define VCL_BGFX_PRIMITIVES_LINES_H

#include <vclib/bgfx/primitives/detail/buffers.h>

#include <vclib/bgfx/buffers.h>

namespace vcl {

/**
 * @brief Renders a set of 3D lines as line segments with variable width.
 *
 * Each line segment is rendered using programmable vertex pulling.
 *
 * Lines are rendered using either consecutive vertex pairs or a strip topology.
 * Optional indices can be provided to define the vertex order; if omitted,
 * vertices are used in declaration order.
 */
class Lines
{
public:
    static const uint64_t DEFAULT_DRAW_STATE =
        0 | BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z |
        BGFX_STATE_DEPTH_TEST_LESS | BGFX_STATE_BLEND_ALPHA;

    static const uint64_t DEFAULT_DRAW_ID_STATE =
        0 | BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z |
        BGFX_STATE_DEPTH_TEST_LEQUAL |
        BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_ZERO);

    /**
     * @brief Specifies how line colors are determined during rendering.
     */
    enum class ColorSetting {
        PER_VERTEX = 0, ///< Each vertex uses color from per-vertex color buffer
        PER_LINE   = 1, ///< Each line uses color from per-line color buffer
        GENERAL    = 2  ///< All vertices use a single general color
    };

    /**
     * @brief Specifies the topology used for rendering lines.
     *
     * - LINES: Lines are defined by consecutive pairs of vertices in the vertex
     *     buffer. (vertices 0-1 form line 1, vertices 2-3 form line 2, etc.)
     * - LINE_STRIP: Lines are defined by a strip of vertices, where each vertex
     *     after the first forms a line segment with the previous vertex.
     *     (vertices 0-1 form line 1, vertices 1-2 form line 2, etc.)
     * - VECTORS: Lines are defined by consecutive pairs of vertices, but the
     * second vertex is interpreted as a direction vector rather than an
     * absolute position. The final endpoint is computed as `pos0 + dir *
     * vectorLength`.
     *
     * The topology determines how the vertex data is interpreted to form lines.
     * The default is LINES.
     */
    enum class Topology { LINES = 0, LINE_STRIP = 1, VECTORS = 2 };

    /**
     * @brief Specifies how lines are shaded.
     */
    enum class Shading {
        NONE       = 0, ///< No shading applied to lines.
        PER_VERTEX = 1, ///< Lighting computed using vertex normals.
        PER_LINE   = 2  ///< Lighting computed using line normals.
    };

private:
    uint mVerPosCount    = 0;
    uint mIndexCount     = 0;
    uint mVerColCount    = 0;
    uint mLineColorCount = 0;
    uint mVerNorCount    = 0;
    uint mLineNorCount   = 0;
    uint mLineSelCount   = 0;

    float        mWidth               = 1.0f;
    Topology     mTopology            = Topology::LINES;
    ColorSetting mColorSetting        = ColorSetting::GENERAL;
    Shading      mShading             = Shading::NONE;
    Color        mGeneralColor        = Color::Black;
    float        mDepthOffset         = 0.0f;
    Color        mSelectionColor      = Color(0x88FF9732, Color::Format::ABGR);
    bool         mSelectionVisibility = false;
    float        mVectorLength        = 1.0f;

    OwnedOrRefBuffer<VertexBuffer> mVertexPositions;
    OwnedOrRefBuffer<VertexBuffer> mVertexColors;
    OwnedOrRefBuffer<VertexBuffer> mVertexNormals;

    OwnedOrRefBuffer<IndexBuffer>   mIndices;
    OwnedOrRefBuffer<IndexBuffer>   mLineColors;
    OwnedOrRefBuffer<VertexBuffer>  mLineNormals;
    OwnedOrRefBuffer<BooleanBuffer> mLineSelections;

    mutable bool                mIsUpdateProgramNeeded = true;
    mutable bgfx::ProgramHandle mProgram               = BGFX_INVALID_HANDLE;
    mutable bgfx::ProgramHandle mIdProgram             = BGFX_INVALID_HANDLE;

public:
    /**
     * @brief Default constructor — creates an empty line set with no lines.
     */
    Lines() = default;

    /**
     * @brief Constructs a line set from ranges of 3D coordinates.
     *
     * @param[in] verts: Range of elements convertible to Point3 (must
     * provide x(), y(), and z()).
     *
     * @note This constructor creates an owned buffer copy of the input data.
     * The original ranges are not referenced after construction.
     */
    template<Range RV>
    requires Point3Concept<std::ranges::range_value_t<RV>>
    Lines(RV&& verts)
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
    Lines(uint vertexCount, OwnedOrRefBuffer<VertexBuffer> verts);

    /**
     * @brief Returns the width of line segments.
     *
     * @return The width of the line segments in pixels.
     */
    float width() const { return mWidth; }

    /**
     * @brief Returns the topology used for rendering lines.
     */
    Topology topology() const { return mTopology; }

    /**
     * @brief Returns the color setting used for rendering lines.
     */
    ColorSetting colorSetting() const { return mColorSetting; }

    /**
     * @brief Returns the shading mode used for rendering lines.
     */
    Shading shading() const { return mShading; }

    /**
     * @brief Returns the general color used for rendering lines when
     * ColorSetting is GENERAL.
     */
    Color generalColor() const { return mGeneralColor; }

    /**
     * @brief Returns the depth offset applied to the lines.
     * @return The depth offset applied to the lines.
     */
    float depthOffset() const { return mDepthOffset; }

    /**
     * @brief Returns whether the selection visibility is enabled.
     * @return True if selection visibility is enabled, false otherwise.
     */
    bool isSelectionVisible() const { return mSelectionVisibility; }

    /**
     * @brief Returns the selection color.
     * @return The selection highlight color.
     */
    Color selectionColor() const { return mSelectionColor; }

    /**
     * @brief Returns whether the line set has valid vertex positions.
     */
    bool hasPositions() const { return mVertexPositions.isValid(); }

    /**
     * @brief Returns whether the line set has valid indices.
     */
    bool hasIndices() const { return mIndices.isValid(); }

    /**
     * @brief Returns whether the line set has valid vertex colors.
     */
    bool hasVertexColors() const { return mVertexColors.isValid(); }

    /**
     * @brief Returns whether the line set has valid line colors.
     */
    bool hasLineColors() const { return mLineColors.isValid(); }

    /**
     * @brief Returns whether the line set has valid vertex normals.
     */
    bool hasVertexNormals() const { return mVertexNormals.isValid(); }

    /**
     * @brief Returns whether the line set has valid line normals.
     */
    bool hasLineNormals() const { return mLineNormals.isValid(); }

    /**
     * @brief Returns whether the line set has valid line selections.
     */
    bool hasLineSelections() const { return mLineSelections.isValid(); }

    /**
     * @brief Returns the number of vertices in the set.
     */
    uint vertexCount() const { return mVerPosCount; }

    /**
     * @brief Returns the number of indices in the set.
     */
    uint indexCount() const { return mIndexCount; }

    /**
     * @brief Returns the number of line segments in the set.
     */
    uint linesCount() const
    {
        uint nv = mIndices.isValid() ? mIndexCount : mVerPosCount;
        if (mTopology == Topology::LINES || mTopology == Topology::VECTORS) {
            return nv / 2;
        }
        else if (mTopology == Topology::LINE_STRIP) {
            return nv > 1 ? nv - 1 : 0;
        }
        return 0;
    }

    /**
     * @brief Sets line coordinates from a range of 3D points.
     *
     * If no indices are set, the interpretation depends on the topology:
     * - For LINES topology, each pair of vertices defines one line segment.
     * - For LINE_STRIP topology, each vertex after the first forms a line
     *   segment with the previous vertex.
     * - For VECTORS topology, each pair of vertices defines an origin and a
     *   direction vector.
     *
     * @tparam R: Range whose value type satisfies Point3Concept (must provide
     * x(), y(), z()).
     * @param[in] verts: Range of 3D points.
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires Point3Concept<std::ranges::range_value_t<R>>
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
     * Expected layout: an array of `float` with 3 components per vertex (x, y,
     * z), stored as consecutive floats: [x0, y0, z0, x1, y1, z1, ..., xn-1,
     * yn-1, zn-1].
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
     * - For VECTORS topology, each pair of indices defines an origin and a
     *   direction vector.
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
     * @brief Sets per-vertex normals from a range of 3D points.
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires Point3Concept<std::ranges::range_value_t<R>>
    void setVertexNormals(R&& vertNormals)
    {
        setVertexNormals(
            std::ranges::size(vertNormals),
            detail::pointVertexBuffer(vertNormals, bgfx::Attrib::Normal));
    }

    /**
     * @brief Sets vertex normals by referencing an existing VertexBuffer.
     *
     * @param[in] vNorCount: Number of vertex normals in the VertexBuffer.
     * @param[in] vertexNormals: VertexBuffer containing vertex normals.
     * Expected layout: an array of `float` with 3 components per vertex (x, y,
     * z), stored as consecutive floats: [x0, y0, z0, x1, y1, z1, ..., xn-1,
     * yn-1, zn-1].
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setVertexNormals(uint vNorCount, const VertexBuffer& vertexNormals);

    /**
     * @brief Sets vertex normals by taking ownership of an existing
     * VertexBuffer.
     *
     * @param[in] vNorCount: Number of vertex normals in the VertexBuffer.
     * @param[in] vertexNormals: VertexBuffer to move into this object, with the
     * layout described in setVertexNormals(uint, const VertexBuffer&).
     */
    void setVertexNormals(uint vNorCount, VertexBuffer&& vertexNormals);

    /**
     * @brief Sets per-line normals from a range of 3D points.
     *
     * @note This creates an owned buffer copy. The original range is not
     * referenced.
     */
    template<Range R>
    requires Point3Concept<std::ranges::range_value_t<R>>
    void setLineNormals(R&& lineNormals)
    {
        setLineNormals(
            std::ranges::size(lineNormals),
            detail::pointVertexBuffer(lineNormals, bgfx::Attrib::Normal));
    }

    /**
     * @brief Sets per-line normals by referencing an existing VertexBuffer.
     *
     * @param[in] lNorCount: Number of line normals in the VertexBuffer.
     * @param[in] lineNormals: VertexBuffer containing per-line normals.
     * Expected layout: an array of `float` with 3 components per line (x, y,
     * z), stored as consecutive floats: [x0, y0, z0, x1, y1, z1, ..., xn-1,
     * yn-1, zn-1].
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setLineNormals(uint lNorCount, const VertexBuffer& lineNormals);

    /**
     * @brief Sets per-line normals by taking ownership of an existing
     * VertexBuffer.
     *
     * @param[in] lNorCount: Number of line normals in the VertexBuffer.
     * @param[in] lineNormals: VertexBuffer to move into this object, with the
     * layout described in setLineNormals(uint, const VertexBuffer&).
     */
    void setLineNormals(uint lNorCount, VertexBuffer&& lineNormals);

    /**
     * @brief Sets per-line selection state from a range of booleans.
     *
     * @tparam R: Range whose value type is bool.
     * @param[in] selections: A range of booleans (size must match line count).
     */
    template<Range R>
    requires std::convertible_to<std::ranges::range_value_t<R>, bool>
    void setLineSelections(R&& selections)
    {
        setLineSelections(
            std::ranges::size(selections), detail::booleanBuffer(selections));
    }

    /**
     * @brief Sets per-line selection state by referencing an existing
     * BooleanBuffer.
     *
     * @param[in] lSelCount: Number of selection states in the BooleanBuffer.
     * @param[in] lineSels: The BooleanBuffer containing selection state.
     *
     * @note The buffer must remain valid for the lifetime of this object.
     */
    void setLineSelections(uint lSelCount, const BooleanBuffer& lineSels);

    /**
     * @brief Sets per-line selection state by taking ownership of an existing
     * BooleanBuffer.
     *
     * @param[in] lSelCount: Number of selection states in the BooleanBuffer.
     * @param[in] lineSels: The BooleanBuffer to move into this object.
     */
    void setLineSelections(uint lSelCount, BooleanBuffer&& lineSels);

    /**
     * @brief Sets the width of line segments.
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
     * @param[in] colorToUse: Whether to use per-vertex colors, per-line colors,
     * or general color.
     */
    void setColorSetting(ColorSetting colorToUse)
    {
        mColorSetting          = colorToUse;
        mIsUpdateProgramNeeded = true;
    }

    /**
     * @brief Sets the shading mode for line rendering.
     * @param[in] shading: Whether to apply no shading, per-vertex, or per-line
     * shading.
     */
    void setShading(Shading shading)
    {
        mShading               = shading;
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

    /**
     * @brief Sets whether the selection should be visible.
     * @param[in] visible: True to visualize selection, false otherwise.
     */
    void setSelectionVisibility(bool visible)
    {
        mSelectionVisibility   = visible;
        mIsUpdateProgramNeeded = true;
    }

    /**
     * @brief Sets the selection color.
     * @param[in] color: The selection highlight color.
     */
    void setSelectionColor(const Color& color) { mSelectionColor = color; }

    /**
     * @brief Sets the depth offset applied to the lines.
     * @param[in] depthOffset: The depth offset value.
     */
    void setDepthOffset(float depthOffset) { mDepthOffset = depthOffset; }

    /**
     * @brief Sets the vector length applied to the vectors.
     * @param[in] length: The vector length value.
     */
    void setVectorLength(float length) { mVectorLength = length; }

    /**
     * @brief Returns the vector length.
     * @return The vector length.
     */
    float vectorLength() const { return mVectorLength; }

    void draw(bgfx::ViewId viewId, uint64_t state = DEFAULT_DRAW_STATE) const;

    void drawId(
        bgfx::ViewId viewId,
        uint32_t     id,
        uint64_t     state = DEFAULT_DRAW_ID_STATE) const;

private:
    void                checkAndUpdateProgram() const;
    uint                vertexPullingInstances() const;
    bgfx::ProgramHandle linesProgramSelector() const;
    bgfx::ProgramHandle linesIdProgramSelector() const;

    static constexpr uint V_POS_STAGE = 0;
    static constexpr uint V_COL_STAGE = 1;
    static constexpr uint L_IND_STAGE = 2;
    static constexpr uint L_COL_STAGE = 3;
    static constexpr uint V_NOR_STAGE = 4;
    static constexpr uint L_NOR_STAGE = 5;
    static constexpr uint L_SEL_STAGE = 6;
};

} // namespace vcl

#endif // VCL_BGFX_PRIMITIVES_LINES_H
