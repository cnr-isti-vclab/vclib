// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_IMGUI_HELPERS_H
#define VCL_IMGUI_IMGUI_HELPERS_H

#include <functional>
#include <imgui/imgui.h>

#include <vclib/space/core/color.h>

namespace ImGui {

inline bool Checkbox(
    const char*               label,
    std::function<bool()>     get,
    std::function<void(bool)> set)
{
    bool       value = get();
    const bool ret   = ImGui::Checkbox(label, &value);
    set(value);
    return ret;
}

inline bool RadioButton(
    const char*               label,
    std::function<bool()>     get,
    std::function<void(bool)> set)
{
    bool       value = get();
    const bool ret   = ImGui::RadioButton(label, value);
    if (ret) {
        set(true);
    }
    return ret;
}

/**
 * @brief Slider that limits also the values typed in it: by default, ImGui
 * accepts any of them.
 */
inline bool SliderFloat(
    const char*                label,
    std::function<float()>     get,
    std::function<void(float)> set,
    float                      vMin,
    float                      vMax,
    const char*                format = "%.3f",
    ImGuiSliderFlags           flags  = 0)
{
    float      value = get();
    const bool ret   = ImGui::SliderFloat(
        label,
        &value,
        vMin,
        vMax,
        format,
        flags | ImGuiSliderFlags_AlwaysClamp);
    if (ret) {
        set(value);
    }
    return ret;
}

/**
 * @brief Slider that limits also the values typed in it: by default, ImGui
 * accepts any of them.
 */
inline bool SliderInt(
    const char*              label,
    std::function<int()>     get,
    std::function<void(int)> set,
    int                      vMin,
    int                      vMax)
{
    int        value = get();
    const bool ret   = ImGui::SliderInt(
        label, &value, vMin, vMax, "%d", ImGuiSliderFlags_AlwaysClamp);
    if (ret) {
        set(value);
    }
    return ret;
}

inline bool ColorEdit4(
    const char*                     label,
    std::function<vcl::Color()>     get,
    std::function<void(vcl::Color)> set,
    ImGuiColorEditFlags             flags)
{
    // TODO: use float based color
    vcl::Color c        = get();
    float      color[4] = {c.redF(), c.greenF(), c.blueF(), c.alphaF()};
    const bool ret      = ImGui::ColorEdit4(label, color, flags);
    if (ret) {
        c.setRgbF(color[0], color[1], color[2], color[3]);
        set(c);
    }
    return ret;
}

/**
 * @brief Draws the label of a row, vertically aligned with the framed widgets
 * that follow it on the same line.
 *
 * @param[in] label: the label of the row.
 */
inline void RowLabel(const char* label)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
}

inline bool ToggleButton(
    const char*   label,
    bool          active,
    const ImVec2& size = ImVec2(0, 0))
{
    if (active) {
        const ImVec4 activeCol =
            ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        const ImVec4 hoverCol = ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive);
        ImGui::PushStyleColor(ImGuiCol_Button, activeCol);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hoverCol);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeCol);
    }

    const bool clicked = ImGui::Button(label, size);

    if (active) {
        ImGui::PopStyleColor(3);
    }

    return clicked;
}

} // namespace ImGui

#endif // VCL_IMGUI_IMGUI_HELPERS_H
