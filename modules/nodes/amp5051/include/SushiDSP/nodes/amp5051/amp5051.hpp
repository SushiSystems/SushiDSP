/**************************************************************************/
/* amp5051.hpp                                                            */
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
 * @file amp5051.hpp
 * @brief Declares the 5051 lead-channel amplifier node and its descriptor.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/calibration.hpp>
#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/looped_amplifier.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/nodes/amp5051/amp5051_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/output_transformer_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/pentode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/power_supply_sag_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/resonance_control.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>
#include <SushiDSP/foundation/math/smoothed_parameter.hpp>

namespace SushiDSP
{
    /// @brief The 5051 block-letter lead channel: six preamp triodes, the shared FMV deck,
    /// the post-gain node's follower and driver, a long-tailed pair, a 6L6GC quad, the output
    /// transformer, power sag, the feedback network's resonance and presence shelves, followed by
    /// a plain full-scale clamp. Cabinet convolution lives in the standalone sushidsp.cabinet
    /// node. Component values come from
    /// the 5051 design dossier research note in the version history and every departure from
    /// it is listed in modules/nodes/amp5051/README.md. Exposes amp5051_descriptor().
    class Amp5051 : public AudioNode, public LoopedAmplifier
    {
        public:
            Amp5051();

            /// @brief Sizes every scratch buffer and rebuilds every sample-rate-dependent filter.
            /// @param info Sample rate, max block size, and channel count for this node's lifetime.
            void prepare(const PrepareInfo& info) override;

            /// @brief Chooses the part of the amplifier this node runs; see LoopedAmplifier.
            /// @pre Called before prepare().
            void set_section(AmplifierSection section) override;

            /// @brief Reads the part this node runs.
            AmplifierSection section() const override;

            /// @brief Runs one block through the full amp chain. Allocation-free.
            /// @param context The per-block input/output buffers and frame count.
            void process(ProcessContext& context) override;

            /// @brief Returns this node's fixed input/output channel counts.
            /// @return Mono in, mono out.
            PortLayout ports() const override;

            /// @brief Clears every stage's state for a click-free restart.
            void reset() override;

            /// @brief Reports the delay this node adds from input to output.
            /// @return The single oversampled region's latency.
            std::uint32_t latency_samples() const override;

            /// @brief This amp's registered type id.
            /// @return "sushidsp.amp5051".
            const char* type_id() const override;

            /// @brief Sets VR2, the lead channel's PRE GAIN.
            /// @param normalized Pot position in [0, 1]; smoothed toward on the audio thread.
            void set_pre_gain(float normalized);

            /// @brief Sets VR3, the LOW control.
            /// @param normalized Pot position in [0, 1]; 0.5 is noon.
            void set_low(float normalized);

            /// @brief Sets VR4, the MID control.
            /// @param normalized Pot position in [0, 1]; 0.5 is noon.
            void set_mid(float normalized);

            /// @brief Sets VR5, the HIGH control.
            /// @param normalized Pot position in [0, 1]; 0.5 is noon.
            void set_high(float normalized);

            /// @brief Sets VR7, the lead channel's POST GAIN. It sits ahead of the driver, the phase
            /// inverter and the output tubes, so it drives the power section rather than trimming the
            /// finished signal.
            /// @param decibels Post gain in [-60, +12] dB; 0 dB is the pot wide open.
            void set_post_gain(float decibels);

            /// @brief Sets VR8, RESONANCE.
            /// @param normalized Pot position in [0, 1]; 0 is flat and 1 is the full shelf.
            void set_resonance(float normalized);

            /// @brief Sets VR9, PRESENCE.
            /// @param normalized Pot position in [0, 1]; 0.5 is flat.
            void set_presence(float normalized);

            /// @brief Sets the input trim applied ahead of the grid stopper.
            /// @param decibels Trim in [-24, +24] dB; 0 dB passes the host's level through unchanged.
            void set_input_trim(float decibels);

            /// @brief Sets the output level applied after the power section, this node's final trim before
            /// handing the dry signal to the standalone cabinet node.
            /// @param decibels Output level in [-60, +12] dB; 0 dB is unity.
            void set_output(float decibels);

            /// @brief Linear gain the finished signal is scaled by so an untouched amp turns a
            /// -12 dBFS 82 Hz input into a -6.00 dBFS peak.
            /// @see modules/nodes/amp5051/README.md, "The post-gain unity gain"
            static constexpr float K_POST_GAIN_UNITY_GAIN = 0.1710120f;

            /// @brief Overrides the 6L6GC quad's grid bias mismatch. A test hook, not a user control
            /// and not in the descriptor. Audio-thread safe.
            /// @param volts Input-referred grid offset applied to the second half, in volts.
            void set_power_tube_grid_bias_mismatch_volts(float volts);

            /// @brief How many TriodeStages this amplifier owns. A test hook, not a user control and
            /// not in the descriptor.
            /// @return 8: V1A, V1B, V2A, V2B, V5B, V5A, V3A and the phase inverter, in signal order.
            std::size_t triode_stage_count() const;

