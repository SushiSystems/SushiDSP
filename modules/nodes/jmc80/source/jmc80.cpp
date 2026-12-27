/**************************************************************************/
/* jmc80.cpp                                                              */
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
 * @file jmc80.cpp
 * @brief Implements the JMC 80 amplifier node from its preamp to its output clamp.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/jmc80/jmc80.hpp>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>
#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>
#include <SushiDSP/foundation/circuits/output_safety_clamp.hpp>
#include <SushiDSP/foundation/core/node_counters.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>
#include <SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

#include "jmc80_first_stages.hpp"
#include "jmc80_high_input.hpp"
#include "jmc80_low_input.hpp"
#include "jmc80_parameters.hpp"

namespace SushiDSP
{
    namespace regions = profile::names::jmc80;

    namespace
    {
        using Jmc80Parts::Control;
        using Jmc80Parts::K_PLATE_LOAD_OHMS;
        using Jmc80Parts::K_SUPPLY_VOLTS;
        using Jmc80Parts::K_TRIODE_GRID_LEAK;
        using Jmc80Parts::K_TRIODE_SOURCE_RESISTANCE;
        using Jmc80Parts::K_V1B;
        using Jmc80Parts::miller_corner_hz;

        static_assert(Jmc80::K_PARAMETER_COUNT == Control::K_COUNT,
                      "the node and its panel must number the same controls");

        /// @brief EL34 as the JMC 80 runs it: the Philips EL34 datasheet's class B push-pull
        /// point at Vg1 -38 V, Raa 3.4 kOhm, 2 x 30 mA, 55 W (modules/nodes/jmc80/README.md, "The EL34
        /// pair"); source (82k || 43.056k) + 5.6k from the corrected inverter and jmc_pp_ot_nfb.
        constexpr PowerTubePreset K_EL34{33831.9f,
                                         220000.0f,
                                         -38.0f,
                                         6.882361f,
                                         K_PENTODE_EL34_GRID_CONDUCTION,
                                         PlateSwing{25.5f, 280.2777f}};

        /// @brief V2a: 100 kOhm over a bypassed 820 Ohm carrying 1.519346 mA; gm 2.2682 mA/V, ra
        /// 41.923 kOhm, mu 95.0908, the plate at 208.065440 V and 119.960758 V at Vgk = 0
        /// (jmc_cf's V2a half).
        constexpr DrawnTriode K_V2A{{K_SUPPLY_VOLTS, K_PLATE_LOAD_OHMS, 820.0, 0.0},
                                    0.0,
                                    true,
                                    K_TRIODE_SOURCE_RESISTANCE,
                                    K_TRIODE_GRID_LEAK,
                                    -1.245863f,
                                    67.001549f,
                                    PlateSwing{151.934560f, 88.104683f}};

        /// @brief Returns the JMC 80's long-tailed pair, modelled as one triode on jmc_ltp's 82
        /// kOhm plate, with both grid leaks returned above the tail as the JMC 80 wires them.
        DrawnInverter phase_inverter_parts()
        {
            return drawn_inverter(K_TRIODE12_AX7_INVERTER82K_PLATE, K_TRIODE_SOURCE_RESISTANCE,
                                  K_TRIODE_GRID_LEAK);
        }

        /// @brief The class-AB bias mismatch between the two output tubes, an input-referred grid
        /// offset on the B side in real volts: the 0.03 model volts the chain carried before
        /// PentodeStage became volt-true, through the deleted 0.125 grid scale
        /// (modules/nodes/jmc80/README.md, "The EL34 pair"). The transformer's 60 Hz high-pass blocks
        /// the DC term it introduces. Held in a member so that
        /// set_power_tube_grid_bias_mismatch_volts() can zero it.
        constexpr float K_POWER_TUBE_GRID_BIAS_MISMATCH_VOLTS = 0.24f;

        /// @brief The output transformer's corners and its core's drive.
        constexpr OutputTransformerComponents K_OUTPUT_TRANSFORMER{60.0f, 8000.0f, 0.3f};

        /// @brief The supply's sag and its recovery.
        constexpr SupplySag K_SUPPLY{0.3f, 0.05f};

        /// @brief The level the output transformer stage receives at the pair's full clip: the
        /// 2 x 20 V x 0.05 the chain delivered before PentodeStage became volt-true.
        constexpr float K_TRANSFORMER_FULL_CLIP_UNITS = 2.0f;

