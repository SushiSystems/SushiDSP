/**************************************************************************/
/* fractional_reader.cpp                                                  */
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
 * @file fractional_reader.cpp
 * @brief Implements the windowed-sinc read.
 * @author Mustafa Garip & Sushi Systems
 */

#include "fractional_reader.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace SushiDSP::PitchShifterParts
{
    namespace
    {
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Returns a sinc of the given cutoff under a raised cosine over the whole kernel.
        double kernel_at(double distance, double cutoff)
        {
            if (std::fabs(distance) >= static_cast<double>(FractionalReader::K_LOOK_AHEAD))
            {
                return 0.0;
            }
            const double angle = K_PI * cutoff * distance;
            const double sinc = std::fabs(angle) < 1.0e-9 ? 1.0 : std::sin(angle) / angle;
            const double window =
                std::cos(K_PI * distance / static_cast<double>(FractionalReader::K_TAPS));
            return cutoff * sinc * window * window;
        }
    } // namespace

    FractionalReader::FractionalReader() : kernels_(K_CUTOFFS * (K_PHASES + 1) * K_TAPS)
    {
        float* tap_value = kernels_.data();
        for (std::size_t semitones = 0; semitones < K_CUTOFFS; ++semitones)
        {
            const double cutoff = std::exp2(-static_cast<double>(semitones) / 12.0);
            for (std::size_t phase = 0; phase <= K_PHASES; ++phase)
            {
                const double fraction = static_cast<double>(phase) / K_PHASES;
                for (std::size_t tap = 0; tap < K_TAPS; ++tap)
                {
                    const double offset = static_cast<double>(tap) - (K_LOOK_AHEAD - 1.0);
                    *tap_value++ = static_cast<float>(kernel_at(fraction - offset, cutoff));
                }
            }
        }
    }

    float FractionalReader::read(const SampleHistory& history, double position,
                                 std::size_t cutoff) const
    {
        const double whole = std::floor(position);
        const double phase = (position - whole) * K_PHASES;
        const auto row = static_cast<std::size_t>(phase);
        const float blend = static_cast<float>(phase - static_cast<double>(row));
        const std::size_t kernel = std::min(cutoff, K_CUTOFFS - 1) * (K_PHASES + 1) + row;
        const float* lower = kernels_.data() + kernel * K_TAPS;
        const float* upper = lower + K_TAPS;
        const float* samples = history.at(static_cast<std::uint64_t>(whole) - (K_LOOK_AHEAD - 1));

        float sum = 0.0f;
        for (std::size_t tap = 0; tap < K_TAPS; ++tap)
        {
            sum += samples[tap] * (lower[tap] + blend * (upper[tap] - lower[tap]));
        }
        return sum;
    }
} // namespace SushiDSP::PitchShifterParts
