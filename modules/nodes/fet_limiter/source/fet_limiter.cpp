/**************************************************************************/
/* fet_limiter.cpp                                                        */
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
 * @file fet_limiter.cpp
 * @brief Implements the limiter.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>

#include <algorithm>
#include <array>
#include <cstddef>

#include <SushiDSP/foundation/core/calibration.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the oversampling of the cell, whose gain moves within a cycle.
        constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 4;

        /// @brief Holds the time constant of the two levels, in milliseconds.
        constexpr float K_SMOOTHING_MS = 20.0f;

        constexpr float K_INPUT_LOW_DB = -12.0f;  ///< Holds the input control's lower end.
        constexpr float K_INPUT_HIGH_DB = 36.0f;  ///< Holds the input control's upper end.
        constexpr float K_OUTPUT_LOW_DB = -36.0f; ///< Holds the output control's lower end.
        constexpr float K_OUTPUT_HIGH_DB = 24.0f; ///< Holds the output control's upper end.
        constexpr float K_ATTACK_LOW_US = 20.0f;  ///< Holds the fastest attack.
        constexpr float K_ATTACK_HIGH_US = 800.0f;   ///< Holds the slowest attack.
        constexpr float K_RELEASE_LOW_MS = 50.0f;    ///< Holds the fastest release.
        constexpr float K_RELEASE_HIGH_MS = 1100.0f; ///< Holds the slowest release.

        /// @brief Holds the ratios of the switch and their names, in order.
        constexpr std::array<double, 4> K_RATIOS = {4.0, 8.0, 12.0, 20.0};
        constexpr const char* K_RATIO_NAMES[] = {"4:1", "8:1", "12:1", "20:1"};

        /// @brief Makes the unit for the registry.
        std::unique_ptr<AudioNode> make_fet_limiter(const PrepareInfo&)
        {
            return std::make_unique<FetLimiter>();
        }
    } // namespace

    fet_limiter::Settings FetLimiter::settings() const noexcept
    {
        const float last = static_cast<float>(K_RATIOS.size() - 1);
        const auto place = static_cast<std::size_t>(std::clamp(ratio_, 0.0f, last) + 0.5f);
        return {K_RATIOS[place], 1.0e-6 * static_cast<double>(attack_us_),
                1.0e-3 * static_cast<double>(release_ms_)};
    }

    void FetLimiter::prepare(const PrepareInfo& info)
    {
        input_gain_.prepare(info.sample_rate, K_SMOOTHING_MS);
        output_gain_.prepare(info.sample_rate, K_SMOOTHING_MS);
        input_gain_.snap(input_gain_.target());
        output_gain_.snap(output_gain_.target());
        oversampler_ = std::make_unique<Oversampler4x>(info.max_block);
        scratch_.assign(info.max_block, 0.0f);
        shaped_.assign(static_cast<std::size_t>(info.max_block) * K_OVERSAMPLING_FACTOR, 0.0f);
        cell_.set(settings());
        cell_.prepare(info.sample_rate * static_cast<double>(K_OVERSAMPLING_FACTOR));
    }

    void FetLimiter::process(ProcessContext& context)
    {
        const float* input = context.inputs[0];
        float* output = context.outputs[0];
        if (oversampler_ == nullptr)
        {
            std::copy(input, input + context.frames, output);
            return;
        }
        cell_.set(settings());
        for (std::uint32_t frame = 0; frame < context.frames; ++frame)
        {
            scratch_[frame] = input[frame] * input_gain_.next();
        }
        const float* raised = oversampler_->upsample(scratch_.data(), context.frames);
        const std::uint32_t raised_frames = context.frames * K_OVERSAMPLING_FACTOR;
        for (std::uint32_t frame = 0; frame < raised_frames; ++frame)
        {
            shaped_[frame] =
                static_cast<float>(cell_.process_sample(static_cast<double>(raised[frame])));
        }
        oversampler_->downsample(shaped_.data(), raised_frames, scratch_.data());
        for (std::uint32_t frame = 0; frame < context.frames; ++frame)
        {
            output[frame] = scratch_[frame] * output_gain_.next();
        }
    }

    PortLayout FetLimiter::ports() const
    {
        return {1, 1};
    }

    void FetLimiter::reset()
    {
        cell_.reset();
        if (oversampler_ != nullptr)
        {
            oversampler_->reset();
        }
    }

    std::uint32_t FetLimiter::latency_samples() const
    {
        return oversampler_ != nullptr ? oversampler_->latency_samples() : 0u;
    }

    const char* FetLimiter::type_id() const
    {
        return "sushidsp.fet_limiter";
    }

    const ParameterTable<FetLimiter, 5>& FetLimiter::parameters()
    {
        static const ParameterTable<FetLimiter, 5> table{{{
            {{"input", "Input", K_INPUT_LOW_DB, K_INPUT_HIGH_DB, 0.0f, ParamKind::Decibel, "dB"},
             [](FetLimiter& unit, float value)
             {
                 unit.input_db_ = std::clamp(value, K_INPUT_LOW_DB, K_INPUT_HIGH_DB);
                 unit.input_gain_.set_target(decibels_to_gain(unit.input_db_));
             },
             [](const FetLimiter& unit)
             {
                 return unit.input_db_;
             }},
            {{"attack", "Attack", K_ATTACK_LOW_US, K_ATTACK_HIGH_US, 200.0f,
              ParamKind::Logarithmic, "us"},
             [](FetLimiter& unit, float value)
             {
                 unit.attack_us_ = std::clamp(value, K_ATTACK_LOW_US, K_ATTACK_HIGH_US);
             },
             [](const FetLimiter& unit)
             {
                 return unit.attack_us_;
             }},
            {{"release", "Release", K_RELEASE_LOW_MS, K_RELEASE_HIGH_MS, 250.0f,
              ParamKind::Logarithmic, "ms"},
             [](FetLimiter& unit, float value)
             {
                 unit.release_ms_ = std::clamp(value, K_RELEASE_LOW_MS, K_RELEASE_HIGH_MS);
             },
             [](const FetLimiter& unit)
             {
                 return unit.release_ms_;
             }},
            {{"ratio", "Ratio", 0.0f, 3.0f, 0.0f, ParamKind::Choice, "", K_RATIO_NAMES},
             [](FetLimiter& unit, float value)
             {
                 unit.ratio_ = std::clamp(value, 0.0f, 3.0f);
             },
             [](const FetLimiter& unit)
             {
                 return unit.ratio_;
             }},
            {{"output", "Output", K_OUTPUT_LOW_DB, K_OUTPUT_HIGH_DB, 0.0f, ParamKind::Decibel,
              "dB"},
             [](FetLimiter& unit, float value)
             {
                 unit.output_db_ = std::clamp(value, K_OUTPUT_LOW_DB, K_OUTPUT_HIGH_DB);
                 unit.output_gain_.set_target(decibels_to_gain(unit.output_db_));
             },
             [](const FetLimiter& unit)
             {
                 return unit.output_db_;
             }},
        }}};
        return table;
    }

    float FetLimiter::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void FetLimiter::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void FetLimiter::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    const NodeDescriptor& fet_limiter_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.fet_limiter",
                                               "FET Limiter",
                                               FetLimiter::parameters().descriptors(),
                                               FetLimiter::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_fet_limiter};
        return descriptor;
    }
} // namespace SushiDSP
