/**************************************************************************/
/* microphone_node.cpp                                                    */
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
 * @file microphone_node.cpp
 * @brief Implements the microphone rig element.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/microphone/microphone_node.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the index of the last pattern the "pattern" parameter counts.
        constexpr float K_LAST_PATTERN = 3.0f;

        /// @brief Names the patterns, in the order the parameter counts them.
        constexpr const char* K_PATTERN_NAMES[] = {"Omni", "Cardioid", "Supercardioid",
                                                   "Figure eight"};
    } // namespace

    MicrophoneNode::MicrophoneNode()
    {
    }

    void MicrophoneNode::prepare(const PrepareInfo&)
    {
    }

    void MicrophoneNode::process(ProcessContext& context)
    {
        const float sign = polarity_inverted_ ? -1.0f : 1.0f;
        const float* input = context.inputs != nullptr ? context.inputs[0] : nullptr;
        float* output = context.outputs[0];
        for (std::uint32_t i = 0; i < context.frames; ++i)
        {
            output[i] = input != nullptr ? input[i] * sign : 0.0f;
        }
    }

    PortLayout MicrophoneNode::ports() const
    {
        return {1, 1};
    }

    void MicrophoneNode::reset()
    {
    }

    const ParameterTable<MicrophoneNode, 4>& MicrophoneNode::parameters()
    {
        static const ParameterTable<MicrophoneNode, 4> table{{{
            {{"pattern", "Pattern", 0.0f, K_LAST_PATTERN, 1.0f, ParamKind::Choice, "",
              K_PATTERN_NAMES},
             [](MicrophoneNode& n, float v)
             {
                 n.pattern_ = static_cast<Pattern>(
                     static_cast<std::uint8_t>(std::clamp(std::round(v), 0.0f, K_LAST_PATTERN)));
             },
             [](const MicrophoneNode& n)
             {
                 return static_cast<float>(static_cast<std::uint8_t>(n.pattern_));
             }},
            {{"proximity", "Proximity", 0.0f, 1.0f, 1.0f, ParamKind::Boolean, ""},
             [](MicrophoneNode& n, float v)
             {
                 n.proximity_ = v >= 0.5f;
             },
             [](const MicrophoneNode& n)
             {
                 return n.proximity_ ? 1.0f : 0.0f;
             }},
            {{"polarity", "Polarity", 0.0f, 1.0f, 0.0f, ParamKind::Boolean, ""},
             [](MicrophoneNode& n, float v)
             {
                 n.polarity_inverted_ = v >= 0.5f;
             },
             [](const MicrophoneNode& n)
             {
                 return n.polarity_inverted_ ? 1.0f : 0.0f;
             }},
            {{"room", "Room Mic", 0.0f, 1.0f, 0.0f, ParamKind::Boolean, ""},
             [](MicrophoneNode& n, float v)
             {
                 n.room_ = v >= 0.5f;
             },
             [](const MicrophoneNode& n)
             {
                 return n.room_ ? 1.0f : 0.0f;
             }},
        }}};
        return table;
    }

    float MicrophoneNode::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void MicrophoneNode::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void MicrophoneNode::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }

    const char* MicrophoneNode::type_id() const
    {
        return "sushidsp.microphone";
    }

    MicrophoneNode::Pattern MicrophoneNode::pattern() const noexcept
    {
        return pattern_;
    }

    bool MicrophoneNode::proximity() const noexcept
    {
        return proximity_;
    }

    bool MicrophoneNode::is_room_microphone() const noexcept
    {
        return room_;
    }

    namespace
    {
        std::unique_ptr<AudioNode> make_microphone(const PrepareInfo&)
        {
            return std::make_unique<MicrophoneNode>();
        }
    } // namespace

    const NodeDescriptor& microphone_descriptor()
    {
        static const NodeDescriptor descriptor{
            "sushidsp.microphone",
            "Microphone",
            MicrophoneNode::parameters().descriptors(),
            MicrophoneNode::parameters().count(),
            PortLayout{1, 1},
            &make_microphone,
        };
        return descriptor;
    }
} // namespace SushiDSP
