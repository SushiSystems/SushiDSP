/**************************************************************************/
/* marker.cpp                                                             */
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
 * @file marker.cpp
 * @brief Implements the marker of a test tone and the search for it.
 * @author Mustafa Garip
 */

#include "marker.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>

#include <SushiDSP/foundation/io/response_conditioning.hpp>
#include <SushiDSP/foundation/math/exponential_sweep.hpp>
#include <SushiDSP/foundation/math/fft.hpp>

#include "sample_count.hpp"

namespace SushiDSP
{
    namespace
    {
        constexpr double K_MARKER_SECONDS = 0.1;
        constexpr double K_MARKER_FADE_SECONDS = 0.01;
        constexpr double K_MARKER_START_HZ = 200.0;
        constexpr double K_MARKER_END_HZ = 8000.0;

        /// @brief Sets how many points the correlation is read at between two samples.
        constexpr std::size_t K_LAG_STEPS = 8;

        /// @brief Holds a signal's spectrum.
        struct Spectrum
        {
                std::vector<float> real;      ///< Holds the real parts.
                std::vector<float> imaginary; ///< Holds the imaginary parts.
        };

        /// @brief Transforms a stretch of a signal, zeroes behind it.
        Spectrum spectrum_of(const Fft& fft, const float* samples, std::size_t length)
        {
            std::vector<float> padded(fft.size(), 0.0f);
            std::copy_n(samples, length, padded.begin());
            Spectrum spectrum{std::vector<float>(fft.size()), std::vector<float>(fft.size())};
            fft.forward(padded.data(), spectrum.real.data(), spectrum.imaginary.data());
            return spectrum;
        }

        /// @brief Multiplies a spectrum by the conjugate of another, in place.
        void multiply_by_conjugate(Spectrum& spectrum, const Spectrum& other)
        {
            for (std::size_t bin = 0; bin < spectrum.real.size(); ++bin)
            {
                const float real = spectrum.real[bin];
                const float imaginary = spectrum.imaginary[bin];
                spectrum.real[bin] = real * other.real[bin] + imaginary * other.imaginary[bin];
                spectrum.imaginary[bin] = imaginary * other.real[bin] - real * other.imaginary[bin];
            }
        }
    } // namespace

    std::vector<float> make_marker(double sample_rate)
    {
        std::vector<float> marker = exponential_sweep(sample_rate, K_MARKER_START_HZ,
                                                      K_MARKER_END_HZ, K_MARKER_SECONDS, 1.0f);
        const auto fade = static_cast<std::size_t>(K_MARKER_FADE_SECONDS * sample_rate);
        fade_out(marker, fade);
        std::reverse(marker.begin(), marker.end());
        fade_out(marker, fade);
        std::reverse(marker.begin(), marker.end());
        return marker;
    }

    std::vector<float> agreement(const std::vector<float>& signal,
                                 const std::vector<float>& pattern, std::size_t begin,
                                 std::size_t places)
    {
        if (signal.size() < begin + pattern.size())
        {
            return {};
        }
        places = std::min(places, signal.size() - begin - pattern.size() + 1);
        const std::size_t size = power_of_two_over(8 * pattern.size());
        const std::size_t step = size - pattern.size() + 1;
        const Fft fft(static_cast<std::uint32_t>(size));
        const Spectrum wanted = spectrum_of(fft, pattern.data(), pattern.size());
        std::vector<float> correlation(size);
        std::vector<float> result(places);
        for (std::size_t first = 0; first < places; first += step)
        {
            const std::size_t from = begin + first;
            Spectrum block =
                spectrum_of(fft, signal.data() + from, std::min(size, signal.size() - from));
            multiply_by_conjugate(block, wanted);
            fft.inverse(block.real.data(), block.imaginary.data(), correlation.data());
            const std::size_t count = std::min(step, places - first);
            for (std::size_t place = 0; place < count; ++place)
            {
                result[first + place] = std::abs(correlation[place]);
            }
        }
        return result;
    }

    double likeness(const std::vector<float>& signal, const std::vector<float>& pattern,
                    std::size_t place)
    {
        assert(place + pattern.size() <= signal.size() && "the pattern reaches past the signal");
        double product = 0.0;
        double signal_energy = 0.0;
        double pattern_energy = 0.0;
        for (std::size_t n = 0; n < pattern.size(); ++n)
        {
            const double a = signal[place + n];
            const double b = pattern[n];
            product += a * b;
            signal_energy += a * a;
            pattern_energy += b * b;
        }
        const double energy = signal_energy * pattern_energy;
        return energy > 0.0 ? std::abs(product) / std::sqrt(energy) : 0.0;
    }

    double lag_between(const std::vector<float>& signal, std::size_t earlier, std::size_t later,
                       std::size_t length, std::size_t furthest)
    {
        assert(std::max(earlier, later) + length <= signal.size() && "a stretch leaves the signal");
        const std::size_t size = power_of_two_over(2 * length);
        const Fft fft(static_cast<std::uint32_t>(size));
        Spectrum product = spectrum_of(fft, signal.data() + later, length);
        multiply_by_conjugate(product, spectrum_of(fft, signal.data() + earlier, length));

        // Zeroes above the old Nyquist bin read the correlation between its samples.
        const std::size_t fine_size = size * K_LAG_STEPS;
        Spectrum fine{std::vector<float>(fine_size, 0.0f), std::vector<float>(fine_size, 0.0f)};
        const std::size_t half = size / 2;
        std::copy_n(product.real.begin(), half, fine.real.begin());
        std::copy_n(product.imaginary.begin(), half, fine.imaginary.begin());
        std::copy(product.real.begin() + static_cast<std::ptrdiff_t>(half + 1), product.real.end(),
                  fine.real.end() - static_cast<std::ptrdiff_t>(half - 1));
        std::copy(product.imaginary.begin() + static_cast<std::ptrdiff_t>(half + 1),
                  product.imaginary.end(),
                  fine.imaginary.end() - static_cast<std::ptrdiff_t>(half - 1));
        std::vector<float> correlation(fine_size);
        Fft(static_cast<std::uint32_t>(fine_size))
            .inverse(fine.real.data(), fine.imaginary.data(), correlation.data());

        const auto at = [&correlation, fine_size](std::ptrdiff_t place)
        {
            const auto wrapped = place < 0 ? place + static_cast<std::ptrdiff_t>(fine_size) : place;
            return static_cast<double>(correlation[static_cast<std::size_t>(wrapped)]);
        };
        const auto reach = static_cast<std::ptrdiff_t>(std::min(furthest, half - 1) * K_LAG_STEPS);
        std::ptrdiff_t best = 0;
        for (std::ptrdiff_t place = -reach; place <= reach; ++place)
        {
            best = at(place) > at(best) ? place : best;
        }
        const double before = at(best - 1);
        const double after = at(best + 1);
        const double curve = before - 2.0 * at(best) + after;
        const double shift = curve < 0.0 ? 0.5 * (before - after) / curve : 0.0;
        return (static_cast<double>(best) + shift) / static_cast<double>(K_LAG_STEPS);
    }
} // namespace SushiDSP
