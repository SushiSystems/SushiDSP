/**************************************************************************/
/* falling_level.hpp                                                      */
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
 * @file falling_level.hpp
 * @brief Defines the level a meter shows: it jumps to a peak and falls back slowly.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <algorithm>

namespace ui
{
    /// @brief Holds the peak a meter shows between two louder ones.
    class FallingLevel
    {
        public:
            /// @brief Holds how much of the shown peak is left after a frame.
            static constexpr float K_FALL = 0.86f;

            /// @brief Takes one frame's peak and returns the one to show.
            float update(float peak) noexcept
            {
                shown_ = std::max(peak, shown_ * K_FALL);
                return shown_;
            }

        private:
            float shown_ = 0.0f;
    };
} // namespace ui
