/**************************************************************************/
/* hv4.hpp                                                                */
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
 * @file hv4.hpp
 * @brief The HV-4 channel-3 amplifier node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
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
#include <SushiDSP/nodes/hv4/hv4_tone_stack.hpp>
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
    /// @brief Models the HV-4's channel 3 ("Mega") from V1a to a full-scale clamp.
    /// @see modules/nodes/hv4/README.md, "What the class models"
    class Hv4 : public AudioNode, public LoopedAmplifier
    {
        public:
            Hv4();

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
            /// @return "sushidsp.hv4".
            const char* type_id() const override;

            /// @brief How many triode stages this amp exposes to grid-excursion probing. A test hook
            /// like Jmc80::set_power_tube_grid_bias_mismatch_volts(): it exists so a test can prove
            /// no grid sits on the solver's bound.
            /// @return 5 - V1a, V2a, V3a, V4a and the phase inverter, in signal order.
            std::size_t triode_stage_count() const;

            /// @brief Reads one stage's largest grid excursion since the last reset(). A test hook.
            /// @param stage Index into the signal order triode_stage_count() describes.
            /// @return The peak |Vg - Vk| in volts, or 0 when the index is out of range.
            float grid_excursion_peak_volts(std::size_t stage) const;

            /// @brief Linear gain the power section is scaled by when the master knob reads 0 dB.
            /// @see modules/nodes/hv4/README.md, "The master unity gain"
            static constexpr float K_MASTER_UNITY_GAIN = 0.2319680f;

            /// @brief Sets the channel-3 GAIN control, the 250 kOhm pot of dossier section 3.2.
            /// @param normalized Gain amount in [0, 1]; it moves the input high-pass corner as well as
            /// the level, which is what voices this channel.
            void set_gain(float normalized);

            /// @brief Sets the tone stack's bass control.
            /// @param normalized Bass pot position in [0, 1].
            void set_bass(float normalized);

            /// @brief Sets the tone stack's middle control.
            /// @param normalized Middle pot position in [0, 1].
            void set_middle(float normalized);

            /// @brief Sets the tone stack's treble control.
            /// @param normalized Treble pot position in [0, 1].
            void set_treble(float normalized);

            /// @brief Sets the channel volume, the 470 kOhm pot feeding the mix bus.
            /// @param normalized Volume amount in [0, 1].
            void set_volume(float normalized);

            /// @brief Sets the master section's Deep control.
            /// @param normalized Deep amount in [0, 1]; 0 is flat and 1 is the full low-shelf lift.
            void set_deep(float normalized);

            /// @brief Sets the master section's Presence control.
            /// @param normalized Presence amount in [0, 1]; 0.5 is flat.
            void set_presence(float normalized);

            /// @brief Sets the master volume.
            /// @param decibels Master level in [-60, +12] dB; 0 dB is the amp's reference loudness.
            void set_master(float decibels);

            /// @brief Sets the input trim applied ahead of the input network.
            /// @param decibels Trim in [-24, +24] dB; 0 dB passes the host's level through unchanged.
            void set_input_trim(float decibels);

            /// @brief Sets the output level applied after the power section, this node's final trim before
            /// handing the dry signal to the standalone cabinet node.
            /// @param decibels Output level in [-60, +12] dB; 0 dB is unity.
            void set_output(float decibels);

            /// @brief Whether a tone, Deep, Presence or gain-corner target is still waiting for the
            /// audio thread to rebuild its coefficients. A diagnostic hook.
            /// @return True while any of those coefficient sets is out of date.
            bool tone_stack_is_dirty() const;

            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;

            /// @brief Sets one parameter by its descriptor index. Audio-thread safe.
            /// @param index Index into hv4_descriptor()'s parameter array.
            /// @param value The new value, in the descriptor's units.
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief This node's parameters, one row each, feeding the descriptor and both
            /// dispatches. Declared on the class rather than at namespace scope so a row's
            /// lambdas can reach the private field a knob actually lives in.
            /// @return The table, built once on first use.
            static const ParameterTable<Hv4, 10>& parameters();

        private:
            /// @brief Runs one oversampled sample from the input to the loop's send.
            /// @param gain_pot The gain control's divider.
            /// @param volume_pot The volume control's divider.
            /// @return The send buffer's cathode, in volts.
            float render_preamp(float input, float gain_pot, float volume_pot);

            /// @brief Runs one oversampled sample from the loop's return to the transformer.
            /// @param loop_return The return, in the send buffer's volts.
            float render_power_amp(float loop_return);

            /// @brief Holds the part of the amplifier this node runs.
            AmplifierSection section_ = AmplifierSection::Whole;

            static constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 8;

            /// @brief Rebuilds the gain pot's coupling high-pass for one knob position.
            /// @param normalized The gain knob position the corner is derived from.
            void rebuild_gain_high_pass(float normalized);

            double sample_rate_ = 48000.0;

            SmoothedParameter gain_{0.5f}, bass_{0.5f}, middle_{0.5f}, treble_{0.5f};
            SmoothedParameter volume_{0.5f}, deep_{0.5f}, presence_{0.5f};
            SmoothedParameter master_gain_{1.0f}, input_trim_gain_{1.0f}, output_gain_{1.0f};
            float master_db_ = 0.0f, input_trim_db_ = 0.0f, output_db_ = 0.0f;
            float applied_gain_ = -1.0f, applied_bass_ = -1.0f, applied_middle_ = -1.0f;
            float applied_treble_ = -1.0f, applied_deep_ = -1.0f, applied_presence_ = -1.0f;

            Biquad gain_high_pass_;
            Biquad v2a_cathode_shelf_;
            Biquad v2a_grid_miller_;
            Biquad v3a_coupling_high_pass_;
            Biquad v3a_cathode_shelf_;
            Biquad v3a_grid_miller_;
            Biquad follower_high_pass_;
            Biquad presence_shelf_;

            TriodeStage v1a_;
            TriodeStage v2a_;
            TriodeStage v3a_;
            Hv4ToneStack tone_stack_;
            TriodeStage v4a_;
            TriodeStage phase_inverter_;
            PentodeStage el34_a_;
            PentodeStage el34_b_;
            OutputTransformerStage output_transformer_;
            PowerSupplySagStage sag_;
            ResonanceControl deep_shelf_;

            std::unique_ptr<Oversampler8x> oversampler_; // spans V1a -> sag

            std::vector<float> scratch_base_;
            std::vector<float> scratch_oversampled_;
    };

    /// @brief The HV-4 channel 3 product registration entry point.
    /// @return The static NodeDescriptor for "sushidsp.hv4".
    const NodeDescriptor& hv4_descriptor();
} // namespace SushiDSP
