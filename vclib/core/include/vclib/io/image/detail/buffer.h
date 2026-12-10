// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_IMAGE_DETAIL_BUFFER_H
#define VCL_IO_IMAGE_DETAIL_BUFFER_H

#include <concepts>
#include <cstddef>
#include <cstring>

namespace vcl::detail {

template<typename Container>
concept ByteBufferConcept = requires (Container c, std::size_t n) {
    typename Container::value_type;
    requires sizeof(typename Container::value_type) == 1;
    c.clear();
    c.resize(n);
    c.data();
    c.size();
};

template<ByteBufferConcept Container>
inline void appendBytesToBuffer(
    Container&  buffer,
    const void* data,
    std::size_t size)
{
    if (size == 0) {
        return;
    }
    const std::size_t oldSize = buffer.size();
    buffer.resize(oldSize + size);
    std::memcpy(buffer.data() + oldSize, data, size);
}

} // namespace vcl::detail

#endif // VCL_IO_IMAGE_DETAIL_BUFFER_H
