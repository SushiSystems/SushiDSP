/**************************************************************************/
/* hv4.cpp                                                                */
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
 * @file hv4.cpp
 * @brief The HV-4 chain around its four channels, its constants and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/hv4/hv4.hpp>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>
#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>
#include <SushiDSP/foundation/circuits/output_safety_clamp.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>
#include <SushiDSP/foundation/core/node_counters.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>
#include <SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

#include "hv4_first_channel.hpp"
#include "hv4_fourth_channel.hpp"
#include "hv4_parameters.hpp"
#include "hv4_second_channel.hpp"
#include "hv4_third_channel.hpp"
#include "hv4_whole_channel.hpp"

namespace SushiDSP
{
    namespace regions = profile::names::hv4;

    namespace
    {
        using Hv4Parts::Control;

        static_assert(Hv4::K_PARAMETER_COUNT == Control::K_COUNT,
                      "the node and its panel must number the same controls");

        /// @brief HV-4, EL34 quad at 500 V: the Philips EL34 datasheet's 500 V push-pull point
        /// (Vg1 -36 V, Raa 4 kOhm, 70 W) at the maker's 35 mA idle (modules/nodes/hv4/README.md, "The
        /// power tube is an EL34").
        constexpr PowerTubePreset K_HV4_POWER_EL34{10000.0f,
                                                   220000.0f,
                                                   -36.0f,
                                                   8.458480f,
                                                   K_PENTODE_EL34_GRID_CONDUCTION,
                                                   PlateSwing{35.0f, 339.1657f}};

        // Each "Section" below is one of the HV-4 dossier's; see modules/nodes/hv4/README.md.

        /// @brief Returns the pair this chain stands in for on the corpus's 82 kOhm operating
        /// point; section 5 of the dossier sets nothing past the send jack.
        DrawnInverter phase_inverter_parts()
        {
            return drawn_inverter(K_TRIODE12_AX7_INVERTER82K_PLATE, 10000.0f, 1000000.0f);
        }

        /// @brief The level the output transformer stage receives at the pair's full clip: the
        /// 2 x 22.222 V x 0.05 this chain delivered before PentodeStage became volt-true. The
        /// unit the transformer stage works in is a corpus convention, held across every
        /// amplifier so one transformer model serves them all.
        /// @see modules/nodes/hv4/README.md, "Level staging is gone"
        constexpr float K_TRANSFORMER_FULL_CLIP_UNITS = 2.222222f;

        /// @brief The output trim from the EL34 plates to the transformer's units, this chain's
        /// one output trim: the pair's full swing, K_HV4_POWER_EL34's two headrooms summed,
        /// lands at K_TRANSFORMER_FULL_CLIP_UNITS.
        constexpr float K_POWER_TUBE_TO_TRANSFORMER_ATTENUATION =
            K_TRANSFORMER_FULL_CLIP_UNITS / (K_HV4_POWER_EL34.plate_swing.headroom_to_supply_volts +
                                             K_HV4_POWER_EL34.plate_swing.headroom_to_bottom_volts);

        // Section 5 establishes none of the five figures below; they are the corpus's stand-ins.
        constexpr OutputTransformerComponents K_OUTPUT_TRANSFORMER{60.0f, 8000.0f, 0.3f};
        constexpr SupplySag K_SUPPLY{0.3f, 0.05f};

        // Sections 5 and 6: Presence centres at about 4 kHz (S2); its 9 dB depth is a choice.
        constexpr float K_PRESENCE_HZ = 4000.0f;
        constexpr float K_MAX_PRESENCE_DB = 9.0f;
        // Sections 5 and 6: Deep centres at 80 Hz (S2); its 10 dB first-order shelf is a choice.
        constexpr float K_DEEP_HZ = 80.0f;
        constexpr float K_MAX_DEEP_BOOST_DB = 10.0f;

        constexpr double K_FILTER_Q = 0.707;

        constexpr float K_SMOOTHING_MS = 20.0f;
        constexpr float K_COEFFICIENT_EPSILON = 1e-4f;

