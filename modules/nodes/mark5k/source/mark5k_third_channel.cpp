/**************************************************************************/
/* mark5k_third_channel.cpp                                               */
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
 * @file mark5k_third_channel.cpp
 * @brief Implements channel 3 of the Mark VK from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark5k_third_channel.hpp"

#include "mark5k_supplies.hpp"

namespace SushiDSP::Mark5kParts
{
    namespace
    {
        constexpr std::size_t K_CHANNEL = 2;

        /// @brief The 120 pF from grid to cathode the lead stages carry.
        constexpr double K_GRID_CATHODE_FARADS = 120.0e-12;

        /// @brief V1A: 150 kOhm from E over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V1A{
            {Supply::K_E3, 150000.0, 1500.0, 0.0}, K_LEAN_BYPASS, K_GUITAR_SOURCE_OHMS, 68000.0};

        /// @brief V5A: 82 kOhm from C over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V5A{
            {Supply::K_C3, 82000.0, 1500.0, 0.0}, {2.2e-6, 0.0}, 200000.0, 283000.0};

        /// @brief V4B's cathode with the Bright switch open, and with its 0.22 uF.
        constexpr CathodeBypass K_V4B_BARE{}, K_V4B_BRIGHT{0.22e-6, 0.0};

        /// @brief V4B: 270 kOhm from C over 3.3 kOhm.
        constexpr BiasedTriodeComponents K_V4B{
            {Supply::K_C3, 270000.0, 3300.0, 0.0}, K_V4B_BRIGHT, 55000.0, 305000.0};

        /// @brief Returns the cathode capacitor V3A has in one mode.
        CathodeBypass v3a_bypass(ThirdMode mode)
        {
            return mode == ThirdMode::MarkTwo ? CathodeBypass{} : CathodeBypass{2.2e-6, 0.0};
        }

        /// @brief Returns V6A: 120 kOhm from C over 1 kOhm.
        BiasedTriodeComponents v6a_parts(ThirdMode mode)
        {
            const double farads = mode == ThirdMode::MarkTwo ? 4.4e-6 : 15.0e-6;
            return {{Supply::K_C3, 120000.0, 1000.0, 0.0}, {farads, 0.0}, 4300.0, 14000.0};
        }

        /// @brief Returns the tone stack, the 180 pF past its treble pot and the fixed divider.
        ToneNetworkComponents tone_parts(const BiasedTriodeStage& source,
                                         const BiasedTriodeStage& load)
        {
            ToneNetworkComponents parts;
            parts.source = source.output_impedance();
            parts.treble_farads = 1000.0e-12;
            parts.slope_ohms = 100000.0;
            parts.bass_farads = 0.1e-6;
            parts.middle_farads = 0.047e-6;
            parts.treble_pot_ohms = 200000.0;
            parts.bass_pot_ohms = 250000.0;
            parts.middle_pot_ohms = 10000.0;
            parts.series_ohms = 386000.0;
            parts.bypass_farads = 180.0e-12;
            parts.output_pot_ohms = 570000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the gain pot behind V1B's 100 kOhm and 680 kOhm.
        GainControlComponents gain_parts(const BiasedTriodeStage& source,
                                         const BiasedTriodeStage& load)
        {
            GainControlComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.coupled_shunt_ohms = 100000.0;
            parts.series_ohms = 680000.0;
            parts.potentiometer_ohms = 1000000.0;
            parts.grid_leak_ohms = 475000.0;
            parts.grid_farads = load.input_capacitance_farads() + K_GRID_CATHODE_FARADS;
            return parts;
        }

        /// @brief Returns the divider that brings V5A's plate down to V4B's grid.
        CoupledDividerComponents v4b_input_parts(const CathodeBypass& bypass,
                                                 const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.02e-6;
            parts.series_ohms = 270000.0;
            parts.shunt_ohms = 68000.0;
            parts.shunt_farads = 1.0e-9;
            parts.grid_farads = load.input_capacitance_farads(bypass, K_GRID_CATHODE_FARADS);
            return parts;
        }

        /// @brief Returns V4B's path to V3A's grid node: 680 kOhm, 100 kOhm and 547 pF to ground.
        CoupledDividerComponents lead_path_parts(const CathodeBypass& bypass,
                                                 const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance(bypass);
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 220000.0;
            parts.series_farads = 250.0e-12;
            parts.shunt_ohms = 84900.0; // With the 3.3 MOhm bridge beside them.
            parts.shunt_farads = 567.0e-12;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the bridge from V1B, loaded by the node and by V4B's path.
        CoupledDividerComponents bridge_parts(const BiasedTriodeStage& source,
                                              const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.coupled_shunt_ohms = 100000.0;
            parts.series_ohms = 3300000.0;
            parts.series_farads = 20.0e-12;
            parts.shunt_ohms = 65800.0;
            parts.shunt_farads = 797.0e-12;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the pad into V6A, folded into the one divider it amounts to.
        CoupledDividerComponents v6a_input_parts(ThirdMode mode, const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            const bool shorted = mode == ThirdMode::MarkFour;
            parts.shunt_ohms = shorted ? 998.0 : 937.0;
            parts.series_ohms = 83000.0 - parts.shunt_ohms;
            parts.grid_farads = load.input_capacitance_farads() + K_GRID_CATHODE_FARADS;
            return parts;
        }

        /// @brief Returns the shunt master behind V6A.
        MasterControlComponents master_parts(const BiasedTriodeStage& source)
        {
            MasterControlComponents parts;
            parts.wiring = MasterWiring::Rheostat;
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.pot_ohms = 100000.0;
            parts.load_ohms = K_EQUALIZER_INPUT_OHMS;
            parts.load_farads = K_EQUALIZER_INPUT_FARADS;
            return parts;
        }
    } // namespace

    ThirdChannel::ThirdChannel(AmplifierBench& bench, ThirdMode mode)
        : v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A)),
          v1b_(bench.build<BiasedTriodeStage>("V1B", v1b_parts(Supply::K_E3, K_FULL_BYPASS))),
          v5a_(bench.build<BiasedTriodeStage>("V5A", K_V5A)),
          v4b_(bench.build<BiasedTriodeStage>("V4B", K_V4B)),
          v3a_(bench.build<BiasedTriodeStage>("V3A",
                                              v3a_parts(Supply::K_C3, v3a_bypass(mode), 83000.0))),
          v6a_(bench.build<BiasedTriodeStage>("V6A", v6a_parts(mode))),
          tone_(bench.build<ToneNetwork>("Channel 3 tone stack", tone_parts(v1a_, v1b_))),
          gain_(bench.build<GainControl>("Channel 3 gain", gain_parts(v1b_, v5a_))),
          v4b_inputs_{
              bench.build<CoupledDivider>("Into V4B", v4b_input_parts(K_V4B_BARE, v5a_, v4b_)),
              bench.build<CoupledDivider>("Into V4B", v4b_input_parts(K_V4B_BRIGHT, v5a_, v4b_))},
          lead_paths_{
              bench.build<CoupledDivider>("Behind V4B", lead_path_parts(K_V4B_BARE, v4b_, v3a_)),
              bench.build<CoupledDivider>("Behind V4B", lead_path_parts(K_V4B_BRIGHT, v4b_, v3a_))},
          bridge_(bench.build<CoupledDivider>("Bridge", bridge_parts(v1b_, v3a_))),
          v6a_input_(bench.build<CoupledDivider>("Into V6A", v6a_input_parts(mode, v3a_, v6a_))),
          master_(bench.build<MasterControl>("Channel 3 master", master_parts(v6a_))),
          equalizer_(bench)
    {
    }

    std::uint32_t ThirdChannel::switch_positions(const PanelValues& panel) const
    {
        return (panel.is_on(Control::K_BRIGHT) ? 1u : 0u) |
               (panel.is_on(Control::of_channel(2, ChannelControl::K_EQUALIZER)) ? 2u : 0u);
    }

    void ThirdChannel::apply_switches(const PanelValues& panel)
    {
        bright_ = panel.is_on(Control::K_BRIGHT) ? 1 : 0;
        v4b_.set_bypass(bright_ != 0 ? K_V4B_BRIGHT : K_V4B_BARE);
    }

    void ThirdChannel::apply_knobs(const PanelValues& panel)
    {
        ToneStackPositions positions = tone_positions(panel, K_CHANNEL);
        positions.volume = 1.0;
        tone_.set_positions(positions);
        gain_.set_position(audio_control(panel, K_CHANNEL, ChannelControl::K_GAIN));
        master_.set_position(audio_control(panel, K_CHANNEL, ChannelControl::K_MASTER));
        equalizer_.apply(panel, 2);
    }

    void ThirdChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        CoupledDivider& v4b_input = v4b_inputs_[bright_];
        CoupledDivider& lead_path = lead_paths_[bright_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float rhythm =
                v1b_.process_sample(tone_.process_sample(v1a_.process_sample(input[i])));
            const float first = v5a_.process_sample(gain_.process_sample(rhythm));
            const float second = v4b_.process_sample(v4b_input.process_sample(first));
            const float mixed = lead_path.process_sample(second) + bridge_.process_sample(rhythm);
            const float third = v6a_input_.process_sample(v3a_.process_sample(mixed));
            output[i] =
                equalizer_.process_sample(master_.process_sample(v6a_.process_sample(third)));
        }
    }

    void ThirdChannel::reset()
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v1b_, &v5a_, &v4b_, &v3a_, &v6a_})
        {
            stage->reset();
        }
        tone_.reset();
        gain_.reset();
        for (CoupledDivider* divider : {&v4b_inputs_[0], &v4b_inputs_[1], &lead_paths_[0],
                                        &lead_paths_[1], &bridge_, &v6a_input_})
        {
            divider->reset();
        }
        master_.reset();
        equalizer_.reset();
    }

    void ThirdChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v1b_, &v5a_, &v4b_, &v3a_, &v6a_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::Mark5kParts
