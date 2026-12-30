/**************************************************************************/
/* exponential_sweep.cpp                                                  */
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
 * @file exponential_sweep.cpp
 * @brief Implements the exponential sine sweep that measurements play.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/math/exponential_sweep.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_PI = 3.14159265358979323846;
    } // namespace

    std::vector<float> exponential_sweep(double sample_rate, double start_hz, double end_hz,
                                         double seconds, float amplitude)
    {
        assert(sample_rate > 0.0 && seconds > 0.0 && "a sweep needs a rate and a length");
        assert(start_hz > 0.0 && end_hz > start_hz && "a sweep rises from above 0 Hz");
        const double rate = std::log(end_hz / start_hz);
        std::vector<float> sweep(static_cast<std::size_t>(seconds * sample_rate));
        for (std::size_t n = 0; n < sweep.size(); ++n)
        {
            const double t = static_cast<double>(n) / sample_rate;
            sweep[n] =
                amplitude * static_cast<float>(std::sin(2.0 * K_PI * start_hz * seconds / rate *
                                                        (std::exp(t * rate / seconds) - 1.0)));
        }
        return sweep;
    }
} // namespace SushiDSP
