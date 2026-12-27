/**************************************************************************/
/* rack_preamp.cpp                                                        */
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
 * @file rack_preamp.cpp
 * @brief Implements a two-stage rack preamp to put in front of an amplifier's power section.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_runtime/program.hpp>

namespace
{
    using namespace SushiDSP::Programs;

    /// @brief A preamp of the MIDI age: two overdrive stages, four bands after them. Its knobs
    /// carry the names an amplifier's panel has, so they follow that panel.
    class RackPreamp
    {
        public:
            static constexpr Knob K_KNOBS[] = {
                {"gain", "Gain", "", 0.0f, 10.0f, 6.0f},
                {"bass", "Bass", "", 0.0f, 10.0f, 5.0f},
                {"middle", "Middle", "", 0.0f, 10.0f, 3.5f},
                {"treble", "Treble", "", 0.0f, 10.0f, 6.5f},
                {"presence", "Presence", "", 0.0f, 10.0f, 5.5f},
                {"master", "Master", "", 0.0f, 10.0f, 5.0f},
            };
            static constexpr int K_OVERSAMPLING = 4;

            void prepare(double sample_rate)
            {
                sample_rate_ = sample_rate;
                input_cut_.set(110.0, sample_rate);
                coupling_.set(35.0, sample_rate);
                after_first_.set(9000.0, sample_rate);
                after_second_.set(6500.0, sample_rate);
                rest_.set(12.0, sample_rate);
            }

            void set_knob(int knob, float value)
            {
                const double band = 2.4 * (value - 5.0);
                switch (knob)
                {
                case 0:
                    drive_ = gain_of_decibels(6.0 + 4.0 * value);
                    break;
                case 1:
                    bass_.set_low_shelf(120.0, band, sample_rate_);
                    break;
                case 2:
                    mid_.set_peak(650.0, 0.8, band, sample_rate_);
                    break;
                case 3:
                    treble_.set_high_shelf(2600.0, band, sample_rate_);
                    break;
                case 4:
                    presence_.set_peak(4200.0, 0.9, 0.6 * band, sample_rate_);
                    break;
                default:
                    level_ = value > 0.0f ? gain_of_decibels(5.0 * value - 42.0) : 0.0;
                    break;
                }
            }

            float process(float sample)
            {
                const double first = tube(drive_ * input_cut_.high(sample), 0.25);
                const double second = tube(6.0 * coupling_.high(after_first_.low(first)), -0.15);
                double shaped = bass_.process(after_second_.low(second));
                shaped = treble_.process(mid_.process(shaped));
                return static_cast<float>(level_ * rest_.high(presence_.process(shaped)));
            }

        private:
            /// @brief Bends a signal round a resting point off the middle, as a triode does.
            static double tube(double volts, double rest)
            {
                return hyperbolic_tangent(volts + rest) - hyperbolic_tangent(rest);
            }

            double sample_rate_ = 48000.0;
            double drive_ = 1.0;
            double level_ = 0.0;
            OnePole input_cut_, coupling_, after_first_, after_second_, rest_;
            Biquad bass_, mid_, treble_, presence_;
    };
} // namespace

SUSHIDSP_PROGRAM(RackPreamp);
