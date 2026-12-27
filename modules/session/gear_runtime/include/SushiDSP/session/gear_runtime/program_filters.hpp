/**************************************************************************/
/* program_filters.hpp                                                    */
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
 * @file program_filters.hpp
 * @brief Declares the filters most programs need.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/session/gear_runtime/program_math.hpp>

namespace SushiDSP::Programs
{
    /// @brief One resistor and one capacitor, solved by the trapezoidal rule.
    class OnePole
    {
        public:
            /// @brief Sets the corner, held under a quarter of the rate.
            void set(double hertz, double sample_rate) noexcept
            {
                const double angle =
                    K_PI * held_between(hertz, 0.01, 0.25 * sample_rate) / sample_rate;
                const double tangent = sine(angle) / cosine(angle);
                share_ = tangent / (1.0 + tangent);
            }

            /// @brief Returns what passes below the corner.
            double low(double input) noexcept
            {
                const double step = share_ * (input - state_);
                const double output = state_ + step;
                state_ = output + step;
                return output;
            }

            /// @brief Returns what passes above the corner.
            double high(double input) noexcept
            {
                return input - low(input);
            }

        private:
            double share_ = 1.0;
            double state_ = 0.0;
    };

    /// @brief A second-order filter in the transposed direct form, after the bilinear cookbook.
    class Biquad
    {
        public:
            /// @brief Passes what is below the corner.
            void set_low_pass(double hertz, double quality, double sample_rate) noexcept
            {
                const Corner corner(hertz, quality, sample_rate);
                const double side = 0.5 * (1.0 - corner.cosine_of);
                set(side, 2.0 * side, side, 1.0 + corner.alpha, -2.0 * corner.cosine_of,
                    1.0 - corner.alpha);
            }

            /// @brief Passes what is above the corner.
            void set_high_pass(double hertz, double quality, double sample_rate) noexcept
            {
                const Corner corner(hertz, quality, sample_rate);
                const double side = 0.5 * (1.0 + corner.cosine_of);
                set(side, -2.0 * side, side, 1.0 + corner.alpha, -2.0 * corner.cosine_of,
                    1.0 - corner.alpha);
            }

            /// @brief Raises or lowers what is around a frequency.
            void set_peak(double hertz, double quality, double decibels,
                          double sample_rate) noexcept
            {
                const Corner corner(hertz, quality, sample_rate);
                const double root = gain_of_decibels(0.5 * decibels);
                set(1.0 + corner.alpha * root, -2.0 * corner.cosine_of, 1.0 - corner.alpha * root,
                    1.0 + corner.alpha / root, -2.0 * corner.cosine_of, 1.0 - corner.alpha / root);
            }

            /// @brief Raises or lowers what is below a frequency.
            void set_low_shelf(double hertz, double decibels, double sample_rate) noexcept
            {
                set_shelf(hertz, decibels, sample_rate, 1.0);
            }

            /// @brief Raises or lowers what is above a frequency.
            void set_high_shelf(double hertz, double decibels, double sample_rate) noexcept
            {
                set_shelf(hertz, decibels, sample_rate, -1.0);
            }

            /// @brief Filters one sample.
            double process(double input) noexcept
            {
                const double output = forward_[0] * input + first_;
                first_ = forward_[1] * input - back_[0] * output + second_;
                second_ = forward_[2] * input - back_[1] * output;
                return output;
            }

        private:
            /// @brief Holds the angle of a corner and its half width.
            struct Corner
            {
                    Corner(double hertz, double quality, double sample_rate) noexcept
                    {
                        const double angle = 2.0 * K_PI *
                                             held_between(hertz, 0.01, 0.49 * sample_rate) /
                                             sample_rate;
                        cosine_of = cosine(angle);
                        alpha = sine(angle) / (2.0 * quality);
                    }

                    double cosine_of; ///< Holds the cosine of the corner's angle.
                    double alpha;     ///< Holds the sine over twice the quality.
            };

            /// @brief Sets a shelf; @p side is 1 for the low one and -1 for the high one.
            void set_shelf(double hertz, double decibels, double sample_rate, double side) noexcept
            {
                const Corner corner(hertz, 0.70710678118654752440, sample_rate);
                const double root = gain_of_decibels(0.5 * decibels);
                const double turn = side * corner.cosine_of;
                const double width = 2.0 * square_root(root) * corner.alpha;
                const double sum = root + 1.0, difference = root - 1.0;
                set(root * (sum - difference * turn + width),
                    side * 2.0 * root * (difference - sum * turn),
                    root * (sum - difference * turn - width), sum + difference * turn + width,
                    side * -2.0 * (difference + sum * turn), sum + difference * turn - width);
            }

            /// @brief Takes the six coefficients and divides them by the fourth.
            void set(double b0, double b1, double b2, double a0, double a1, double a2) noexcept
            {
                forward_[0] = b0 / a0;
                forward_[1] = b1 / a0;
                forward_[2] = b2 / a0;
                back_[0] = a1 / a0;
                back_[1] = a2 / a0;
            }

            double forward_[3] = {1.0, 0.0, 0.0};
            double back_[2] = {0.0, 0.0};
            double first_ = 0.0;
            double second_ = 0.0;
    };
} // namespace SushiDSP::Programs
