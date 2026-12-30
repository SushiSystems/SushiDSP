/**************************************************************************/
/* knob_tracker.hpp                                                       */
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
 * @file knob_tracker.hpp
 * @brief Declares the memory that tells whether a knob has moved since it was last applied.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cmath>

namespace SushiDSP
{
    /// @brief Remembers the position a filter was last derived for, so that a knob at rest costs no
    /// derivation.
    class KnobTracker
    {
        public:
            /// @brief Reports whether a knob in [0, 1] has moved, and takes its position when it
            /// has. The first call reports true.
            [[nodiscard]] bool take(float position)
            {
                if (std::fabs(position - applied_) <= K_STILL_DISTANCE)
                {
                    return false;
                }
                applied_ = position;
                return true;
            }

        private:
            /// @brief The travel that is no movement.
            static constexpr float K_STILL_DISTANCE = 1.0e-4f;

            /// @brief The position last taken; outside a knob's range before the first.
            float applied_ = -1.0f;
    };
} // namespace SushiDSP
