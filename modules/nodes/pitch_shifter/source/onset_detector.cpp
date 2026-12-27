/**************************************************************************/
/* onset_detector.cpp                                                     */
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
 * @file onset_detector.cpp
 * @brief Implements the attack detector.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/pitch_shifter/README.md
 */

#include "onset_detector.hpp"

#include <algorithm>
#include <cmath>

namespace SushiDSP::PitchShifterParts
{
    namespace
    {
        constexpr double K_HIGH_PASS_HZ = 3000.0, K_HIGH_PASS_Q = 0.7071;
        constexpr double K_PEAK_SECONDS = 0.012;
        constexpr double K_RISE_SECONDS = 0.020, K_FALL_SECONDS = 0.030;
        constexpr double K_HOLD_SECONDS = 0.050;

        /// @brief How far the peak has to stand over the past, and over silence.
        constexpr float K_LEAP = 1.9f, K_FLOOR = 3.0e-4f;

        /// @brief Returns the step of a one-pole follower.
        float step_of(double seconds, double sample_rate)
        {
            return static_cast<float>(1.0 - std::exp(-1.0 / (seconds * sample_rate)));
        }
    } // namespace

    OnsetDetector::OnsetDetector(double sample_rate)
        : peak_decay_(1.0f - step_of(K_PEAK_SECONDS, sample_rate)),
          past_rise_(step_of(K_RISE_SECONDS, sample_rate)),
          past_fall_(step_of(K_FALL_SECONDS, sample_rate)),
          hold_samples_(static_cast<std::uint32_t>(K_HOLD_SECONDS * sample_rate))
    {
        high_pass_.set_high_pass(sample_rate, K_HIGH_PASS_HZ, K_HIGH_PASS_Q);
    }

    bool OnsetDetector::process_sample(float sample)
    {
        peak_ = std::max(std::fabs(high_pass_.process_sample(sample)), peak_ * peak_decay_);
        const bool struck = held_ == 0 && peak_ > K_LEAP * past_ + K_FLOOR;
        held_ = struck ? hold_samples_ : held_ - (held_ > 0 ? 1u : 0u);
        past_ += (peak_ > past_ ? past_rise_ : past_fall_) * (peak_ - past_);
        return struck;
    }

    void OnsetDetector::reset()
    {
        high_pass_.reset();
        peak_ = 0.0f;
        past_ = 0.0f;
        held_ = 0;
    }
} // namespace SushiDSP::PitchShifterParts
