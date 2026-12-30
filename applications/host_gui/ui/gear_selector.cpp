/**************************************************************************/
/* gear_selector.cpp                                                      */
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
 * @file gear_selector.cpp
 * @brief Draws the column of tabs and lists gear is chosen in.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_selector.hpp"

#include <optional>

#include <imgui.h>

#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the column's inner margin.
        constexpr float K_MARGIN = 16.0f;

        /// @brief Holds the gap between two buttons of a row.
        constexpr float K_GAP = 6.0f;

        /// @brief Returns where a button of a row that fills the column stands.
        Rect place_in_row(float width, float top, float height, std::size_t count,
                          std::size_t index)
        {
            const float step = (width - 2.0f * K_MARGIN + K_GAP) / static_cast<float>(count);
            return {K_MARGIN + step * static_cast<float>(index), top, step - K_GAP, height};
        }
    } // namespace

    void GearSelector::show(std::size_t tab)
    {
        if (tab != tab_)
        {
            lists_.clear();
        }
        tab_ = tab;
    }

    void GearSelector::draw_search(const Canvas& canvas, float width)
    {
        const Rect box{K_MARGIN, 16.0f, width - 2.0f * K_MARGIN, 40.0f};
        canvas.fill(box, palette().well, 5.0f);
        draw_icon(canvas, Icon::Search, {box.x + 22.0f, box.centre().y}, palette().dim);
        const float scale = canvas.scale();
        ImFont* const font = font_for(FontFace::Regular, 15.5f * scale);
        ImGui::PushFont(font, font->LegacySize);
        const float text_height = ImGui::GetTextLineHeight();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                            ImVec2(0.0f, 0.5f * (box.h * scale - text_height)));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::SetCursorScreenPos(canvas.at({box.x + 42.0f, box.y}));
        const bool searching = search_[0] != '\0';
        ImGui::SetNextItemWidth((box.w - (searching ? 80.0f : 52.0f)) * scale);
        ImGui::InputTextWithHint("##search", "Search gear", search_.data(), search_.size());
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        ImGui::PopFont();
        const Rect clear{box.x + box.w - 36.0f, box.y + 6.0f, 28.0f, 28.0f};
        if (searching)
        {
            const Press press = press_area(canvas, "clear", clear);
            draw_icon(canvas, Icon::Close, clear.centre(),
                      press.hovered ? palette().ink : palette().dim);
            if (press.clicked)
            {
                search_[0] = '\0';
            }
        }
    }

    float GearSelector::draw_tabs(const Canvas& canvas, float width,
                                  const std::vector<SelectorTab>& tabs)
    {
        for (std::size_t index = 0; index < tabs.size(); ++index)
        {
            ImGui::PushID(static_cast<int>(index));
            if (icon_button(canvas, "tab", place_in_row(width, 70.0f, 46.0f, tabs.size(), index),
                            tabs[index].icon, tab_ == index, tabs[index].help))
            {
                tab_ = index;
            }
            ImGui::PopID();
        }
        const std::vector<SelectorList>& lists = tabs[tab_].lists;
        if (lists.size() < 2)
        {
            return 130.0f;
        }
        for (std::size_t index = 0; index < lists.size(); ++index)
        {
            const bool lit = lists_[tab_] == index;
            if (text_button(canvas, lists[index].name,
                            place_in_row(width, 128.0f, 32.0f, lists.size(), index),
                            lists[index].name,
                            lit ? std::optional<Color>(palette().first_cable) : std::nullopt, ""))
            {
                lists_[tab_] = index;
            }
        }
        return 172.0f;
    }

    void GearSelector::draw(const Canvas& canvas, Vec2 size, const std::vector<SelectorTab>& tabs)
    {
        canvas.fill({0.0f, 0.0f, size.x, size.y}, palette().panel);
        canvas.fill({0.0f, 0.0f, 1.0f, size.y}, palette().edge);
        ImGui::PushID("selector");
        draw_search(canvas, size.x);
        const float top = draw_tabs(canvas, size.x, tabs);
        tabs[tab_].lists[lists_[tab_]].draw(
            canvas, {K_MARGIN, top, size.x - K_MARGIN - 6.0f, size.y - top - 8.0f},
            search_.data());
        ImGui::PopID();
    }
} // namespace ui
