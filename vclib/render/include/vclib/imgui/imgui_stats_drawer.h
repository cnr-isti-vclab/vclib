// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_IMGUI_STATS_DRAWER_H
#define VCL_IMGUI_IMGUI_STATS_DRAWER_H

#include <imgui/imgui.h>
#include <vclib/render/drawers/plain_drawer.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <bgfx/bgfx.h>
#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
// include OpenGL headers
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#ifdef _WIN32
// dirty trick to avoid including all headers distributed by Khronos
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#include <windows.h>
#endif
#include <GL/gl.h>
#endif
#endif

namespace vcl::imgui {

/**
 * @brief Shows the renderer and frame statistics in an ImGui window.
 *
 * @note With bgfx, the draw calls and times come from `bgfx::getStats()`,
 * which describes the last frame rendered by any window: with several windows
 * they may be those of another window.
 */
template<typename DerivedRenderApp>
class ImguiStatsDrawer : public vcl::PlainDrawer<DerivedRenderApp>
{
    // frame times
    static constexpr size_t FRAME_COUNT = 256;
    std::vector<float>      mFrameTimes = std::vector<float>(FRAME_COUNT, 0.0f);

#ifdef VCLIB_RENDER_BACKEND_OPENGL2
    // OpenGL information
    const GLubyte* mGlRendererString  = nullptr;
    const GLubyte* mGlVendorString    = nullptr;
    const GLubyte* mGlVersionString   = nullptr;
    const GLubyte* mGlslVersionString = nullptr;
#endif

public:
    using vcl::PlainDrawer<DerivedRenderApp>::PlainDrawer;
    using Base = vcl::PlainDrawer<DerivedRenderApp>;

protected:
    using Base::derived;

public:
    void onDraw(uint viewId)
    {
        Base::onDraw(viewId);

        ImGuiIO& io = ImGui::GetIO();
        ImGui::Begin("Stats", nullptr);

#ifdef VCLIB_RENDER_BACKEND_BGFX
        // map renderer type to string
        static const std::unordered_map<uint16_t, const char*> sVendorIdNames =
            {
                {BGFX_PCI_ID_NONE,                "None"     },
                {BGFX_PCI_ID_SOFTWARE_RASTERIZER, "Software" },
                {BGFX_PCI_ID_AMD,                 "AMD"      },
                {BGFX_PCI_ID_APPLE,               "Apple"    },
                {BGFX_PCI_ID_INTEL,               "Intel"    },
                {BGFX_PCI_ID_NVIDIA,              "NVIDIA"   },
                {BGFX_PCI_ID_MICROSOFT,           "Microsoft"},
                {BGFX_PCI_ID_ARM,                 "ARM"      },
        };

        ImGui::SeparatorText("BGFX");
        // get bgfx information
        ImGui::Text(
            "Renderer: %s",
            bgfx::getRendererName(bgfx::getCaps()->rendererType));
        auto it = sVendorIdNames.find(bgfx::getCaps()->vendorId);
        ImGui::Text(
            "Vendor ID: %s",
            it != sVendorIdNames.end() ? it->second : "Unknown");
        ImGui::Text("Device ID: %d", bgfx::getCaps()->deviceId);
        ImGui::Text("GPUs: %d", bgfx::getCaps()->numGPUs);

        ImGui::Separator();

        // get bgfx stats
        const bgfx::Stats* stats = bgfx::getStats();
        ImGui::Text("Submitted calls:");
        ImGui::Text(
            "\t%d draw - %d compute - %d blit",
            stats->numDraw,
            stats->numCompute,
            stats->numBlit);
        if (stats->gpuMemoryUsed > 0) {
            ImGui::Text(
                "GPU mem: %d / %d MB",
                int(stats->gpuMemoryUsed / (1024 * 1024)),
                int(stats->gpuMemoryMax / (1024 * 1024)));
        }
        const int64_t texMem =
            stats->gpuMemoryUsedByType[bgfx::MemoryType::Texture];
        if (texMem != -INT64_MAX) {
            ImGui::Text("Texture memory: %d MB", int(texMem / (1024 * 1024)));
        }
        const int64_t rtMem =
            stats->gpuMemoryUsedByType[bgfx::MemoryType::RenderTarget];
        if (rtMem != -INT64_MAX) {
            ImGui::Text("RT memory: %d MB", int(rtMem / (1024 * 1024)));
        }

        // frame times
        const double toMsCpu = 1000.0 / stats->cpuTimerFreq;
        const double toMsGpu = 1000.0 / stats->gpuTimerFreq;
        // const double frameMs = double(stats->cpuTimeFrame)*toMsCpu;

        ImGui::Text(
            "Submit CPU %0.3f, GPU %0.3f (L: %d) ms",
            double(stats->cpuTimeEnd - stats->cpuTimeBegin) * toMsCpu,
            double(stats->gpuTimeEnd - stats->gpuTimeBegin) * toMsGpu,
            stats->maxGpuLatency);

#elif defined(VCLIB_RENDER_BACKEND_OPENGL2)
        // Display OpenGL information
        if (mGlRendererString == nullptr) {
            mGlRendererString  = glGetString(GL_RENDERER);
            mGlVendorString    = glGetString(GL_VENDOR);
            mGlVersionString   = glGetString(GL_VERSION);
            mGlslVersionString = glGetString(GL_SHADING_LANGUAGE_VERSION);
        }
        ImGui::SeparatorText("OpenGL");
        ImGui::Text("Renderer: %s", mGlRendererString);
        ImGui::Text("Vendor: %s", mGlVendorString);
        ImGui::Text("Version: %s", mGlVersionString);
        ImGui::Text("GLSL Version: %s", mGlslVersionString);

#endif
        ImGui::Separator();

        // Update frame times
        std::rotate(
            mFrameTimes.begin(), mFrameTimes.begin() + 1, mFrameTimes.end());
        mFrameTimes.back() = io.Framerate;

        // Display ImGui + Canvas information
        // size of the canvas framebuffer (bgfx::Stats::width and height are the
        // size of the bgfx main swap chain, not of the canvas one)
        const auto canvasSize = DerivedRenderApp::DRW::canvasSize(derived());
        ImGui::Text(
            "Display size: %g x %g", io.DisplaySize.x, io.DisplaySize.y);
        ImGui::Text(
            "Framebuffer scale: %g x %g",
            io.DisplayFramebufferScale.x,
            io.DisplayFramebufferScale.y);
        ImGui::Text("Canvas size: %u x %u", canvasSize.x(), canvasSize.y());
        ImGui::Separator();
        // Display framerate plot
        ImGui::PlotLines(
            "FPS",
            mFrameTimes.data(),
            int(mFrameTimes.size()),
            0,
            nullptr,
            -5.0f,
            120.0f,
            ImVec2(200, 0));

        // Display framerate
        ImGui::Text(
            "%.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);

        ImGui::End();
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_IMGUI_STATS_DRAWER_H
