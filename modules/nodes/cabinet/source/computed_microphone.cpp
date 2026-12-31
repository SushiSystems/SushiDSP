/**************************************************************************/
/* computed_microphone.cpp                                                */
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
 * @file computed_microphone.cpp
 * @brief Implements the comparison and the limits of a computed microphone.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/computed_microphone.hpp>

#include <algorithm>
#include <tuple>

namespace SushiDSP
{
    namespace
    {
        /// @brief Lists every setting of a microphone.
        auto settings(const ComputedMicrophone& m) noexcept
        {
            return std::tie(m.speaker, m.offset_mm, m.distance_mm, m.angle_deg, m.behind,
                            m.capsule);
        }
    } // namespace

    bool operator==(const ComputedMicrophone& left, const ComputedMicrophone& right) noexcept
    {
        return settings(left) == settings(right);
    }

    ComputedMicrophone within_limits(ComputedMicrophone microphone, std::size_t speakers) noexcept
    {
        using Microphone = ComputedMicrophone;
        const std::uint32_t last = speakers > 0u ? static_cast<std::uint32_t>(speakers - 1u) : 0u;
        microphone.speaker = std::min(microphone.speaker, last);
        microphone.offset_mm = std::clamp(microphone.offset_mm, -Microphone::K_WIDEST_OFFSET_MM,
                                          Microphone::K_WIDEST_OFFSET_MM);
        microphone.distance_mm =
            std::clamp(microphone.distance_mm, Microphone::K_NEAREST_MM, Microphone::K_FARTHEST_MM);
        microphone.angle_deg = std::clamp(microphone.angle_deg, -Microphone::K_WIDEST_ANGLE_DEG,
                                          Microphone::K_WIDEST_ANGLE_DEG);
        return microphone;
    }
} // namespace SushiDSP
