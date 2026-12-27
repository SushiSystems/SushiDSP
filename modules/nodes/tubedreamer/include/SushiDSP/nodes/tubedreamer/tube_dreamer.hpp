/**************************************************************************/
/* tube_dreamer.hpp                                                       */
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
 * @file tube_dreamer.hpp
 * @brief Declares the Tube Dreamer overdrive pedal node and its descriptor.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/gear_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/program_slot.hpp>
#include <SushiDSP/foundation/core/calibration.hpp>
#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/bench_built_gear.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>
#include <SushiDSP/foundation/math/smoothed_parameter.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer_circuits.hpp>

namespace SushiDSP
{
    /// @brief The Tube Dreamer overdrive pedal: the td_clip and td_tone DK blocks cascaded
    /// inside one 4x-oversampled region, then output level. Exposes tube_dreamer_descriptor().
    class TubeDreamer : public AudioNode, public BenchBuiltGear
    {
        public:
            /// @brief Constructs the pedal at its default knob positions; prepare() builds the blocks.
            TubeDreamer();

            /// @brief Derives both DK blocks at the run rate and sizes the oversampled scratch.
            /// @param info Sample rate, max block size, and channel count for this node's lifetime.
            void prepare(const PrepareInfo& info) override;

            /// @brief Runs one block through the clip block, the tone block and the level gain.
            /// @param context The per-block input/output buffers and frame count.
            void process(ProcessContext& context) override;

            /// @brief Returns this node's fixed input/output channel counts.
            /// @return Mono in, mono out.
            PortLayout ports() const override;

            /// @brief Clears both DK blocks and the oversampler for a click-free restart.
            void reset() override;

            /// @brief The delay a host can compensate: the 4x oversampler's round-trip. The DK
            /// blocks' own group delay is frequency- and tone-dependent, so it is tone, not latency,
            /// and is deliberately left out - the impulse peak sits a couple of samples later.
            /// @return The oversampler's round-trip group delay in base-rate samples; 0 before
            /// prepare(), when no oversampler exists yet.
            std::uint32_t latency_samples() const override;

            /// @brief This pedal's registered type id.
            /// @return "sushidsp.tubedreamer".
            const char* type_id() const override;

            /// @brief Sets the drive control, smoothed toward this value over subsequent samples.
            /// @param normalized Drive amount in [0, 1].
            void set_drive(float normalized);

            /// @brief Sets the tone control, smoothed toward this value over subsequent samples.
            /// @param normalized Tone position in [0, 1] (0 = dark, 1 = bright).
            void set_tone(float normalized);

            /// @brief Sets the output level, smoothed toward this value in the gain domain.
            /// @param db Output level in [-60, +12] dB; 0 dB is the pedal's unity-ish output.
            void set_level(float db);

            /// @brief Sets the trim applied to the input before the clip block's coupling capacitor.
            /// @param db Input trim in [-24, +24] dB.
            void set_input_trim(float db);

            /// @brief Reads a parameter by string id.
            /// @param id One of "drive", "tone", "level", "input_trim".
            /// @return The parameter's target value, or 0 for an unknown id.
            float get_parameter(const char* id) const override;

            /// @brief Sets a parameter by string id.
            /// @param id One of "drive", "tone", "level", "input_trim".
            /// @param value The new target value, in that parameter's own units.
            void set_parameter_for_control_thread(const char* id, float value) override;

            /// @brief Sets a parameter by descriptor index, RT-safe and free of string compares.
            /// @param index The parameter's index in tube_dreamer_descriptor().
            /// @param value The new target value, in that parameter's own units.
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief This node's parameters, one row each, feeding the descriptor and both
            /// dispatches. Declared on the class rather than at namespace scope so a row's
            /// lambdas can reach the private field a knob actually lives in.
            /// @return The table, built once on first use.
            static const ParameterTable<TubeDreamer, 4>& parameters();

            /// @brief Linear output gain at 0 dB on the Level knob, a -3.17 dB trim. Re-calibrated in
            /// Phase 7 step 3 against the measured DK chain at 4x, where a -12 dBFS 82 Hz sine came out at
            /// -7.94 dBFS; phase 6 step 2's 1.1078783 belonged to the memoryless clipper and the low-pass /
            /// high-pass crossfade that stood in for the tone control before phase 7 step 3 netlisted it. It
            /// multiplies the signal after the last nonlinearity, so it scales the output and
            /// nothing else.
            static constexpr float K_LEVEL_UNITY_GAIN = 0.6942987f;

        private:
            /// @brief Builds both circuits and the sockets' programs on a bench. Control thread.
            /// @throws std::runtime_error When a circuit cannot be derived at the rate.
            void build_circuits(GearBench& bench);

            /// @brief Renders the clip stage, or the program in its place, into clipped_volts_.
            void render_clip(const PanelValues& panel, const float* input, std::uint32_t samples);

            /// @brief Renders the tone stage, or the program in its place, from clipped_volts_ into
            /// oversampled_.
            void render_tone(const PanelValues& panel, std::uint32_t samples);

            double sample_rate_ = 48000.0;

            SmoothedParameter drive_{0.5f};
            SmoothedParameter tone_{0.5f};
            SmoothedParameter level_gain_{1.0f};
            SmoothedParameter input_trim_gain_{1.0f};
            float level_db_ = 0.0f;
            float input_trim_db_ = 0.0f;

            // The plain port nulls deeper at the 4x rate; see modules/nodes/tubedreamer/README.md.
            tube_dreamer_circuits::ClipCircuit clip_circuit_;
            tube_dreamer_circuits::DiodePairPort clip_port_;
            tube_dreamer_circuits::ToneCircuit tone_circuit_;
            tube_dreamer_circuits::LinearPort tone_port_;
            std::size_t drive_pot_ = 0;
            std::size_t tone_pot_ = 0;
            bool circuits_ready_ = false;

            std::unique_ptr<Oversampler4x> oversampler_;
            std::vector<float> oversampled_scratch_;

            /// @brief The oversampled signal between and behind the circuits, in volts.
            std::vector<float> oversampled_;

            /// @brief The clip stage's output, in volts.
            std::vector<double> clipped_volts_;

            /// @brief The programs before the pedal, in place of its two circuits, and behind it.
            ProgramSlot input_program_, clip_program_, tone_program_, output_program_;
    };

    /// @brief The Tube Dreamer's product registration entry point.
    /// @return The static NodeDescriptor for "sushidsp.tubedreamer".
    const NodeDescriptor& tube_dreamer_descriptor();
} // namespace SushiDSP
