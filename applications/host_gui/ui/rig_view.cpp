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

#include "gear_catalogue.hpp"
#include "ui/chain_view.hpp"
#include "ui/gear_view.hpp"
#include "ui/region.hpp"
#include "ui/studio_edits.hpp"
#include "ui/tuner_view.hpp"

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

        /// @brief Reports whether the selected slot is a cabinet.
        bool cabinet_selected(const ChainEdits& chain)
        {
            const std::optional<SlotId> selected = chain.selected();
            if (!selected.has_value())
            {
                return false;
            }
            const std::optional<StageAddress> address = chain.topology().find(*selected);
            return address.has_value() && address->kind == StageKind::Cabinet;
        }
    } // namespace

    RigView::RigView(std::string response_directory) : studio_(std::move(response_directory))
    {

    }

    void RigView::reset()
    {
        studio_.reset();
        shown_.reset();
    }

    void RigView::draw_stage(const Canvas& canvas, Vec2 size, const Surroundings& around)
    {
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
        if (cabinet_selected(around.chain))
        {
            studio_.draw(canvas, size, {around.chain, around.rooms, around.slots, around.responses},
                         around.page);
            return;
        }
        draw_gear_view(canvas, size, around.slots, around.chain);
    }

    void RigView::draw_selector(const Canvas& canvas, Vec2 size, const Surroundings& around)
    {
        const std::optional<SlotId> selected = around.chain.selected();
        SelectorMarks marks;
        if (selected.has_value())
        {
            marks.gear = around.chain.gear_of(*selected);
        }
        if (selected != shown_ && marks.gear.has_value())
        {
            selector_.show(gear_catalogue()[*marks.gear].kind);
        }
        shown_ = selected;
        marks.room = selected_room_kind(around.rooms, studio_.selection());
        marks.microphone = selected_microphone_kind(around.rooms, studio_.selection());
        const SelectorChoice choice = selector_.draw(canvas, size, marks);
        if (choice.gear.has_value())
        {
            around.chain.add(gear_catalogue()[*choice.gear]);
            around.page = Page::Gear;
        }
        if (choice.room.has_value())
        {
            studio_.move_into(around.rooms, *choice.room);
        }
        if (choice.microphone.has_value())
        {
            choose_microphone(around.rooms, studio_.selection(), *choice.microphone);
        }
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
            draw_chain_view(region.canvas(), {wide, chain}, around.slots, around.chain,
                            around.page);
        }
        {
            const Region list(canvas, "selector", {wide, 0.0f, K_SELECTOR, size.y});
            draw_selector(list.canvas(), {K_SELECTOR, size.y}, around);
        }
    }
} // namespace ui
