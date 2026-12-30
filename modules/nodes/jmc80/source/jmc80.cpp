/**************************************************************************/
/* jmc80.cpp                                                              */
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
 * @file jmc80.cpp
 * @brief Implements the JMC 80's circuit and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/jmc80/jmc80.hpp>

#include <utility>
#include <vector>

#include "jmc80_high_input.hpp"
#include "jmc80_low_input.hpp"
#include "jmc80_parameters.hpp"
#include "jmc80_power.hpp"
#include "jmc80_whole_preamp.hpp"

namespace SushiDSP
{
    namespace
    {
        using Jmc80Parts::Control;

        static_assert(Jmc80Circuit::K_PARAMETER_COUNT == Control::K_COUNT &&
                          Jmc80Circuit::K_INPUT_TRIM == Control::K_INPUT_TRIM &&
                          Jmc80Circuit::K_OUTPUT == Control::K_OUTPUT,
                      "the circuit and its panel must number the same controls");

        /// @brief The gain that brings the default panel to the library's reference level.
        /// @see modules/nodes/jmc80/README.md, "Calibration"
        constexpr float K_OUTPUT_UNITY_GAIN = 0.2500494f;

        /// @brief The bright cap's corner and its slope.
        constexpr double K_BRIGHT_CAP_HZ = 60.0, K_BRIGHT_CAP_Q = 0.707;

        /// @brief Returns the parts outside the oversampled region.
        HostRateStages host_rate_stages(double sample_rate)
        {
            HostRateStages stages;
            stages.input_filter.emplace();
            stages.input_filter->set_high_pass(sample_rate, K_BRIGHT_CAP_HZ, K_BRIGHT_CAP_Q);
            stages.master_section =
                std::make_unique<MasterSection>(sample_rate, Jmc80Parts::master_section_parts());
            return stages;
        }
    } // namespace

    Jmc80Circuit::Jmc80Circuit(float grid_bias_mismatch_volts)
        : grid_bias_mismatch_volts_(grid_bias_mismatch_volts)
    {
    }

    const std::array<ParameterDescriptor, Jmc80Circuit::K_PARAMETER_COUNT>&
    Jmc80Circuit::descriptors()
    {
        return Jmc80Parts::descriptors();
    }

    std::unique_ptr<OpenLoopAmplifierChain> Jmc80Circuit::make_chain(const PrepareInfo& info,
                                                                     AmplifierBench& bench) const
    {
        std::vector<std::unique_ptr<PanelStage>> inputs = bench.whole_preamp();
        if (inputs.empty())
        {
            // The jacks stand in the order of the input selector.
            inputs.push_back(
                std::make_unique<Jmc80Parts::WholePreamp<Jmc80Parts::HighInput>>(bench));
            inputs.push_back(
                std::make_unique<Jmc80Parts::WholePreamp<Jmc80Parts::LowInput>>(bench));
        }
        OpenLoopPowerAmplifier power_amplifier =
            bench.power_amplifier(Jmc80Parts::power_amplifier_parts(grid_bias_mismatch_volts_));
        return std::make_unique<Chain>(info.max_block, bench.selector(std::move(inputs)),
                                       bench.selector({}), std::move(power_amplifier),
                                       K_LOOP_FULL_SCALE_VOLTS, bench.inserts(),
                                       host_rate_stages(info.sample_rate));
    }

    void Jmc80Circuit::render(Chain& chain, const float* panel, std::uint32_t first_frame,
                              std::uint32_t frames, const Chain::Halves& halves) const
    {
        const PanelValues values(panel);
        chain.render(values.choice(Control::K_INPUT), values, {}, first_frame, frames, halves);
    }

    float Jmc80Circuit::output_unity_gain() const
    {
        return K_OUTPUT_UNITY_GAIN;
    }

    const char* Jmc80Circuit::type_id() const
    {
        return jmc80_descriptor().id;
    }

    namespace
    {
        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_jmc80(const PrepareInfo&)
        {
            return std::make_unique<Jmc80>();
        }
    } // namespace

    const NodeDescriptor& jmc80_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.jmc80",
                                               "JMC 80",
                                               Jmc80::parameters().descriptors(),
                                               Jmc80::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_jmc80};
        return descriptor;
    }
} // namespace SushiDSP
