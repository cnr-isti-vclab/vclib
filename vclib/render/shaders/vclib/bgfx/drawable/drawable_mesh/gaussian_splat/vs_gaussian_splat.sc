// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

// $output v_color

#include <vclib/bgfx/shaders_common.sh>

BUFFER_RAW_RO(pointsBuffer, 0); // 3D point positions
DECLARE_FETCH_VEC3(fetchPosition, pointsBuffer)

// TODO 3dgs: other buffers here...

#define WIDTH 4.0 // TODO 3dgs: make this configurable

void main()
{
    // Calculate which point and which vertex of the quad we are processing
    // Each point generates 6 vertices (2 triangles)
    uint pointIndex = gl_VertexID / 6u;
    uint localVertex = gl_VertexID % 6u;

    vec3 centerPos = fetchPosition(pointIndex);

    const vec2 offsets[6] = {
        vec2(-1.0, -1.0), vec2(-1.0,  1.0), vec2( 1.0, -1.0),
        vec2( 1.0, -1.0), vec2(-1.0,  1.0), vec2( 1.0,  1.0)
    };

    vec2 quadUv = offsets[localVertex] * 0.5 + 0.5;

    vec4 pos = mul(u_modelViewProj, vec4(centerPos, 1.0));
    
    vec4 offset = vec4(
        offsets[localVertex].x * WIDTH * u_viewTexel.x * pos.w,
        offsets[localVertex].y * WIDTH * u_viewTexel.y * pos.w,
        0.0, 0.0);

    gl_Position = pos + offset;

    // v_color = ... TODO 3dgs: set the color for the Gaussian splat
}