        /// @brief The output trim from the EL34 plates to the transformer's units, applied after
        /// the last grid, so it sets output level rather than any stage's drive: the pair's
        /// full swing, K_EL34's two headrooms summed, lands at K_TRANSFORMER_FULL_CLIP_UNITS.
        constexpr float K_POWER_TUBE_TO_TRANSFORMER_ATTENUATION =
            K_TRANSFORMER_FULL_CLIP_UNITS / (K_EL34.plate_swing.headroom_to_supply_volts +
                                             K_EL34.plate_swing.headroom_to_bottom_volts);

        /// @brief The flat insertion loss of the passive JMC 80 tone stack, measured on
        /// FmvToneStack(K_JMC80_TONE_STACK) at bass = middle = treble = 0.5 and 1 kHz: 0.4030488,
        /// -7.8928 dB, against the -7.84 dB jmc_fmv's own sweep reads (docs/reference/spice/
        /// jmc_fmv). JmcToneStack is unity at flat and does not carry it.
        constexpr float K_TONE_STACK_INSERTION_LOSS = 0.4030488f;

        /// @brief The voltage on V2a's plate that a full-scale sample stands for in the effects
        /// loop, which the original has none of; pinned by the loop's calibration test.
        constexpr float K_LOOP_FULL_SCALE_VOLTS = 100.0f;

        constexpr float K_BRIGHT_CAP_HZ = 60.0f;
        constexpr float K_PRESENCE_HZ = 3000.0f;
        constexpr float K_MAX_PRESENCE_DB = 9.0f;
        constexpr double K_FILTER_Q = 0.707;

        constexpr float K_SMOOTHING_MS = 20.0f;

        // Below this a coefficient rebuild is skipped; see modules/nodes/jmc80/README.md.
        constexpr float K_COEFFICIENT_EPSILON = 1e-4f;

        float presence_gain_db(float normalized)
        {
            return (normalized - 0.5f) * 2.0f * K_MAX_PRESENCE_DB;
        }
    } // namespace

    Jmc80::Jmc80()
        : bank_(Jmc80Parts::descriptors()), v1b_(make_triode_stage(K_V1B)),
          tone_stack_(48000.0 * K_OVERSAMPLING_FACTOR), v2a_(make_triode_stage(K_V2A)),
          phase_inverter_(make_triode_stage(phase_inverter_parts().triode)), el34_a_(K_EL34),
          el34_b_(K_EL34),
          output_transformer_(48000.0 * K_OVERSAMPLING_FACTOR, K_OUTPUT_TRANSFORMER.low_rolloff_hz,
                              K_OUTPUT_TRANSFORMER.leakage_hz,
                              K_OUTPUT_TRANSFORMER.saturation_drive),
          sag_(48000.0 * K_OVERSAMPLING_FACTOR, K_SUPPLY.amount, K_SUPPLY.recovery_seconds)
    {
        power_tube_grid_bias_mismatch_volts_ = K_POWER_TUBE_GRID_BIAS_MISMATCH_VOLTS;
    }

    void Jmc80::build_preamp(AmplifierBench& bench)
    {
        PartBench& parts = bench.parts();
        written_preamp_.reset();
        std::vector<std::unique_ptr<PanelStage>> written = bench.whole_preamp();
        if (!written.empty())
        {
            written_preamp_ =
                std::make_unique<PanelStageSelector>(bench.selector(std::move(written)));
        }

        // The jacks stand in the order of the input selector.
        std::vector<std::unique_ptr<PanelStage>> inputs;
        inputs.push_back(std::make_unique<Jmc80Parts::HighInput>(bench));
        inputs.push_back(std::make_unique<Jmc80Parts::LowInput>(bench));
        inputs_ = std::make_unique<PanelStageSelector>(bench.selector(std::move(inputs)));

        const DrawnTriode v2a = fitted(parts, "V2A", K_V2A);
        v1b_ = make_triode_stage(fitted(parts, "V1B", K_V1B));
        v2a_ = make_triode_stage(v2a);

        // The Miller poles are derived at the oversampled rate; see modules/nodes/jmc80/README.md.
        v2a_grid_miller_.set_one_pole_low_pass(bench.sample_rate(), miller_corner_hz(v2a));

        // The tone stack is built at the oversampled rate; see modules/nodes/jmc80/README.md.
        tone_stack_ = JmcToneStack(bench.sample_rate());
    }

