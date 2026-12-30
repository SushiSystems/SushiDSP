/**************************************************************************/
/* gear_kind.cpp                                                          */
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
 * @file gear_kind.cpp
 * @brief Implements the lookup of a gear's kind.
 * @author Mustafa Garip & Sushi Systems
 */

#include "gear_kind.hpp"

#include <SushiDSP/catalog/node_registry/node_registry.hpp>
#include <SushiDSP/nodes/blank_gear/blank_amplifier.hpp>
#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>

namespace
{
    /// @brief Returns the kind of gear a role in the registry means.
    GearKind kind_of(SushiDSP::NodeRole role) noexcept
    {
        switch (role)
        {
        case SushiDSP::NodeRole::Pedal:
            return GearKind::Pedal;
        case SushiDSP::NodeRole::RackUnit:
            return GearKind::Rack;
        case SushiDSP::NodeRole::Amplifier:
            return GearKind::Amplifier;
        case SushiDSP::NodeRole::Cabinet:
            return GearKind::Cabinet;
        case SushiDSP::NodeRole::Internal:
            break;
        }
        return GearKind::Hidden;
    }
} // namespace

bool is_effect(GearKind kind) noexcept
{
    return kind == GearKind::Pedal || kind == GearKind::Rack;
}

bool is_exchangeable(GearKind first, GearKind second) noexcept
{
    return first == second || (is_effect(first) && is_effect(second));
}

GearKind gear_kind_of(const std::string& descriptor_id)
{
    for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
    {
        if (descriptor_id == entry.descriptor->id)
        {
            return kind_of(entry.category.role);
        }
    }
    return GearKind::Pedal;
}

bool is_blank_gear(const std::string& descriptor_id)
{
    return descriptor_id == SushiDSP::blank_pedal_descriptor().id ||
           descriptor_id == SushiDSP::blank_amplifier_descriptor().id;
}
