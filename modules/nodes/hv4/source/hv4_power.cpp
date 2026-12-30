/**************************************************************************/
/* hv4_power.cpp                                                          */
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
 * @file hv4_power.cpp
 * @brief Gives the parts of the HV-4's power amplifier and its master section.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_power.hpp"

#include <optional>

#include <SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_parameters.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        /// @brief HV-4, EL34 quad at 500 V: the Philips EL34 datasheet's 500 V push-pull point
        /// (Vg1 -36 V, Raa 4 kOhm, 70 W) at the maker's 35 mA idle (modules/nodes/hv4/README.md,
        /// "The power tube is an EL34").
        constexpr PowerTubePreset K_HV4_POWER_EL34{10000.0f,
                                                   220000.0f,
                                                   -36.0f,
                                                   8.458480f,
                                                   K_PENTODE_EL34_GRID_CONDUCTION,
                                                   PlateSwing{35.0f, 339.1657f}};

        /// @brief The level the output transformer stage receives at the pair's full clip: the
        /// 2 x 22.222 V x 0.05 this chain delivered before PentodeStage became volt-true.
        /// @see modules/nodes/hv4/README.md, "Level staging is gone"
        constexpr float K_TRANSFORMER_FULL_CLIP_UNITS = 2.222222f;

        /// @brief What drives the inverter's grid, and its grid leak, in ohms.
        constexpr float K_INVERTER_SOURCE_OHMS = 10000.0f, K_INVERTER_GRID_LEAK_OHMS = 1000000.0f;

        // Section 5 establishes none of the five figures below; they are the corpus's stand-ins.
        constexpr OutputTransformerComponents K_OUTPUT_TRANSFORMER{60.0f, 8000.0f, 0.3f};
        constexpr SupplySag K_SUPPLY{0.3f, 0.05f};

        // Sections 5 and 6: Presence centres at about 4 kHz (S2); its 9 dB depth is a choice.
        constexpr PresenceControl K_PRESENCE{Control::K_PRESENCE, 4000.0f, 9.0f};

        // Sections 5 and 6: Deep centres at 80 Hz (S2); its 10 dB first-order shelf is a choice.
        constexpr DeepControl K_DEEP{Control::K_DEEP, 80.0f, 10.0f};
    } // namespace

    OpenLoopPowerComponents power_amplifier_parts()
    {
        // Section 5 sets nothing past the send jack, so the pair is the corpus's 82 kOhm one.
        return {drawn_inverter(K_TRIODE12_AX7_INVERTER82K_PLATE, K_INVERTER_SOURCE_OHMS,
                               K_INVERTER_GRID_LEAK_OHMS),
                std::nullopt,
                K_HV4_POWER_EL34,
                PowerTubeKind::EL34,
                0.0f,
                transformer_units_per_plate_volt(K_HV4_POWER_EL34, K_TRANSFORMER_FULL_CLIP_UNITS),
                K_OUTPUT_TRANSFORMER,
                K_SUPPLY};
    }

    MasterSectionComponents fitted_master_section(PartBench& bench)
    {
        const PartGroup feedback(bench, "Power amp feedback");
        PresenceControl presence = K_PRESENCE;
        presence.corner_hz = feedback.figure("presence_corner", "Presence corner",
                                             PartKind::Frequency, presence.corner_hz);
        DeepControl deep = K_DEEP;
        deep.corner_hz =
            feedback.figure("deep_corner", "Deep corner", PartKind::Frequency, deep.corner_hz);
        return {Control::K_MASTER, presence, deep};
    }
} // namespace SushiDSP::Hv4Parts
