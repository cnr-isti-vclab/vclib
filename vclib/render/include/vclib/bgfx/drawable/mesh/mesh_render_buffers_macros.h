// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_DRAWABLE_MESH_MESH_RENDER_BUFFERS_MACROS_H
#define VCL_BGFX_DRAWABLE_MESH_MESH_RENDER_BUFFERS_MACROS_H

/**
 * These macros are used both on the library and on the shader side.
 */

/* Stages */

// first 9 stages for 2d textures, then 3 for cubemaps, and 3 for buffers
#define VCL_MRB_MAX_TEXTURES 9

#define VCL_MRB_CUBEMAP0 9
#define VCL_MRB_CUBEMAP1 10
#define VCL_MRB_CUBEMAP2 11

#define VCL_MRB_PRIMITIVE_SELECTION_BUFFER 12
#define VCL_MRB_PRIMITIVE_COLOR_BUFFER     13
#define VCL_MRB_PRIMITIVE_NORMAL_BUFFER    14
// don't use stage 15 - it does not work on mac...

/* Mapping polygon - triangle (used in selection and drawId) */
#define VCL_MRB_TRI_TO_POLY_BUFFER       7
#define VCL_MRB_POLY_TO_TRI_BEGIN_BUFFER 8
#define VCL_MRB_POLY_TO_TRI_COUNT_BUFFER 9

/* Constants - Compute (just for selection at the moment) */

#define VCL_COMPUTE_THREAD_COUNT_X 64
#define VCL_COMPUTE_THREAD_COUNT_Y 1
#define VCL_COMPUTE_THREAD_COUNT_Z 1

#endif // VCL_BGFX_DRAWABLE_MESH_MESH_RENDER_BUFFERS_MACROS_H
