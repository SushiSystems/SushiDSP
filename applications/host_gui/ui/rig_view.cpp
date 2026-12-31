/**************************************************************************/
/* rig_view.cpp                                                           */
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
 * @file rig_view.cpp
 * @brief Implements the pages that show one rig.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/rig_view.hpp"

#include <algorithm>
#include <utility>

#include "file_name.hpp"
#include "gear_catalogue.hpp"
#include "ui/cabinet_look.hpp"
#include "ui/cabinet_picture.hpp"
#include "ui/cabinet_question.hpp"
#include "ui/chain_view.hpp"
#include "ui/gear_view.hpp"
#include "ui/region.hpp"
#include "ui/room_drag.hpp"
#include "ui/selected_cabinet.hpp"
#include "ui/theme.hpp"
#include "ui/tuner_view.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the width of the list of gear.
        constexpr float K_SELECTOR = 310.0f;

        /// @brief Holds the chain's height at the design size, and its share of any more.
        constexpr float K_CHAIN = 298.0f;
        constexpr float K_CHAIN_SHARE = 0.3f;

        /// @brief Holds the height of the gear and the chain together at the design size.
        constexpr float K_MIDDLE = 788.0f;
    } // namespace

    RigView::RigView(std::string response_directory) : studio_(std::move(response_directory))
    {
    }

    void RigView::reset()
    {
        studio_.reset();
        fronts_.reset();
        workbench_.reset();
        lists_.reset();
        side_ = GearSide::Front;
    }

    std::optional<std::string> RigView::take_file(const Surroundings& around,
                                                  const std::string& path)
    {
        if (has_extension(path, SushiDSP::K_PACKAGE_EXTENSION))
        {
            std::string reason;
            const std::optional<SushiDSP::GearPackage> package = around.shelf.open(path, reason);
            if (package.has_value() && around.shelf.put(*package, reason))
            {
                around.notice.say("It is on your shelf now, under Baked.", Notice::Tone::Done);
            }
            return reason;
        }
        if (around.page != Page::Gear)
        {
            return std::nullopt;
        }
        return studio_.take_file(
            {around.chain, around.rooms, around.slots, around.cabinets, around.shelf, around.saved},
            path);
    }

    void RigView::draw_faces(const Canvas& canvas)
    {
        const auto lit = [](bool on)
        {
            return on ? std::optional<Color>(palette().accent) : std::nullopt;
        };
        if (text_button(canvas, "face_front", {14.0f, 12.0f, 62.0f, 32.0f}, "Front",
                        lit(!is_open_ && side_ == GearSide::Front),
                        "The knobs and the switches"))
        {
            is_open_ = false;
            side_ = GearSide::Front;
        }
        if (text_button(canvas, "face_inside", {80.0f, 12.0f, 92.0f, 32.0f}, "Inside",
                        lit(is_open_), "The parts, and the places your own code can stand in"))
        {
            is_open_ = true;
        }
    }

    void RigView::draw_gear(const Canvas& canvas, Vec2 size, const Surroundings& around)
    {
        const std::optional<SlotId> selected = around.chain.selected();
        const std::optional<std::size_t> gear =
            selected.has_value() ? around.chain.gear_of(*selected) : std::nullopt;
        const GearItem* const item = gear.has_value() ? &gear_catalogue()[*gear] : nullptr;
        const GearInside* const inside =
            item != nullptr ? &fronts_.inside(*selected, *item, around.gears) : nullptr;
        const bool opens = inside != nullptr && !(inside->parts.empty() && inside->sockets.empty());
        const FrontOf front_of = fronts_.on(around.gears);
        if (opens && is_open_)
        {
            workbench_.draw(canvas, size, {*selected, front_of(*selected, *item).name, *inside},
                            around.gears, around.shelf);
        }
        else
        {
            draw_gear_view(canvas, size, around.slots, around.chain, front_of, side_);
        }
        if (opens)
        {
            draw_faces(canvas);
        }
    }

    void RigView::draw_stage(const Canvas& canvas, Vec2 size, const Surroundings& around)
    {
        // What is dragged to a room needs the room on show to land in.
        const bool carried = current_room_load().has_value();
        if (carried)
        {
            around.page = Page::Gear;
        }
        switch (around.page)
        {
        case Page::Mixer:
            mixer_.draw(canvas, size, around.slots, around.mixer, around.page);
            return;
        case Page::Tuner:
            draw_tuner_view(canvas, size, around.tuner, around.muted, around.page);
            return;
        case Page::Gear:
        case Page::Tracks:
            break;
        }
        if (selected_cabinet(around.chain).has_value() || carried)
        {
            studio_.draw(canvas, size,
                         {around.chain, around.rooms, around.slots, around.cabinets, around.shelf,
                          around.saved},
                         around.page);
            return;
        }
        studio_.leave();
        draw_gear(canvas, size, around);
    }

    void RigView::draw(const Canvas& canvas, Vec2 size, const Surroundings& around)
    {
        const float wide = size.x - K_SELECTOR;
        const float chain = K_CHAIN + std::max(0.0f, K_CHAIN_SHARE * (size.y - K_MIDDLE));
        {
            const Region stage(canvas, "stage", {0.0f, 0.0f, wide, size.y - chain});
            draw_stage(stage.canvas(), {wide, size.y - chain}, around);
        }
        {
            const Region region(canvas, "chain", {0.0f, size.y - chain, wide, chain});
            const PictureOf picture_of_slot = [&around](SlotId slot, StockCabinet box)
            {
                return picture_of(around.cabinets.cabinet_design(slot), box,
                                  amplifier_skin(around.slots, around.chain.topology(), slot));
            };
            draw_chain_view(region.canvas(), {wide, chain}, around.slots, around.chain,
                            fronts_.on(around.gears), picture_of_slot, around.page);
        }
        {
            const Region list(canvas, "selector", {wide, 0.0f, K_SELECTOR, size.y});
            lists_.draw(list.canvas(), {K_SELECTOR, size.y},
                        {around.chain, around.rooms, around.slots, around.cabinets, around.gears,
                         around.shelf, around.saved, studio_, around.notice, around.page});
        }
        draw_cabinet_question(around.chain, around.offers);
    }
} // namespace ui