    void Jmc80::build_power_amp(AmplifierBench& bench)
    {
        PartBench& parts = bench.parts();
        const DrawnInverter inverter = fitted(parts, phase_inverter_parts());
        phase_inverter_ = make_triode_stage(inverter.triode);
        inverter_degeneration_ = inverter.input_degeneration;
        phase_inverter_grid_miller_.set_one_pole_low_pass(bench.sample_rate(),
                                                          miller_corner_hz(inverter.triode));

        const PowerTubePreset tubes = fitted(parts, "Power tubes", K_EL34, PowerTubeKind::EL34);
        el34_a_ = PentodeStage(tubes);
        el34_b_ = PentodeStage(tubes);

        // Both stages are built at the oversampled rate; see modules/nodes/jmc80/README.md.
        const OutputTransformerComponents transformer = fitted(parts, K_OUTPUT_TRANSFORMER);
        output_transformer_ =
            OutputTransformerStage(bench.sample_rate(), transformer.low_rolloff_hz,
                                   transformer.leakage_hz, transformer.saturation_drive);
        const SupplySag supply = fitted(parts, K_SUPPLY);
        sag_ = PowerSupplySagStage(bench.sample_rate(), supply.amount, supply.recovery_seconds);
    }

    void Jmc80::prepare(const PrepareInfo& info)
    {
        sample_rate_ = info.sample_rate;
        bright_cap_.set_high_pass(sample_rate_, K_BRIGHT_CAP_HZ, K_FILTER_Q);
        bank_.prepare(sample_rate_, K_SMOOTHING_MS);
        presence_shelf_.set_high_shelf(sample_rate_, K_PRESENCE_HZ,
                                       presence_gain_db(bank_.target(Control::K_PRESENCE)),
                                       K_FILTER_Q);

        AmplifierBench bench(modification(), sample_rate_ * K_OVERSAMPLING_FACTOR,
                             info.max_block * K_OVERSAMPLING_FACTOR,
                             {Jmc80Parts::descriptors().data(), K_PARAMETER_COUNT},
                             K_LOOP_FULL_SCALE_VOLTS);
        build_preamp(bench);
        build_power_amp(bench);
        inserts_ = bench.inserts();
        adopt(bench);

        applied_bass_ = -1.0f;
        applied_middle_ = -1.0f;
        applied_treble_ = -1.0f;
        applied_presence_ = -1.0f;

        oversampler_ = std::make_unique<Oversampler8x>(info.max_block);

        scratch_base_.assign(info.max_block, 0.0f);
        scratch_oversampled_.assign(
            static_cast<std::size_t>(info.max_block) * K_OVERSAMPLING_FACTOR, 0.0f);

        reset();
    }

    void Jmc80::set_section(AmplifierSection section)
    {
        section_ = section;
    }

    AmplifierSection Jmc80::section() const
    {
        return section_;
    }

    void Jmc80::render_preamp(const float* input, std::uint32_t samples)
    {
        float* const block = scratch_oversampled_.data();
        const PanelValues panel(bank_.values());
        input = inserts_.input.run(panel, input, block, samples);
        if (written_preamp_ != nullptr)
        {
            written_preamp_->process(0, panel, input, block, samples);
        }
        else
        {
            inputs_->process(panel.choice(Control::K_INPUT), panel, input, block, samples);
            for (std::uint32_t i = 0; i < samples; ++i)
            {
                const float v1b_out = v1b_.process_sample(block[i]);
                const float toned = v2a_grid_miller_.process_sample(
                    tone_stack_.process_sample(v1b_out) * K_TONE_STACK_INSERTION_LOSS);
                block[i] = v2a_.process_sample(toned);
            }
        }
        inserts_.send.run(panel, block, block, samples);
    }

    void Jmc80::render_power_amp(std::uint32_t samples)
    {
        float* const block = scratch_oversampled_.data();
        const PanelValues panel(bank_.values());
        inserts_.power_stage.run(panel, block, block, samples);
        if (!inserts_.power_stage.is_filled())
        {
            for (std::uint32_t i = 0; i < samples; ++i)
            {
                block[i] = power_amp_sample(block[i]);
            }
        }
        inserts_.output.run(panel, block, block, samples);
    }

