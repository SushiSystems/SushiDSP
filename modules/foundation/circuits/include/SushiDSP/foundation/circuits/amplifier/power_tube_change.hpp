/**************************************************************************/
/* power_tube_change.hpp                                                  */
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
 * @file power_tube_change.hpp
 * @brief Declares what other tubes or another bias make of a power stage.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/foundation/circuits/models/power_tube_kind.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

namespace SushiDSP
{
    /// @brief Returns a power stage with other tubes in its sockets, set to the idle current the
    /// drawn ones have, and with its bias moved from there. The gain follows the transconductance,
    /// the swing the current the tubes reach. Control thread only.
    /// @param drawn The stage of the drawing; it is returned as it is when nothing differs.
    /// @param bias_ratio The bias over the one at that idle current; above 1 is colder.
    /// @see modules/foundation/circuits/README.md, "The power tubes"
    [[nodiscard]] PowerTubePreset with_power_tubes(const PowerTubePreset& drawn,
                                                   PowerTubeKind drawn_kind, PowerTubeKind kind,
                                                   double bias_ratio);
} // namespace SushiDSP
