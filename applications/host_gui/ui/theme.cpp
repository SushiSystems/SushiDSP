/**************************************************************************/
/* theme.cpp                                                              */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file theme.cpp
 * @brief Implements the two looks and their hand-over to ImGui.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/theme.hpp"

#include <cstddef>

namespace ui
{
    namespace
    {
        /// @brief Holds the looks, in ThemeKind order.
        constexpr Palette K_PALETTES[K_THEME_COUNT] = {
            {"Urushi", rgba(18, 13, 12), rgba(30, 22, 20), rgba(24, 17, 16), rgba(12, 8, 7),
             rgba(66, 48, 42), rgba(43, 31, 28), rgba(243, 234, 219), rgba(166, 149, 134),
             rgba(226, 73, 47), rgba(230, 180, 90), rgba(226, 73, 47), rgba(95, 146, 234),
             rgba(58, 21, 18), rgba(28, 10, 9), rgba(127, 176, 90), rgba(240, 70, 44),
             rgba(230, 180, 90), rgba(255, 128, 104)},
            {"Hinoki", rgba(233, 220, 195), rgba(217, 199, 165), rgba(226, 210, 180),
             rgba(247, 239, 223), rgba(178, 152, 110), rgba(205, 184, 143), rgba(42, 29, 18),
             rgba(98, 78, 54), rgba(192, 52, 29), rgba(176, 114, 15), rgba(192, 52, 29),
             rgba(35, 83, 159), rgba(202, 168, 119), rgba(169, 133, 83), rgba(82, 128, 52),
             rgba(192, 40, 20), rgba(138, 84, 4), rgba(164, 30, 12)}};

        /// @brief Returns the active look, to read or to change.
        ThemeKind& active_theme() noexcept
        {
            static ThemeKind kind = ThemeKind::Urushi;
            return kind;
        }
    } // namespace

    ThemeKind theme() noexcept
    {
        return active_theme();
    }

    const Palette& palette_of(ThemeKind kind) noexcept
    {
        return K_PALETTES[static_cast<std::size_t>(kind)];
    }

    const Palette& palette() noexcept
    {
        return palette_of(active_theme());
    }

    void set_theme(ThemeKind kind) noexcept
    {
        active_theme() = kind;
    }

    ImU32 to_imu32(Color color) noexcept
    {
        return IM_COL32((color >> 24) & 0xFFu, (color >> 16) & 0xFFu, (color >> 8) & 0xFFu,
                        color & 0xFFu);
    }

    ImVec4 to_imvec4(Color color) noexcept
    {
        return ImVec4(static_cast<float>((color >> 24) & 0xFFu) / 255.0f,
                      static_cast<float>((color >> 16) & 0xFFu) / 255.0f,
                      static_cast<float>((color >> 8) & 0xFFu) / 255.0f,
                      static_cast<float>(color & 0xFFu) / 255.0f);
    }

    void apply_theme(float scale)
    {
        const Palette& colors = palette();
        ImGuiStyle& style = ImGui::GetStyle();
        style = ImGuiStyle();
        style.WindowRounding = 6.0f;
        style.ChildRounding = 0.0f;
        style.PopupRounding = 6.0f;
        style.FrameRounding = 4.0f;
        style.GrabRounding = 3.0f;
        style.ScrollbarRounding = 4.0f;
        style.WindowBorderSize = 1.0f;
        style.ChildBorderSize = 0.0f;
        style.FrameBorderSize = 0.0f;
        style.PopupBorderSize = 1.0f;
        style.WindowPadding = ImVec2(12.0f, 10.0f);
        style.FramePadding = ImVec2(9.0f, 5.0f);
        style.ItemSpacing = ImVec2(8.0f, 7.0f);
        style.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
        style.ScrollbarSize = 10.0f;
        style.GrabMinSize = 10.0f;
        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
        style.SeparatorTextPadding = ImVec2(0.0f, 5.0f);
        style.ScaleAllSizes(scale);
        // Hairlines stay one pixel wide at every scale.
        style.WindowBorderSize = 1.0f;
        style.PopupBorderSize = 1.0f;
        style.SeparatorTextBorderSize = 1.0f;

        const auto set = [&style](ImGuiCol slot, Color color)
        {
            style.Colors[slot] = to_imvec4(color);
        };
        const Color hovered = mix(colors.button, colors.ink, 0.14f);
        set(ImGuiCol_WindowBg, colors.panel);
        set(ImGuiCol_ChildBg, with_opacity(colors.panel, 0.0f));
        set(ImGuiCol_PopupBg, colors.panel);
        set(ImGuiCol_MenuBarBg, colors.bar);
        set(ImGuiCol_Text, colors.ink);
        set(ImGuiCol_TextDisabled, colors.dim);
        set(ImGuiCol_TextSelectedBg, with_opacity(colors.accent, 0.4f));
        set(ImGuiCol_Border, colors.edge);
        set(ImGuiCol_BorderShadow, with_opacity(colors.edge, 0.0f));
        set(ImGuiCol_FrameBg, colors.well);
        set(ImGuiCol_FrameBgHovered, mix(colors.well, colors.button, 0.5f));
        set(ImGuiCol_FrameBgActive, mix(colors.well, colors.button, 0.8f));
        set(ImGuiCol_TitleBg, colors.bar);
        set(ImGuiCol_TitleBgActive, colors.bar);
        set(ImGuiCol_TitleBgCollapsed, colors.bar);
        set(ImGuiCol_ScrollbarBg, with_opacity(colors.well, 0.0f));
        set(ImGuiCol_ScrollbarGrab, colors.edge);
        set(ImGuiCol_ScrollbarGrabHovered, colors.dim);
        set(ImGuiCol_ScrollbarGrabActive, colors.accent);
        set(ImGuiCol_CheckMark, colors.accent);
        // A slider's value is written over its grab, so the grab stays near the track.
        set(ImGuiCol_SliderGrab, mix(colors.edge, colors.dim, 0.2f));
        set(ImGuiCol_SliderGrabActive, mix(colors.edge, colors.accent, 0.6f));
        set(ImGuiCol_Button, colors.button);
        set(ImGuiCol_ButtonHovered, hovered);
        set(ImGuiCol_ButtonActive, colors.accent);
        set(ImGuiCol_Header, colors.button);
        set(ImGuiCol_HeaderHovered, hovered);
        set(ImGuiCol_HeaderActive, colors.accent);
        set(ImGuiCol_Separator, colors.edge);
        set(ImGuiCol_SeparatorHovered, colors.dim);
        set(ImGuiCol_SeparatorActive, colors.accent);
        set(ImGuiCol_ResizeGrip, colors.edge);
        set(ImGuiCol_ResizeGripHovered, colors.dim);
        set(ImGuiCol_ResizeGripActive, colors.accent);
        set(ImGuiCol_PlotHistogram, colors.accent);
        set(ImGuiCol_DragDropTarget, colors.accent);
        set(ImGuiCol_NavHighlight, colors.accent);
        set(ImGuiCol_ModalWindowDimBg, with_opacity(rgba(0, 0, 0), 0.5f));
    }
} // namespace ui
