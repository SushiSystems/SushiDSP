/**************************************************************************/
/* known_cabinet.hpp                                                      */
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
 * @file known_cabinet.hpp
 * @brief Defines a cabinet made of three filters and the errors its measured response is judged by.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/fft.hpp>

namespace TestSupport
{
    constexpr double K_CABINET_RATE = 48000.0;

    /// @brief Returns a signal with silence ahead of it, played through the filters.
    inline std::vector<float> through_cabinet(const std::vector<float>& signal,
                                              std::size_t delay = 0)
    {
        SushiDSP::Biquad high_pass;
        SushiDSP::Biquad peak;
        SushiDSP::Biquad low_pass;
        high_pass.set_high_pass(K_CABINET_RATE, 80.0, 0.7);
        peak.set_peaking(K_CABINET_RATE, 2500.0, 6.0, 2.0);
        low_pass.set_low_pass(K_CABINET_RATE, 5000.0, 0.7);
        std::vector<float> output(delay + signal.size(), 0.0f);
        for (std::size_t n = 0; n < signal.size(); ++n)
        {
            output[delay + n] =
                low_pass.process_sample(peak.process_sample(high_pass.process_sample(signal[n])));
        }
        return output;
    }

    /// @brief Returns the filters' own impulse response.
    inline std::vector<float> cabinet_response(std::size_t length)
    {
        std::vector<float> impulse(length, 0.0f);
        impulse[0] = 1.0f;
        return through_cabinet(impulse);
    }

    /// @brief Holds how far a response is from the true one between 60 Hz and 10 kHz.
    struct ResponseError
    {
            double null_db = 0.0;      ///< Holds the power of the difference over the true power.
            double magnitude_db = 0.0; ///< Holds the largest error of the magnitude.
    };

    /// @brief Compares a response with the true one, both starting at the same moment.
    /// @param gain What the measured response is multiplied by first.
    inline ResponseError response_error(const std::vector<float>& measured,
                                        const std::vector<float>& truth, double gain = 1.0)
    {
        constexpr std::uint32_t K_SIZE = 1u << 15u;
        const SushiDSP::Fft fft(K_SIZE);
        std::vector<float> samples(K_SIZE, 0.0f);
        std::vector<float> a_real(K_SIZE), a_imaginary(K_SIZE), b_real(K_SIZE), b_imaginary(K_SIZE);
        std::copy_n(measured.begin(), std::min<std::size_t>(measured.size(), K_SIZE),
                    samples.begin());
        fft.forward(samples.data(), a_real.data(), a_imaginary.data());
        std::fill(samples.begin(), samples.end(), 0.0f);
        std::copy_n(truth.begin(), std::min<std::size_t>(truth.size(), K_SIZE), samples.begin());
        fft.forward(samples.data(), b_real.data(), b_imaginary.data());

        const auto low = static_cast<std::size_t>(60.0 * K_SIZE / K_CABINET_RATE);
        const auto high = static_cast<std::size_t>(10000.0 * K_SIZE / K_CABINET_RATE);
        double difference = 0.0;
        double power = 0.0;
        ResponseError error;
        for (std::size_t bin = low; bin <= high; ++bin)
        {
            const double real = gain * a_real[bin];
            const double imaginary = gain * a_imaginary[bin];
            difference +=
                std::pow(real - b_real[bin], 2) + std::pow(imaginary - b_imaginary[bin], 2);
            const double true_power =
                std::pow(static_cast<double>(b_real[bin]), 2) + std::pow(b_imaginary[bin], 2);
            power += true_power;
            const double ratio = (real * real + imaginary * imaginary) / true_power;
            error.magnitude_db = std::max(error.magnitude_db, std::abs(10.0 * std::log10(ratio)));
        }
        error.null_db = 10.0 * std::log10(difference / power);
        return error;
    }

    /// @brief Returns the gain that brings one response closest to another.
    inline double closest_gain(const std::vector<float>& measured, const std::vector<float>& truth)
    {
        double product = 0.0;
        double energy = 0.0;
        for (std::size_t n = 0; n < std::min(measured.size(), truth.size()); ++n)
        {
            product += static_cast<double>(measured[n]) * truth[n];
            energy += static_cast<double>(measured[n]) * measured[n];
        }
        return product / energy;
    }
} // namespace TestSupport