        /// @brief Presence in decibels for a knob position.
        /// @param normalized Presence knob position in [0, 1]; 0.5 is flat.
        /// @return The shelf gain in decibels.
        float presence_gain_db(float normalized)
        {
            return (normalized - 0.5f) * 2.0f * K_MAX_PRESENCE_DB;
        }
    } // namespace

    Hv4::Hv4()
        : bank_(Hv4Parts::descriptors()), presence_hz_(K_PRESENCE_HZ),
          phase_inverter_(make_triode_stage(phase_inverter_parts().triode)),
          el34_a_(K_HV4_POWER_EL34), el34_b_(K_HV4_POWER_EL34),
          output_transformer_(48000.0 * K_OVERSAMPLING_FACTOR, K_OUTPUT_TRANSFORMER.low_rolloff_hz,
                              K_OUTPUT_TRANSFORMER.leakage_hz,
                              K_OUTPUT_TRANSFORMER.saturation_drive),
          sag_(48000.0 * K_OVERSAMPLING_FACTOR, K_SUPPLY.amount, K_SUPPLY.recovery_seconds),
          deep_shelf_(48000.0, K_DEEP_HZ, K_MAX_DEEP_BOOST_DB)
    {
    }

    void Hv4::build_preamp(AmplifierBench& bench)
    {
        using namespace Hv4Parts;

        // The channels stand in the order of the channel selector.
        std::vector<std::unique_ptr<PanelStage>> channels = bench.whole_preamp();
        if (channels.empty())
        {
            channels.push_back(bench.channel<WholeChannel<FirstChannel>>("channel_1", "Channel 1"));
            channels.push_back(
                bench.channel<WholeChannel<SecondChannel>>("channel_2", "Channel 2"));
            channels.push_back(bench.channel<WholeChannel<ThirdChannel>>("channel_3", "Channel 3"));
            channels.push_back(
                bench.channel<WholeChannel<FourthChannel>>("channel_4", "Channel 4"));
        }
        channels_ = std::make_unique<PanelStageSelector>(bench.selector(std::move(channels)));
    }

    void Hv4::build_power_amp(AmplifierBench& bench)
    {
        PartBench& parts = bench.parts();
        const DrawnInverter inverter = fitted(parts, phase_inverter_parts());
        phase_inverter_ = make_triode_stage(inverter.triode);
        inverter_degeneration_ = inverter.input_degeneration;

        const PowerTubePreset tubes =
            fitted(parts, "Power tubes", K_HV4_POWER_EL34, PowerTubeKind::EL34);
        el34_a_ = PentodeStage(tubes);
        el34_b_ = PentodeStage(tubes);

        const OutputTransformerComponents transformer = fitted(parts, K_OUTPUT_TRANSFORMER);
        output_transformer_ =
            OutputTransformerStage(bench.sample_rate(), transformer.low_rolloff_hz,
                                   transformer.leakage_hz, transformer.saturation_drive);
        const SupplySag supply = fitted(parts, K_SUPPLY);
        sag_ = PowerSupplySagStage(bench.sample_rate(), supply.amount, supply.recovery_seconds);

        const PartGroup feedback(parts, "Power amp feedback");
        presence_hz_ = feedback.figure("presence_corner", "Presence corner", PartKind::Frequency,
                                       K_PRESENCE_HZ);
        deep_shelf_ = ResonanceControl(
            sample_rate_,
            feedback.figure("deep_corner", "Deep corner", PartKind::Frequency, K_DEEP_HZ),
            K_MAX_DEEP_BOOST_DB);
    }

