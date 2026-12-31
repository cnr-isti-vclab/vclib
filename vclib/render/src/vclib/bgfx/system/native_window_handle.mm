// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bgfx/system/native_window_handle.h>

#import <Foundation/Foundation.h>
#import <QuartzCore/CAMetalLayer.h>

namespace vcl::detail {

void* createMetalLayer()
{
    @autoreleasepool {
        return (void*) CFBridgingRetain([CAMetalLayer layer]);
    }
}

void releaseMetalLayer(void* layer)
{
    if (layer != nullptr)
        CFRelease((CFTypeRef) layer);
}

} // namespace vcl::detail
