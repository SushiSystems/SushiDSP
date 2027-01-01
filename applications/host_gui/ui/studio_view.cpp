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
#include <array>
#include <cstddef>
#include <utility>
#include <vector>

#include <imgui.h>

#include "ui/cabinet_look.hpp"
#include "ui/gear_view.hpp"
#include "ui/region.hpp"
#include "ui/room_drag.hpp"
#include "ui/selected_cabinet.hpp"
#include "ui/studio_bar.hpp"
#include "ui/studio_edits.hpp"
#include "ui/studio_flight.hpp"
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

        /// @brief Holds how far the right button may slip and still have clicked, in design units.
        constexpr float K_CLICK_SLIP = 4.0f;

        /// @brief Holds the space the rooms leave beside them, under the buttons and over the hint.
        constexpr float K_SIDE_SPACE = 20.0f;
        constexpr float K_TOP_SPACE = 58.0f;
        constexpr float K_BOTTOM_SPACE = 34.0f;

        /// @brief Holds the width of the buttons that turn the view, in front of the room's own.
        constexpr float K_FACES_WIDTH = 250.0f;

        /// @brief Returns a rectangle of a canvas in pixels.
        Rect in_pixels(const Canvas& canvas, const Rect& rect)
        {
            const ImVec2 from = canvas.at({rect.x, rect.y});
            return {from.x, from.y, rect.w * canvas.scale(), rect.h * canvas.scale()};
        }

        /// @brief Makes the view an item that takes every button of the pointer.
        void take_pointer(const Canvas& canvas, const Rect& view)
        {
            const Rect pixels = in_pixels(canvas, view);
            ImGui::SetCursorScreenPos(ImVec2(pixels.x, pixels.y));
            ImGui::InvisibleButton("rooms", ImVec2(pixels.w, pixels.h),
                                   ImGuiButtonFlags_MouseButtonLeft |
                                       ImGuiButtonFlags_MouseButtonRight |
                                       ImGuiButtonFlags_MouseButtonMiddle);
        }

        /// @brief Reads what the pointer did to the things in the rooms, the last item drawn.
        StudioPointer read_pointer(const Canvas& canvas)
        {
            const ImGuiIO& io = ImGui::GetIO();
            const float slip = K_CLICK_SLIP * canvas.scale();
            StudioPointer pointer;
            pointer.at = {io.MousePos.x, io.MousePos.y};
            pointer.moved = {io.MouseDelta.x, io.MouseDelta.y};
            pointer.over = ImGui::IsItemHovered();
            // Alt leaves the left button to the camera.
            pointer.pressed = ImGui::IsItemActivated() && ImGui::IsMouseClicked(0) && !io.KeyAlt;
            pointer.down = ImGui::IsMouseDown(0);
            pointer.asks = ImGui::IsItemDeactivated() && ImGui::IsMouseReleased(1) &&
                           io.MouseDragMaxDistanceSqr[1] < slip * slip;
            pointer.raises = io.KeyShift;
            pointer.turns = io.KeyCtrl;
            pointer.reach = K_PICK_RADIUS * canvas.scale();
            return pointer;
        }

        /// @brief Returns -1, 0 or 1 for the one or the other of two keys held.
        double axis_of(ImGuiKey back, ImGuiKey ahead)
        {
            return (ImGui::IsKeyDown(ahead) ? 1.0 : 0.0) - (ImGui::IsKeyDown(back) ? 1.0 : 0.0);
        }

        /// @brief Reads what was asked of the camera over the rooms, the last item drawn.
        StudioFlight read_flight()
        {
            const ImGuiIO& io = ImGui::GetIO();
            StudioFlight flight;
            flight.moved = {io.MouseDelta.x, io.MouseDelta.y};
            flight.seconds = io.DeltaTime;
            flight.is_fast = io.KeyShift;
            if (ImGui::IsItemActive())
            {
                flight.drag = ImGui::IsMouseDown(1)                ? CameraDrag::Look
                              : ImGui::IsMouseDown(2)              ? CameraDrag::Pan
                              : ImGui::IsMouseDown(0) && io.KeyAlt ? CameraDrag::Orbit
                                                                   : CameraDrag::None;
            }
            const bool is_over = ImGui::IsItemHovered();
            flight.wheel = is_over ? io.MouseWheel : 0.0f;
            // A key beside Control is a command, and one typed into a field is text.
            if ((is_over || ImGui::IsItemActive()) && !io.WantTextInput && !io.KeyCtrl)
            {
                flight.keys = {axis_of(ImGuiKey_A, ImGuiKey_D), axis_of(ImGuiKey_S, ImGuiKey_W),
                               axis_of(ImGuiKey_Q, ImGuiKey_E)};
            }
            return flight;
        }
    } // namespace

    StudioView::StudioView(std::string response_directory)
        : page_(response_directory), build_(std::move(response_directory))
    {
    }

    void StudioView::reset()
    {
        stage_ = StudioStage();
        hand_ = StudioHand();
        selection_ = StudioSelection();
        followed_.reset();
        page_.reset();
        build_.reset();
        face_ = Face::Cabinet;
    }

    void StudioView::leave() noexcept
    {
        followed_.reset();
    }

    const StudioSelection& StudioView::selection() const noexcept
    {
        return selection_;
    }

    std::optional<SlotId> StudioView::cabinet_on_show(const ChainEdits& chain) const
    {
        const std::optional<SelectedCabinet> cabinet = selected_cabinet(chain);
        return face_ != Face::Room && cabinet.has_value() ? std::optional<SlotId>(cabinet->slot)
                                                          : std::nullopt;
    }

    std::optional<std::string> StudioView::take_file(const Surroundings& around,
                                                     const std::string& path)
    {
        const std::optional<SlotId> cabinet = cabinet_on_show(around.chain);
        if (!cabinet.has_value())
        {
            return std::nullopt;
        }
        face_ = Face::Responses;
        return page_.add_file(around.cabinets, *cabinet, path);
    }

    void StudioView::draw_faces(const Canvas& canvas)
    {
        struct Button
        {
                const char* id;
                const char* label;
                Rect rect;
                Face face;
                const char* help;
        };
        constexpr std::array<Button, 3> K_BUTTONS{{{"face_cabinet",
                                                    "Cabinet",
                                                    {14.0f, 12.0f, 78.0f, 32.0f},
                                                    Face::Cabinet,
                                                    "The box, its back and its speakers"},
                                                   {"face_responses",
                                                    "Responses",
                                                    {96.0f, 12.0f, 92.0f, 32.0f},
                                                    Face::Responses,
                                                    "The impulse responses the cabinet is made of"},
                                                   {"face_room",
                                                    "Room",
                                                    {192.0f, 12.0f, 62.0f, 32.0f},
                                                    Face::Room,
                                                    "The room the cabinet stands in"}}};
        const Face shown = face_;
        for (const Button& button : K_BUTTONS)
        {
            const std::optional<Color> lit =
                shown == button.face ? std::optional<Color>(palette().accent) : std::nullopt;
            if (text_button(canvas, button.id, button.rect, button.label, lit, button.help))
            {
                face_ = button.face;
            }
        }
    }

    void StudioView::move_into(RoomEdits& rooms, const SushiDSP::room::RoomScene& scene)
    {
        ui::move_into(rooms, selection_, scene);
        stage_.turn_back();
        face_ = Face::Room;
    }

    void StudioView::follow(const ChainEdits& chain)
    {
        const std::optional<SlotId> selected = chain.selected();
        if (selected == followed_)
        {
            return;
        }
        followed_ = selected;
        const std::optional<SelectedCabinet> cabinet = selected_cabinet(chain);
        if (!cabinet.has_value())
        {
            return;
        }
        selection_.room = chain.topology().cabinet_room(cabinet->lane);
        if (selection_.only.has_value())
        {
            selection_.only = selection_.room;
        }
        selection_.item = SceneItem{SceneItemKind::Cabinet, cabinet->slot, {}, 0.0};
        face_ = Face::Cabinet;
    }

    void StudioView::take_load(const Canvas& canvas, const Rect& view, const Surroundings& around,
                               const std::optional<RoomSpot>& spot)
    {
        const std::optional<RoomLoad> dropped =
            take_room_load(canvas, "room_drop", view, spot.has_value());
        if (!dropped.has_value() || !spot.has_value())
        {
            return;
        }
        put_down(around.rooms, selection_, *dropped, *spot);
        const std::vector<SushiDSP::Room::SourcePlacement> cabinets =
            around.rooms.room(spot->room).sources();
        // The rooms stay on show only while a cabinet is selected.
        if (!cabinets.empty() && !selected_cabinet(around.chain).has_value())
        {
            around.chain.select(static_cast<SlotId>(cabinets.front().id));
        }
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
                looks.back().push_back(look_of(around.slots, around.chain.topology(),
                                               around.cabinets, static_cast<SlotId>(source.id)));
            }
        }
        const std::optional<RoomLoad> load = current_room_load();
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const std::optional<RoomSpot> spot =
            load.has_value() && view.holds(canvas.from_screen(mouse))
                ? spot_under(stage_, {mouse.x, mouse.y}, *load)
                : std::nullopt;
        const std::optional<std::size_t> landing =
            spot.has_value() ? std::optional<std::size_t>(spot->room) : hand_.landing();
        draw_studio(canvas, view, stage_, {selection_, hand_.hovered(), landing}, looks);
        draw_studio_tools(canvas.moved({K_FACES_WIDTH, 0.0f}), view.w - K_FACES_WIDTH,
                          {stage_, selection_, around.rooms, around.saved, saving_,
                           inspector_open_});
        draw_faces(canvas);
        // The rooms are the last item, so a button over them takes the pointer first.
        take_pointer(canvas, view);
        const StudioPointer pointer = read_pointer(canvas);
        fly(stage_.camera(), read_flight());
        hand_.work(pointer, {stage_, selection_, around.rooms, around.chain});
        inspector_open_ = inspector_open_ || pointer.asks;
        if (load.has_value())
        {
            take_load(canvas, view, around, spot);
        }
        // A cabinet picked in the room is worked on there and does not turn to its box.
        followed_ = around.chain.selected();
        text_plate(canvas, {0.5f * view.w, view.h - 17.0f},
                   "Left: select, move, turn by the arrow, Shift for height. Right: look round, "
                   "click for settings. Middle: pan. W A S D Q E: fly. Wheel: zoom.",
                   {FontFace::Regular, 13.0f, with_opacity(palette_of(ThemeKind::Dark).ink, 0.8f),
                    Align::Centre});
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
        if (current_room_load().has_value())
        {
            face_ = Face::Room;
        }
        const std::size_t count = rooms.size();
        selection_.room = std::min(selection_.room, count > 0 ? count - 1 : 0);
        if (selection_.only.has_value() && *selection_.only >= count)
        {
            selection_.only.reset();
        }
        stage_.show(std::move(rooms), selection_.only, around.saved.rooms());
        const std::optional<SlotId> cabinet = cabinet_on_show(around.chain);
        if (cabinet.has_value())
        {
            if (face_ == Face::Cabinet)
            {
                build_.draw(canvas, {size.x, height}, around.cabinets, *cabinet,
                            amplifier_skin(around.slots, around.chain.topology(), *cabinet));
            }
            else
            {
                page_.draw(canvas, {size.x, height}, around.cabinets, around.shelf, *cabinet);
            }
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
