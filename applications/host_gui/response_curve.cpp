/**************************************************************************/
/* response_curve.cpp                                                     */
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
 * @file response_curve.cpp
 * @brief Implements the level of an impulse response over the frequencies.
 * @author Mustafa Garip
 */

#include "response_curve.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <SushiDSP/foundation/math/fft.hpp>

std::vector<float> response_curve(const SushiDSP::Ir& response, std::size_t points)
{
    constexpr std::uint32_t K_SMALLEST = 16384;
    std::uint32_t size = K_SMALLEST;
    while (size < response.samples.size())
    {
        size *= 2;
    }
    std::vector<float> padded(size, 0.0f);
    std::copy(response.samples.begin(), response.samples.end(), padded.begin());
    std::vector<float> real(size, 0.0f);
    std::vector<float> imaginary(size, 0.0f);
    SushiDSP::Fft(size).forward(padded.data(), real.data(), imaginary.data());

    const double bins_per_hz = size / response.sample_rate;
    const double octaves = std::log2(K_CURVE_HIGH_HZ / K_CURVE_LOW_HZ);
    const double last_bin = 0.5 * size;
    const auto bin_at = [&](double point)
    {
        const double hz = K_CURVE_LOW_HZ * std::exp2(octaves * point / (points - 1.0));
        return static_cast<std::uint32_t>(std::clamp(hz * bins_per_hz, 0.0, last_bin));
    };
    std::vector<float> curve(points);
    for (std::size_t point = 0; point < points; ++point)
    {
        const std::uint32_t first = bin_at(static_cast<double>(point) - 0.5);
        const std::uint32_t last = bin_at(static_cast<double>(point) + 0.5);
        double power = 0.0;
        for (std::uint32_t bin = first; bin <= last; ++bin)
        {
            power += static_cast<double>(real[bin]) * real[bin] +
                     static_cast<double>(imaginary[bin]) * imaginary[bin];
        }
        power /= last - first + 1u;
        curve[point] = static_cast<float>(10.0 * std::log10(std::max(power, 1e-12)));
    }
    return curve;
}
