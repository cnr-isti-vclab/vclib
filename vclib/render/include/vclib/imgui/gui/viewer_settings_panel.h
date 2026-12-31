// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_VIEWER_SETTINGS_PANEL_H
#define VCL_IMGUI_GUI_VIEWER_SETTINGS_PANEL_H

#include "../imgui_helpers.h"

#include <vclib/render/settings/render_mode.h>
#include <vclib/render/settings/viewer_settings.h>

#include <imgui/imgui.h>

#include <cstring>
#include <string>

namespace vcl::imgui {

/**
 * @brief ImGui panel for editing ViewerSettings (render mode,
 * exposure, tone mapping, panorama, background color, IBL).
 *
 * This is the ImGui counterpart of vcl::qt::ViewerSettingsFrame.
 */
class ViewerSettingsPanel
{
    char        mPanoramaPathBuffer[1024] = "";
    std::string mLastSyncedPanoramaPath;

public:
    ViewerSettingsPanel() = default;

    /**
     * @brief Draws the viewer settings controls inside the current ImGui
     * window and updates @p settings in place.
     *
     * @param[in,out] settings: ViewerSettings struct to inspect and edit.
     * @return true if any setting changed.
     */
    bool draw(vcl::ViewerSettings& settings)
    {
        // Sync the InputText buffer only when settings.panoramaPath changed
        // externally, avoiding overwriting uncommitted user edits each frame.
        if (mLastSyncedPanoramaPath != settings.panoramaPath) {
            mLastSyncedPanoramaPath = settings.panoramaPath;
            std::strncpy(
                mPanoramaPathBuffer,
                settings.panoramaPath.c_str(),
                sizeof(mPanoramaPathBuffer) - 1);
            mPanoramaPathBuffer[sizeof(mPanoramaPathBuffer) - 1] = '\0';
        }

        bool changed = false;

        // Render Mode
        ImGui::RowLabel("Render Mode:");
        if (ImGui::RadioButton(
                "Classic", settings.renderMode == vcl::RenderMode::CLASSIC)) {
            settings.renderMode = vcl::RenderMode::CLASSIC;
            changed             = true;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton(
                "PBR", settings.renderMode == vcl::RenderMode::PBR)) {
            settings.renderMode = vcl::RenderMode::PBR;
            changed             = true;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton(
                "Gaussian Splat",
                settings.renderMode == vcl::RenderMode::GAUSSIAN_SPLAT)) {
            settings.renderMode = vcl::RenderMode::GAUSSIAN_SPLAT;
            changed             = true;
        }

        // Exposure slider
        float exposure = settings.exposure;
        if (ImGui::SliderFloat(
                "Exposure",
                &exposure,
                0.001f,
                64.0f,
                "%.3f",
                ImGuiSliderFlags_Logarithmic)) {
            settings.exposure = exposure;
            changed           = true;
        }

        // Tone mapping combo box
        const uint  toneMapping = vcl::toUnderlying(settings.toneMapping);
        const auto* toneMappingNames =
            vcl::ViewerSettings::TONE_MAPPING_STRINGS;
        if (ImGui::BeginCombo("Tone mapping", toneMappingNames[toneMapping])) {
            const uint cnt =
                vcl::toUnderlying(vcl::ViewerSettings::ToneMapping::COUNT);
            for (uint n = 0; n < cnt; ++n) {
                const bool isSelected = (toneMapping == n);
                if (ImGui::Selectable(toneMappingNames[n], isSelected)) {
                    settings.toneMapping =
                        static_cast<vcl::ViewerSettings::ToneMapping>(n);
                    changed = true;
                }
                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        // Panorama path
        ImGui::InputText(
            "Panorama Path",
            mPanoramaPathBuffer,
            IM_ARRAYSIZE(mPanoramaPathBuffer));
        ImGui::SameLine();
        if (ImGui::Button("Load")) {
            settings.panoramaPath   = std::string(mPanoramaPathBuffer);
            mLastSyncedPanoramaPath = settings.panoramaPath;
            changed                 = true;
        }

        // Background color
        if (ImGui::ColorEdit4(
                "Background Color",
                [&] { return settings.backgroundColor; },
                [&](vcl::Color c) { settings.backgroundColor = c; },
                ImGuiColorEditFlags_NoInputs)) {
            changed = true;
        }

        // Panorama-dependent options
        const bool hasPanorama = !settings.panoramaPath.empty();
        ImGui::BeginDisabled(!hasPanorama);

        if (ImGui::Checkbox(
                "Image Based Lighting",
                [&]() { return settings.imageBasedLighting; },
                [&](bool ibl) { settings.imageBasedLighting = ibl; })) {
            changed = true;
        }

        if (ImGui::Checkbox(
                "Render Background Panorama",
                [&]() { return settings.renderBackgroundPanorama; },
                [&](bool renderBg) {
                    settings.renderBackgroundPanorama = renderBg;
                })) {
            changed = true;
        }

        ImGui::EndDisabled();

        return changed;
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_VIEWER_SETTINGS_PANEL_H
