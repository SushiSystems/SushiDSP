/**************************************************************************/
/* jmc80_power.cpp                                                        */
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
 * @file jmc80_power.cpp
 * @brief Gives the parts of the JMC 80's power amplifier and its master section.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc80_power.hpp"

#include <optional>

#include <SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

#include "jmc80_first_stages.hpp"
#include "jmc80_parameters.hpp"

namespace SushiDSP::Jmc80Parts
{
    namespace
    {
        /// @brief EL34 as the JMC 80 runs it: the Philips EL34 datasheet's class B push-pull
        /// point at Vg1 -38 V, Raa 3.4 kOhm, 2 x 30 mA, 55 W (modules/nodes/jmc80/README.md, "The
        /// EL34 pair"); source (82k || 43.056k) + 5.6k from the corrected inverter and jmc_pp_ot_nfb.
        constexpr PowerTubePreset K_EL34{33831.9f,
                                         220000.0f,
                                         -38.0f,
                                         6.882361f,
                                         K_PENTODE_EL34_GRID_CONDUCTION,
                                         PlateSwing{25.5f, 280.2777f}};

        /// @brief The output transformer's corners and its core's drive.
        constexpr OutputTransformerComponents K_OUTPUT_TRANSFORMER{60.0f, 8000.0f, 0.3f};

        /// @brief The supply's sag and its recovery.
        constexpr SupplySag K_SUPPLY{0.3f, 0.05f};

        /// @brief The level the output transformer stage receives at the pair's full clip: the
        /// 2 x 20 V x 0.05 the chain delivered before PentodeStage became volt-true.
        constexpr float K_TRANSFORMER_FULL_CLIP_UNITS = 2.0f;

        /// @brief Where the presence turns and how far it lifts and cuts.
        constexpr PresenceControl K_PRESENCE{Control::K_PRESENCE, 3000.0f, 9.0f};
    } // namespace

    OpenLoopPowerComponents power_amplifier_parts(float grid_bias_mismatch_volts)
    {
        // Both grid leaks of the pair return above the tail; see modules/nodes/jmc80/README.md.
        return {drawn_inverter(K_TRIODE12_AX7_INVERTER82K_PLATE, K_TRIODE_SOURCE_RESISTANCE,
                               K_TRIODE_GRID_LEAK),
                K_PLATE_LOAD_OHMS,
                K_EL34,
                PowerTubeKind::EL34,
                grid_bias_mismatch_volts,
                transformer_units_per_plate_volt(K_EL34, K_TRANSFORMER_FULL_CLIP_UNITS),
                K_OUTPUT_TRANSFORMER,
                K_SUPPLY};
    }

    MasterSectionComponents master_section_parts()
    {
        return {Control::K_MASTER, K_PRESENCE, std::nullopt};
    }
} // namespace SushiDSP::Jmc80Parts
