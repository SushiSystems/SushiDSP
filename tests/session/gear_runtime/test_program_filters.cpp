/**************************************************************************/
/* test_program_filters.cpp                                               */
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
 * @file test_program_filters.cpp
 * @brief Tests the guest's filters by their gain at a frequency.
 * @author Mustafa Garip
 */

#include <cmath>
#include <complex>
#include <functional>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_runtime/program_filters.hpp>

namespace
{
    using SushiDSP::Programs::Biquad;
    using SushiDSP::Programs::OnePole;

    constexpr double K_RATE = 48000.0;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Filters one sample.
    using Filter = std::function<double(double)>;

    /// @brief Returns a filter's gain at a frequency in decibels, from its impulse response.
    double decibels_at(const Filter& filter, double hertz)
    {
        constexpr int K_SAMPLES = 16384;
        std::complex<double> sum = 0.0;
        for (int sample = 0; sample < K_SAMPLES; ++sample)
        {
            const double output = filter(sample == 0 ? 1.0 : 0.0);
            sum += output * std::polar(1.0, -2.0 * K_PI * hertz * sample / K_RATE);
        }
        return 20.0 * std::log10(std::abs(sum));
    }

    /// @brief Holds half the power, in decibels.
    constexpr double K_HALF_POWER = -3.0102999566398120;

    /// @brief One filter, a frequency and the gain its formula has there.
    struct Point
    {
            const char* name;   ///< The name a failure is reported under.
            Filter (*filter)(); ///< Builds the filter.
            double hertz;       ///< The frequency.
            double decibels;    ///< The expected gain.
    };

    Filter one_pole_low()
    {
        OnePole pole;
        pole.set(1000.0, K_RATE);
        return [pole](double input) mutable
        {
            return pole.low(input);
        };
    }

    Filter one_pole_high()
    {
        OnePole pole;
        pole.set(1000.0, K_RATE);
        return [pole](double input) mutable
        {
            return pole.high(input);
        };
    }

    /// @brief Wraps a set biquad.
    Filter wrapped(Biquad biquad)
    {
        return [biquad](double input) mutable
        {
            return biquad.process(input);
        };
    }

    Filter low_pass()
    {
        Biquad biquad;
        biquad.set_low_pass(1000.0, std::sqrt(0.5), K_RATE);
        return wrapped(biquad);
    }

    Filter high_pass()
    {
        Biquad biquad;
        biquad.set_high_pass(1000.0, std::sqrt(0.5), K_RATE);
        return wrapped(biquad);
    }

    Filter peak()
    {
        Biquad biquad;
        biquad.set_peak(1000.0, 1.0, 9.0, K_RATE);
        return wrapped(biquad);
    }

    Filter low_shelf()
    {
        Biquad biquad;
        biquad.set_low_shelf(1000.0, 6.0, K_RATE);
        return wrapped(biquad);
    }

    Filter high_shelf()
    {
        Biquad biquad;
        biquad.set_high_shelf(1000.0, -6.0, K_RATE);
        return wrapped(biquad);
    }

    class Small_ProgramFilter : public ::testing::TestWithParam<Point>
    {
    };
} // namespace

TEST_P(Small_ProgramFilter, AFilterHasItsFormulasGainAtAFrequency)
{
    const Point& point = GetParam();

    EXPECT_NEAR(decibels_at(point.filter(), point.hertz), point.decibels, 0.01);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_ProgramFilter,
    ::testing::Values(Point{"one_pole_low_at_its_corner", one_pole_low, 1000.0, K_HALF_POWER},
                      Point{"one_pole_low_at_rest", one_pole_low, 0.0, 0.0},
                      Point{"one_pole_high_at_its_corner", one_pole_high, 1000.0, K_HALF_POWER},
                      Point{"one_pole_high_at_the_top", one_pole_high, 24000.0, 0.0},
                      Point{"low_pass_at_its_corner", low_pass, 1000.0, K_HALF_POWER},
                      Point{"low_pass_at_rest", low_pass, 0.0, 0.0},
                      Point{"high_pass_at_its_corner", high_pass, 1000.0, K_HALF_POWER},
                      Point{"high_pass_at_the_top", high_pass, 24000.0, 0.0},
                      Point{"peak_at_its_middle", peak, 1000.0, 9.0},
                      Point{"peak_at_rest", peak, 0.0, 0.0},
                      Point{"low_shelf_at_rest", low_shelf, 0.0, 6.0},
                      Point{"low_shelf_at_its_middle", low_shelf, 1000.0, 3.0},
                      Point{"low_shelf_at_the_top", low_shelf, 24000.0, 0.0},
                      Point{"high_shelf_at_rest", high_shelf, 0.0, 0.0},
                      Point{"high_shelf_at_its_middle", high_shelf, 1000.0, -3.0},
                      Point{"high_shelf_at_the_top", high_shelf, 24000.0, -6.0}),
    [](const auto& row)
    {
        return std::string(row.param.name);
    });