            /// @brief Reads one triode's largest grid excursion since the last reset(). A test hook,
            /// not a user control and not in the descriptor. Audio-thread safe.
            /// @param stage Index into the signal order triode_stage_count() describes.
            /// @return The peak |Vg - Vk| in volts, or 0 when stage is out of range.
            float grid_excursion_peak_volts(std::size_t stage) const;

            /// @brief Whether a tone, resonance or presence target is still waiting for the audio
            /// thread to rebuild its coefficients.
            /// @return True while any of those coefficient sets is out of date.
            bool tone_stack_is_dirty() const;

            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;

            /// @brief Sets one parameter by its descriptor index. Audio-thread safe.
            /// @param index Index into amp5051_descriptor()'s parameter array.
            /// @param value The new value, in the descriptor's units.
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief This node's parameters, one row each, feeding the descriptor and both
            /// dispatches. Declared on the class rather than at namespace scope so a row's
            /// lambdas can reach the private field a knob actually lives in.
            /// @return The table, built once on first use.
            static const ParameterTable<Amp5051, 9>& parameters();

        private:
            /// @brief Runs one oversampled sample from the input to the loop's send.
            /// @param pre_gain_scalar The pre gain control's divider.
            /// @param post_gain The post gain control's linear gain.
            /// @return The send follower's cathode, in volts.
            float render_preamp(float input, float pre_gain_scalar, float post_gain);

            /// @brief Runs one oversampled sample from the loop's return to the transformer.
            /// @param loop_return The return, in the send follower's volts.
            float render_power_amp(float loop_return);

            /// @brief Holds the part of the amplifier this node runs.
            AmplifierSection section_ = AmplifierSection::Whole;

            static constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 8;

            double sample_rate_ = 48000.0;

            SmoothedParameter pre_gain_{0.5f}, resonance_{0.5f}, presence_{0.5f};
            SmoothedParameter low_{0.5f}, mid_{0.5f}, high_{0.5f};
            SmoothedParameter post_gain_{1.0f}, input_trim_gain_{1.0f}, output_gain_{1.0f};
            float post_gain_db_ = 0.0f, input_trim_db_ = 0.0f, output_db_ = 0.0f;
            float power_tube_grid_bias_mismatch_volts_ = 0.0f;
            float applied_low_ = -1.0f, applied_mid_ = -1.0f, applied_high_ = -1.0f;
            float applied_presence_ = -1.0f, applied_resonance_ = -1.0f;

            Biquad input_low_pass_;  ///< R22 68k against C20 39p.
            Biquad c6_coupling_;     ///< V1A's plate into the lead pre-gain network.
            Biquad pre_gain_peaker_; ///< R29 470k in parallel with C17 2.2n.
            Biquad c2_coupling_;     ///< V1B's plate into the R6/R9 divider.
            Biquad c1_coupling_;     ///< V2A's plate into its output node.
            Biquad c48_low_pass_;    ///< C48 1n against that node's shunt.
            Biquad c57_coupling_;    ///< V2B's plate through R32 into R101.
            Biquad c56_coupling_;    ///< V5B's plate through R87 and R88 into R91.
            Biquad c52_coupling_;    ///< The post-gain node into V3B's grid.
            Biquad c11_coupling_;    ///< The post-gain node into V3A's grid.
            Biquad c49_coupling_;    ///< V3A's plate through R48 into the pair's grid.

            Biquad v1a_cathode_shelf_; ///< R12 1.02k partially bypassed by C3 1u.
            Biquad v1b_cathode_shelf_; ///< R17 1.02k partially bypassed by C4 1u.
            Biquad v2b_cathode_shelf_; ///< R13 1.02k partially bypassed by C5 1u.
            Biquad v3a_cathode_shelf_; ///< R14 3.3k with C61 4.7n, an oscillation stopper.

            // One-pole rolloffs, one per driven grid; amp5051.cpp sets their corners.
            Biquad v1b_grid_miller_;
            Biquad v2a_grid_miller_;
            Biquad v2b_grid_miller_;
            Biquad v5b_grid_miller_;
            Biquad v5a_grid_miller_;
            Biquad v3a_grid_miller_;
            Biquad phase_inverter_grid_miller_;

            Biquad presence_shelf_;

            TriodeStage v1a_;
            TriodeStage v1b_;
            TriodeStage v2a_;
            TriodeStage v2b_;
            TriodeStage v5b_;
            TriodeStage v5a_;
            Amp5051ToneStack tone_stack_;
            TriodeStage v3a_;
            TriodeStage phase_inverter_;
            PentodeStage power_tube_a_;
            PentodeStage power_tube_b_;
            OutputTransformerStage output_transformer_;
            PowerSupplySagStage sag_;
            ResonanceControl resonance_shelf_;

            std::unique_ptr<Oversampler8x> oversampler_; // spans V1A -> sag

            std::vector<float> scratch_base_;
            std::vector<float> scratch_oversampled_;
    };

    /// @brief The 5051's product registration entry point.
    /// @return The static NodeDescriptor for "sushidsp.amp5051".
    const NodeDescriptor& amp5051_descriptor();
} // namespace SushiDSP
