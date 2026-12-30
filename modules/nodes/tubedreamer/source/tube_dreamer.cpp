/**************************************************************************/
/* tube_dreamer.cpp                                                       */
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
 * @file tube_dreamer.cpp
 * @brief Implements the Tube Dreamer pedal: the clip block, the tone block and the level gain.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

#include <SushiDSP/foundation/core/node_counters.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/foundation/profile/profile.hpp>
#include <SushiDSP/foundation/profile/sushidsp_profile_names.hpp>
#include <SushiDSP/nodes/tubedreamer/tubedreamer_log_category.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>

#include "tube_dreamer_parts.hpp"

namespace SushiDSP
{
    namespace regions = profile::names::tubedreamer;

    namespace
    {
        // Four is where the alias floor was measured; see modules/nodes/tubedreamer/README.md.
        constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 4;

        // One time constant serves every knob's smoother; see modules/nodes/tubedreamer/README.md.
        constexpr float K_SMOOTHING_MS = 20.0f;

        constexpr float K_MIN_LEVEL_DECIBELS = -60.0f;
        constexpr float K_MAX_LEVEL_DECIBELS = 12.0f;
        constexpr float K_MIN_INPUT_TRIM_DECIBELS = -24.0f;
        constexpr float K_MAX_INPUT_TRIM_DECIBELS = 24.0f;
    } // namespace

    TubeDreamer::TubeDreamer() = default;

    void TubeDreamer::build_circuits(GearBench& bench)
    {
        using namespace tube_dreamer_circuits;

        ClipNetlist clip_netlist;
        drive_pot_ = build_clip_block(clip_netlist,
                                      TubeDreamerParts::fitted(bench.parts(), ClipComponents{}));
        clip_port_ = TubeDreamerParts::fitted_diodes(bench.parts());
        ToneNetlist tone_netlist;
        const TonePotentiometers tone_pots = build_tone_block(
            tone_netlist, TubeDreamerParts::fitted(bench.parts(), ToneComponents{}));
        tone_pot_ = tone_pots.tone;

        if (!(clip_circuit_.prepare(clip_netlist, bench.sample_rate()) &&
              tone_circuit_.prepare(tone_netlist, bench.sample_rate())))
        {
            SD_LOG_ERROR(K_TUBEDREAMER_LOG_CATEGORY,
                         "TubeDreamer could not derive its clip and tone circuits at {} Hz; "
                         "prepare() throws and the node stays unprepared",
                         bench.sample_rate());
            throw std::runtime_error("TubeDreamer::prepare: the DK derivation failed");
        }
        clip_circuit_.set_step_tolerance(K_CLIP_STEP_TOLERANCE);
        tone_circuit_.set_potentiometer(tone_pots.level, K_LEVEL_POT_POSITION);

        const ProgramLevels volts{K_FULL_SCALE_VOLTS, K_FULL_SCALE_VOLTS};
        input_program_ = ProgramSlot(bench.program({"input", "Before the pedal", true}, volts));
        clip_program_ = ProgramSlot(bench.program({"clipping", "Clipping", false}, volts));
        tone_program_ = ProgramSlot(bench.program({"tone", "Tone", false}, volts));
        output_program_ = ProgramSlot(bench.program({"output", "Behind the pedal", true}, volts));
    }

    void TubeDreamer::prepare(const PrepareInfo& info)
    {
        sample_rate_ = info.sample_rate;

        // The DK blocks are discretised at the oversampled run rate, not at the host rate.
        const std::uint32_t max_samples = info.max_block * K_OVERSAMPLING_FACTOR;
        GearBench bench(modification(), sample_rate_ * static_cast<double>(K_OVERSAMPLING_FACTOR),
                        max_samples, {parameters().descriptors(), parameters().count()});
        circuits_ready_ = false;
        build_circuits(bench);
        adopt(bench);
        circuits_ready_ = true;

        clip_circuit_.set_potentiometer(drive_pot_,
                                        tube_dreamer_circuits::drive_to_position(drive_.target()));
        tone_circuit_.set_potentiometer(tone_pot_,
                                        tube_dreamer_circuits::tone_to_position(tone_.target()));
        clip_circuit_.update_matrices_if_dirty();
        tone_circuit_.update_matrices_if_dirty();

        drive_.prepare(sample_rate_, K_SMOOTHING_MS);
        tone_.prepare(sample_rate_, K_SMOOTHING_MS);
        level_gain_.prepare(sample_rate_, K_SMOOTHING_MS);
        input_trim_gain_.prepare(sample_rate_, K_SMOOTHING_MS);
        drive_.snap(drive_.target());
        tone_.snap(tone_.target());
        level_gain_.snap(level_gain_.target());
        input_trim_gain_.snap(input_trim_gain_.target());
        oversampler_ = std::make_unique<Oversampler4x>(info.max_block);
        oversampled_scratch_.assign(info.max_block, 0.0f);
        oversampled_.assign(max_samples, 0.0f);
        clipped_volts_.assign(max_samples, 0.0);
        reset();
    }

