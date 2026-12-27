/**************************************************************************/
/* sine_gain.hpp                                                          */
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
 * @file sine_gain.hpp
 * @brief Measures the gain of a stage at one frequency.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/foundation/circuits/README.md
 */

#pragma once

#include <cmath>
#include <cstddef>

namespace TestSupport
{
    /// @brief Returns the gain of a stage for one sine: the output's part at the sine's own
    /// frequency over eight periods, read once the stage has settled.
    /// @tparam Stage A type with process_sample(float).
    /// @param settle_seconds How long the stage runs before the reading.
    /// @pre sample_rate / frequency_hz is a whole number.
    template <typename Stage>
    double sine_gain(Stage& stage, double sample_rate, double frequency_hz, double settle_seconds,
                     double amplitude = 1.0)
    {
        constexpr double K_TWO_PI = 6.283185307179586;
        const auto period = static_cast<std::size_t>(std::lround(sample_rate / frequency_hz));
        const std::size_t settled =
            period * static_cast<std::size_t>(std::ceil(settle_seconds * frequency_hz));
        const std::size_t measured = 8 * period;
        double in_phase = 0.0;
        double quadrature = 0.0;
        for (std::size_t n = 0; n < settled + measured; ++n)
        {
            const double angle =
                K_TWO_PI * static_cast<double>(n % period) / static_cast<double>(period);
            const double output =
                stage.process_sample(static_cast<float>(amplitude * std::sin(angle)));
            const double weight = n < settled ? 0.0 : output;
            in_phase += weight * std::sin(angle);
            quadrature += weight * std::cos(angle);
        }
        return 2.0 * std::hypot(in_phase, quadrature) / (amplitude * static_cast<double>(measured));
    }
} // namespace TestSupport
