// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_PRIMITIVES_DETAIL_BUFFERS_H
#define VCL_BGFX_PRIMITIVES_DETAIL_BUFFERS_H

#include <vclib/bgfx/buffers.h>
#include <vclib/bgfx/context.h>

#include <vclib/base.h>
#include <vclib/space/core.h>

#include <concepts>
#include <cstddef>
#include <ranges>

// Buffers of the Lines, Points, ScreenSpaceLines and ScreenSpacePoints
// primitives, built from ranges.
namespace vcl::detail {

// A float raw buffer (positions or normals) of a range of 2D or 3D points,
// with DIM components per point.
template<Range R>
requires PointConcept<std::ranges::range_value_t<R>>
RawBuffer pointRawBuffer(R&& points)
{
    constexpr uint DIM = std::ranges::range_value_t<R>::DIM;

    const uint n = std::ranges::size(points);

    auto [buffer, releaseFn] =
        Context::getAllocatedBufferAndReleaseFn<float>(n * DIM);

    for (std::size_t i = 0; const auto& p : points) {
        for (uint d = 0; d < DIM; ++d)
            buffer[i * DIM + d] = p(d);
        ++i;
    }

    RawBuffer rb;
    rb.create(buffer, n * DIM, PrimitiveType::FLOAT, releaseFn);
    return rb;
}

// A raw buffer of uint of a range of values convertible to uint.
template<Range R>
requires std::convertible_to<std::ranges::range_value_t<R>, uint>
RawBuffer uintRawBuffer(R&& values)
{
    const uint n = std::ranges::size(values);

    auto [buffer, releaseFn] = Context::getAllocatedBufferAndReleaseFn<uint>(n);

    for (std::size_t i = 0; const auto& v : values) {
        buffer[i++] = static_cast<uint>(v);
    }

    RawBuffer rb;
    rb.create(buffer, n, PrimitiveType::UINT, releaseFn);
    return rb;
}

// A raw buffer of ABGR colors of a range of colors.
template<Range R>
requires ColorConcept<std::ranges::range_value_t<R>>
RawBuffer colorRawBuffer(R&& colors)
{
    return uintRawBuffer(
        colors | std::views::transform([](const auto& c) { return c.abgr(); }));
}

// A float vertex buffer (positions or normals) of a range of 2D or 3D points,
// with DIM components per point.
template<Range R>
requires PointConcept<std::ranges::range_value_t<R>>
VertexBuffer pointVertexBuffer(R&& points, bgfx::Attrib::Enum attrib)
{
    constexpr uint DIM = std::ranges::range_value_t<R>::DIM;

    const uint n = std::ranges::size(points);

    auto [buffer, releaseFn] =
        Context::getAllocatedBufferAndReleaseFn<float>(n * DIM);

    for (std::size_t i = 0; const auto& p : points) {
        for (uint d = 0; d < DIM; ++d)
            buffer[i * DIM + d] = p(d);
        ++i;
    }

    VertexBuffer vb;
    vb.create(buffer, n, attrib, DIM, PrimitiveType::FLOAT, releaseFn);
    return vb;
}

// A vertex buffer of ABGR colors of a range of colors.
template<Range R>
requires ColorConcept<std::ranges::range_value_t<R>>
VertexBuffer colorVertexBuffer(R&& colors)
{
    const uint n = std::ranges::size(colors);

    auto [buffer, releaseFn] = Context::getAllocatedBufferAndReleaseFn<uint>(n);

    for (std::size_t i = 0; const auto& c : colors) {
        buffer[i++] = c.abgr();
    }

    VertexBuffer vb;
    vb.create(
        buffer,
        n,
        bgfx::Attrib::Color0,
        4,
        PrimitiveType::UCHAR,
        true,
        releaseFn);
    return vb;
}

// An index buffer of uint of a range of values convertible to uint.
template<Range R>
requires std::convertible_to<std::ranges::range_value_t<R>, uint>
IndexBuffer uintIndexBuffer(R&& values)
{
    const uint n = std::ranges::size(values);

    auto [buffer, releaseFn] = Context::getAllocatedBufferAndReleaseFn<uint>(n);

    for (std::size_t i = 0; const auto& v : values) {
        buffer[i++] = static_cast<uint>(v);
    }

    IndexBuffer ib;
    ib.create(buffer, n, releaseFn);
    return ib;
}

// An index buffer of ABGR colors of a range of colors.
template<Range R>
requires ColorConcept<std::ranges::range_value_t<R>>
IndexBuffer colorIndexBuffer(R&& colors)
{
    return uintIndexBuffer(
        colors | std::views::transform([](const auto& c) { return c.abgr(); }));
}

// A boolean buffer of a range of values convertible to bool.
template<Range R>
requires std::convertible_to<std::ranges::range_value_t<R>, bool>
BooleanBuffer booleanBuffer(R&& values)
{
    const uint n = std::ranges::size(values);

    vcl::BitVector<true> backup(n, false);
    for (uint i = 0; bool v : values) {
        backup[i++] = v;
    }

    BooleanBuffer bb;
    bb.init(n);
    bb.setFromCPUBuffer(backup);
    return bb;
}

} // namespace vcl::detail

#endif // VCL_BGFX_PRIMITIVES_DETAIL_BUFFERS_H
