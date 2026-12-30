/**************************************************************************/
/* open_loop_power_amplifier.hpp                                          */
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
 * @file open_loop_power_amplifier.hpp
 * @brief Declares a power amplifier modelled without its global feedback.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstdint>
#include <optional>

#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>
#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/models/power_tube_kind.hpp>
#include <SushiDSP/foundation/circuits/stages/output_transformer_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/pentode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/power_supply_sag_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP
{
    /// @brief Every part of a power amplifier whose inverter is one triode.
    struct OpenLoopPowerComponents
    {
            DrawnInverter inverter;                     ///< The phase inverter.
            std::optional<double> inverter_source_ohms; ///< What the inverter's grid capacitance
                                                        ///< is driven through; none leaves it out.
            PowerTubePreset tubes;                      ///< The tubes of both halves.
            PowerTubeKind kind;                         ///< What the tubes are.
            float grid_bias_mismatch_volts;             ///< How much colder the second half rests.
            float transformer_units_per_plate_volt; ///< The scale from the plates to the core.
            OutputTransformerComponents transformer; ///< The output transformer.
            SupplySag supply;                        ///< The supply.
    };

    /// @brief Returns the scale that brings both plates' full travel to a level at the transformer.
    [[nodiscard]] constexpr float transformer_units_per_plate_volt(const PowerTubePreset& tubes,
                                                                   float full_clip_units)
    {
        return full_clip_units / (tubes.plate_swing.headroom_to_supply_volts +
                                  tubes.plate_swing.headroom_to_bottom_volts);
    }

    /// @brief A phase inverter, one push-pull pair, an output transformer and the supply that sags
    /// under them. The controls of the feedback stand outside it, in a MasterSection.
    class OpenLoopPowerAmplifier
    {
        public:
            /// @brief The panel moves nothing in here.
            struct Settings
            {
            };

            /// @brief Builds every stage. Control thread only.
            /// @param sample_rate The rate process() renders at, in hertz.
            OpenLoopPowerAmplifier(double sample_rate, const OpenLoopPowerComponents& components);

            /// @brief Moves nothing.
            void apply(const Settings& settings);

            /// @brief Renders samples in place, from volts at the inverter's grid to the
            /// transformer's units.
            void process(float* samples, std::uint32_t count);

            /// @brief Returns every stage to rest.
            void reset();

        private:
            /// @brief The pole of the inverter's grid capacitance, where the model has one.
            std::optional<Biquad> inverter_low_pass_;

            /// @brief What the inverter's shared cathode divides its input by.
            float inverter_degeneration_;

            /// @brief The phase inverter.
            TriodeStage inverter_;

            /// @brief The two halves of the output pair.
            PentodeStage first_half_, second_half_;

            /// @brief How much colder the second half rests, in volts at its grid.
            float grid_bias_mismatch_volts_;

            /// @brief The scale from the plates to the core.
            float to_transformer_;

            /// @brief The output transformer.
            OutputTransformerStage transformer_;

            /// @brief The supply.
            PowerSupplySagStage sag_;

            /// @brief The output's scale under the supply.
            float supply_level_;
    };
} // namespace SushiDSP
