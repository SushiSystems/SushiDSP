/**************************************************************************/
/* jmc80_output_stages.hpp                                                */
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
 * @file jmc80_output_stages.hpp
 * @brief Declares the JMC 80's V1b, tone stack and V2a.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/jmc80/README.md
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/knob_tracker.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/nodes/jmc80/jmc_tone_stack.hpp>

namespace SushiDSP::Jmc80Parts
{
    /// @brief The preamplifier from V1b's grid to V2a's plate, where the effects loop is cut.
    class OutputStages
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit OutputStages(AmplifierBench& bench);

            /// @brief Moves the three tone knobs.
            void apply_knobs(const PanelValues& panel);

            /// @brief Renders samples in place, in volts.
            void process(float* samples, std::uint32_t count);

            /// @brief Returns every tube and capacitor to rest.
            void reset();

        private:
            /// @brief V1b, the cold clipper.
            TriodeStage v1b_;

            /// @brief The tone stack.
            JmcToneStack tone_stack_;

            /// @brief The positions the tone stack stands at.
            KnobTracker bass_knob_, middle_knob_, treble_knob_;

            /// @brief V2a's input capacitance.
            Biquad v2a_grid_miller_;

            /// @brief V2a.
            TriodeStage v2a_;
    };
} // namespace SushiDSP::Jmc80Parts
