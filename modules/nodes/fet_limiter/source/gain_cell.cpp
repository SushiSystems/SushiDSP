/**************************************************************************/
/* gain_cell.cpp                                                          */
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
 * @file gain_cell.cpp
 * @brief Implements the limiter's circuit.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/fet_limiter/gain_cell.hpp>

#include <algorithm>
#include <cmath>

namespace SushiDSP::fet_limiter
{
    double rectifier_bias(double ratio) noexcept
    {
        const double rated_volts = (K_RATED_LOSS - 1.0) / K_LOSS_PER_VOLT;
        return (ratio - 1.0) * K_RATED_LOSS / K_LOSS_PER_VOLT - rated_volts;
    }

    void GainCell::prepare(double sample_rate) noexcept
    {
        sample_rate_ = sample_rate;
        derive();
        reset();
    }

    void GainCell::set(const Settings& settings) noexcept
    {
        settings_ = settings;
        derive();
    }

    void GainCell::derive() noexcept
    {
        // The loop closes the capacitor's own time constant down by the ratio.
        const double charge_s = settings_.attack_s * settings_.ratio;
        charge_share_ = 1.0 / (sample_rate_ * charge_s);
        drain_share_ = 1.0 / (sample_rate_ * settings_.release_s);
        bias_ = rectifier_bias(settings_.ratio);
        sensitivity_ = bias_ / K_THRESHOLD;
    }

    double GainCell::process_sample(double input) noexcept
    {
        const double drive = sensitivity_ * std::fabs(input);
        const double before = volts_;
        const double emptied = before / (1.0 + drain_share_);
        volts_ = emptied;
        if (drive / (1.0 + K_LOSS_PER_VOLT * emptied) > bias_ + emptied)
        {
            // The backward Euler step of both nodes is a quadratic; see README.md, "The step".
            const double slope = 1.0 + charge_share_ + drain_share_;
            const double held = before - charge_share_ * bias_;
            const double a = K_LOSS_PER_VOLT * slope;
            const double b = slope - K_LOSS_PER_VOLT * held;
            const double c = -held - charge_share_ * drive;
            volts_ = (std::sqrt(b * b - 4.0 * a * c) - b) / (2.0 * a);
        }
        volts_ = std::min(volts_, K_PINCH_OFF_VOLTS);
        return input / (1.0 + K_LOSS_PER_VOLT * volts_);
    }

    void GainCell::reset() noexcept
    {
        volts_ = 0.0;
    }
} // namespace SushiDSP::fet_limiter