    void TubeDreamer::render_clip(const PanelValues& panel, const float* input,
                                  std::uint32_t samples)
    {
        if (clip_program_.is_filled())
        {
            std::copy_n(clip_program_.run(panel, input, oversampled_.data(), samples), samples,
                        clipped_volts_.data());
            return;
        }
        for (std::uint32_t index = 0; index < samples; ++index)
        {
            std::array<double, 1> clipped{};
            clip_circuit_.process_sample(clip_port_, {static_cast<double>(input[index])}, clipped);
            clipped_volts_[index] = clipped[0];
        }
    }

    void TubeDreamer::render_tone(const PanelValues& panel, std::uint32_t samples)
    {
        if (tone_program_.is_filled())
        {
            std::transform(clipped_volts_.data(), clipped_volts_.data() + samples,
                           oversampled_.data(),
                           [](double volts)
                           {
                               return static_cast<float>(volts);
                           });
            tone_program_.run(panel, oversampled_.data(), oversampled_.data(), samples);
            return;
        }
        for (std::uint32_t index = 0; index < samples; ++index)
        {
            std::array<double, 1> toned{};
            tone_circuit_.process_sample(tone_port_, {clipped_volts_[index]}, toned);
            oversampled_[index] = static_cast<float>(toned[0]);
        }
    }

    void TubeDreamer::process(ProcessContext& context)
    {
        const float* input = context.inputs[0];
        float* output = context.outputs[0];

        if (!circuits_ready_)
        {
            // A node that is not prepared copies the dry signal (tubedreamer/README.md).
            std::copy(input, input + context.frames, output);
            return;
        }

        const float drive = drive_.skip(context.frames);
        const float tone = tone_.skip(context.frames);
        const float input_gain = input_trim_gain_.skip(context.frames);

        // A still knob marks nothing dirty; see modules/nodes/tubedreamer/README.md.
        clip_circuit_.set_potentiometer(
            drive_pot_, tube_dreamer_circuits::drive_to_position(static_cast<double>(drive)));
        tone_circuit_.set_potentiometer(
            tone_pot_, tube_dreamer_circuits::tone_to_position(static_cast<double>(tone)));
        clip_circuit_.update_matrices_if_dirty();
        tone_circuit_.update_matrices_if_dirty();

        // The loop works in volts in and volts out; see modules/nodes/tubedreamer/README.md.
        {
            SD_ZONE_GROUP(regions::K_INPUT_ZONE, regions::K_GROUP);
            for (std::uint32_t frame = 0; frame < context.frames; ++frame)
            {
                oversampled_scratch_[frame] = input[frame] * input_gain * K_FULL_SCALE_VOLTS;
            }
        }

        const float* upsampled = nullptr;
        {
            SD_ZONE_GROUP(regions::K_UPSAMPLE_ZONE, regions::K_GROUP);
            upsampled = oversampler_->upsample(oversampled_scratch_.data(), context.frames);
        }

        const std::uint32_t frames_oversampled = context.frames * K_OVERSAMPLING_FACTOR;
        {
            SD_ZONE_GROUP(regions::K_LOOP_ZONE, regions::K_GROUP);
            // The circuits are fed forward, so a block at a time is exact (tubedreamer/README.md).
            const std::array<float, 4> values{drive, tone, level_db_, input_trim_db_};
            const PanelValues panel(values.data());
            render_clip(
                panel,
                input_program_.run(panel, upsampled, oversampled_.data(), frames_oversampled),
                frames_oversampled);
            render_tone(panel, frames_oversampled);
            output_program_.run(panel, oversampled_.data(), oversampled_.data(),
                                frames_oversampled);
        }
        flush_dk_statistics(clip_circuit_);

        {
            SD_ZONE_GROUP(regions::K_DOWNSAMPLE_ZONE, regions::K_GROUP);
            // downsample() overwrites [0, frames) of oversampled_scratch_ before the read-back.
            oversampler_->downsample(oversampled_.data(), frames_oversampled,
                                     oversampled_scratch_.data());
        }

        SD_ZONE_GROUP(regions::K_OUTPUT_ZONE, regions::K_GROUP);
        for (std::uint32_t frame = 0; frame < context.frames; ++frame)
        {
            // Level alone ramps per sample; see modules/nodes/tubedreamer/README.md.
            output[frame] = oversampled_scratch_[frame] / K_FULL_SCALE_VOLTS * level_gain_.next() *
                            K_LEVEL_UNITY_GAIN;
        }
    }

