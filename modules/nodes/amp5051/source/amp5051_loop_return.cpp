/**************************************************************************/
/* amp5051_loop_return.cpp                                                */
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
 * @file amp5051_loop_return.cpp
 * @brief Implements the stage behind the 5051's effects loop from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_loop_return.hpp"

#include "amp5051_supplies.hpp"

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        /// @brief V3A: 68 kOhm over 3.3 kOhm and 4.7 nF.
        constexpr BiasedTriodeComponents K_V3A{
            {K_SUPPLY_VOLTS, 68000.0, 3300.0, 0.0}, {4.7e-9, 0.0}, 10000.0, 690000.0};

        /// @brief The corner of 47 nF into V3A's 1 MOhm.
        constexpr double K_COUPLING_HZ = 3.39;

        /// @brief Returns 22 nF and 100 kOhm into the inverter's 1 MOhm.
        CoupledDividerComponents inverter_input_parts(const BiasedTriodeStage& source)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.022e-6;
            parts.shunt_ohms = 1000000.0;
            parts.stopper_ohms = 100000.0;
            parts.grid_farads = 70.0e-12;
            return parts;
        }
    } // namespace

    LoopReturn::LoopReturn(AmplifierBench& bench)
        : v3a_(bench.build<BiasedTriodeStage>("V3A", K_V3A)),
          inverter_input_(
              bench.build<CoupledDivider>("Into the phase inverter", inverter_input_parts(v3a_)))
    {
        coupling_.set_first_order_high_pass(bench.sample_rate(), K_COUPLING_HZ);
    }

    std::uint32_t LoopReturn::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void LoopReturn::apply_switches(const PanelValues&)
    {
    }

    void LoopReturn::apply_knobs(const PanelValues&)
    {
    }

    void LoopReturn::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] = inverter_input_.process_sample(
                v3a_.process_sample(coupling_.process_sample(input[i])));
        }
    }

    void LoopReturn::reset()
    {
        coupling_.reset();
        v3a_.reset();
        inverter_input_.reset();
    }

    void LoopReturn::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v3a_.take_newton_tally(into);
    }
} // namespace SushiDSP::Amp5051Parts
