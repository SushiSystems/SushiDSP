/**************************************************************************/
/* amp5051_cascade.cpp                                                    */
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
 * @file amp5051_cascade.cpp
 * @brief Implements the 5051's shared gain stages from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_cascade.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>
#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

#include "amp5051_parameters.hpp"
#include "amp5051_supplies.hpp"

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        /// @brief V2A, the cold clipper: 100 kOhm over a bare 39 kOhm.
        constexpr BiasedTriodeComponents K_V2A{
            {K_SUPPLY_VOLTS, 100000.0, 39000.0, 0.0}, {}, 330000.0, 220000.0};

        /// @brief V2B: 220 kOhm over 1.82 kOhm and 1 uF.
        constexpr BiasedTriodeComponents K_V2B{
            {K_SUPPLY_VOLTS, 220000.0, 1820.0, 0.0}, {1.0e-6, 0.0}, 280000.0, 1100000.0};

        /// @brief V5B: 220 kOhm over a bare 2.2 kOhm.
        constexpr BiasedTriodeComponents K_V5B{
            {K_SUPPLY_VOLTS, 220000.0, 2200.0, 0.0}, {}, 91000.0, 1040000.0};

        /// @brief The 470 kOhm between V5A's plate and the tone stack, and the 33 kOhm across it.
        constexpr double K_TONE_SERIES_OHMS = 470000.0, K_TONE_SHUNT_OHMS = 33000.0;

        /// @brief V5A's plate resistance as the tone stack's divider sees it.
        constexpr double K_V5A_OUTPUT_OHMS = 5000.0;

        /// @brief What V5A's open-circuit plate leaves on the unloaded 33 kOhm.
        constexpr float K_TONE_FEED = static_cast<float>(
            K_TONE_SHUNT_OHMS / (K_V5A_OUTPUT_OHMS + K_TONE_SERIES_OHMS + K_TONE_SHUNT_OHMS));

        /// @brief The corners of C56 into V5A's 2 MOhm and of C58 into the tone stack's divider.
        constexpr double K_V5A_COUPLING_HZ = 3.45, K_TONE_COUPLING_HZ = 14.2;

        /// @brief The 1 MOhm V2B and V5B each drive the next stage through.
        constexpr double K_STAGE_SERIES_OHMS = 1000000.0;

        /// @brief Returns V1B: 100 kOhm over 1.82 kOhm, 1 uF, and the rhythm's 22 uF.
        BiasedTriodeComponents v1b_parts(CascadeRelay relay)
        {
            const double farads = relay == CascadeRelay::Rhythm ? 23.0e-6 : 1.0e-6;
            return {{K_SUPPLY_VOLTS, 100000.0, 1820.0, 0.0}, {farads, 0.0}, 670000.0, 1400000.0};
        }

        /// @brief Returns V5A inside its feedback: 1 MOhm in, to ground and from its plate.
        PlateFeedbackComponents v5a_parts(const BiasedTriodeStage& source)
        {
            return {{K_SUPPLY_VOLTS, 100000.0, 2200.0, K_TONE_SERIES_OHMS + 31000.0},
                    K_STAGE_SERIES_OHMS + source.output_impedance().ohms,
                    1000000.0,
                    1000000.0,
                    false};
        }

        /// @brief Returns the divider into V2A, with the 220 kOhm the rhythm relay adds.
        CoupledDividerComponents v2a_input_parts(CascadeRelay relay,
                                                 const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.022e-6;
            parts.series_ohms = 470000.0;
            parts.shunt_ohms = relay == CascadeRelay::Rhythm ? 180328.0 : 1000000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the 1 nF and 330 kOhm behind the cold clipper, and V2B's stopper.
        CoupledDividerComponents v2b_input_parts(const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.022e-6;
            parts.shunt_ohms = 330000.0;
            parts.shunt_farads = 1.0e-9;
            parts.stopper_ohms = 220000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the 1 MOhm and 100 kOhm between V2B and V5B.
        CoupledDividerComponents v5b_input_parts(const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance().behind(K_STAGE_SERIES_OHMS);
            parts.coupling_farads = 0.022e-6;
            parts.shunt_ohms = 100000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the tone stack behind its 33 kOhm, loaded by both channels' post pots.
        LoadedToneStackComponents tone_parts()
        {
            LoadedToneStackComponents parts{};
            parts.source = FirstOrderImpedance::resistor((1.0 - K_TONE_FEED) * K_TONE_SHUNT_OHMS);
            parts.source_shunt_farads = 0.01e-6;
            parts.source_shunt_series_ohms = 47000.0;
            parts.treble_farads = 570.0e-12;
            parts.slope_ohms = 47000.0;
            parts.bass_farads = 0.022e-6;
            parts.middle_farads = 0.022e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.bass_pot_ohms = 1000000.0;
            parts.middle_pot_ohms = 50000.0;
            parts.middle_shunt_ohms = 47000.0;
            parts.middle_feed = MiddleFeed::Wiper;
            parts.volume_pot_ohms = 1000000.0;
            parts.volume_shunt_ohms = 1000000.0;
            parts.grid_leak_ohms = 2200000.0;
            parts.grid_farads = 10.0e-12;
            return parts;
        }
    } // namespace

    Cascade::Cascade(AmplifierBench& bench, CascadeRelay relay)
        : v1b_(bench.build<BiasedTriodeStage>("V1B", v1b_parts(relay))),
          v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          v2b_(bench.build<BiasedTriodeStage>("V2B", K_V2B)),
          v5b_(bench.build<BiasedTriodeStage>("V5B", K_V5B)),
          v5a_(fitted(bench.parts(), "V5A", v5a_parts(v5b_))),
          v2a_input_(bench.build<CoupledDivider>("Into V2A", v2a_input_parts(relay, v1b_, v2a_))),
          v2b_input_(bench.build<CoupledDivider>("Into V2B", v2b_input_parts(v2a_, v2b_))),
          v5b_input_(bench.build<CoupledDivider>("Into V5B", v5b_input_parts(v2b_, v5b_))),
          tone_(bench.build<LoadedToneStack>("Tone stack", tone_parts()))
    {
        v5a_coupling_.set_first_order_high_pass(bench.sample_rate(), K_V5A_COUPLING_HZ);
        tone_coupling_.set_first_order_high_pass(bench.sample_rate(), K_TONE_COUPLING_HZ);
    }

    void Cascade::apply_knobs(const PanelValues& panel, double post_gain)
    {
        ToneStackPositions positions{};
        positions.treble = panel[Control::K_HIGH];
        positions.middle = panel[Control::K_MID];
        positions.bass = audio_taper_position(panel[Control::K_LOW]);
        positions.volume = post_gain;
        tone_.set_positions(positions);
    }

    float Cascade::process_sample(float grid_volts)
    {
        const float first = v2a_input_.process_sample(v1b_.process_sample(grid_volts));
        const float second = v2b_input_.process_sample(v2a_.process_sample(first));
        const float third = v5b_input_.process_sample(v2b_.process_sample(second));
        const float driver =
            v5a_.process_sample(v5a_coupling_.process_sample(v5b_.process_sample(third)));
        const float toned =
            tone_.process_sample(tone_coupling_.process_sample(driver) * K_TONE_FEED);
        return toned * static_cast<float>(K_TRIODE12_AX7_FOLLOWER.gain);
    }

    void Cascade::reset()
    {
        for (BiasedTriodeStage* stage : {&v1b_, &v2a_, &v2b_, &v5b_})
        {
            stage->reset();
        }
        v5a_.reset();
        for (CoupledDivider* divider : {&v2a_input_, &v2b_input_, &v5b_input_})
        {
            divider->reset();
        }
        v5a_coupling_.reset();
        tone_coupling_.reset();
        tone_.reset();
    }

    void Cascade::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v1b_, &v2a_, &v2b_, &v5b_})
        {
            stage->take_newton_tally(into);
        }
        v5a_.take_newton_tally(into);
    }
} // namespace SushiDSP::Amp5051Parts
