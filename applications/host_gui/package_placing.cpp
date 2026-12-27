/**************************************************************************/
/* package_placing.cpp                                                    */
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
 * @file package_placing.cpp
 * @brief Implements how a package comes into the chain.
 * @author Mustafa Garip
 */

#include "package_placing.hpp"

#include <optional>
#include <variant>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>

#include "gear_catalogue.hpp"
#include "rig_topology.hpp"

namespace
{
    using ui::SlotId;

    /// @brief Returns the cabinet a recipe goes into, a new one in a chain without any.
    std::optional<SlotId> cabinet_in(ChainEdits& chain)
    {
        const std::optional<SlotId> selected = chain.selected();
        if (selected.has_value())
        {
            const std::optional<StageAddress> address = chain.topology().find(*selected);
            if (address.has_value() && address->kind == StageKind::Cabinet)
            {
                return selected;
            }
        }
        const std::vector<SlotId>& first = chain.topology().stage({StageKind::Cabinet, 0});
        if (!first.empty())
        {
            return first.front();
        }
        chain.clear_error();
        chain.add(gear_catalogue()[*find_gear(SushiDSP::cabinet_descriptor().id, std::nullopt)]);
        return chain.error().empty() ? chain.selected() : std::nullopt;
    }

    /// @brief Puts either kind of package into a rig.
    struct Placing
    {
            const PackageTarget& rig; ///< Holds the rig.

            /// @brief Puts gear into the chain.
            std::string operator()(const SushiDSP::GearDesign& gear) const
            {
                const std::string refusal = refusal_of(gear, rig);
                if (!refusal.empty())
                {
                    return refusal;
                }
                rig.chain.clear_error();
                rig.chain.add(gear_catalogue()[*find_gear(gear.base, std::nullopt)]);
                const std::optional<SlotId> slot = rig.chain.selected();
                if (!rig.chain.error().empty() || !slot.has_value())
                {
                    return "";
                }
                std::string reason;
                if (rig.gears.set_gear_design(*slot, gear, reason))
                {
                    for (const auto& [knob, value] : gear.knobs)
                    {
                        rig.slots.set_parameter(*slot, knob.c_str(), value);
                    }
                }
                return reason;
            }

            /// @brief Gives a cabinet the recipe.
            std::string operator()(const SushiDSP::PackagedCabinet& cabinet) const
            {
                std::string reason;
                const std::optional<SlotId> slot = cabinet_in(rig.chain);
                const std::optional<SushiDSP::CabinetDesign> design =
                    slot.has_value() ? rig.cabinets.unpack_design(cabinet, reason) : std::nullopt;
                if (design.has_value() && rig.cabinets.set_cabinet_design(*slot, *design, reason))
                {
                    rig.chain.select(*slot);
                }
                return reason;
            }
    };
} // namespace

std::string refusal_of(const SushiDSP::GearPackage& package, const PackageTarget& rig)
{
    const auto* const gear = std::get_if<SushiDSP::GearDesign>(&package);
    if (gear == nullptr)
    {
        return "";
    }
    if (!find_gear(gear->base, std::nullopt).has_value())
    {
        return "This SushiDSP has no \"" + gear->base + "\" to build it from.";
    }
    return rig.gears.refusal_of(*gear);
}

std::string place_package(const SushiDSP::GearPackage& package, const PackageTarget& rig)
{
    return std::visit(Placing{rig}, package);
}
