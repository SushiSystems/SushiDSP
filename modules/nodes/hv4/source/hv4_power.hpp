/**************************************************************************/
/* hv4_power.hpp                                                          */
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
 * @file hv4_power.hpp
 * @brief Declares the HV-4's power amplifier and its master section.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/hv4/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/master_section.hpp>
#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP::Hv4Parts
{
    /// @brief Returns the power amplifier with its EL34.
    OpenLoopPowerComponents power_amplifier_parts();

    /// @brief Returns Presence, Deep and the master volume with a person's changes, noted under
    /// "Power amp feedback".
    MasterSectionComponents fitted_master_section(PartBench& bench);
} // namespace SushiDSP::Hv4Parts
