/**************************************************************************/
/* pitch_shifter.cpp                                                      */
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
 * @file pitch_shifter.cpp
 * @brief Implements the pitch shifter pedal node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/pitch_shifter/pitch_shifter.hpp>

#include <algorithm>

#include <SushiDSP/foundation/core/calibration.hpp>

#include "splicing_shifter.hpp"

namespace SushiDSP
{
    namespace
    {
        /// @brief Numbers the panel in descriptor order.
        struct Control
        {
                static constexpr std::size_t K_INTERVAL = 0; ///< The interval, in semitones.
                static constexpr std::size_t K_FINE = 1;     ///< The detune, in cents.
                static constexpr std::size_t K_MIX = 2;      ///< The shifted signal's share.
                static constexpr std::size_t K_LEVEL = 3;    ///< The output level.
        };

        constexpr const char* K_INTERVAL_NAMES[] = {
            "-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3",  "-2",  "-1", "0",
            "+1",  "+2",  "+3",  "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12"};

        /// @brief The interval the first name stands for, in semitones.
        constexpr float K_LOWEST_INTERVAL = -12.0f;

        /// @brief The time a moved control takes to reach 63 % of the way.
        constexpr double K_SMOOTHING_MS = 20.0;

        /// @brief The frames the panel is held still for.
        constexpr std::uint32_t K_CONTROL_FRAMES = 32;

        /// @brief Returns the panel's descriptors, in index order.
        const std::array<ParameterDescriptor, PitchShifter::K_PARAMETER_COUNT>& descriptors()
        {
            // Row order is a contract; rows are only appended.
            static constexpr std::array<ParameterDescriptor, PitchShifter::K_PARAMETER_COUNT>
                K_ROWS{{
                    {"interval", "Interval", 0.0f, 24.0f, 10.0f, ParamKind::Choice, "st",
                     K_INTERVAL_NAMES},
                    {"fine", "Fine", -50.0f, 50.0f, 0.0f, ParamKind::Linear, "cent"},
                    {"mix", "Mix", 0.0f, 1.0f, 1.0f, ParamKind::Linear, ""},
                    {"level", "Level", -24.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"},
                }};
            return K_ROWS;
        }

        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_pitch_shifter(const PrepareInfo&)
        {
            return std::make_unique<PitchShifter>();
        }
    } // namespace

    PitchShifter::PitchShifter() : bank_(descriptors())
    {
    }

    PitchShifter::~PitchShifter() = default;

    void PitchShifter::prepare(const PrepareInfo& info)
    {
        bank_.prepare(info.sample_rate, K_SMOOTHING_MS);
        shifter_ = std::make_unique<PitchShifterParts::SplicingShifter>(info.sample_rate);
    }

    void PitchShifter::process(ProcessContext& context)
    {
        const float* const input = context.inputs[0];
        float* const output = context.outputs[0];
        for (std::uint32_t first = 0; first < context.frames; first += K_CONTROL_FRAMES)
        {
            const std::uint32_t last = std::min(first + K_CONTROL_FRAMES, context.frames);
            bank_.advance(last - first);
            const float* const panel = bank_.values();
            shifter_->set_shift(
                static_cast<double>(K_LOWEST_INTERVAL + panel[Control::K_INTERVAL]) +
                static_cast<double>(panel[Control::K_FINE]) * 0.01);
            const float level = decibels_to_gain(panel[Control::K_LEVEL]);
            const float shifted = level * panel[Control::K_MIX];
            const float dry = level - shifted;
            for (std::uint32_t frame = first; frame < last; ++frame)
            {
                const float moved = shifter_->process_sample(input[frame]);
                output[frame] = shifted * moved + dry * shifter_->delayed_input();
            }
        }
    }

    PortLayout PitchShifter::ports() const
    {
        return {1, 1};
    }

    void PitchShifter::reset()
    {
        if (shifter_)
        {
            shifter_->reset();
        }
    }

    std::uint32_t PitchShifter::latency_samples() const
    {
        return shifter_ ? PitchShifterParts::SplicingShifter::K_LEAST_DELAY : 0;
    }

    const char* PitchShifter::type_id() const
    {
        return pitch_shifter_descriptor().id;
    }

    float PitchShifter::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void PitchShifter::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void PitchShifter::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    const ParameterTable<PitchShifter, PitchShifter::K_PARAMETER_COUNT>& PitchShifter::parameters()
    {
        static const ParameterTable<PitchShifter, K_PARAMETER_COUNT> table =
            BankedParameters<PitchShifter, K_PARAMETER_COUNT>::table(descriptors());
        return table;
    }

    const NodeDescriptor& pitch_shifter_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.pitch_shifter",
                                               "Pitch Shifter",
                                               PitchShifter::parameters().descriptors(),
                                               PitchShifter::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_pitch_shifter};
        return descriptor;
    }
} // namespace SushiDSP
