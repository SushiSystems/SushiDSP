/**************************************************************************/
/* response_conditioning.cpp                                              */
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
 * @file response_conditioning.cpp
 * @brief Implements the fade and the level of an impulse response.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/io/response_conditioning.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <SushiDSP/foundation/math/fft.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Returns the smallest power of two that is not below a value.
        std::uint32_t next_power_of_two(std::size_t value)
        {
            std::uint32_t size = 1;
            while (size < value)
            {
                size <<= 1;
            }
            return size;
        }
    } // namespace

    void fade_out(std::vector<float>& samples, std::size_t length)
    {
        length = std::min(length, samples.size());
        const std::size_t start = samples.size() - length;
        for (std::size_t i = 0; i < length; ++i)
        {
            const double gain =
                0.5 * (1.0 + std::cos(K_PI * static_cast<double>(i) / static_cast<double>(length)));
            samples[start + i] = static_cast<float>(samples[start + i] * gain);
        }
    }

    double band_level_gain(const std::vector<float>& samples, double sample_rate, float low_hz,
                           float high_hz)
    {
        if (samples.empty())
        {
            return 1.0;
        }

        const std::uint32_t fft_size = next_power_of_two(samples.size() * 2);
        std::vector<float> padded(fft_size, 0.0f);
        std::copy(samples.begin(), samples.end(), padded.begin());
        std::vector<float> real(fft_size, 0.0f);
        std::vector<float> imaginary(fft_size, 0.0f);
        Fft(fft_size).forward(padded.data(), real.data(), imaginary.data());

        const double bin_width = sample_rate / static_cast<double>(fft_size);
        const auto first_bin = static_cast<std::uint32_t>(std::ceil(low_hz / bin_width));
        const auto last_bin = std::min<std::uint32_t>(
            static_cast<std::uint32_t>(std::floor(high_hz / bin_width)), fft_size / 2);
        if (first_bin > last_bin)
        {
            return 1.0;
        }

        double decibel_sum = 0.0;
        for (std::uint32_t bin = first_bin; bin <= last_bin; ++bin)
        {
            const double magnitude =
                std::sqrt(static_cast<double>(real[bin]) * real[bin] +
                          static_cast<double>(imaginary[bin]) * imaginary[bin]);
            decibel_sum += 20.0 * std::log10(std::max(magnitude, 1e-12));
        }
        return std::pow(10.0, -(decibel_sum / (last_bin - first_bin + 1u)) / 20.0);
    }
} // namespace SushiDSP
