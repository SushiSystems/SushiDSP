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
 * @brief The HV-4 four-channel amplifier node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/calibration.hpp>
#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/bench_built_gear.hpp>
#include <SushiDSP/foundation/core/looped_amplifier.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_bank.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/foundation/circuits/amplifier/amplifier_inserts.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp>
#include <SushiDSP/foundation/circuits/stages/output_transformer_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/pentode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/power_supply_sag_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/resonance_control.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>

namespace SushiDSP
{
    class AmplifierBench;

    /// @brief Models the HV-4's four channels from V1a to a full-scale clamp.
    /// @see modules/nodes/hv4/README.md, "What the class models"
    class Hv4 : public AudioNode, public LoopedAmplifier, public BenchBuiltGear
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

            /// @brief The voltage at the send buffer's cathode that a full-scale sample stands for
            /// in the effects loop; pinned by the loop's calibration test.
            static constexpr float K_LOOP_FULL_SCALE_VOLTS = 100.0f;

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

            /// @brief Reports whether channel 3's gain or tone, Deep or Presence still moves to its
            /// target. A diagnostic hook.
            bool tone_stack_is_dirty() const;

            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;

            /// @brief Sets one parameter by its descriptor index. Audio-thread safe.
            /// @param index Index into hv4_descriptor()'s parameter array.
            /// @param value The new value, in the descriptor's units.
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief The size of the panel.
            static constexpr std::size_t K_PARAMETER_COUNT = 28;

            /// @brief Returns the panel's rows, built once on first use.
            static const ParameterTable<Hv4, K_PARAMETER_COUNT>& parameters();

        private:
            friend class BankedParameters<Hv4, K_PARAMETER_COUNT>;

            /// @brief Returns the panel's store.
            ParameterBank<K_PARAMETER_COUNT>& parameter_bank()
            {
                return bank_;
            }

            /// @brief Returns the panel's store.
            const ParameterBank<K_PARAMETER_COUNT>& parameter_bank() const
            {
                return bank_;
            }

            /// @brief Renders oversampled samples from the input to the loop's send into
            /// scratch_oversampled_, in the send buffer's volts.
            void render_preamp(const float* input, std::uint32_t samples);

            /// @brief Renders scratch_oversampled_ in place from the loop's return, in the send
            /// buffer's volts, to the transformer.
            void render_power_amp(std::uint32_t samples);

            /// @brief Runs one oversampled sample through the stock power amplifier.
            float power_amp_sample(float loop_return);

            /// @brief Builds every stage up to the loop's send on a bench. Control thread only.
            void build_preamp(AmplifierBench& bench);

            /// @brief Builds every stage from the loop's return on a bench. Control thread only.
            void build_power_amp(AmplifierBench& bench);

            /// @brief Holds the part of the amplifier this node runs.
            AmplifierSection section_ = AmplifierSection::Whole;

            static constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 8;

            double sample_rate_ = 48000.0;

            /// @brief The panel.
            ParameterBank<K_PARAMETER_COUNT> bank_;

            float applied_deep_ = -1.0f, applied_presence_ = -1.0f;

            /// @brief Where the presence shelf turns, in hertz.
            float presence_hz_;

            Biquad presence_shelf_;

            /// @brief The channels from the jack to the loop's send; prepare() builds them.
            std::unique_ptr<PanelStageSelector> channels_;

            /// @brief The programs between the parts.
            AmplifierInserts inserts_;

            /// @brief What the phase inverter's shared cathode divides its input by.
            float inverter_degeneration_ = 1.0f;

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

    /// @brief The HV-4 product registration entry point.
    /// @return The static NodeDescriptor for "sushidsp.hv4".
    const NodeDescriptor& hv4_descriptor();
} // namespace SushiDSP