    void Hv4::prepare(const PrepareInfo& info)
    {
        sample_rate_ = info.sample_rate;
        bank_.prepare(sample_rate_, K_SMOOTHING_MS);

        AmplifierBench bench(modification(), sample_rate_ * K_OVERSAMPLING_FACTOR,
                             info.max_block * K_OVERSAMPLING_FACTOR,
                             {Hv4Parts::descriptors().data(), K_PARAMETER_COUNT},
                             K_LOOP_FULL_SCALE_VOLTS);
        build_preamp(bench);
        build_power_amp(bench);
        inserts_ = bench.inserts();
        adopt(bench);

        presence_shelf_.set_high_shelf(sample_rate_, presence_hz_,
                                       presence_gain_db(bank_.target(Control::K_PRESENCE)),
                                       K_FILTER_Q);
        deep_shelf_.set_depth(bank_.target(Control::K_DEEP));

        applied_deep_ = -1.0f;
        applied_presence_ = -1.0f;

        oversampler_ = std::make_unique<Oversampler8x>(info.max_block);

        scratch_base_.assign(info.max_block, 0.0f);
        scratch_oversampled_.assign(
            static_cast<std::size_t>(info.max_block) * K_OVERSAMPLING_FACTOR, 0.0f);

        reset();
    }

    void Hv4::set_section(AmplifierSection section)
    {
        section_ = section;
    }

    AmplifierSection Hv4::section() const
    {
        return section_;
    }

    void Hv4::render_preamp(const float* input, std::uint32_t samples)
    {
        float* const block = scratch_oversampled_.data();
        const PanelValues panel(bank_.values());
        input = inserts_.input.run(panel, input, block, samples);
        channels_->process(panel.choice(Control::K_CHANNEL), panel, input, block, samples);
        inserts_.send.run(panel, block, block, samples);
    }

    void Hv4::render_power_amp(std::uint32_t samples)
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

    float Hv4::power_amp_sample(float loop_return)
    {
        const float phase_inverted =
            phase_inverter_.process_sample(loop_return / inverter_degeneration_);
        const float el34_a_out = el34_a_.process_sample(phase_inverted);
        const float el34_b_out = el34_b_.process_sample(-phase_inverted);
        const float power_tube_out =
            (el34_a_out - el34_b_out) * K_POWER_TUBE_TO_TRANSFORMER_ATTENUATION;
        return sag_.process_sample(output_transformer_.process_sample(power_tube_out));
    }

    void Hv4::process(ProcessContext& context)
    {
        const float* input = context.inputs[0];
        float* output = context.outputs[0];
        const std::uint32_t frames = context.frames;
        const std::uint32_t oversampled_frames = frames * K_OVERSAMPLING_FACTOR;

        bank_.advance(frames);
        const PanelValues panel(bank_.values());
        const float deep = panel[Control::K_DEEP];
        const float presence = panel[Control::K_PRESENCE];
        const float input_gain = decibels_to_gain(panel[Control::K_INPUT_TRIM]);
        const float master = decibels_to_gain(panel[Control::K_MASTER]);
        const float output_gain = decibels_to_gain(panel[Control::K_OUTPUT]);

        if (std::fabs(deep - applied_deep_) > K_COEFFICIENT_EPSILON)
        {
            deep_shelf_.set_depth(deep);
            applied_deep_ = deep;
        }
        if (std::fabs(presence - applied_presence_) > K_COEFFICIENT_EPSILON)
        {
            presence_shelf_.set_high_shelf(sample_rate_, presence_hz_, presence_gain_db(presence),
                                           K_FILTER_Q);
            applied_presence_ = presence;
        }

        const float master_gain = master * Hv4::K_MASTER_UNITY_GAIN;
        const bool runs_preamp = section_ != AmplifierSection::PowerAmp;
        const bool runs_power_amp = section_ != AmplifierSection::Preamp;

        {
            SD_ZONE_GROUP(regions::K_INPUT_ZONE, regions::K_GROUP);
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                scratch_base_[i] = input[i] * (runs_preamp ? input_gain : K_LOOP_FULL_SCALE_VOLTS);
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
        channels_->take_newton_tally(newton_tally);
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
            // Deep and Presence are linear, so they run after the decimator with the master volume.
            for (std::uint32_t i = 0; i < frames; ++i)
            {
                const float presence_out = presence_shelf_.process_sample(scratch_base_[i]);
                scratch_base_[i] = deep_shelf_.process_sample(presence_out) * master_gain;
            }
        }

        // Cabinet convolution is the sushidsp.cabinet node's; the dry signal goes straight out.
        for (std::uint32_t i = 0; i < frames; ++i)
        {
            output[i] = scratch_base_[i];
        }

        // The clamp is a safety rail for the DAC's range; see modules/nodes/hv4/README.md.
        {
            SD_ZONE_GROUP(regions::K_CLAMP_ZONE, regions::K_GROUP);
            note_output_clamp(apply_output_safety_clamp(output, frames, output_gain));
        }
    }

