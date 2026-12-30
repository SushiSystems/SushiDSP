/**************************************************************************/
/* deconvolver.cpp                                                        */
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
 * @file deconvolver.cpp
 * @brief Implements the division of recordings by the sweep they were made with.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#include <SushiDSP/foundation/deconvolution/deconvolver.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iterator>

#include "sample_count.hpp"

namespace SushiDSP
{
    namespace
    {
        /// @brief Sets the regularisation inside the band, as a power of ten of the median power.
        constexpr double K_INSIDE_EXPONENT = -6.0;

        /// @brief Sets how many octaves above the band the regularisation takes to reach its most.
        constexpr double K_OCTAVES_ABOVE = 0.25;

        /// @brief Holds the band a sweep covers, in bins, and the power it has there.
        struct Band
        {
                std::size_t low = 1;  ///< Holds its lowest bin.
                std::size_t high = 1; ///< Holds its highest bin.
                double power = 0.0;   ///< Holds its median power.
        };

        /// @brief Returns the median power of the bins that carry the sweep.
        double median_power(const std::vector<double>& power)
        {
            constexpr double K_CARRIES = 1e-4;
            const double least = K_CARRIES * *std::max_element(power.begin(), power.end());
            std::vector<double> carrying;
            carrying.reserve(power.size());
            std::copy_if(power.begin(), power.end(), std::back_inserter(carrying),
                         [least](double value)
                         {
                             return value > least;
                         });
            const auto middle = carrying.begin() + static_cast<std::ptrdiff_t>(carrying.size() / 2);
            std::nth_element(carrying.begin(), middle, carrying.end());
            return *middle;
        }

        /// @brief Finds the band from the power averaged over a sixteenth of each frequency.
        Band find_band(const std::vector<double>& power)
        {
            constexpr double K_LOW_SHARE = 0.5;
            constexpr double K_HIGH_SHARE = 0.1;
            constexpr std::size_t K_FEWEST_BINS = 8;
            Band band;
            band.power = median_power(power);
            std::vector<double> sums(power.size() + 1, 0.0);
            for (std::size_t bin = 0; bin < power.size(); ++bin)
            {
                sums[bin + 1] = sums[bin] + power[bin];
            }
            bool is_found = false;
            for (std::size_t bin = 1; bin < power.size(); ++bin)
            {
                const std::size_t end =
                    std::min(bin + std::max(K_FEWEST_BINS, bin / 16), power.size());
                const double mean = (sums[end] - sums[bin]) / static_cast<double>(end - bin);
                if (!is_found && mean >= K_LOW_SHARE * band.power)
                {
                    band.low = bin;
                    is_found = true;
                }
                if (mean >= K_HIGH_SHARE * band.power)
                {
                    band.high = bin;
                }
            }
            return band;
        }

        /// @brief Returns what is added to the sweep's power at a bin before it divides.
        double regularisation(const Band& band, std::size_t bin)
        {
            if (bin == 0)
            {
                return band.power;
            }
            const double place = static_cast<double>(bin);
            const double below = std::log2(static_cast<double>(band.low) / place);
            const double above =
                std::log2(place / static_cast<double>(band.high)) / K_OCTAVES_ABOVE;
            const double outside = std::clamp(std::max(below, above), 0.0, 1.0);
            return band.power * std::pow(10.0, K_INSIDE_EXPONENT * (1.0 - outside));
        }
    } // namespace

    Deconvolver::Deconvolver(const std::vector<float>& sweep, std::size_t longest_recording)
        : fft_(static_cast<std::uint32_t>(power_of_two_over(sweep.size() + longest_recording))),
          inverse_real_(fft_.size()), inverse_imaginary_(fft_.size())
    {
        const std::size_t size = fft_.size();
        std::vector<float> padded(size, 0.0f);
        std::copy(sweep.begin(), sweep.end(), padded.begin());
        fft_.forward(padded.data(), inverse_real_.data(), inverse_imaginary_.data());

        std::vector<double> power(size / 2 + 1);
        for (std::size_t bin = 0; bin < power.size(); ++bin)
        {
            const double real = inverse_real_[bin];
            const double imaginary = inverse_imaginary_[bin];
            power[bin] = real * real + imaginary * imaginary;
        }
        const Band band = find_band(power);
        assert(band.power > 0.0 && "a silent sweep divides nothing");
        for (std::size_t bin = 0; bin < power.size(); ++bin)
        {
            const double divisor = power[bin] + regularisation(band, bin);
            const std::size_t mirrored = (size - bin) % size;
            const auto real = static_cast<float>(inverse_real_[bin] / divisor);
            const auto imaginary = static_cast<float>(-inverse_imaginary_[bin] / divisor);
            inverse_real_[mirrored] = real;
            inverse_imaginary_[mirrored] = -imaginary;
            inverse_real_[bin] = real;
            inverse_imaginary_[bin] = imaginary;
        }
    }

    std::vector<float> Deconvolver::respond(const std::vector<float>& recording,
                                            std::size_t length) const
    {
        assert(recording.size() <= fft_.size() && length <= fft_.size() &&
               "the recording is longer than the division was prepared for");
        const std::size_t size = fft_.size();
        std::vector<float> samples(size, 0.0f);
        std::copy(recording.begin(), recording.end(), samples.begin());
        std::vector<float> real(size);
        std::vector<float> imaginary(size);
        fft_.forward(samples.data(), real.data(), imaginary.data());
        for (std::size_t bin = 0; bin < size; ++bin)
        {
            const float a = real[bin];
            const float b = imaginary[bin];
            real[bin] = a * inverse_real_[bin] - b * inverse_imaginary_[bin];
            imaginary[bin] = a * inverse_imaginary_[bin] + b * inverse_real_[bin];
        }
        fft_.inverse(real.data(), imaginary.data(), samples.data());
        samples.resize(length);
        return samples;
    }
} // namespace SushiDSP
