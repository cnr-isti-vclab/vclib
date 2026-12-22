// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bindings/core/io/image.h>
#include <vclib/bindings/utils.h>

#include <vclib/io/image/load.h>
#include <vclib/io/image/save.h>
#include <vclib/meshes.h>

#include <pybind11/stl.h>

namespace vcl::bind {

namespace {

BitSet16 toTextureTypeBitSet(
    const std::optional<std::vector<Material::TextureType>>& textureTypes)
{
    if (!textureTypes.has_value()) {
        return BitSet16::ALL();
    }

    BitSet16 bs;
    for (Material::TextureType t : *textureTypes) {
        bs[vcl::toUnderlying(t)] = true;
    }
    return bs;
}

} // namespace

void initIOImage(pybind11::module& m)
{
    namespace py = pybind11;
    using namespace py::literals;

    m.def("load_image_formats", []() {
        auto ff = vcl::loadImageFormats();
        return std::vector<FileFormat>(ff.begin(), ff.end());
    });

    m.def(
        "load_image",
        [](const std::string& filename) { return vcl::loadImage(filename); },
        "filename"_a);

    m.def(
        "load_image_from_buffer",
        [](const py::buffer& data) {
            const py::buffer_info info = data.request();
            if (info.ndim != 1 || info.strides[0] != info.itemsize) {
                throw py::value_error(
                    "load_image_from_buffer: data must be a contiguous "
                    "one-dimensional buffer (e.g. bytes)");
            }
            return vcl::loadImage(
                info.ptr, std::size_t(info.size * info.itemsize));
        },
        "data"_a);

    m.def("save_image_formats", []() {
        auto ff = vcl::saveImageFormats();
        return std::vector<FileFormat>(ff.begin(), ff.end());
    });

    m.def(
        "save_image",
        [](const Image& image, const std::string& filename, uint quality) {
            vcl::saveImage(image, filename, quality);
        },
        "image"_a,
        "filename"_a,
        "quality"_a = 90);

    m.def(
        "save_image_to_buffer",
        [](const Image& image, const FileFormat& format, uint quality) {
            const std::vector<char> buffer =
                vcl::saveImageToBuffer<char>(image, format, quality);
            return py::bytes(buffer.data(), buffer.size());
        },
        "image"_a,
        "format"_a,
        "quality"_a = 90);

    auto fMaterials =
        []<MeshConcept MeshType>(pybind11::module& m, MeshType = MeshType())
            requires HasMaterials<MeshType>
    {
        m.def(
            "load_texture_images",
            [](MeshType&          mesh,
               const std::string& basePath,
               const std::optional<std::vector<Material::TextureType>>& types,
               AbstractLogger&                                          log) {
                vcl::loadTextureImages(
                    mesh, basePath, toTextureTypeBitSet(types), log);
            },
            "mesh"_a,
            "base_path"_a     = "",
            "texture_types"_a = py::none(),
            "log"_a           = py::cast(&vcl::nullLogger));

        m.def(
            "save_texture_images",
            [](const MeshType&    mesh,
               const std::string& basePath,
               const std::optional<std::vector<Material::TextureType>>& types,
               AbstractLogger&                                          log) {
                vcl::saveTextureImages(
                    mesh, basePath, toTextureTypeBitSet(types), log);
            },
            "mesh"_a,
            "base_path"_a,
            "texture_types"_a = py::none(),
            "log"_a           = py::cast(&vcl::nullLogger));
    };

    defForAllMeshTypes(m, fMaterials);
}

} // namespace vcl::bind
