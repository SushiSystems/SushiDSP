/**************************************************************************/
/* tuner.cpp                                                              */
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
 * @file tuner.cpp
 * @brief Implements the tuner's reading of the live input.
 * @author Mustafa Garip & Sushi Systems
 */

#include "tuner.hpp"

#include <cmath>

namespace
{
    /// @brief Holds the time between two measurements, in seconds.
    constexpr double K_PERIOD_S = 0.06;

    /// @brief Holds how long a note stays after it was last heard, in seconds.
    constexpr double K_HOLD_S = 1.2;

    /// @brief Holds how much of a new measurement of the same note is taken.
    constexpr double K_SMOOTHING = 0.35;

    /// @brief Holds the ratio past which a measurement is another note: half a semitone.
    constexpr double K_OTHER_NOTE = 1.0293;
} // namespace

void Tuner::update(const Listen& listen, double sample_rate, double now_seconds)
{
    if (measured_at_ >= 0.0 && now_seconds - measured_at_ < K_PERIOD_S)
    {
        return;
    }
    measured_at_ = now_seconds;
    listen(samples_);
    const std::optional<double> heard = detect_pitch(samples_, sample_rate);
    if (!heard.has_value())
    {
        if (now_seconds - heard_at_ > K_HOLD_S)
        {
            frequency_hz_ = 0.0;
        }
        return;
    }
    heard_at_ = now_seconds;
    const bool same_note = frequency_hz_ > 0.0 && *heard < frequency_hz_ * K_OTHER_NOTE &&
                           *heard > frequency_hz_ / K_OTHER_NOTE;
    frequency_hz_ = same_note ? frequency_hz_ + K_SMOOTHING * (*heard - frequency_hz_) : *heard;
}

void Tuner::reset() noexcept
{
    frequency_hz_ = 0.0;
    measured_at_ = -1.0;
}

std::optional<Note> Tuner::note() const
{
    return frequency_hz_ > 0.0 ? std::optional<Note>(nearest_note(frequency_hz_)) : std::nullopt;
}

double Tuner::frequency_hz() const noexcept
{
    return frequency_hz_;
}
