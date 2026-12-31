// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_MESH_COMPONENTS_BASE_REFERENCE_VECTOR_H
#define VCL_MESH_COMPONENTS_BASE_REFERENCE_VECTOR_H

#include <vclib/space/core.h>

namespace vcl {

template<std::unsigned_integral Index, int N, std::size_t SMALL_SIZE = 0>
class ReferenceVector : public vcl::Vector<Index, N, SMALL_SIZE>
{
    using Base = vcl::Vector<Index, N, SMALL_SIZE>;

public:
    using Base::Base;
    static constexpr Index NULL_INDEX = vcl::NULL_INDEX<Index>;

    ReferenceVector()
    {
        if constexpr (N >= 0) {
            this->fill(NULL_INDEX);
        }
    }

    explicit ReferenceVector(std::size_t size) : Base(size, NULL_INDEX) {}

    uint indexOf(Index value) const
    {
        std::size_t pos = Base::indexOf(value);
        return pos == vcl::NULL_INDEX<std::size_t> ? UINT_NULL :
                                                     static_cast<uint>(pos);
    }

    void resize(std::size_t size, Index value = NULL_INDEX) requires (N < 0)
    {
        Base::resize(size, value);
    }

    void pushBack(Index value = NULL_INDEX) requires (N < 0)
    {
        Base::pushBack(value);
    }

    void insert(std::size_t i, Index value = NULL_INDEX) requires (N < 0)
    {
        Base::insert(i, value);
    }
};

} // namespace vcl

#endif // VCL_MESH_COMPONENTS_BASE_REFERENCE_VECTOR_H
