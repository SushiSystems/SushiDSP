/**************************************************************************/
/* gate_detector.cpp                                                      */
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
 * @file gate_detector.cpp
 * @brief Implements the gate's detector.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/noise_gate/README.md
 */

#include "gate_detector.hpp"

#include <algorithm>
#include <cmath>

namespace SushiDSP::NoiseGateParts
{
    namespace
    {
        constexpr double K_HUM_HZ = 120.0, K_HISS_HZ = 4000.0, K_FILTER_Q = 0.7071;

        /// @brief The decay of the level a ringing string would still have.
        constexpr double K_RINGING_SECONDS = 0.120;

        /// @brief The most a muted string quickens the release by.
        constexpr float K_FASTEST_FALL = 12.0f;

        /// @brief Returns what a peak keeps of itself per sample.
        float decay_of(double seconds, double sample_rate)
        {
            return static_cast<float>(std::exp(-1.0 / (seconds * sample_rate)));
        }
    } // namespace

    GateDetector::GateDetector(double sample_rate)
        : peak_(sample_rate), ringing_decay_(decay_of(K_RINGING_SECONDS, sample_rate))
    {
        high_pass_.set_high_pass(sample_rate, K_HUM_HZ, K_FILTER_Q);
        low_pass_.set_low_pass(sample_rate, K_HISS_HZ, K_FILTER_Q);
    }

    GateState GateDetector::process_sample(float sample, const GateThresholds& thresholds)
    {
        const float peak = peak_.process_sample(
            std::fabs(low_pass_.process_sample(high_pass_.process_sample(sample))));
        ringing_peak_ = std::max(peak, ringing_peak_ * ringing_decay_);

        if (peak >= thresholds.open_level || (is_open_ && peak >= thresholds.close_level))
        {
            is_open_ = true;
            held_ = thresholds.hold_samples;
        }
        else if (held_ > 0)
        {
            --held_;
        }
        else
        {
            is_open_ = false;
        }

        const float fall = ringing_peak_ / std::max(peak, 1.0e-7f);
        return {is_open_, std::clamp(fall, 1.0f, K_FASTEST_FALL)};
    }

    void GateDetector::reset()
    {
        high_pass_.reset();
        low_pass_.reset();
        peak_.reset();
        ringing_peak_ = 0.0f;
        is_open_ = false;
        held_ = 0;
    }
} // namespace SushiDSP::NoiseGateParts
