/**************************************************************************/
/* power_amplifier.hpp                                                    */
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
 * @file power_amplifier.hpp
 * @brief Declares a push-pull tube power amplifier from its phase inverter to its speaker tap.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/circuits/models/power_tube_kind.hpp>
#include <SushiDSP/foundation/circuits/speaker_feedback_loop.hpp>
#include <SushiDSP/foundation/circuits/stages/long_tailed_pair.hpp>
#include <SushiDSP/foundation/circuits/stages/long_tailed_pair_circuit.hpp>
#include <SushiDSP/foundation/circuits/stages/output_transformer_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/pentode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/power_supply_sag_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/newton_raphson_solver.hpp>

namespace SushiDSP
{
    /// @brief How far a supply falls under load and how fast it returns.
    struct SupplySag
    {
            float amount;           ///< The gain lost per unit of output.
            float recovery_seconds; ///< The time constant the supply follows the output with.
            float level = 1.0f;     ///< The idle supply over the one the tubes are biased at.
    };

    /// @brief The output transformer's corners and how hard its core is driven.
    struct OutputTransformerComponents
    {
            float low_rolloff_hz;   ///< The primary inductance's corner.
            float leakage_hz;       ///< The leakage inductance's corner.
            float saturation_drive; ///< The drive into the core's tanh.
    };

    /// @brief One push-pull pair and how much of the output it carries.
    struct TubePair
    {
            PowerTubePreset tubes; ///< The tubes of both halves.
            float output_share;    ///< The pair's part of K_FULL_CLIP_UNITS at full travel.
            PowerTubeKind kind;    ///< What the tubes are.
            const char* place;     ///< The sockets' name; the same tubes at two settings share it.
    };

    /// @brief Every part of a power amplifier.
    struct PowerAmplifierComponents
    {
            LongTailedPairCircuit inverter;          ///< The phase inverter.
            std::vector<TubePair> tube_pairs;        ///< The push-pull pairs, 16 at most.
            OutputTransformerComponents transformer; ///< The output transformer.
            std::vector<SupplySag> supplies;         ///< The rectifiers a switch chooses between.
            SpeakerImpedance speaker;                ///< The loudspeaker on the tap.
            double forward_gain;                     ///< Tap volts per volt at the inverter.
    };

    /// @brief Where the panel has the power amplifier's controls.
    struct PowerAmplifierSettings
    {
            FeedbackDivider feedback;    ///< The feedback divider with the presence applied.
            bool feedback_closed = true; ///< Whether the global feedback is connected.
            double inverter_low_pass_hz = 19000.0; ///< The inverter's plate capacitors' corner.
            std::size_t supply = 0;                ///< The rectifier in circuit.
            std::uint32_t halves = ~0u; ///< Two bits per pair, plate a's below plate b's, set
                                        ///< while the half runs.
    };

    /// @brief A power amplifier: the speaker's response inside its feedback loop, the long-tailed
    /// pair, the push-pull pairs into one transformer, and the supply that sags under them.
    class PowerAmplifier
    {
        public:
            /// @brief Builds every stage. Control thread only.
            /// @param sample_rate The rate process() renders at, in hertz.
            /// @pre At least one tube pair and one supply.
            PowerAmplifier(double sample_rate, const PowerAmplifierComponents& components);

            /// @brief Moves the controls. Audio-thread safe.
            void apply(const PowerAmplifierSettings& settings);

            /// @brief Renders samples in place, from volts at the inverter's grid to the
            /// transformer's units, where both plates' full travel is K_FULL_CLIP_UNITS.
            void process(float* samples, std::uint32_t count);

            /// @brief Returns every stage to rest.
            void reset();

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept;

            /// @brief The transformer's input at both plates' full travel, the unit every amplifier
            /// of the library drives its transformer in.
            static constexpr float K_FULL_CLIP_UNITS = 2.083333f;

        private:
            /// @brief One push-pull pair and the scale that brings its plates to the transformer.
            struct Pair
            {
                    PentodeStage a;       ///< The tubes on the inverter's plate a.
                    PentodeStage b;       ///< The tubes on the inverter's plate b.
                    float to_transformer; ///< Transformer units per plate volt.
            };

            /// @brief The rate every stage runs at.
            double sample_rate_;

            /// @brief The parts the controls choose between.
            PowerAmplifierComponents components_;

            /// @brief The rectifier in circuit.
            std::size_t supply_ = 0;

            /// @brief The tube halves that run, as PowerAmplifierSettings counts them.
            std::uint32_t halves_ = ~0u;

            /// @brief The speaker's response and the global feedback.
            SpeakerFeedbackLoop loop_;

            /// @brief The roll-off of the inverter's plate capacitors.
            Biquad inverter_low_pass_;

            /// @brief The corner the roll-off was last derived for.
            double applied_low_pass_hz_ = 0.0;

            /// @brief The phase inverter.
            LongTailedPair inverter_;

            /// @brief The push-pull pairs.
            std::vector<Pair> pairs_;

            /// @brief The output transformer.
            OutputTransformerStage transformer_;

            /// @brief The supply in circuit.
            PowerSupplySagStage sag_;

            /// @brief The output's scale under the supply in circuit.
            float supply_level_;
    };
} // namespace SushiDSP
