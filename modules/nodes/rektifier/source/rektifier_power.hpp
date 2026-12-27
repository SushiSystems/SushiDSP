/**************************************************************************/
/* rektifier_power.hpp                                                    */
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
 * @file rektifier_power.hpp
 * @brief Declares the Rektifier's power amplifier and how the panel reaches it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>
#include <SushiDSP/nodes/rektifier/rektifier.hpp>

namespace SushiDSP::Rektifiers
{
    /// @brief Returns the 6L6 power amplifier with one model's supplies.
    PowerAmplifierComponents power_amplifier_parts(RektifierModel model);

    /// @brief Returns where the panel has the presence, the feedback relay and the supply.
    PowerAmplifierSettings power_amplifier_settings(const PanelValues& panel);
} // namespace SushiDSP::Rektifiers
