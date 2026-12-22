// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bgfx/primitives/lines.h>

#include <vclib/bgfx/context.h>
#include <vclib/bgfx/primitives/uniforms/lines_uniforms.h>
#include <vclib/bgfx/programs/vert_frag_loader.h>

#include <stdexcept>

namespace vcl {

Lines::Lines(uint vertexCount, OwnedOrRefBuffer<VertexBuffer> verts) :
        mVerPosCount(vertexCount), mVertexPositions(std::move(verts))
{
}

void Lines::setVertices(uint vertexCount, const VertexBuffer& verts)
{
    mVerPosCount = vertexCount;
    mVertexPositions.setReferenced(&verts);
    mIsUpdateProgramNeeded = true;
}

void Lines::setVertices(uint vertexCount, VertexBuffer&& verts)
{
    mVerPosCount = vertexCount;
    mVertexPositions.setOwned(std::move(verts));
    mIsUpdateProgramNeeded = true;
}

void Lines::setIndices(uint indexCount, const IndexBuffer& indices)
{
    mIndexCount = indexCount;
    mIndices.setReferenced(&indices);
    mIsUpdateProgramNeeded = true;
}

void Lines::setIndices(uint indexCount, IndexBuffer&& indices)
{
    mIndexCount = indexCount;
    mIndices.setOwned(std::move(indices));
    mIsUpdateProgramNeeded = true;
}

void Lines::setVertexColors(uint vColsCount, const VertexBuffer& vertexColors)
{
    mVerColCount = vColsCount;
    mVertexColors.setReferenced(&vertexColors);
    mIsUpdateProgramNeeded = true;
}

void Lines::setVertexColors(uint vColsCount, VertexBuffer&& vertexColors)
{
    mVerColCount = vColsCount;
    mVertexColors.setOwned(std::move(vertexColors));
    mIsUpdateProgramNeeded = true;
}

void Lines::setLineColors(uint lColorCount, const IndexBuffer& lineColors)
{
    mLineColorCount = lColorCount;
    mLineColors.setReferenced(&lineColors);
    mIsUpdateProgramNeeded = true;
}

void Lines::setLineColors(uint lColorCount, IndexBuffer&& lineColors)
{
    mLineColorCount = lColorCount;
    mLineColors.setOwned(std::move(lineColors));
    mIsUpdateProgramNeeded = true;
}

void Lines::setVertexNormals(uint vNorCount, const VertexBuffer& vertexNormals)
{
    mVerNorCount = vNorCount;
    mVertexNormals.setReferenced(&vertexNormals);
    mIsUpdateProgramNeeded = true;
}

void Lines::setVertexNormals(uint vNorCount, VertexBuffer&& vertexNormals)
{
    mVerNorCount = vNorCount;
    mVertexNormals.setOwned(std::move(vertexNormals));
    mIsUpdateProgramNeeded = true;
}

void Lines::setLineNormals(uint lNorCount, const VertexBuffer& lineNormals)
{
    mLineNorCount = lNorCount;
    mLineNormals.setReferenced(&lineNormals);
    mIsUpdateProgramNeeded = true;
}

void Lines::setLineNormals(uint lNorCount, VertexBuffer&& lineNormals)
{
    mLineNorCount = lNorCount;
    mLineNormals.setOwned(std::move(lineNormals));
    mIsUpdateProgramNeeded = true;
}

void Lines::setLineSelections(uint lSelCount, const BooleanBuffer& lineSels)
{
    mLineSelCount = lSelCount;
    mLineSelections.setReferenced(&lineSels);
    mIsUpdateProgramNeeded = true;
}

void Lines::setLineSelections(uint lSelCount, BooleanBuffer&& lineSels)
{
    mLineSelCount = lSelCount;
    mLineSelections.setOwned(std::move(lineSels));
    mIsUpdateProgramNeeded = true;
}

/**
 * @brief Draws the line segments on the specified view.
 *
 * Renders all lines as screen-space line segments with variable width using
 * vertex pulling. Each line (pair of endpoints) is expanded into 2 triangles
 * (6 vertices) procedurally in the vertex shader.
 *
 * If the line set is empty/invalid, this method does nothing.
 *
 * @param[in] viewId: The bgfx view ID to submit the rendering commands to.
 */
void Lines::draw(bgfx::ViewId viewId, uint64_t state) const
{
    if (mVerPosCount == 0 || !mVertexPositions.isValid()) {
        return;
    }

    checkAndUpdateProgram();

    LinesUniforms::setWidth(mWidth);
    LinesUniforms::setGeneralColor(mGeneralColor);
    LinesUniforms::setDepthOffset(mDepthOffset);
    LinesUniforms::setSelectionColor(mSelectionColor);
    LinesUniforms::setVectorLength(mVectorLength);

    // Bind buffers for compute / vertex pulling
    mVertexPositions.get().bindCompute(V_POS_STAGE, bgfx::Access::Read);

    if (mVertexColors.isValid() && mColorSetting == ColorSetting::PER_VERTEX) {
        mVertexColors.get().bindCompute(V_COL_STAGE, bgfx::Access::Read);
    }
    if (mLineColors.isValid() && mColorSetting == ColorSetting::PER_LINE) {
        mLineColors.get().bind(L_COL_STAGE, bgfx::Access::Read);
    }
    if (mIndices.isValid()) {
        mIndices.get().bind(L_IND_STAGE, bgfx::Access::Read);
    }
    if (mVertexNormals.isValid() && mShading == Shading::PER_VERTEX) {
        mVertexNormals.get().bindCompute(V_NOR_STAGE, bgfx::Access::Read);
    }
    if (mLineNormals.isValid() && mShading == Shading::PER_LINE) {
        mLineNormals.get().bindCompute(L_NOR_STAGE, bgfx::Access::Read);
    }
    if (mSelectionVisibility) {
        mLineSelections.get().bind(L_SEL_STAGE, bgfx::Access::Read);
    }

    bgfx::setVertexCount(vertexPullingInstances());
    bgfx::setState(state);
    LinesUniforms::bind();
    bgfx::submit(viewId, mProgram);
}

void Lines::drawId(bgfx::ViewId viewId, uint32_t id, uint64_t state) const
{
    if (mVerPosCount == 0 || !mVertexPositions.isValid()) {
        return;
    }

    checkAndUpdateProgram();

    LinesUniforms::setWidth(mWidth);
    LinesUniforms::setDepthOffset(mDepthOffset);
    LinesUniforms::setId(id);
    LinesUniforms::setVectorLength(mVectorLength);

    // Bind buffers for compute / vertex pulling
    mVertexPositions.get().bindCompute(V_POS_STAGE, bgfx::Access::Read);

    if (mIndices.isValid()) {
        mIndices.get().bind(L_IND_STAGE, bgfx::Access::Read);
    }

    bgfx::setVertexCount(vertexPullingInstances());
    bgfx::setState(state);
    LinesUniforms::bind();
    bgfx::submit(viewId, mIdProgram);
}

void Lines::checkAndUpdateProgram() const
{
    if (!mIsUpdateProgramNeeded) {
        return;
    }

    uint        nv      = mIndices.isValid() ? mIndexCount : mVerPosCount;
    std::string primstr = mIndices.isValid() ? "indices" : "vertices";

    // Validate that buffer capacities match the expected topology rules.
    // E.g., LINES requires pairs, and LINE_STRIP requires at least 2 points.

    if ((mTopology == Topology::LINES || mTopology == Topology::VECTORS) &&
        nv % 2 != 0) {
        throw std::runtime_error(
            "Lines: For LINES or VECTORS topology, the number of " + primstr +
            " must be even (each line requires 2 endpoints).");
    }
    if (mTopology == Topology::LINE_STRIP && nv < 2) {
        throw std::runtime_error(
            "Lines: For LINE_STRIP topology, at least 2 " + primstr +
            " are required to form a line.");
    }

    if (mColorSetting == ColorSetting::PER_VERTEX) {
        if (!mVertexColors.isValid()) {
            throw std::runtime_error(
                "Lines: PER_VERTEX color setting requires a valid vertex color "
                "buffer.");
        }
        if (mVerColCount != mVerPosCount) {
            throw std::runtime_error(
                "Lines: The number of vertex colors must match the number of "
                "vertices.");
        }
    }
    else if (mColorSetting == ColorSetting::PER_LINE) {
        if (!mLineColors.isValid()) {
            throw std::runtime_error(
                "Lines: PER_LINE color setting requires a valid line color "
                "buffer.");
        }
        if ((mTopology == Topology::LINES || mTopology == Topology::VECTORS) &&
            mLineColorCount != nv / 2) {
            throw std::runtime_error(
                "Lines: The number of line colors must match the number of "
                "lines (" +
                primstr + " / 2) for LINES or VECTORS topology.");
        }
        if (mTopology == Topology::LINE_STRIP && mLineColorCount != nv - 1) {
            throw std::runtime_error(
                "Lines: The number of line colors must match the number of "
                "lines (" +
                primstr + " - 1) for LINE_STRIP topology.");
        }
    }

    if (mShading == Shading::PER_VERTEX) {
        if (!mVertexNormals.isValid()) {
            throw std::runtime_error(
                "Lines: PER_VERTEX shading setting requires a valid vertex "
                "normal buffer.");
        }
        if (mVerNorCount != mVerPosCount) {
            throw std::runtime_error(
                "Lines: The number of vertex normals must match the number of "
                "vertices.");
        }
    }
    else if (mShading == Shading::PER_LINE) {
        if (!mLineNormals.isValid()) {
            throw std::runtime_error(
                "Lines: PER_LINE shading setting requires a valid line normal "
                "buffer.");
        }
        if ((mTopology == Topology::LINES || mTopology == Topology::VECTORS) &&
            mLineNorCount != nv / 2) {
            throw std::runtime_error(
                "Lines: The number of line normals must match the number of "
                "lines (" +
                primstr + " / 2) for LINES or VECTORS topology.");
        }
        if (mTopology == Topology::LINE_STRIP && mLineNorCount != nv - 1) {
            throw std::runtime_error(
                "Lines: The number of line normals must match the number of "
                "lines (" +
                primstr + " - 1) for LINE_STRIP topology.");
        }
    }

    if (mSelectionVisibility) {
        if (!mLineSelections.isValid()) {
            throw std::runtime_error(
                "Lines: Selection visibility is ON but the line selection "
                "buffer "
                "is invalid.");
        }
        if ((mTopology == Topology::LINES || mTopology == Topology::VECTORS) &&
            mLineSelCount != nv / 2) {
            throw std::runtime_error(
                "Lines: The number of line selection elements must match the "
                "number of "
                "lines (" +
                primstr + " / 2) for LINES or VECTORS topology.");
        }
        if (mTopology == Topology::LINE_STRIP && mLineSelCount != nv - 1) {
            throw std::runtime_error(
                "Lines: The number of line selection elements must match the "
                "number of "
                "lines (" +
                primstr + " - 1) for LINE_STRIP topology.");
        }
    }

    mProgram               = linesProgramSelector();
    mIdProgram             = linesIdProgramSelector();
    mIsUpdateProgramNeeded = false;
}

uint Lines::vertexPullingInstances() const
{
    uint nVPI = 0;
    uint nv   = mIndices.isValid() ? mIndexCount : mVerPosCount;

    if (mTopology == Topology::LINES || mTopology == Topology::VECTORS) {
        // each line generates 6 vertices (2 triangles) in the shader
        nVPI = (nv / 2) * 6; // Which is nv * 3
    }
    else if (mTopology == Topology::LINE_STRIP) {
        // each vertex after the first forms a line
        nVPI = (nv - 1) * 6;
    }

    return nVPI;
}

bgfx::ProgramHandle Lines::linesProgramSelector() const
{
    using enum VertFragProgram;

    constexpr uint N_SHADING_MODES   = 3;
    constexpr uint N_INDEX_MODES     = 2;
    constexpr uint N_TOPO_MODES      = 3;
    constexpr uint N_COLOR_MODES     = 3;
    constexpr uint N_SELECTION_MODES = 2;

    uint shading  = toUnderlying(mShading);
    uint indices  = mIndices.isValid() ? 0 : 1;
    uint topology = toUnderlying(mTopology);
    uint color    = toUnderlying(mColorSetting);
    uint select   = mSelectionVisibility ? 1 : 0;

    // the first shader of all the combinations
    uint base = toUnderlying(
        PRIMITIVE_LINES_SHADING_NONE_INDICES_ON_TOPO_LINES_COLOR_PER_VERTEX_SELECTION_OFF);

    uint offset = linearizeIndex<
        N_SHADING_MODES,
        N_INDEX_MODES,
        N_TOPO_MODES,
        N_COLOR_MODES,
        N_SELECTION_MODES>(shading, indices, topology, color, select);

    uint program = base + offset;

    ProgramManager& pm = Context::instance().programManager();
    return pm.getProgram(static_cast<VertFragProgram>(program));
}

bgfx::ProgramHandle Lines::linesIdProgramSelector() const
{
    using enum VertFragProgram;

    constexpr uint N_INDEX_MODES = 2;
    constexpr uint N_TOPO_MODES  = 3;

    uint indices  = mIndices.isValid() ? 0 : 1;
    uint topology = toUnderlying(mTopology);

    // the first shader of all the combinations
    uint base = toUnderlying(
        PRIMITIVE_LINES_ID_SHADING_NONE_INDICES_ON_TOPO_LINES_COLOR_GENERAL);

    uint offset =
        linearizeIndex<N_INDEX_MODES, N_TOPO_MODES>(indices, topology);

    uint program = base + offset;

    ProgramManager& pm = Context::instance().programManager();
    return pm.getProgram(static_cast<VertFragProgram>(program));
}

} // namespace vcl
