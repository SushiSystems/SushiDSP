/**************************************************************************/
/* studio_view.cpp                                                        */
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
 * @file studio_view.cpp
 * @brief Implements the 3D view of the rooms.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_view.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include <imgui.h>

#include "ui/gear_view.hpp"
#include "ui/panel_library.hpp"
#include "ui/region.hpp"
#include "ui/studio_bar.hpp"
#include "ui/studio_edits.hpp"
#include "ui/studio_painter.hpp"
#include "ui/studio_tools.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the width of the pane beside the view.
        constexpr float K_INSPECTOR_WIDTH = 300.0f;

        /// @brief Holds how far from a capsule the pointer still takes it, in design units.
        constexpr float K_PICK_RADIUS = 15.0f;

        /// @brief Holds the space the rooms leave beside them, under the buttons and over the hint.
        constexpr float K_SIDE_SPACE = 20.0f;
        constexpr float K_TOP_SPACE = 58.0f;
        constexpr float K_BOTTOM_SPACE = 34.0f;

        /// @brief Holds the width of the buttons that turn the view, in front of the room's own.
        constexpr float K_FACES_WIDTH = 168.0f;

        /// @brief Returns how a cabinet is dressed: like the amplifier of its path.
        CabinetLook look_of(const SlotSettings& slots, const RigTopology& topology, SlotId cabinet)
        {
            CabinetLook look;
            look.id = cabinet;
            look.dress = panel_table().front().skin;
            const std::optional<StageAddress> address = topology.find(cabinet);
            if (!address.has_value())
            {
                return look;
            }
            const std::size_t path =
                RigTopology::path_of_cabinet(topology.chain_type(), address->lane);
            const std::vector<SlotId>& amplifiers = topology.stage({StageKind::Amplifier, path});
            if (amplifiers.empty())
            {
                return look;
            }
            if (const PanelDescriptor* panel = panel_for(slots.descriptor_id(amplifiers.front())))
            {
                look.dress = panel->skin;
                // The second cabinet of one amplifier stands without a head.
                look.head = address->lane == path;
            }
            return look;
        }

        /// @brief Returns a rectangle of a canvas in pixels.
        Rect in_pixels(const Canvas& canvas, const Rect& rect)
        {
            const ImVec2 from = canvas.at({rect.x, rect.y});
            return {from.x, from.y, rect.w * canvas.scale(), rect.h * canvas.scale()};
        }

        /// @brief Makes the view an item and reads what the pointer did to it.
        StudioPointer read_pointer(const Canvas& canvas, const Rect& view)
        {
            const Rect pixels = in_pixels(canvas, view);
            ImGui::SetCursorScreenPos(ImVec2(pixels.x, pixels.y));
            ImGui::InvisibleButton("rooms", ImVec2(pixels.w, pixels.h),
                                   ImGuiButtonFlags_MouseButtonLeft |
                                       ImGuiButtonFlags_MouseButtonRight |
                                       ImGuiButtonFlags_MouseButtonMiddle);
            const ImGuiIO& io = ImGui::GetIO();
            StudioPointer pointer;
            pointer.at = {io.MousePos.x, io.MousePos.y};
            pointer.moved = {io.MouseDelta.x, io.MouseDelta.y};
            pointer.over = ImGui::IsItemHovered();
            pointer.pressed = ImGui::IsItemActivated() && ImGui::IsMouseClicked(0);
            pointer.down = ImGui::IsMouseDown(0);
            pointer.pulls = ImGui::IsItemActive();
            pointer.slides = ImGui::IsMouseDown(1) || ImGui::IsMouseDown(2);
            pointer.raises = io.KeyShift;
            pointer.turns = io.KeyAlt;
            pointer.wheel = io.MouseWheel;
            pointer.reach = K_PICK_RADIUS * canvas.scale();
            return pointer;
        }
    } // namespace

    StudioView::StudioView(std::string response_directory) : page_(std::move(response_directory))
    {
    }

    void StudioView::reset()
    {
        stage_ = StudioStage();
        hand_ = StudioHand();
        selection_ = StudioSelection();
        followed_.reset();
        page_.reset();
        responses_open_ = false;
    }

    const StudioSelection& StudioView::selection() const noexcept
    {
        return selection_;
    }

    std::optional<SlotId> StudioView::cabinet_on_show(const ChainEdits& chain) const
    {
        const std::optional<SlotId> selected = chain.selected();
        const std::optional<StageAddress> address =
            selected.has_value() ? chain.topology().find(*selected) : std::nullopt;
        const bool shown =
            responses_open_ && address.has_value() && address->kind == StageKind::Cabinet;
        return shown ? selected : std::nullopt;
    }

    std::optional<std::string> StudioView::take_file(const Surroundings& around,
                                                     const std::string& path)
    {
        const std::optional<SlotId> cabinet = cabinet_on_show(around.chain);
        if (!cabinet.has_value())
        {
            return std::nullopt;
        }
        return page_.add_file(around.cabinets, *cabinet, path);
    }

    void StudioView::draw_faces(const Canvas& canvas)
    {
        const auto lit = [](bool on)
        {
            return on ? std::optional<Color>(palette().accent) : std::nullopt;
        };
        if (text_button(canvas, "face_room", {14.0f, 12.0f, 62.0f, 32.0f}, "Room",
                        lit(!responses_open_), "The room the cabinet stands in"))
        {
            responses_open_ = false;
        }
        if (text_button(canvas, "face_responses", {80.0f, 12.0f, 92.0f, 32.0f}, "Responses",
                        lit(responses_open_), "The impulse responses the cabinet is made of"))
        {
            responses_open_ = true;
        }
    }

    void StudioView::move_into(RoomEdits& rooms, SushiDSP::room::RoomKind kind)
    {
        ui::move_into(rooms, selection_, kind);
        stage_.turn_back();
    }

    void StudioView::follow(const ChainEdits& chain)
    {
        const std::optional<SlotId> cabinet = chain.selected();
        if (cabinet == followed_)
        {
            return;
        }
        followed_ = cabinet;
        const std::optional<StageAddress> address =
            cabinet.has_value() ? chain.topology().find(*cabinet) : std::nullopt;
        if (!address.has_value() || address->kind != StageKind::Cabinet)
        {
            return;
        }
        selection_.room = chain.topology().cabinet_room(address->lane);
        if (selection_.only.has_value())
        {
            selection_.only = selection_.room;
        }
        selection_.item = SceneItem{SceneItemKind::Cabinet, *cabinet, {}, 0.0};
    }

    void StudioView::draw_rooms(const Canvas& canvas, const Rect& view, const Surroundings& around)
    {
        stage_.frame(in_pixels(canvas, view),
                     in_pixels(canvas, {view.x + K_SIDE_SPACE, view.y + K_TOP_SPACE,
                                        view.w - 2.0f * K_SIDE_SPACE,
                                        view.h - K_TOP_SPACE - K_BOTTOM_SPACE}));
        std::vector<std::vector<CabinetLook>> looks;
        for (const SushiDSP::Room::Arrangement& room : stage_.rooms())
        {
            looks.emplace_back();
            for (const SushiDSP::Room::SourcePlacement& source : room.sources())
            {
                looks.back().push_back(
                    look_of(around.slots, around.chain.topology(), static_cast<SlotId>(source.id)));
            }
        }
        draw_studio(canvas, view, stage_, {selection_, hand_.hovered(), hand_.landing()}, looks);
        draw_studio_tools(canvas.moved({K_FACES_WIDTH, 0.0f}), view.w - K_FACES_WIDTH, stage_,
                          selection_, around.rooms, inspector_open_);
        draw_faces(canvas);
        // The rooms are the last item, so a button over them takes the pointer first.
        hand_.work(read_pointer(canvas, view), {stage_, selection_, around.rooms, around.chain});
        text_plate(canvas, {0.5f * view.w, view.h - 17.0f},
                   "Drag to move, Shift: height, Alt: turn. Drag the floor to look round, the "
                   "right button slides, the wheel zooms.",
                   {FontFace::Regular, 13.0f, rgba(243, 234, 219, 200), Align::Centre});
    }

    void StudioView::draw_inspector(const Canvas& canvas, const Rect& side,
                                    const Surroundings& around)
    {
        canvas.fill(side, palette().panel);
        canvas.fill({side.x, side.y, 1.0f, side.h}, palette().edge);
        ImGui::SetCursorScreenPos(canvas.at({side.x + 12.0f, side.y + 6.0f}));
        ImGui::BeginChild("inspector", ImVec2((side.w - 16.0f) * canvas.scale(),
                                              (side.h - 12.0f) * canvas.scale()));
        inspector_.draw({around.rooms, around.slots},
                        std::min(selection_.room, around.rooms.room_count() - 1), selection_.item);
        ImGui::EndChild();
    }

    void StudioView::draw(const Canvas& canvas, Vec2 size, const Surroundings& around, Page& page)
    {
        std::vector<SushiDSP::Room::Arrangement> rooms;
        for (std::size_t room = 0; room < around.rooms.room_count(); ++room)
        {
            rooms.push_back(around.rooms.room(room));
        }
        const float height = size.y - K_GEAR_BAR_HEIGHT;
        ImGui::PushID("studio");
        follow(around.chain);
        const std::size_t count = rooms.size();
        selection_.room = std::min(selection_.room, count > 0 ? count - 1 : 0);
        if (selection_.only.has_value() && *selection_.only >= count)
        {
            selection_.only.reset();
        }
        stage_.show(std::move(rooms), selection_.only);
        const std::optional<SlotId> cabinet = cabinet_on_show(around.chain);
        if (cabinet.has_value())
        {
            page_.draw(canvas, {size.x, height}, around.cabinets, around.shelf, *cabinet);
            draw_faces(canvas);
        }
        else if (count == 0)
        {
            canvas.fill({0.0f, 0.0f, size.x, height}, palette().stage_dark);
            draw_faces(canvas);
        }
        else
        {
            const float pane = inspector_open_ ? K_INSPECTOR_WIDTH : 0.0f;
            draw_rooms(canvas, {0.0f, 0.0f, size.x - pane, height}, around);
            // The button over the rooms may just have opened the pane, which takes no room yet.
            if (inspector_open_ && pane > 0.0f)
            {
                draw_inspector(canvas, {size.x - pane, 0.0f, pane, height}, around);
            }
        }
        draw_studio_bar(canvas, size, stage_, selection_,
                        {around.chain, around.rooms, around.slots}, page);
        ImGui::PopID();
    }
} // namespace ui
