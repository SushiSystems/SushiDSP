/**************************************************************************/
/* true_peak.hpp                                                          */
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
 * @file true_peak.hpp
 * @brief Declares the reader of the peaks that lie between two samples.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace SushiDSP
{
    /// @brief Reads how high the wave between the samples of one channel goes: it works the signal
    /// out at three points between each two samples, four times the rate, as ITU-R BS.1770-5 asks
    /// of a true-peak meter.
    /// @see modules/nodes/master/README.md, "The true peak"
    class TruePeak
    {
        public:
            /// @brief Holds how many samples each point is worked out from.
            static constexpr std::size_t K_TAPS = 16;

            /// @brief Holds how many samples ago the stretch began that push() reports on.
            static constexpr std::uint32_t K_DELAY = K_TAPS / 2;

            /// @brief Takes the next sample.
            /// @return The largest magnitude from the sample K_DELAY ago up to the one after it.
            float push(float sample) noexcept;

            /// @brief Forgets every sample.
            void reset() noexcept;

        private:
            /// @brief Holds the samples twice over, so the last K_TAPS always lie in one run.
            std::array<float, 2 * K_TAPS> history_{};

            /// @brief Holds where the next sample goes.
            std::size_t next_ = 0;
    };
} // namespace SushiDSP
