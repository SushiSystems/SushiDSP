/**************************************************************************/
/* noise_gate.cpp                                                         */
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
 * @file noise_gate.cpp
 * @brief Implements the noise gate pedal node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/noise_gate/noise_gate.hpp>

#include <algorithm>

#include <SushiDSP/foundation/core/calibration.hpp>

#include "gate_detector.hpp"
#include "gate_gain.hpp"

namespace SushiDSP
{
    namespace
    {
        /// @brief Numbers the panel in descriptor order.
        struct Control
        {
                static constexpr std::size_t K_THRESHOLD = 0;  ///< The level that opens the gate.
                static constexpr std::size_t K_HYSTERESIS = 1; ///< How far under it it closes.
                static constexpr std::size_t K_RANGE = 2;      ///< The closed gate's gain.
                static constexpr std::size_t K_ATTACK = 3;     ///< The opening time.
                static constexpr std::size_t K_HOLD = 4;       ///< The least time open.
                static constexpr std::size_t K_RELEASE = 5;    ///< The closing time.
        };

        /// @brief The time a moved control takes to reach 63 % of the way.
        constexpr double K_SMOOTHING_MS = 20.0;

        /// @brief The frames the panel is held still for.
        constexpr std::uint32_t K_CONTROL_FRAMES = 32;

        /// @brief Returns the panel's descriptors, in index order.
        const std::array<ParameterDescriptor, NoiseGate::K_PARAMETER_COUNT>& descriptors()
        {
            // Row order is a contract; rows are only appended.
            static constexpr std::array<ParameterDescriptor, NoiseGate::K_PARAMETER_COUNT> K_ROWS{{
                {"threshold", "Threshold", -90.0f, -10.0f, -55.0f, ParamKind::Decibel, "dB"},
                {"hysteresis", "Hysteresis", 0.0f, 20.0f, 6.0f, ParamKind::Decibel, "dB"},
                {"range", "Range", -90.0f, 0.0f, -80.0f, ParamKind::Decibel, "dB"},
                {"attack", "Attack", 0.05f, 20.0f, 0.3f, ParamKind::Logarithmic, "ms"},
                {"hold", "Hold", 0.0f, 500.0f, 10.0f, ParamKind::Linear, "ms"},
                {"release", "Release", 5.0f, 2000.0f, 250.0f, ParamKind::Logarithmic, "ms"},
            }};
            return K_ROWS;
        }

        /// @brief Makes the node.
        std::unique_ptr<AudioNode> make_noise_gate(const PrepareInfo&)
        {
            return std::make_unique<NoiseGate>();
        }
    } // namespace

    NoiseGate::NoiseGate() : bank_(descriptors())
    {
    }

    NoiseGate::~NoiseGate() = default;

    void NoiseGate::prepare(const PrepareInfo& info)
    {
        bank_.prepare(info.sample_rate, K_SMOOTHING_MS);
        samples_per_ms_ = static_cast<float>(info.sample_rate * 1.0e-3);
        detector_ = std::make_unique<NoiseGateParts::GateDetector>(info.sample_rate);
        gain_ = std::make_unique<NoiseGateParts::GateGain>();
    }

    void NoiseGate::process(ProcessContext& context)
    {
        const float* const input = context.inputs[0];
        float* const output = context.outputs[0];
        for (std::uint32_t first = 0; first < context.frames; first += K_CONTROL_FRAMES)
        {
            const std::uint32_t last = std::min(first + K_CONTROL_FRAMES, context.frames);
            bank_.advance(last - first);
            const float* const panel = bank_.values();
            const float threshold = panel[Control::K_THRESHOLD];
            const NoiseGateParts::GateThresholds thresholds{
                decibels_to_gain(threshold),
                decibels_to_gain(threshold - panel[Control::K_HYSTERESIS]),
                static_cast<std::uint32_t>(panel[Control::K_HOLD] * samples_per_ms_)};
            const NoiseGateParts::GateTravel travel{
                panel[Control::K_RANGE], std::max(panel[Control::K_ATTACK] * samples_per_ms_, 1.0f),
                std::max(panel[Control::K_RELEASE] * samples_per_ms_, 1.0f)};
            for (std::uint32_t frame = first; frame < last; ++frame)
            {
                const float sample = input[frame];
                output[frame] = sample * gain_->process_sample(
                                             detector_->process_sample(sample, thresholds), travel);
            }
        }
    }

    PortLayout NoiseGate::ports() const
    {
        return {1, 1};
    }

    void NoiseGate::reset()
    {
        if (detector_)
        {
            detector_->reset();
            gain_->reset();
        }
    }

    const char* NoiseGate::type_id() const
    {
        return noise_gate_descriptor().id;
    }

    float NoiseGate::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void NoiseGate::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void NoiseGate::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    const ParameterTable<NoiseGate, NoiseGate::K_PARAMETER_COUNT>& NoiseGate::parameters()
    {
        static const ParameterTable<NoiseGate, K_PARAMETER_COUNT> table =
            BankedParameters<NoiseGate, K_PARAMETER_COUNT>::table(descriptors());
        return table;
    }

    const NodeDescriptor& noise_gate_descriptor()
    {
        static const NodeDescriptor descriptor{"sushidsp.noise_gate",
                                               "Noise Gate",
                                               NoiseGate::parameters().descriptors(),
                                               NoiseGate::parameters().count(),
                                               PortLayout{1, 1},
                                               &make_noise_gate};
        return descriptor;
    }
} // namespace SushiDSP
