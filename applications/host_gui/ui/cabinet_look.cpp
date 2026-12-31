/**************************************************************************/
/* cabinet_look.cpp                                                       */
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
 * @file cabinet_look.cpp
 * @brief Implements how the cabinets of a chain are dressed.
 * @author Mustafa Garip
 */

#include "ui/cabinet_look.hpp"

#include <cstddef>
#include <optional>
#include <vector>

#include "ui/cabinet_finish.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the amplifier of a cabinet's path.
        struct Feed
        {
                const PanelDescriptor* panel = nullptr; ///< Holds its panel; nullptr for none.
                bool first = false;                     ///< True for the first cabinet of the path.
        };

        /// @brief Finds the amplifier that feeds a cabinet.
        Feed feed_of(const SlotSettings& slots, const RigTopology& topology, SlotId cabinet)
        {
            const std::optional<StageAddress> address = topology.find(cabinet);
            if (!address.has_value() || address->kind != StageKind::Cabinet)
            {
                return {};
            }
            const std::size_t path =
                RigTopology::path_of_cabinet(topology.chain_type(), address->lane);
            const std::vector<SlotId>& amplifiers = topology.stage({StageKind::Amplifier, path});
            if (amplifiers.empty())
            {
                return {};
            }
            return {panel_for(slots.descriptor_id(amplifiers.front())), address->lane == path};
        }
    } // namespace

    const PanelSkin& amplifier_skin(const SlotSettings& slots, const RigTopology& topology,
                                    SlotId cabinet)
    {
        const Feed feed = feed_of(slots, topology, cabinet);
        return feed.panel != nullptr ? feed.panel->skin : panel_table().front().skin;
    }

    CabinetLook look_of(const SlotSettings& slots, const RigTopology& topology,
                        const CabinetDesk& desk, SlotId cabinet)
    {
        const Feed feed = feed_of(slots, topology, cabinet);
        const PanelSkin& amplifier =
            feed.panel != nullptr ? feed.panel->skin : panel_table().front().skin;
        CabinetLook look;
        look.id = cabinet;
        look.head_dress = amplifier;
        look.dress = skin_of(desk.cabinet_design(cabinet).finish, amplifier);
        look.head = feed.panel != nullptr && feed.first;
        return look;
    }
} // namespace ui