    std::uint32_t Hv4::latency_samples() const
    {
        return oversampler_ ? oversampler_->latency_samples() : 0;
    }

    const char* Hv4::type_id() const
    {
        return "sushidsp.hv4";
    }

    PortLayout Hv4::ports() const
    {
        return {1, 1};
    }

    void Hv4::reset()
    {
        presence_shelf_.reset();
        if (channels_)
        {
            channels_->reset();
        }
        inserts_.reset();
        phase_inverter_.reset();
        el34_a_.reset();
        el34_b_.reset();
        output_transformer_.reset();
        sag_.reset();
        deep_shelf_.reset();
        if (oversampler_)
        {
            oversampler_->reset();
        }
    }

    void Hv4::set_gain(float normalized)
    {
        bank_.set(Control::K_CH3_GAIN, normalized);
    }
    void Hv4::set_bass(float normalized)
    {
        bank_.set(Control::K_CH3_BASS, normalized);
    }
    void Hv4::set_middle(float normalized)
    {
        bank_.set(Control::K_CH3_MIDDLE, normalized);
    }
    void Hv4::set_treble(float normalized)
    {
        bank_.set(Control::K_CH3_TREBLE, normalized);
    }
    void Hv4::set_volume(float normalized)
    {
        bank_.set(Control::K_CH3_VOLUME, normalized);
    }
    void Hv4::set_deep(float normalized)
    {
        bank_.set(Control::K_DEEP, normalized);
    }
    void Hv4::set_presence(float normalized)
    {
        bank_.set(Control::K_PRESENCE, normalized);
    }
    void Hv4::set_master(float decibels)
    {
        bank_.set(Control::K_MASTER, decibels);
    }
    void Hv4::set_input_trim(float decibels)
    {
        bank_.set(Control::K_INPUT_TRIM, decibels);
    }
    void Hv4::set_output(float decibels)
    {
        bank_.set(Control::K_OUTPUT, decibels);
    }

    bool Hv4::tone_stack_is_dirty() const
    {
        for (const std::size_t control :
             {Control::K_CH3_GAIN, Control::K_CH3_BASS, Control::K_CH3_MIDDLE,
              Control::K_CH3_TREBLE, Control::K_DEEP, Control::K_PRESENCE})
        {
            if (std::fabs(bank_.target(control) - bank_.values()[control]) > K_COEFFICIENT_EPSILON)
            {
                return true;
            }
        }
        return false;
    }

    const ParameterTable<Hv4, Hv4::K_PARAMETER_COUNT>& Hv4::parameters()
    {
        static const ParameterTable<Hv4, K_PARAMETER_COUNT> table =
            BankedParameters<Hv4, K_PARAMETER_COUNT>::table(Hv4Parts::descriptors());
        return table;
    }

    float Hv4::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void Hv4::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void Hv4::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    namespace
    {
        std::unique_ptr<AudioNode> make_hv4(const PrepareInfo&)
        {
            return std::make_unique<Hv4>();
        }
    } // namespace

    const NodeDescriptor& hv4_descriptor()
    {
        static const NodeDescriptor descriptor{
            "sushidsp.hv4",   "HV-4",    Hv4::parameters().descriptors(), Hv4::parameters().count(),
            PortLayout{1, 1}, &make_hv4,
        };
        return descriptor;
    }
} // namespace SushiDSP
