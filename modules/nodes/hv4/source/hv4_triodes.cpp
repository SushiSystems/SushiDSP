/**************************************************************************/
/* hv4_triodes.cpp                                                        */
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
 * @file hv4_triodes.cpp
 * @brief Holds the figures of the HV-4's four measured triodes.
 * @author Mustafa Garip
 */

#include "hv4_triodes.hpp"

#include <string>

#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        // Each "Section" below is one of the HV-4 dossier's; see modules/nodes/hv4/README.md.

        /// @brief The plate resistor all four tubes carry.
        constexpr double K_PLATE_OHMS = 120000.0;

        /// @brief V1a, sections 3.1 and 6: 2.2 kOhm bypassed by 47 uF, x56.8 into the 470 kOhm the
        /// channel-3 leg presents. The plate rests at 255.3 V and reaches 111.133 V at Vgk = 0. No
        /// stopper is drawn and 10 kOhm stands in.
        constexpr DrawnTriode K_V1A{{K_SUPPLY_VOLTS, K_PLATE_OHMS, 2200.0, 0.0},
                                    0.0,
                                    true,
                                    10000.0f,
                                    1000000.0f,
                                    -2.05f,
                                    56.8f,
                                    PlateSwing{111.700f, 144.167f}};

        /// @brief V2a, section 3.3: R21 47 kOhm, R22 3.3 MOhm, 680 ohms, x67.2 into the 500 kOhm
        /// behind its coupling capacitor. The plate rests at 186.2 V and reaches 110.343 V at
        /// Vgk = 0.
        constexpr DrawnTriode K_V2A{{K_SUPPLY_VOLTS, K_PLATE_OHMS, 680.0, 0.0},
                                    0.0,
                                    true,
                                    47000.0f,
                                    3300000.0f,
                                    -1.02f,
                                    67.2f,
                                    PlateSwing{180.800f, 75.857f}};

        /// @brief V3a, section 3.4: R26 470 kOhm, 680 ohms, x71.4 unloaded into its follower. It
        /// rests where V2a does.
        constexpr DrawnTriode K_V3A{{K_SUPPLY_VOLTS, K_PLATE_OHMS, 680.0, 0.0},
                                    0.0,
                                    true,
                                    470000.0f,
                                    500000.0f,
                                    -1.02f,
                                    71.4f,
                                    PlateSwing{180.800f, 75.857f}};

        /// @brief V4a, sections 2 and 6: 640 ohms without a capacitor. The mix node is its grid and
        /// sets both resistances there. The plate rests at 183.0 V and reaches 110.312 V at
        /// Vgk = 0, read at the idle cathode voltage.
        constexpr DrawnTriode K_V4A{{K_SUPPLY_VOLTS, K_PLATE_OHMS, 640.0, 0.0},
                                    0.0,
                                    false,
                                    44923.0f,
                                    48100.0f,
                                    -0.98f,
                                    28.7f,
                                    PlateSwing{184.000f, 72.688f}};

        /// @brief V1a's plate: 120 kOhm beside the tube's 54.6 kOhm, and x61.4 unloaded.
        constexpr PlateSource K_V1A_PLATE{37530.0, 61.4f / 56.8f};

        /// @brief The capacitors across V2a's and V3a's cathode resistors.
        constexpr double K_V2A_CATHODE_FARADS = 1.0e-6, K_V3A_CATHODE_FARADS = 2.2e-6;

        /// @brief Fits the tube and moves its cathode corners by what the law gives: both with the
        /// capacitor and its resistor, and the pole with what the cathode takes back as well.
        GridStage fitted_grid_stage(PartBench& bench, const std::string& group,
                                    const DrawnTriode& drawn, double cathode_farads, double zero_hz,
                                    double pole_hz)
        {
            const PartGroup fit(bench, group);
            GridStage stage{fitted(bench, group, drawn), {}};
            stage.triode.source_ohms = static_cast<float>(
                fit.resistor("grid_stopper", "Grid stopper", stage.triode.source_ohms));

            const double farads =
                fit.capacitor("cathode_capacitor", "Cathode capacitor", cathode_farads);
            const double slower =
                farads / cathode_farads *
                (stage.triode.circuit.cathode_resistor_ohms / drawn.circuit.cathode_resistor_ohms);
            const double deeper = cathode_degeneration(stage.triode) / cathode_degeneration(drawn);
            stage.corners = {zero_hz / slower, pole_hz * deeper / slower};
            return stage;
        }
    } // namespace

    DrawnTriode fitted_v1a(PartBench& bench)
    {
        DrawnTriode v1a = fitted(bench, "V1A", K_V1A);
        v1a.grid_leak_ohms = static_cast<float>(
            PartGroup(bench, "V1A").resistor("grid_leak", "Grid leak", v1a.grid_leak_ohms));
        return v1a;
    }

    DrawnTriode fitted_v4a(PartBench& bench)
    {
        return fitted(bench, "V4A", K_V4A);
    }

    GridStage fitted_v2a(PartBench& bench, double zero_hz, double pole_hz)
    {
        GridStage v2a =
            fitted_grid_stage(bench, "V2A", K_V2A, K_V2A_CATHODE_FARADS, zero_hz, pole_hz);
        v2a.triode.grid_leak_ohms = static_cast<float>(
            PartGroup(bench, "V2A").resistor("grid_leak", "Grid leak", v2a.triode.grid_leak_ohms));
        return v2a;
    }

    GridStage fitted_v3a(PartBench& bench, double zero_hz, double pole_hz)
    {
        return fitted_grid_stage(bench, "V3A", K_V3A, K_V3A_CATHODE_FARADS, zero_hz, pole_hz);
    }

    PlateSource fitted_v1a_plate(PartBench& bench)
    {
        // The load costs the gain in proportion to the impedance it is driven through.
        const double change = plate_impedance_ohms(fitted_v1a(bench)) / plate_impedance_ohms(K_V1A);
        return {K_V1A_PLATE.impedance_ohms * change,
                1.0f + (K_V1A_PLATE.open_circuit - 1.0f) * static_cast<float>(change)};
    }
} // namespace SushiDSP::Hv4Parts
