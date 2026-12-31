/**************************************************************************/
/* cabinet_look.hpp                                                       */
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
 * @file cabinet_look.hpp
 * @brief Declares how the cabinets of a chain are dressed.
 * @author Mustafa Garip
 */

#pragma once

#include "cabinet_desk.hpp"
#include "rig_topology.hpp"
#include "slot_settings.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"
#include "ui/room_model.hpp"

namespace ui
{
    /// @brief Returns the colors of the amplifier that feeds a cabinet, or those of the first one
    /// in the library when none does.
    const PanelSkin& amplifier_skin(const SlotSettings& slots, const RigTopology& topology,
                                    SlotId cabinet);

    /// @brief Returns how a cabinet looks in its room: in its finish, or like the amplifier of its
    /// path, whose head stands on the first cabinet of that path.
    CabinetLook look_of(const SlotSettings& slots, const RigTopology& topology,
                        const CabinetDesk& desk, SlotId cabinet);
} // namespace ui
