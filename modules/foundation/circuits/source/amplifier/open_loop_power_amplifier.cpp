/**************************************************************************/
/* open_loop_power_amplifier.cpp                                          */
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
 * @file open_loop_power_amplifier.cpp
 * @brief Implements the power amplifier without its global feedback.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>

#include <SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp>

namespace SushiDSP
{
    OpenLoopPowerAmplifier::OpenLoopPowerAmplifier(double sample_rate,
                                                   const OpenLoopPowerComponents& components)
        : inverter_degeneration_(components.inverter.input_degeneration),
          inverter_(make_triode_stage(components.inverter.triode)), first_half_(components.tubes),
          second_half_(components.tubes),
          grid_bias_mismatch_volts_(components.grid_bias_mismatch_volts),
          to_transformer_(components.transformer_units_per_plate_volt),
          transformer_(sample_rate, components.transformer.low_rolloff_hz,
                       components.transformer.leakage_hz, components.transformer.saturation_drive),
          sag_(sample_rate, components.supply.amount, components.supply.recovery_seconds),
          supply_level_(components.supply.level)
    {
        if (components.inverter_source_ohms)
        {
            const DrawnTriode& triode = components.inverter.triode;
            inverter_low_pass_.emplace();
            inverter_low_pass_->set_one_pole_low_pass(
                sample_rate, miller_capacitance_of(triode.circuit.tube)
                                 .corner_hz(triode.gain, *components.inverter_source_ohms));
        }
    }

    void OpenLoopPowerAmplifier::apply(const Settings&)
    {
    }

    void OpenLoopPowerAmplifier::process(float* samples, std::uint32_t count)
    {
        for (std::uint32_t i = 0; i < count; ++i)
        {
            float grid = samples[i] / inverter_degeneration_;
            if (inverter_low_pass_)
            {
                grid = inverter_low_pass_->process_sample(grid);
            }
            const float plate = inverter_.process_sample(grid);
            const float first = first_half_.process_sample(plate);
            const float second = second_half_.process_sample(-plate - grid_bias_mismatch_volts_);
            const float primary = (first - second) * to_transformer_;
            samples[i] = sag_.process_sample(transformer_.process_sample(primary)) * supply_level_;
        }
    }

    void OpenLoopPowerAmplifier::reset()
    {
        if (inverter_low_pass_)
        {
            inverter_low_pass_->reset();
        }
        inverter_.reset();
        first_half_.reset();
        second_half_.reset();
        transformer_.reset();
        sag_.reset();
    }
} // namespace SushiDSP
