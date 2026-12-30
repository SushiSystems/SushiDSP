/**************************************************************************/
/* gear_fronts.cpp                                                        */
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
 * @file gear_fronts.cpp
 * @brief Implements how a slot's gear looks once a person has changed it.
 * @author Mustafa Garip
 */

#include "ui/gear_fronts.hpp"

#include <utility>

#include "gear_kind.hpp"
#include "ui/blank_panels.hpp"
#include "ui/gear_art.hpp"

namespace ui
{
    FrontOf GearFronts::on(const GearDesk& desk)
    {
        return [this, &desk](SlotId slot, const GearItem& item) -> const GearFront&
        {
            return entry(slot, item, desk).front;
        };
    }

    const GearInside& GearFronts::inside(SlotId slot, const GearItem& item, const GearDesk& desk)
    {
        Entry& known = entry(slot, item, desk);
        if (!known.inside.has_value())
        {
            known.inside = desk.gear_inside(slot).value_or(GearInside());
        }
        return *known.inside;
    }

    void GearFronts::reset()
    {
        entries_.clear();
    }

    GearFronts::Entry& GearFronts::entry(SlotId slot, const GearItem& item, const GearDesk& desk)
    {
        Entry& known = entries_[slot];
        const std::uint64_t revision = desk.gear_revision(slot);
        if (known.front.item == &item && known.revision == revision)
        {
            return known;
        }
        const std::string name = desk.gear_design(slot).name;
        known = {revision, {&item, name.empty() ? item.name : name, {}, {}}, std::nullopt};
        if (!is_blank_gear(item.product))
        {
            known.front.panel = panel_of(item);
            return known;
        }
        known.inside = desk.gear_inside(slot).value_or(GearInside());
        known.front.knobs = known.inside->knobs;
        std::vector<std::string> captions;
        for (const SushiDSP::ProgramKnob& knob : known.front.knobs)
        {
            captions.push_back(knob.label);
        }
        known.front.panel = blank_panel(item.product, captions);
        return known;
    }
} // namespace ui
