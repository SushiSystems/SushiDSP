/**************************************************************************/
/* jmc80.hpp                                                              */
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
 * @file jmc80.hpp
 * @brief Declares the JMC 80 amplifier node and its descriptor.
 * @author Mustafa Garip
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
#include <SushiDSP/nodes/jmc80/jmc_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/amplifier/amplifier_inserts.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp>
#include <SushiDSP/foundation/circuits/stages/output_transformer_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/pentode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/power_supply_sag_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>

namespace SushiDSP
{
    class AmplifierBench;

    /// @brief The JMC 80 amp: its High and Low inputs, bright cap, V1a/V1b/tone-stack/V2a/
    /// phase-inverter/EL34-push-pull, output transformer, power sag, presence, followed by a plain
    /// full-scale clamp. Cabinet convolution lives in the standalone sushidsp.cabinet node. Exposes
    /// jmc80_descriptor().
    class Jmc80 : public AudioNode, public LoopedAmplifier, public BenchBuiltGear
    {
        public:
            Jmc80();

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

            /// @brief Reports the delay this node adds from input to output, so the host can
            /// compensate it.
            /// @return The single oversampled region's latency.
            std::uint32_t latency_samples() const override;

            /// @brief This amp's registered type id.
            /// @return "sushidsp.jmc80".
            const char* type_id() const override;

            /// @brief Sets the preamp (gain) control.
            /// @param normalized Preamp amount in [0, 1]; smoothed toward on the audio thread.
            void set_preamp(float normalized);

            /// @brief Linear gain the power section is scaled by when the master knob reads 0 dB.
            /// Pinned by Jmc80DefaultSettingsPeakNearMinusSixDbfsForAMinusTwelveDbfsInput: an
            /// untouched amp turns a -12 dBFS 82 Hz sine into a -6.00 dBFS peak, the calibration
            /// point all four amplifiers share (the grid knee antialiasing design spec in the
            /// version history, section 6). Re-measured 2026-09-07 on the
            /// Norman grid law, on the volt-true power stage and on the transformer whose secondary
            /// carries no mean; 0.2534701, 0.3105599 and 0.3101991 before those. It multiplies the
            /// signal after the last nonlinearity, so it scales the output and nothing else.
            static constexpr float K_MASTER_UNITY_GAIN = 0.2500494f;

            /// @brief Sets the master volume.
            /// @param decibels Master level in [-60, +12] dB; 0 dB is the amp's reference loudness.
            void set_master(float decibels);

            /// @brief Sets the input trim applied ahead of the bright cap.
            /// @param decibels Trim in [-24, +24] dB; 0 dB passes the host's level through unchanged.
            void set_input_trim(float decibels);

            /// @brief Sets the output level applied after the power section, this node's final trim before
            /// handing the dry signal to the standalone cabinet node.
            /// @param decibels Output level in [-60, +12] dB; 0 dB is unity.
            void set_output(float decibels);

            /// @brief Sets the tone stack's bass control.
            /// @param normalized Bass amount in [0, 1]; 0.5 is flat.
            void set_bass(float normalized);

            /// @brief Sets the tone stack's middle control.
            /// @param normalized Middle amount in [0, 1]; 0.5 is flat.
            void set_middle(float normalized);

            /// @brief Sets the tone stack's treble control.
            /// @param normalized Treble amount in [0, 1]; 0.5 is flat.
            void set_treble(float normalized);

            /// @brief Sets the presence (high-shelf) control.
            /// @param normalized Presence amount in [0, 1]; 0.5 is flat.
            void set_presence(float normalized);

            /// @brief Overrides the EL34 pair's grid bias mismatch. A test/advanced hook, not a
            /// user control and not in the descriptor: it exists so a test can zero the mismatch and
            /// measure what it contributes. The default is the shipped constant in jmc80.cpp, so
            /// leaving it alone leaves the amp's output unchanged. Audio-thread safe.
            /// @param volts Input-referred grid offset applied to the second EL34, in volts.
            void set_power_tube_grid_bias_mismatch_volts(float volts);

            /// @brief Whether a tone or presence target is still waiting for the audio thread to
            /// rebuild its coefficients. A diagnostic hook: it is what makes "the control thread only
            /// stores a target" observable from a test.
            /// @return True while any tone-stack or presence coefficient is out of date.
            bool tone_stack_is_dirty() const;

            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;

            /// @brief Sets one parameter by its descriptor index. Audio-thread safe.
            /// @param index Index into jmc80_descriptor()'s parameter array.
            /// @param value The new value, in the descriptor's units.
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief The size of the panel.
            static constexpr std::size_t K_PARAMETER_COUNT = 9;

            /// @brief Returns the panel's rows, built once on first use.
            static const ParameterTable<Jmc80, K_PARAMETER_COUNT>& parameters();

        private:
            friend class BankedParameters<Jmc80, K_PARAMETER_COUNT>;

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
            /// scratch_oversampled_, in V2a's plate volts.
            void render_preamp(const float* input, std::uint32_t samples);

            /// @brief Renders scratch_oversampled_ in place from the loop's return, in V2a's plate
            /// volts, to the transformer.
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

            float power_tube_grid_bias_mismatch_volts_ = 0.0f;
            float applied_bass_ = -1.0f, applied_middle_ = -1.0f, applied_treble_ = -1.0f,
                  applied_presence_ = -1.0f;

            Biquad bright_cap_;
            Biquad presence_shelf_;

            // One-pole rolloffs, one per driven triode grid; see modules/nodes/jmc80/README.md.
            Biquad v2a_grid_miller_;
            Biquad phase_inverter_grid_miller_;

            /// @brief The High and Low jacks up to V1b's grid; prepare() builds them.
            std::unique_ptr<PanelStageSelector> inputs_;

            /// @brief A person's program in place of the whole preamplifier; nullptr is the stock.
            std::unique_ptr<PanelStageSelector> written_preamp_;

            /// @brief The programs between the parts.
            AmplifierInserts inserts_;

            /// @brief What the phase inverter's shared cathode divides its input by.
            float inverter_degeneration_ = 1.0f;

            TriodeStage v1b_;
            JmcToneStack tone_stack_;
            TriodeStage v2a_;
            TriodeStage phase_inverter_;
            PentodeStage el34_a_;
            PentodeStage el34_b_;
            OutputTransformerStage output_transformer_;
            PowerSupplySagStage sag_;

            std::unique_ptr<Oversampler8x> oversampler_; // spans V1a -> sag

            std::vector<float> scratch_base_;
            std::vector<float> scratch_oversampled_;
    };

    /// @brief The JMC 80's product registration entry point.
    /// @return The static NodeDescriptor for "sushidsp.jmc80".
    const NodeDescriptor& jmc80_descriptor();
} // namespace SushiDSP
