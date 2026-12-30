/**************************************************************************/
/* studio_tools.cpp                                                       */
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
 * @file studio_tools.cpp
 * @brief Implements the buttons over the studio.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_tools.hpp"

#include <cstddef>
#include <optional>
#include <string>

#include <imgui.h>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>

#include "room_codec.hpp"
#include "ui/studio_edits.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Moves the room worked on into another one and frames it again.
        void enter(const StudioToolsDesk& desk, const SushiDSP::room::RoomScene& scene)
        {
            move_into(desk.rooms, desk.selection, scene);
            desk.stage.turn_back();
        }

        /// @brief Draws the list of the shipped and the saved rooms while it is open.
        /// @param saved The saved room the room worked on is, or nullptr.
        void draw_room_menu(const StudioToolsDesk& desk, const SavedRoom* saved)
        {
            if (!ImGui::BeginPopup("room_menu"))
            {
                return;
            }
            const std::optional<SushiDSP::room::RoomKind> current =
                selected_room_kind(desk.rooms, desk.selection);
            for (std::size_t index = 0; index < SushiDSP::room::K_ROOM_KIND_COUNT; ++index)
            {
                const auto kind = static_cast<SushiDSP::room::RoomKind>(index);
                const SushiDSP::room::RoomPreset& preset = SushiDSP::room::room_preset(kind);
                if (ImGui::MenuItem(preset.name, nullptr, current == kind))
                {
                    enter(desk, preset.scene());
                }
                if (ImGui::IsItemHovered())
                {
                    ImGui::SetTooltip("%s", preset.description);
                }
            }
            if (!desk.shelf.rooms().empty())
            {
                ImGui::SeparatorText("Yours");
            }
            for (const SavedRoom& room : desk.shelf.rooms())
            {
                ImGui::PushID(room.path.c_str());
                if (ImGui::MenuItem(room.name.c_str(), nullptr, saved == &room))
                {
                    enter(desk, scene_of(room.arrangement));
                }
                ImGui::PopID();
            }
            ImGui::EndPopup();
        }

        /// @brief Draws the list of furniture while it is open.
        void draw_furniture_menu(StudioSelection& selection, RoomEdits& rooms)
        {
            if (!ImGui::BeginPopup("furniture_menu"))
            {
                return;
            }
            for (std::size_t index = 0; index < SushiDSP::room::K_FURNITURE_COUNT; ++index)
            {
                const auto item = static_cast<SushiDSP::room::FurnitureId>(index);
                if (ImGui::MenuItem(SushiDSP::room::furniture(item).name))
                {
                    add_furniture(rooms, selection, item);
                }
            }
            ImGui::EndPopup();
        }
    } // namespace

    void draw_studio_tools(const Canvas& canvas, float width, const StudioToolsDesk& desk)
    {
        StudioStage& stage = desk.stage;
        StudioSelection& selection = desk.selection;
        constexpr float K_TOP = 12.0f;
        constexpr float K_HEIGHT = 32.0f;
        float x = 14.0f;
        const auto lit = [](bool on)
        {
            return on ? std::optional<Color>(palette().first_cable) : std::nullopt;
        };
        if (stage.rooms().size() > 1)
        {
            if (text_button(canvas, "all", {x, K_TOP, 58.0f, K_HEIGHT}, "All", lit(!selection.only),
                            "Show every room"))
            {
                selection.only.reset();
            }
            x += 62.0f;
            for (std::size_t room = 0; room < stage.rooms().size(); ++room)
            {
                ImGui::PushID(static_cast<int>(room));
                if (text_button(canvas, "room", {x, K_TOP, 34.0f, K_HEIGHT},
                                std::to_string(room + 1), lit(selection.only == room),
                                "Show " + stage.name_of(room) + " alone"))
                {
                    selection.only = room;
                    selection.room = room;
                    selection.item.reset();
                }
                ImGui::PopID();
                x += 38.0f;
            }
            x += 8.0f;
        }
        const Rect kind{x, K_TOP, 156.0f, K_HEIGHT};
        if (text_button(canvas, "kind", kind, stage.name_of(selection.room) + "...",
                        std::nullopt, "Move into another room"))
        {
            ImGui::OpenPopup("room_menu");
        }
        place_popup(canvas, kind, PopupSide::Under);
        const SavedRoom* const saved =
            saved_room_of(desk.shelf.rooms(), stage.rooms()[selection.room].shell());
        draw_room_menu(desk, saved);
        const Rect save{kind.x + kind.w + 4.0f, K_TOP, 40.0f, K_HEIGHT};
        if (icon_button(canvas, "save_room", save, Icon::Save, false,
                        "Save this room to stand cabinets in it again"))
        {
            desk.saving.open(saved != nullptr ? saved->name : "");
        }
        place_popup(canvas, save, PopupSide::Under);
        desk.saving.draw(stage.rooms()[selection.room], desk.shelf);

        x = width - 14.0f - 44.0f;
        if (icon_button(canvas, "inspector", {x, K_TOP, 44.0f, K_HEIGHT}, Icon::Settings,
                        desk.inspector_open, "Edit the room by number"))
        {
            desk.inspector_open = !desk.inspector_open;
        }
        x -= 48.0f;
        if (icon_button(canvas, "frame", {x, K_TOP, 44.0f, K_HEIGHT}, Icon::Undo, false,
                        "Bring the camera back"))
        {
            stage.turn_back();
        }
        x -= 98.0f;
        const Rect furniture{x, K_TOP, 94.0f, K_HEIGHT};
        if (text_button(canvas, "furniture", furniture, "+ Furniture",
                        std::nullopt, "Put furniture or people in the room"))
        {
            ImGui::OpenPopup("furniture_menu");
        }
        place_popup(canvas, furniture, PopupSide::Under);
        draw_furniture_menu(selection, desk.rooms);
        x -= 70.0f;
        if (text_button(canvas, "microphone", {x, K_TOP, 66.0f, K_HEIGHT}, "+ Mic", std::nullopt,
                        "Put another microphone in the room"))
        {
            add_microphone(desk.rooms, selection);
        }
    }
} // namespace ui
