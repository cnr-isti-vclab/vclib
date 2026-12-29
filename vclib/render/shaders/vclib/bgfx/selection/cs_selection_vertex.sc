// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "selection_common.sh"

#include <vclib/bgfx/selection/uniforms.sh>

BUFFER_RAW_RO(positions, 0); // coordinates (3 floats)
DECLARE_FETCH_VEC3(fetchPosition, positions)

BUFFER_RW(vertex_selected, uint, 4);   // is vertex selected? 1 bit per vertex...

// Selection is checked in NDC space using explicit uniforms, as bgfx does not
// update predefined view uniforms (u_viewRect, u_modelViewProj) for compute
// dispatches.

NUM_THREADS(VCL_COMPUTE_THREAD_COUNT_X, VCL_COMPUTE_THREAD_COUNT_Y, VCL_COMPUTE_THREAD_COUNT_Z)
// 1 'thread' per point
void main()
{
    uint pointId = linearIndex(gl_GlobalInvocationID);
    if(pointId >= u_primitiveCount) {
        return;
    }

    vec3 minNDC = vec3(u_selectionBox.xy, 0.0);
    vec3 maxNDC = vec3(u_selectionBox.zw, 1.0);

    vec4 pNDC = mul(u_selectionModelViewProj, vec4(fetchPosition(pointId), 1.0));
    pNDC = pNDC / pNDC.w;

    if (pointInAABB(pNDC.xyz, minNDC, maxNDC)) {
        if (u_selectionAction > 0.0) { // subtract
            atomicClearBoolInBuffer(vertex_selected, pointId);
        } else {
            atomicSetBoolInBuffer(vertex_selected, pointId);
        }
    }
}
