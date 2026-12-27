/**************************************************************************/
/* hv4_lead_stage.cpp                                                     */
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
 * @file hv4_lead_stage.cpp
 * @brief Implements V2a and its interstage from the HV-4 dossier.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_lead_stage.hpp"

#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        /// @brief C18 behind V2a, and its corner into V2a's 30.8 kOhm plate impedance plus the
        /// 500 kOhm shunt; section 6 of the dossier.
        constexpr double K_COUPLING_FARADS = 4.7e-9, K_COUPLING_HIGH_PASS_HZ = 63.8;
    } // namespace

    LeadStage::LeadStage(AmplifierBench& bench, const GridStage& v2a, double grid_source_ohms)
        : grid_(bench.sample_rate(), v2a.corners, grid_source_ohms,
                grid_capacitance_farads(v2a.triode)),
          v2a_(make_triode_stage(v2a.triode))
    {
        const PartGroup fit(bench.parts(), "V2A");
        const double farads =
            fit.capacitor("output_capacitor", "Output capacitor", K_COUPLING_FARADS);
        coupling_.set_first_order_high_pass(bench.sample_rate(),
                                            K_COUPLING_HIGH_PASS_HZ / (farads / K_COUPLING_FARADS));
    }

    float LeadStage::process_sample(float input)
    {
        return coupling_.process_sample(v2a_.process_sample(grid_.process_sample(input))) *
               K_RELAY_NODE_DIVIDER;
    }

    void LeadStage::reset()
    {
        grid_.reset();
        v2a_.reset();
        coupling_.reset();
    }
} // namespace SushiDSP::Hv4Parts
