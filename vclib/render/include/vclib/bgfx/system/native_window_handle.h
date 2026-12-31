// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_SYSTEM_NATIVE_WINDOW_HANDLE_H
#define VCL_BGFX_SYSTEM_NATIVE_WINDOW_HANDLE_H

namespace vcl {

#ifdef __APPLE__
namespace detail {

// Creates a CAMetalLayer that is not attached to any window: the Metal backend
// of bgfx can use it as the surface of a headless context. Unlike a window, it
// does not need a connection to the window server nor the main thread. The
// caller owns the returned layer and must free it with releaseMetalLayer().
void* createMetalLayer();

void releaseMetalLayer(void* layer);

} // namespace detail
#endif // __APPLE__

} // namespace vcl

#endif // VCL_BGFX_SYSTEM_NATIVE_WINDOW_HANDLE_H
