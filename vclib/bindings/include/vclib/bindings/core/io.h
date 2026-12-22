// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BINDINGS_CORE_IO_H
#define VCL_BINDINGS_CORE_IO_H

#include "io/camera.h"
#include "io/file_format.h"
#include "io/gcode.h"
#include "io/image.h"
#include "io/mesh.h"

#include <pybind11/pybind11.h>

namespace vcl::bind {

inline void initIO(pybind11::module& m)
{
    initIOCamera(m);
    initFileFormat(m);
    initIOGCode(m);
    initIOImage(m);
    initIOMesh(m);
}

} // namespace vcl::bind

#endif // VCL_BINDINGS_CORE_IO_H
