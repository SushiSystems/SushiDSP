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
 * @brief Implements the column that lists every piece of gear, room and microphone.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_selector.hpp"

#include <algorithm>

#include <imgui.h>

#include "ui/gear_art.hpp"
#include "ui/gear_drag.hpp"
#include "ui/region.hpp"
#include "ui/room_picture.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the column's inner margin.
        constexpr float K_MARGIN = 16.0f;

        /// @brief Holds the space a list keeps free for its scrollbar, inside the right margin.
        constexpr float K_SCROLL_SPACE = 10.0f;

        /// @brief Holds the gap between the two columns of a list.
        constexpr float K_TILE_GAP = 9.0f;

        /// @brief Holds one tab.
        struct Tab
        {
                GearTab tab;      ///< Holds what it lists.
                Icon icon;        ///< Holds its icon.
                const char* help; ///< Holds the line shown on hover.
        };

        /// @brief Lists the tabs in the order they are drawn.
        constexpr std::array<Tab, K_GEAR_TAB_COUNT> K_TABS = {
            {{GearTab::Pedals, Icon::Pedal, "Pedals"},
             {GearTab::Amplifiers, Icon::Amplifier, "Amplifiers"},
             {GearTab::Cabinets, Icon::Cabinet, "Cabinets, microphones and rooms"},
             {GearTab::Racks, Icon::Rack, "Rack units"}}};

        /// @brief Returns the size of the picture of one entry in a tab.
        Vec2 picture_size(GearKind kind)
        {
            switch (kind)
            {
            case GearKind::Amplifier:
                return Vec2{118.0f, 52.0f};
            case GearKind::Cabinet:
                return Vec2{96.0f, 84.0f};
            default:
                return Vec2{100.0f, 95.0f};
            }
        }

        /// @brief Draws the frame of an entry and handles its clicks.
        Press draw_entry(const Canvas& canvas, const Rect& box, bool marked)
        {
            const Press press = press_area(canvas, "entry", box);
            if (marked)
            {
                canvas.fill(box, palette().well, 6.0f);
                canvas.outline(box, palette().accent, 6.0f, 1.8f);
            }
            else if (press.hovered)
            {
                canvas.fill(box, with_opacity(palette().ink, 0.07f), 6.0f);
            }
            return press;
        }

        /// @brief Draws an entry's name, centred under its picture.
        void draw_name(const Canvas& canvas, const Rect& box, const std::string& name, bool marked)
        {
            canvas.text_within({box.centre().x, box.y + box.h - 18.0f}, box.w - 12.0f, name,
                               {FontFace::Condensed, 16.0f,
                                marked ? palette().accent : palette().ink, Align::Centre});
        }
    } // namespace

    void GearSelector::show(GearTab tab)
    {
        tab_ = tab;
        cabinet_list_ = CabinetList::Speakers;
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

    float GearSelector::draw_tabs(const Canvas& canvas, float width)
    {
        const float inner = width - 2.0f * K_MARGIN;
        const float step = (inner + 6.0f) / static_cast<float>(K_TABS.size());
        for (std::size_t index = 0; index < K_TABS.size(); ++index)
        {
            const Rect box{K_MARGIN + step * static_cast<float>(index), 70.0f, step - 6.0f, 46.0f};
            ImGui::PushID(static_cast<int>(index));
            if (icon_button(canvas, "tab", box, K_TABS[index].icon, tab_ == K_TABS[index].tab,
                            K_TABS[index].help))
            {
                tab_ = K_TABS[index].tab;
            }
            ImGui::PopID();
        }
        if (tab_ != GearTab::Cabinets)
        {
            return 130.0f;
        }
        constexpr const char* K_LISTS[] = {"Speaker", "Mic", "Room"};
        const float third = (inner + 6.0f) / 3.0f;
        for (int index = 0; index < 3; ++index)
        {
            const Rect box{K_MARGIN + third * static_cast<float>(index), 128.0f, third - 6.0f,
                           32.0f};
            const bool lit = cabinet_list_ == static_cast<CabinetList>(index);
            if (text_button(canvas, K_LISTS[index], box, K_LISTS[index],
                            lit ? std::optional<Color>(palette().first_cable) : std::nullopt, ""))
            {
                cabinet_list_ = static_cast<CabinetList>(index);
            }
        }
        return 172.0f;
    }

    bool GearSelector::draw_heading(const Canvas& canvas, const Rect& rect, const std::string& name)
    {
        const bool open = closed_.count(name) == 0;
        const Press press = press_area(canvas, name.c_str(), rect);
        canvas.fill(rect, press.hovered ? palette().button : palette().bar, 4.0f);
        canvas.text({rect.x + 12.0f, rect.centre().y}, name,
                    {FontFace::Condensed, 16.0f, palette().ink});
        draw_icon(canvas, open ? Icon::Up : Icon::Down, {rect.x + rect.w - 16.0f, rect.centre().y},
                  palette().dim);
        if (press.clicked)
        {
            open ? static_cast<void>(closed_.insert(name)) : static_cast<void>(closed_.erase(name));
        }
        return open;
    }

    float GearSelector::draw_group(const Canvas& list, float width, const GearGroup& group,
                                   const SelectorMarks& marks, SelectorChoice& choice)
    {
        const float column = 0.5f * (width + K_TILE_GAP);
        float y = 0.0f;
        for (std::size_t place = 0; place < group.items.size(); ++place)
        {
            const std::size_t index = group.items[place];
            const GearItem& item = gear_catalogue()[index];
            const Vec2 picture = picture_size(item.kind);
            const float row_height = picture.y + 46.0f;
            const Rect box{column * static_cast<float>(place % 2), y, column - K_TILE_GAP,
                           row_height};
            const bool marked = marks.gear == index;
            ImGui::PushID(static_cast<int>(index));
            const Press press = draw_entry(list, box, marked);
            offer_gear(list, index);
            tip("Drag to the chain, or double-click to add");
            GearDrawing drawing;
            drawing.item = &item;
            draw_gear(list,
                      rect_around({box.centre().x, box.y + 10.0f + 0.5f * picture.y}, picture),
                      drawing);
            draw_name(list, box, item.name, marked);
            if (press.doubled)
            {
                choice.gear = index;
            }
            ImGui::PopID();
            if (place % 2 == 1 || place + 1 == group.items.size())
            {
                y += row_height + 8.0f;
            }
        }
        return y;
    }

    void GearSelector::draw_gear_list(const Canvas& canvas, const Rect& rect,
                                      const SelectorMarks& marks,
                                      const std::vector<ShelvedPackage>& packages,
                                      SelectorChoice& choice)
    {
        const std::vector<GearGroup> groups = filter_gear(gear_catalogue(), tab_, search_.data());
        const std::vector<std::size_t> baked = filter_packages(packages, tab_, search_.data());
        const Region region(canvas, "gear", rect, {0.0f, std::max(list_height_, 1.0f)});
        const Canvas& list = region.canvas();
        const float width = rect.w - K_SCROLL_SPACE;
        float y = 0.0f;
        for (const GearGroup& group : groups)
        {
            const bool open = draw_heading(list, {0.0f, y, width, 30.0f}, group.name);
            y += 40.0f;
            if (open)
            {
                y += draw_group(list.moved({0.0f, y}), width, group, marks, choice) + 6.0f;
            }
        }
        if (!baked.empty())
        {
            const bool open = draw_heading(list, {0.0f, y, width, 30.0f}, "Baked");
            y += 40.0f;
            if (open)
            {
                y += baked_.draw(list.moved({0.0f, y}), width, packages, baked, choice.package);
            }
        }
        if (groups.empty() && baked.empty())
        {
            list.text({0.5f * rect.w, 40.0f}, "Nothing by that name here.",
                      {FontFace::Regular, 15.0f, palette().dim, Align::Centre});
            y = 80.0f;
        }
        list_height_ = y;
    }

    void GearSelector::draw_microphones(const Canvas& canvas, const Rect& rect,
                                        const SelectorMarks& marks, SelectorChoice& choice)
    {
        using namespace SushiDSP::room;
        const Region region(canvas, "microphones", rect,
                            {0.0f, 74.0f * static_cast<float>(K_MICROPHONE_KIND_COUNT) + 60.0f});
        const Canvas& list = region.canvas();
        float y = 0.0f;
        for (std::size_t index = 0; index < K_MICROPHONE_KIND_COUNT; ++index)
        {
            const auto kind = static_cast<MicrophoneKind>(index);
            const MicrophonePreset& preset = microphone_preset(kind);
            const Rect box{0.0f, y, rect.w - K_SCROLL_SPACE, 66.0f};
            const bool marked = marks.microphone == kind;
            ImGui::PushID(static_cast<int>(index));
            const Press press = draw_entry(list, box, marked);
            tip(std::string("On-axis curve: ") + preset.citation);
            draw_icon(list, Icon::Microphone, {box.x + 32.0f, box.centre().y}, palette().ink);
            list.text_within(
                {box.x + 62.0f, box.y + 24.0f}, box.w - 74.0f, preset.name,
                {FontFace::Condensed, 17.0f, marked ? palette().accent : palette().ink});
            list.text_within({box.x + 62.0f, box.y + 45.0f}, box.w - 74.0f, preset.transducer,
                             {FontFace::Regular, 13.0f, palette().dim});
            ImGui::PopID();
            if (press.clicked)
            {
                choice.microphone = kind;
            }
            y += 74.0f;
        }
        list.text_within({4.0f, y + 14.0f}, rect.w - 12.0f,
                         marks.microphone.has_value() ? "A click gives it to the selected mic."
                                                      : "Select a mic in the room to change it.",
                         {FontFace::Regular, 13.0f, palette().dim});
    }

    void GearSelector::draw_rooms(const Canvas& canvas, const Rect& rect,
                                  const SelectorMarks& marks, SelectorChoice& choice)
    {
        using namespace SushiDSP::room;
        constexpr float K_ROW = 122.0f;
        const float column = 0.5f * (rect.w - K_SCROLL_SPACE + K_TILE_GAP);
        const std::size_t rows = (K_ROOM_KIND_COUNT + 1) / 2;
        const Region region(canvas, "rooms", rect, {0.0f, K_ROW * static_cast<float>(rows)});
        const Canvas& list = region.canvas();
        for (std::size_t index = 0; index < K_ROOM_KIND_COUNT; ++index)
        {
            const auto kind = static_cast<RoomKind>(index);
            const RoomPreset& preset = room_preset(kind);
            const Rect box{column * static_cast<float>(index % 2),
                           K_ROW * static_cast<float>(index / 2), column - K_TILE_GAP,
                           K_ROW - 8.0f};
            const bool marked = marks.room == kind;
            ImGui::PushID(static_cast<int>(index));
            const Press press = draw_entry(list, box, marked);
            tip(preset.description);
            draw_room_picture(list, {box.x + 6.0f, box.y + 5.0f, box.w - 12.0f, box.h - 38.0f},
                              kind);
            draw_name(list, box, preset.name, marked);
            ImGui::PopID();
            if (press.clicked)
            {
                choice.room = kind;
            }
        }
    }

    SelectorChoice GearSelector::draw(const Canvas& canvas, Vec2 size, const SelectorMarks& marks,
                                      const std::vector<ShelvedPackage>& packages)
    {
        canvas.fill({0.0f, 0.0f, size.x, size.y}, palette().panel);
        canvas.fill({0.0f, 0.0f, 1.0f, size.y}, palette().edge);
        ImGui::PushID("selector");
        draw_search(canvas, size.x);
        const float top = draw_tabs(canvas, size.x);
        const Rect list{K_MARGIN, top, size.x - K_MARGIN - 6.0f, size.y - top - 8.0f};
        SelectorChoice choice;
        if (tab_ == GearTab::Cabinets && cabinet_list_ == CabinetList::Microphones)
        {
            draw_microphones(canvas, list, marks, choice);
        }
        else if (tab_ == GearTab::Cabinets && cabinet_list_ == CabinetList::Rooms)
        {
            draw_rooms(canvas, list, marks, choice);
        }
        else
        {
            draw_gear_list(canvas, list, marks, packages, choice);
        }
        ImGui::PopID();
        return choice;
    }
} // namespace ui