    float Jmc80::power_amp_sample(float loop_return)
    {
        const float phase_split = loop_return / inverter_degeneration_;
        const float phase_inverted =
            phase_inverter_.process_sample(phase_inverter_grid_miller_.process_sample(phase_split));
        const float el34_a_out = el34_a_.process_sample(phase_inverted);
        const float el34_b_out =
            el34_b_.process_sample(-phase_inverted - power_tube_grid_bias_mismatch_volts_);
        const float power_tube_out =
            (el34_a_out - el34_b_out) * K_POWER_TUBE_TO_TRANSFORMER_ATTENUATION;

        // Both nonlinear stages stay in the 8x region; see modules/nodes/jmc80/README.md.
        return sag_.process_sample(output_transformer_.process_sample(power_tube_out));
    }

    void Jmc80::process(ProcessContext& context)
    {
        const float* input = context.inputs[0];
        float* output = context.outputs[0];
        const std::uint32_t frames = context.frames;
        const std::uint32_t oversampled_frames = frames * K_OVERSAMPLING_FACTOR;

        // Control changes are only ever targets here; see modules/nodes/jmc80/README.md.
        bank_.advance(frames);
        const PanelValues panel(bank_.values());
        const float bass = panel[Control::K_BASS];
        const float middle = panel[Control::K_MIDDLE];
        const float treble = panel[Control::K_TREBLE];
        const float presence = panel[Control::K_PRESENCE];
        const float input_gain = decibels_to_gain(panel[Control::K_INPUT_TRIM]);
        const float master = decibels_to_gain(panel[Control::K_MASTER]);
        const float output_gain = decibels_to_gain(panel[Control::K_OUTPUT]);

        if (std::fabs(bass - applied_bass_) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_bass(bass);
            applied_bass_ = bass;
        }
        if (std::fabs(middle - applied_middle_) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_middle(middle);
            applied_middle_ = middle;
        }
        if (std::fabs(treble - applied_treble_) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_treble(treble);
            applied_treble_ = treble;
        }
        if (std::fabs(presence - applied_presence_) > K_COEFFICIENT_EPSILON)
        {
            presence_shelf_.set_high_shelf(sample_rate_, K_PRESENCE_HZ, presence_gain_db(presence),
                                           K_FILTER_Q);
            applied_presence_ = presence;
        }

        const float master_gain = master * Jmc80::K_MASTER_UNITY_GAIN;
        const bool runs_preamp = section_ != AmplifierSection::PowerAmp;
        const bool runs_power_amp = section_ != AmplifierSection::Preamp;

        {
            SD_ZONE_GROUP(regions::K_INPUT_ZONE, regions::K_GROUP);
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                scratch_base_[i] = runs_preamp ? bright_cap_.process_sample(input[i] * input_gain)
                                               : input[i] * K_LOOP_FULL_SCALE_VOLTS;
            }
        }

        const float* upsampled = nullptr;
        {
            SD_ZONE_GROUP(regions::K_UPSAMPLE_ZONE, regions::K_GROUP);
            upsampled = oversampler_->upsample(scratch_base_.data(), frames);
        }
        {
            SD_ZONE_GROUP(regions::K_LOOP_ZONE, regions::K_GROUP);
            if (runs_preamp)
            {
                render_preamp(upsampled, oversampled_frames);
            }
            else
            {
                std::copy_n(upsampled, oversampled_frames, scratch_oversampled_.data());
            }
            if (runs_power_amp)
            {
                render_power_amp(oversampled_frames);
            }
        }
        NewtonRaphsonSolver::Tally newton_tally;
        inputs_->take_newton_tally(newton_tally);
        v1b_.take_newton_tally(newton_tally);
        v2a_.take_newton_tally(newton_tally);
        phase_inverter_.take_newton_tally(newton_tally);
        el34_a_.take_newton_tally(newton_tally);
        el34_b_.take_newton_tally(newton_tally);
        note_newton_solves(newton_tally.solves, newton_tally.iteration_caps,
                           newton_tally.non_finite_steps, newton_tally.worst_iterations);
        {
            SD_ZONE_GROUP(regions::K_DOWNSAMPLE_ZONE, regions::K_GROUP);
            oversampler_->downsample(scratch_oversampled_.data(), oversampled_frames,
                                     scratch_base_.data());
        }

