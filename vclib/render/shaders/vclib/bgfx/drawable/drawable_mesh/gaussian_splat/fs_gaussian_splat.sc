// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

// $input v_color

#include <vclib/bgfx/shaders_common.sh>

// TODO 3dgs: implement Gaussian splatting fragment shader

void main()
{
    vec4 color = vec4(1.0, 0.0, 1.0, 1.0); //v_color;

    gl_FragColor = color;
}