    PortLayout TubeDreamer::ports() const
    {
        return {1, 1};
    }

    void TubeDreamer::reset()
    {
        // Zeroing the state vectors is the whole reset; see modules/nodes/tubedreamer/README.md.
        clip_circuit_.reset();
        tone_circuit_.reset();
        for (ProgramSlot* slot :
             {&input_program_, &clip_program_, &tone_program_, &output_program_})
        {
            slot->reset();
        }
        if (oversampler_)
        {
            oversampler_->reset();
        }
    }

    std::uint32_t TubeDreamer::latency_samples() const
    {
        return oversampler_ ? oversampler_->latency_samples() : 0u;
    }

    const char* TubeDreamer::type_id() const
    {
        return "sushidsp.tubedreamer";
    }

    void TubeDreamer::set_drive(float normalized)
    {
        drive_.set_target(normalized);
    }
    void TubeDreamer::set_tone(float normalized)
    {
        tone_.set_target(normalized);
    }

    void TubeDreamer::set_level(float db)
    {
        level_db_ = std::clamp(db, K_MIN_LEVEL_DECIBELS, K_MAX_LEVEL_DECIBELS);
        level_gain_.set_target(decibels_to_gain(level_db_));
    }

    void TubeDreamer::set_input_trim(float db)
    {
        input_trim_db_ = std::clamp(db, K_MIN_INPUT_TRIM_DECIBELS, K_MAX_INPUT_TRIM_DECIBELS);
        input_trim_gain_.set_target(decibels_to_gain(input_trim_db_));
    }

    const ParameterTable<TubeDreamer, 4>& TubeDreamer::parameters()
    {
        static const ParameterTable<TubeDreamer, 4> table{{{
            {{"drive", "Drive", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](TubeDreamer& n, float v)
             {
                 n.set_drive(v);
             },
             [](const TubeDreamer& n)
             {
                 return n.drive_.target();
             }},
            {{"tone", "Tone", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
             [](TubeDreamer& n, float v)
             {
                 n.set_tone(v);
             },
             [](const TubeDreamer& n)
             {
                 return n.tone_.target();
             }},
            {{"level", "Level", K_MIN_LEVEL_DECIBELS, K_MAX_LEVEL_DECIBELS, 0.0f,
              ParamKind::Decibel, "dB"},
             [](TubeDreamer& n, float v)
             {
                 n.set_level(v);
             },
             [](const TubeDreamer& n)
             {
                 return n.level_db_;
             }},
            {{"input_trim", "Input Trim", K_MIN_INPUT_TRIM_DECIBELS, K_MAX_INPUT_TRIM_DECIBELS,
              0.0f, ParamKind::Decibel, "dB"},
             [](TubeDreamer& n, float v)
             {
                 n.set_input_trim(v);
             },
             [](const TubeDreamer& n)
             {
                 return n.input_trim_db_;
             }},
        }}};
        return table;
    }

    float TubeDreamer::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void TubeDreamer::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void TubeDreamer::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    namespace
    {
        std::unique_ptr<AudioNode> make_tube_dreamer(const PrepareInfo&)
        {
            return std::make_unique<TubeDreamer>();
        }
    } // namespace

    const NodeDescriptor& tube_dreamer_descriptor()
    {
        static const NodeDescriptor descriptor{
            "sushidsp.tubedreamer",
            "Tube Dreamer",
            TubeDreamer::parameters().descriptors(),
            TubeDreamer::parameters().count(),
            PortLayout{1, 1},
            &make_tube_dreamer,
        };
        return descriptor;
    }
} // namespace SushiDSP
