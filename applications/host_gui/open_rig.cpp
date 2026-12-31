/**************************************************************************/
/* open_rig.cpp                                                           */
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
 * @file open_rig.cpp
 * @brief Implements the rig that is open for edits.
 * @author Mustafa Garip & Sushi Systems
 */

#include "open_rig.hpp"

#include <exception>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/log/log.hpp>

#include "gear_kind.hpp"
#include "host_gui_log_category.hpp"
#include "legacy_room_migration.hpp"

std::string OpenRig::open(RigController& rig)
{
    rig_ = &rig;
    applier_ = TopologyApplier();
    topology_ = RigTopology();
    error_.clear();
    std::string note;
    const bool opened = attempt(
        [&]
        {
            if (rig.shape().has_value())
            {
                const RigShape shape = *rig.shape();
                topology_ = shape.topology;
                applier_.adopt(shape, rig);
            }
            else
            {
                std::vector<std::pair<SlotId, GearKind>> order;
                for (const SlotId slot : rig.slot_order())
                {
                    const GearKind kind = gear_kind_of(rig.descriptor_id(slot));
                    if (kind != GearKind::Hidden)
                    {
                        order.emplace_back(slot, kind);
                    }
                }
                topology_ = RigTopology::from_linear_order(order);
            }
            applier_.apply(topology_, rig);
            if (const std::optional<LegacyRoom> legacy = rig.take_legacy_room())
            {
                migrate_legacy_room(*legacy, applier_, topology_, rig);
                note = "The preset's room was moved into the rig's first room.";
            }
        });
    return opened ? note : error_;
}

RigController& OpenRig::rig() const noexcept
{
    return *rig_;
}

const RigTopology& OpenRig::topology() const noexcept
{
    return topology_;
}

const HiddenSlots& OpenRig::hidden() const noexcept
{
    return applier_.hidden();
}

const std::string& OpenRig::error() const noexcept
{
    return error_;
}

void OpenRig::set_error(std::string reason) noexcept
{
    error_ = std::move(reason);
}

bool OpenRig::attempt(const std::function<void()>& edit)
{
    try
    {
        edit();
        error_.clear();
        return true;
    }
    catch (const std::exception& refusal)
    {
        error_ = refusal.what();
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "a rig edit was refused: {}", error_);
        return false;
    }
}

void OpenRig::edit(const TopologyApplier::Change& change)
{
    applier_.edit(topology_, *rig_, change);
}

void OpenRig::switch_chain_type(ChainType type)
{
    applier_.switch_chain_type(topology_, *rig_, type);
}

void OpenRig::move_cabinet(std::size_t lane, std::size_t room)
{
    applier_.move_cabinet(topology_, *rig_, lane, room);
}

OpenRig::SlotId OpenRig::add_microphone(std::size_t room)
{
    return applier_.add_microphone(topology_, *rig_, room);
}

void OpenRig::remove_microphone(SlotId microphone)
{
    applier_.remove_microphone(topology_, *rig_, microphone);
}

void OpenRig::rewire()
{
    applier_.apply(topology_, *rig_);
}
