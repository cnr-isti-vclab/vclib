// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/imgui/style.h>

#include <vclib/imgui/icons_codicons.h>

#include <cstdint>

#include <imgui/imgui.h>

#ifdef VCLIB_RENDER_BACKEND_BGFX
#include <vclib/assets/fonts/codicon.ttf.bin.h>
#include <vclib/assets/fonts/roboto_regular.ttf.bin.h>
#endif

namespace vcl::imgui {

void setupModernStyle()
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark(&style);

    // Geometry & spacing (clean flat VS Code Dark+ aesthetic)
    style.WindowPadding     = ImVec2(10.0f, 10.0f);
    style.FramePadding      = ImVec2(8.0f, 4.0f);
    style.CellPadding       = ImVec2(6.0f, 4.0f);
    style.ItemSpacing       = ImVec2(8.0f, 6.0f);
    style.ItemInnerSpacing  = ImVec2(6.0f, 4.0f);
    style.IndentSpacing     = 16.0f;
    style.ScrollbarSize     = 12.0f;
    style.GrabMinSize       = 10.0f;

    style.WindowBorderSize  = 1.0f;
    style.ChildBorderSize   = 1.0f;
    style.PopupBorderSize   = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.TabBorderSize     = 0.0f;

    style.WindowRounding    = 6.0f;
    style.ChildRounding     = 4.0f;
    style.FrameRounding     = 4.0f;
    style.PopupRounding     = 5.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 4.0f;
    style.TabRounding       = 4.0f;

    style.WindowTitleAlign        = ImVec2(0.0f, 0.5f);
    style.WindowMenuButtonPosition = ImGuiDir_None;

    // Palette inspired by VS Code Dark+
    ImVec4* c = style.Colors;

    const ImVec4 bgDark      = ImVec4(0.118f, 0.118f, 0.118f, 0.96f); // #1E1E1E
    const ImVec4 bgPanel     = ImVec4(0.145f, 0.145f, 0.149f, 0.96f); // #252526
    const ImVec4 bgElevated  = ImVec4(0.176f, 0.176f, 0.188f, 1.00f); // #2D2D30
    const ImVec4 bgInput     = ImVec4(0.200f, 0.200f, 0.208f, 1.00f); // #333335
    const ImVec4 bgHover     = ImVec4(0.243f, 0.243f, 0.259f, 1.00f); // #3E3E42
    const ImVec4 border      = ImVec4(0.243f, 0.243f, 0.259f, 1.00f); // #3E3E42
    const ImVec4 textPrimary = ImVec4(0.831f, 0.831f, 0.831f, 1.00f); // #D4D4D4
    const ImVec4 textMuted   = ImVec4(0.522f, 0.522f, 0.522f, 1.00f); // #858585
    const ImVec4 accent      = ImVec4(0.000f, 0.478f, 0.800f, 1.00f); // #007ACC
    const ImVec4 accentHover = ImVec4(0.110f, 0.592f, 0.918f, 1.00f); // #1C97EA
    const ImVec4 accentMuted = ImVec4(0.035f, 0.278f, 0.443f, 1.00f); // #094771

    c[ImGuiCol_Text]                 = textPrimary;
    c[ImGuiCol_TextDisabled]         = textMuted;
    c[ImGuiCol_WindowBg]             = bgPanel;
    c[ImGuiCol_ChildBg]              = bgDark;
    c[ImGuiCol_PopupBg]              = bgPanel;
    c[ImGuiCol_Border]               = border;
    c[ImGuiCol_BorderShadow]         = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