        if (!runs_power_amp)
        {
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                output[i] = scratch_base_[i] / K_LOOP_FULL_SCALE_VOLTS;
            }
            return;
        }

        {
            SD_ZONE_GROUP(regions::K_POST_ZONE, regions::K_GROUP);
            // Presence and master run after the decimator; see modules/nodes/jmc80/README.md.
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                scratch_base_[i] = presence_shelf_.process_sample(scratch_base_[i]) * master_gain;
            }
        }

        // Cabinet convolution is the sushidsp.cabinet node's; see modules/nodes/jmc80/README.md.
        for (std::uint32_t i = 0; i < frames; ++i)
        {
            output[i] = scratch_base_[i];
        }

        // The clamp is a safety rail for the DAC's range; see modules/nodes/jmc80/README.md.
        {
            SD_ZONE_GROUP(regions::K_CLAMP_ZONE, regions::K_GROUP);
            note_output_clamp(apply_output_safety_clamp(output, frames, output_gain));
        }
    }

    std::uint32_t Jmc80::latency_samples() const
    {
        return oversampler_ ? oversampler_->latency_samples() : 0;
    }

    const char* Jmc80::type_id() const
    {
        return "sushidsp.jmc80";
    }

    PortLayout Jmc80::ports() const
    {
        return {1, 1};
    }

    void Jmc80::reset()
    {
        bright_cap_.reset();
        presence_shelf_.reset();
        v2a_grid_miller_.reset();
        phase_inverter_grid_miller_.reset();
        for (PanelStageSelector* stages : {inputs_.get(), written_preamp_.get()})
        {
            if (stages != nullptr)
            {
                stages->reset();
            }
        }
        inserts_.reset();
        v1b_.reset();
        tone_stack_.reset();
        v2a_.reset();
        phase_inverter_.reset();
        el34_a_.reset();
        el34_b_.reset();
        output_transformer_.reset();
        sag_.reset();
        if (oversampler_)
        {
            oversampler_->reset();
        }
    }

    void Jmc80::set_preamp(float normalized)
    {
        bank_.set(Control::K_PREAMP, normalized);
    }
    void Jmc80::set_bass(float normalized)
    {
        bank_.set(Control::K_BASS, normalized);
    }
    void Jmc80::set_middle(float normalized)
    {
        bank_.set(Control::K_MIDDLE, normalized);
    }
    void Jmc80::set_treble(float normalized)
    {
        bank_.set(Control::K_TREBLE, normalized);
    }
    void Jmc80::set_presence(float normalized)
    {
        bank_.set(Control::K_PRESENCE, normalized);
    }

    void Jmc80::set_power_tube_grid_bias_mismatch_volts(float volts)
    {
        power_tube_grid_bias_mismatch_volts_ = volts;
    }

    void Jmc80::set_master(float decibels)
    {
        bank_.set(Control::K_MASTER, decibels);
    }
    void Jmc80::set_input_trim(float decibels)
    {
        bank_.set(Control::K_INPUT_TRIM, decibels);
    }
    void Jmc80::set_output(float decibels)
    {
        bank_.set(Control::K_OUTPUT, decibels);
    }

    bool Jmc80::tone_stack_is_dirty() const
    {
        return std::fabs(bank_.target(Control::K_BASS) - applied_bass_) > K_COEFFICIENT_EPSILON ||
               std::fabs(bank_.target(Control::K_MIDDLE) - applied_middle_) >
                   K_COEFFICIENT_EPSILON ||
               std::fabs(bank_.target(Control::K_TREBLE) - applied_treble_) >
                   K_COEFFICIENT_EPSILON ||
               std::fabs(bank_.target(Control::K_PRESENCE) - applied_presence_) >
                   K_COEFFICIENT_EPSILON;
    }

    const ParameterTable<Jmc80, Jmc80::K_PARAMETER_COUNT>& Jmc80::parameters()
    {
        static const ParameterTable<Jmc80, K_PARAMETER_COUNT> table =
            BankedParameters<Jmc80, K_PARAMETER_COUNT>::table(Jmc80Parts::descriptors());
        return table;
    }

    float Jmc80::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void Jmc80::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void Jmc80::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    namespace
    {
        std::unique_ptr<AudioNode> make_jmc80(const PrepareInfo&)
        {
            return std::make_unique<Jmc80>();
        }
    } // namespace

    const NodeDescriptor& jmc80_descriptor()
    {
        static const NodeDescriptor descriptor{
            "sushidsp.jmc80",
            "JMC 80",
            Jmc80::parameters().descriptors(),
            Jmc80::parameters().count(),
            PortLayout{1, 1},
            &make_jmc80,
        };
        return descriptor;
    }
} // namespace SushiDSP
