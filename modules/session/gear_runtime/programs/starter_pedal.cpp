/**************************************************************************/
/* starter_pedal.cpp                                                      */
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
 * @file starter_pedal.cpp
 * @brief Shows the least a program is; sd gear new copies it under another name.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_runtime/program.hpp>

namespace
{
    using namespace SushiDSP::Programs;

    /// @brief A clipper with three knobs, to start from.
    class StarterPedal
    {
        public:
            static constexpr Knob K_KNOBS[] = {
                {"drive", "Drive", "dB", 0.0f, 40.0f, 20.0f},
                {"tone", "Tone", "Hz", 500.0f, 8000.0f, 3000.0f},
                {"level", "Level", "dB", -40.0f, 0.0f, -12.0f},
            };

            /// @brief Runs at four times the rig's rate, so the clipper folds little back.
            static constexpr int K_OVERSAMPLING = 4;

            /// @brief Hears the rate process() will run at, before any knob is set.
            void prepare(double sample_rate)
            {
                sample_rate_ = sample_rate;
            }

            /// @brief Hears where a knob stands, by its place in K_KNOBS.
            void set_knob(int knob, float value)
            {
                switch (knob)
                {
                case 0:
                    drive_ = gain_of_decibels(value);
                    break;
                case 1:
                    tone_.set(value, sample_rate_);
                    break;
                default:
                    level_ = gain_of_decibels(value);
                    break;
                }
            }

            /// @brief Returns one sample for each it is given.
            float process(float sample)
            {
                return static_cast<float>(level_ * tone_.low(hyperbolic_tangent(drive_ * sample)));
            }

        private:
            double sample_rate_ = 48000.0;
            double drive_ = 1.0;
            double level_ = 1.0;
            OnePole tone_;
    };
} // namespace

SUSHIDSP_PROGRAM(StarterPedal);