    c[ImGuiCol_FrameBg]              = bgInput;
    c[ImGuiCol_FrameBgHovered]       = bgHover;
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.280f, 0.280f, 0.300f, 1.00f);

    c[ImGuiCol_TitleBg]              = bgDark;
    c[ImGuiCol_TitleBgActive]        = bgElevated;
    c[ImGuiCol_TitleBgCollapsed]     = bgDark;
    c[ImGuiCol_MenuBarBg]            = bgElevated;

    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.118f, 0.118f, 0.118f, 0.60f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.310f, 0.310f, 0.330f, 0.80f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.420f, 0.420f, 0.450f, 0.90f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.520f, 0.520f, 0.550f, 1.00f);

    c[ImGuiCol_CheckMark]            = accentHover;
    c[ImGuiCol_SliderGrab]           = accent;
    c[ImGuiCol_SliderGrabActive]     = accentHover;

    c[ImGuiCol_Button]               = bgInput;
    c[ImGuiCol_ButtonHovered]        = bgHover;
    c[ImGuiCol_ButtonActive]         = accent;

    c[ImGuiCol_Header]               = accentMuted;
    c[ImGuiCol_HeaderHovered]        = accent;
    c[ImGuiCol_HeaderActive]         = accentHover;

    c[ImGuiCol_Separator]            = border;
    c[ImGuiCol_SeparatorHovered]     = accent;
    c[ImGuiCol_SeparatorActive]      = accentHover;

    c[ImGuiCol_ResizeGrip]           = ImVec4(0.30f, 0.30f, 0.33f, 0.40f);
    c[ImGuiCol_ResizeGripHovered]    = accent;
    c[ImGuiCol_ResizeGripActive]     = accentHover;

    c[ImGuiCol_Tab]                  = bgElevated;
    c[ImGuiCol_TabHovered]           = bgHover;
    c[ImGuiCol_TabSelected]          = bgDark;
    c[ImGuiCol_TabSelectedOverline]  = accent;
    c[ImGuiCol_TabDimmed]            = bgPanel;
    c[ImGuiCol_TabDimmedSelected]    = bgDark;

    c[ImGuiCol_TableHeaderBg]        = bgElevated;
    c[ImGuiCol_TableBorderStrong]    = border;
    c[ImGuiCol_TableBorderLight]     = ImVec4(0.20f, 0.20f, 0.22f, 0.80f);
    c[ImGuiCol_TableRowBg]           = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(1.0f, 1.0f, 1.0f, 0.025f);

    c[ImGuiCol_TextSelectedBg]       = ImVec4(0.15f, 0.31f, 0.47f, 0.75f);
    c[ImGuiCol_NavCursor]            = accent;
}

void setupModernFonts(float fontSize, float dpiScale)
{
#ifdef VCLIB_RENDER_BACKEND_BGFX
    ImGuiIO& io = ImGui::GetIO();

    const float scale        = (dpiScale > 0.0f) ? dpiScale : 1.0f;
    const float scaledSize   = fontSize * scale;

    ImFontConfig fontCfg;
    fontCfg.FontDataOwnedByAtlas = false;
    fontCfg.OversampleH          = 2;
    fontCfg.OversampleV          = 2;
    fontCfg.PixelSnapH           = true;

    io.Fonts->AddFontFromMemoryTTF(
        const_cast<void*>(static_cast<const void*>(roboto_regular)),
        static_cast<int>(sizeof(roboto_regular)),
        scaledSize,
        &fontCfg);

    static const ImWchar iconRanges[] = {ICON_MIN_CI, ICON_MAX_CI, 0};

    ImFontConfig iconCfg;
    iconCfg.FontDataOwnedByAtlas = false;
    iconCfg.MergeMode            = true;
    iconCfg.PixelSnapH           = true;
    iconCfg.GlyphMinAdvanceX     = scaledSize;
    iconCfg.GlyphOffset          = ImVec2(0.0f, 2.0f * scale);

    io.Fonts->AddFontFromMemoryTTF(
        const_cast<void*>(static_cast<const void*>(codicon)),
        static_cast<int>(sizeof(codicon)),
        scaledSize,
        &iconCfg,
        iconRanges);

    io.FontGlobalScale = 1.0f / scale;
#else
    (void) fontSize;
    (void) dpiScale;
#endif
}

} // namespace vcl::imgui
