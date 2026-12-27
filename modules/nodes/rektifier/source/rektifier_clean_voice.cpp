/**************************************************************************/
/* rektifier_clean_voice.cpp                                              */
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
 * @file rektifier_clean_voice.cpp
 * @brief Implements channel 1 of the Rektifier from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rektifier_clean_voice.hpp"

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

#include "rektifier_parameters.hpp"
#include "rektifier_supplies.hpp"

namespace SushiDSP::Rektifiers
{
    namespace
    {
        /// @brief The pots of the network behind V1b.
        struct MasterPots
        {
                static constexpr std::size_t K_PRESENCE = 0; ///< The presence rheostat.
                static constexpr std::size_t K_MASTER = 1;   ///< The master pot.
        };

        /// @brief V2a: 100 kOhm from D, 1.8 kOhm, with channel 1's 15 uF beside the shared bypass.
        constexpr BiasedTriodeComponents K_V2A{
            {Supply::K_D, 100000.0, 1800.0, 0.0}, {15.0e-6, 0.0}, 100000.0, 1000000.0};

        /// @brief V1b: 100 kOhm from D over a bare 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V1B{
            {Supply::K_D, 100000.0, 1500.0, 0.0}, {}, 300000.0, 288000.0};

        /// @brief Returns the stack, whose treble capacitor gains 2 nF when pushed.
        LoadedToneStackComponents tone_stack_parts(CleanMode mode, const BiasedTriodeStage& source,
                                                   const BiasedTriodeStage& load)
        {
            LoadedToneStackComponents parts{};
            parts.source = source.output_impedance();
            parts.source_shunt_farads = 1.0e-9;
            parts.treble_farads = mode == CleanMode::Pushed ? 2250.0e-12 : 250.0e-12;
            parts.slope_ohms = 150000.0;
            parts.bass_farads = 0.1e-6;
            parts.middle_farads = 0.047e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.bass_pot_ohms = 250000.0;
            parts.middle_pot_ohms = 25000.0;
            parts.middle_feed = MiddleFeed::TrackTop;
            parts.volume_pot_ohms = 1000000.0;
            parts.bright_farads = 120.0e-12;
            parts.grid_farads = load.input_capacitance_farads() + 20.0e-12;
            return parts;
        }

        /// @brief Returns the divider before V1b, whose bypass gains 2 nF when pushed.
        CoupledDividerComponents divider_parts(CleanMode mode, const BiasedTriodeStage& source,
                                               const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 3300000.0;
            parts.series_farads = mode == CleanMode::Pushed ? 2039.0e-12 : 39.0e-12;
            parts.shunt_ohms = 330000.0;
            parts.shunt_farads = 47.0e-12;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Lays out what V1b drives: 220 kOhm, the pushed mode's pad, the presence leg, the
        /// 250 pF shunt and the master with the phase inverter on its wiper.
        LinearNetwork<5>::Netlist master_netlist(PartBench& bench, CleanMode mode,
                                                 const BiasedTriodeStage& source)
        {
            constexpr std::size_t K_SOURCE = 1, K_PLATE = 2, K_COUPLED = 3, K_PAD = 4;
            constexpr std::size_t K_PAD_LEG = 5, K_TOP = 6, K_PRESENCE = 7, K_WIPER = 8;
            const bool pushed = mode == CleanMode::Pushed;
            const PartGroup fit(bench, "Channel 1 master");

            LinearNetwork<5>::Netlist netlist;
            netlist.node_count = K_WIPER;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.resistor(K_SOURCE, K_PLATE, source.output_impedance().ohms);
            netlist.capacitor(K_PLATE, K_COUPLED,
                              fit.capacitor("coupling_capacitor", "Coupling capacitor", 0.047e-6));
            netlist.resistor(K_COUPLED, K_PAD,
                             fit.resistor("series_resistor", "Series resistor", 220000.0));
            netlist.resistor(K_PAD, K_TOP,
                             present_series_ohms(fit.resistor("pad_resistor", "Pushed mode's pad",
                                                              pushed ? 1500000.0 : 0.0)));
            netlist.resistor(K_PAD, K_PAD_LEG,
                             fit.resistor("treble_resistor", "Resistor beside the pad", 330000.0));
            netlist.capacitor(
                K_PAD_LEG, K_TOP,
                fit.capacitor("treble_capacitor", "Capacitor beside the pad", 47.0e-12));
            netlist.capacitor(K_TOP, K_PRESENCE,
                              fit.capacitor("presence_capacitor", "Presence capacitor", 2.0e-9));
            netlist.potentiometer(K_PRESENCE, 0, 0,
                                  fit.pot("presence_pot", "Presence pot", 250000.0));
            netlist.capacitor(K_TOP, 0,
                              fit.capacitor("shunt_capacitor", "Capacitor to ground", 250.0e-12));
            netlist.potentiometer(K_TOP, K_WIPER, 0, fit.pot("pot", "Pot", 1000000.0));
            netlist.resistor(K_WIPER, 0, K_INVERTER_GRID_LEAK_OHMS);
            netlist.capacitor(K_WIPER, 0, K_INVERTER_GRID_FARADS);
            netlist.output(K_WIPER, 0);
            return netlist;
        }

        /// @brief Returns the index of one of channel 1's controls.
        constexpr std::size_t control(std::size_t index)
        {
            return Control::of_channel(0, index);
        }
    } // namespace

    CleanVoice::CleanVoice(AmplifierBench& bench, CleanMode mode)
        : v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A)),
          v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          v1b_(bench.build<BiasedTriodeStage>("V1B", K_V1B)),
          tone_stack_(bench.build<LoadedToneStack>("Channel 1 tone stack",
                                                   tone_stack_parts(mode, v1a_, v2a_))),
          divider_(bench.build<CoupledDivider>("Into V1B", divider_parts(mode, v2a_, v1b_))),
          master_(bench.sample_rate(), master_netlist(bench.parts(), mode, v1b_))
    {
    }

    std::uint32_t CleanVoice::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void CleanVoice::apply_switches(const PanelValues&)
    {
    }

    void CleanVoice::apply_knobs(const PanelValues& panel)
    {
        ToneStackPositions positions{};
        positions.treble = audio_taper_position(panel[control(ChannelControl::K_TREBLE)]);
        positions.middle = audio_taper_position(panel[control(ChannelControl::K_MIDDLE)]);
        positions.bass = audio_taper_position(panel[control(ChannelControl::K_BASS)]);
        positions.volume = audio_taper_position(panel[control(ChannelControl::K_GAIN)]);
        tone_stack_.set_positions(positions);

        master_.set_potentiometer(MasterPots::K_PRESENCE,
                                  panel[control(ChannelControl::K_PRESENCE)]);
        master_.set_potentiometer(
            MasterPots::K_MASTER,
            1.0 - audio_taper_position(panel[control(ChannelControl::K_MASTER)]));
        master_.update();
    }

    void CleanVoice::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = tone_stack_.process_sample(v1a_.process_sample(input[i]));
            const float second = divider_.process_sample(v2a_.process_sample(first));
            output[i] = master_.process_sample(v1b_.process_sample(second));
        }
    }

    void CleanVoice::reset()
    {
        v1a_.reset();
        v2a_.reset();
        v1b_.reset();
        tone_stack_.reset();
        divider_.reset();
        master_.reset();
    }

    void CleanVoice::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v1a_.take_newton_tally(into);
        v2a_.take_newton_tally(into);
        v1b_.take_newton_tally(into);
    }
} // namespace SushiDSP::Rektifiers
