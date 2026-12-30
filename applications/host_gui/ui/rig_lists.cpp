/**************************************************************************/
/* rig_lists.cpp                                                          */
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
 * @file rig_lists.cpp
 * @brief Names the lists beside the rig and carries out what is chosen in them.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/rig_lists.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "gear_catalogue.hpp"
#include "package_placing.hpp"
#include "room_codec.hpp"
#include "ui/furniture_tiles.hpp"
#include "ui/microphone_list.hpp"
#include "ui/studio_edits.hpp"
#include "ui/studio_view.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the tab of one kind of gear.
        struct GearTab
        {
                GearKind kind;    ///< Holds the gear it lists.
                Icon icon;        ///< Holds its icon.
                const char* help; ///< Holds the line shown on hover.
                const char* name; ///< Names the gear among the tab's other lists.
                Vec2 picture;     ///< Holds the size of one picture.
        };

        /// @brief Lists the tabs in the order they are drawn.
        constexpr std::array<GearTab, 4> K_GEAR_TABS = {
            {{GearKind::Pedal, Icon::Pedal, "Pedals", "Pedal", {100.0f, 95.0f}},
             {GearKind::Amplifier, Icon::Amplifier, "Amplifiers", "Amplifier", {118.0f, 52.0f}},
             {GearKind::Cabinet, Icon::Cabinet, "Cabinets, microphones, rooms and furniture",
              "Speaker", {96.0f, 84.0f}},
             {GearKind::Rack, Icon::Rack, "Rack units", "Rack", {100.0f, 95.0f}}}};

        /// @brief Returns the place of a kind's tab, or the count of tabs for one without a tab.
        std::size_t tab_of(GearKind kind)
        {
            const auto tab = std::find_if(K_GEAR_TABS.begin(), K_GEAR_TABS.end(),
                                          [kind](const GearTab& candidate)
                                          {
                                              return candidate.kind == kind;
                                          });
            return static_cast<std::size_t>(tab - K_GEAR_TABS.begin());
        }

        /// @brief Returns the catalogue index of the selected gear.
        std::optional<std::size_t> selected_gear(const ChainEdits& chain)
        {
            const std::optional<SlotId> selected = chain.selected();
            return selected.has_value() ? chain.gear_of(*selected) : std::nullopt;
        }

        /// @brief Names the room on show, when it is a shipped or a saved one.
        RoomMark room_on_show(const RigLists::Desk& desk)
        {
            const StudioSelection& studio = desk.studio.selection();
            RoomMark mark;
            mark.shipped = selected_room_kind(desk.rooms, studio);
            if (studio.room < desk.rooms.room_count())
            {
                const SavedRoom* const saved =
                    saved_room_of(desk.saved.rooms(), desk.rooms.room(studio.room).shell());
                mark.saved = saved != nullptr ? saved->path : "";
            }
            return mark;
        }

        /// @brief Puts the chosen package into the chain, or deletes it.
        void take_package(const PackageChoice& choice, const RigLists::Desk& desk)
        {
            std::string reason;
            if (choice.placed.has_value())
            {
                const std::optional<SushiDSP::GearPackage> package =
                    desk.shelf.open(*choice.placed, reason);
                if (package.has_value())
                {
                    reason = place_package(*package,
                                           {desk.chain, desk.slots, desk.gears, desk.cabinets});
                    desk.page = Page::Gear;
                }
            }
            if (choice.removed.has_value())
            {
                reason = desk.shelf.remove(*choice.removed);
            }
            desk.notice.say(reason, Notice::Tone::Refused);
        }

        /// @brief Adds the chosen gear to the chain.
        void take_gear(const GearChoice& choice, const RigLists::Desk& desk)
        {
            if (choice.gear.has_value())
            {
                desk.chain.add(gear_catalogue()[*choice.gear]);
                desk.page = Page::Gear;
            }
            take_package(choice.package, desk);
        }

        /// @brief Gives the chosen capsule to the selected microphone.
        void take_microphone(std::optional<SushiDSP::room::MicrophoneKind> choice,
                             const RigLists::Desk& desk)
        {
            if (choice.has_value())
            {
                choose_microphone(desk.rooms, desk.studio.selection(), *choice);
            }
        }

        /// @brief Moves into the chosen room, or deletes a saved one.
        void take_room(const RoomChoice& choice, const RigLists::Desk& desk)
        {
            if (choice.shipped.has_value())
            {
                desk.studio.move_into(desk.rooms,
                                      SushiDSP::room::room_preset(*choice.shipped).scene());
            }
            for (const SavedRoom& room : desk.saved.rooms())
            {
                if (choice.saved == room.path)
                {
                    desk.studio.move_into(desk.rooms, scene_of(room.arrangement));
                }
            }
            if (choice.removed.has_value())
            {
                desk.notice.say(desk.saved.remove(*choice.removed), Notice::Tone::Refused);
            }
        }
    } // namespace

    RigLists::RigLists()
    {
        selector_.show(tab_of(GearKind::Amplifier));
    }

    void RigLists::reset()
    {
        shown_.reset();
    }

    std::vector<SelectorTab> RigLists::tabs(const Desk& desk)
    {
        std::vector<SelectorTab> made;
        for (const GearTab& tab : K_GEAR_TABS)
        {
            const auto draw = [this, &desk, &tab](const Canvas& canvas, const Rect& rect,
                                                  const std::string& search)
            {
                take_gear(gear_.draw(canvas, rect,
                                     {tab.kind, tab.picture, search, selected_gear(desk.chain),
                                      desk.shelf.packages()}),
                          desk);
            };
            made.push_back({tab.icon, tab.help, {{tab.name, draw}}});
        }
        std::vector<SelectorList>& beside_cabinets = made[tab_of(GearKind::Cabinet)].lists;
        beside_cabinets.push_back(
            {"Mic", [&desk](const Canvas& canvas, const Rect& rect, const std::string&)
             {
                 take_microphone(draw_microphone_list(canvas, rect,
                                                      selected_microphone_kind(
                                                          desk.rooms, desk.studio.selection())),
                                 desk);
             }});
        beside_cabinets.push_back(
            {"Room", [this, &desk](const Canvas& canvas, const Rect& rect, const std::string&)
             {
                 take_room(rooms_.draw(canvas, rect, room_on_show(desk), desk.saved.rooms()),
                           desk);
             }});
        beside_cabinets.push_back(
            {"Furniture", [](const Canvas& canvas, const Rect& rect, const std::string&)
             {
                 draw_furniture_tiles(canvas, rect);
             }});
        return made;
    }

    void RigLists::draw(const Canvas& canvas, Vec2 size, const Desk& desk)
    {
        const std::optional<std::size_t> gear = selected_gear(desk.chain);
        if (desk.chain.selected() != shown_ && gear.has_value())
        {
            const std::size_t tab = tab_of(gear_catalogue()[*gear].kind);
            if (tab < K_GEAR_TABS.size())
            {
                selector_.show(tab);
            }
        }
        shown_ = desk.chain.selected();
        selector_.draw(canvas, size, tabs(desk));
    }
} // namespace ui
