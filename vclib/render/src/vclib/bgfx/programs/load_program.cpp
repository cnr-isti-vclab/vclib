// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bgfx/programs/load_program.h>

#include <vclib/io.h>

#include <bx/bx.h>
#include <bx/file.h>
#include <bx/readerwriter.h>

#include <bgfx/embedded_shader.h>

namespace vcl {

namespace detail {

class BXFileReader
{
    bx::DefaultAllocator allocator;
    bx::FileReaderI*     fileReader = BX_NEW(&allocator, bx::FileReader);

public:
    BXFileReader() = default;

    ~BXFileReader() { bx::deleteObject(&allocator, fileReader); }

    bx::FileReaderI* get() { return fileReader; }
};

const bgfx::Memory* loadMem(
    bx::FileReaderI*   reader,
    const std::string& filePath)
{
    if (bx::open(reader, filePath.c_str())) {
        uint32_t            size = (uint32_t) bx::getSize(reader);
        const bgfx::Memory* mem  = bgfx::alloc(size + 1);
        bx::read(reader, mem->data, size, bx::ErrorAssert {});
        bx::close(reader);
        mem->data[mem->size - 1] = '\0';
        return mem;
    }

    throw vcl::CannotOpenFileException(filePath);
    return nullptr;
}

bgfx::ShaderHandle loadShader(bx::FileReaderI* reader, std::string name)
{
    std::string shaderPath = "???";

    switch (bgfx::getRendererType()) {
    case bgfx::RendererType::Noop:
    case bgfx::RendererType::Direct3D11: shaderPath = "shaders/dxbc/"; break;
    case bgfx::RendererType::Direct3D12: shaderPath = "shaders/dxil/"; break;
    case bgfx::RendererType::Agc:
    case bgfx::RendererType::Gnm: shaderPath = "shaders/pssl/"; break;
    case bgfx::RendererType::Metal: shaderPath = "shaders/mtl/"; break;
    case bgfx::RendererType::Nvn: shaderPath = "shaders/nvn/"; break;
    case bgfx::RendererType::OpenGL: shaderPath = "shaders/glsl/"; break;
    case bgfx::RendererType::OpenGLES: shaderPath = "shaders/essl/"; break;
    case bgfx::RendererType::Vulkan: shaderPath = "shaders/spirv/"; break;

    case bgfx::RendererType::Count:
        BX_ASSERT(false, "You should not be here!");
        break;
    }

    // if name starts with "shaders/", remove it
    if (name.find("shaders/") == 0) {
        name = name.substr(8);
    }

    std::string filePath = shaderPath + name + ".bin";

    bgfx::ShaderHandle handle = bgfx::createShader(loadMem(reader, filePath));
    bgfx::setName(handle, name.c_str());

    return handle;
}

bgfx::ProgramHandle loadProgram(
    bx::FileReaderI*   reader,
    const std::string& vsName,
    const std::string& fsName)
{
    bgfx::ShaderHandle vsh = loadShader(reader, vsName);
    bgfx::ShaderHandle fsh = BGFX_INVALID_HANDLE;
    if (!fsName.empty()) {
        try {
            fsh = loadShader(reader, fsName);
        }
        catch (...) {
            // createProgram has not taken ownership of the vertex shader yet.
            if (bgfx::isValid(vsh))
                bgfx::destroy(vsh);
            throw;
        }
    }

    return bgfx::createProgram(vsh, fsh, true);
}

} // namespace detail

bgfx::ShaderHandle loadShader(const std::string& name)
{
    detail::BXFileReader fr;
    return detail::loadShader(fr.get(), name);
}

bgfx::ShaderHandle loadShader(const bgfx::EmbeddedShader::Data& data)
{
    return bgfx::createShader(bgfx::makeRef(data.data, data.size));
}

bgfx::ProgramHandle loadProgram(
    const std::string& vsName,
    const std::string& fsName)
{
    detail::BXFileReader fr;
    return detail::loadProgram(fr.get(), vsName, fsName);
}

bgfx::ProgramHandle createProgram(
    bgfx::ShaderHandle vsHandle,
    bgfx::ShaderHandle fsHandle)
{
    return bgfx::createProgram(vsHandle, fsHandle, true);
}

bgfx::ProgramHandle createProgram(bgfx::ShaderHandle csHandle)
{
    return bgfx::createProgram(csHandle, true);
}

} // namespace vcl
