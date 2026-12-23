/**************************************************************************/
/* count_in.cpp                                                           */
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
 * @file count_in.cpp
 * @brief Implements the bars of click that run before the tape does.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/capture/count_in.hpp>

#include <algorithm>
#include <cmath>

namespace SushiDSP
{
    CountIn::CountIn(double sample_rate) : click_(sample_rate)
    {
        click_.set_enabled(true);
    }

    void CountIn::start(std::uint32_t bars, const MusicalClock& clock, double speed,
                        float level) noexcept
    {
        click_.set_level(level);
        counter_.set_speed(speed);
        counter_.seek(0);
        counter_.play();
        const double frames = static_cast<double>(clock.frame_of(bars + 1u, 1)) / counter_.speed();
        frames_left_.store(bars == 0 ? 0 : static_cast<std::uint64_t>(std::llround(frames)),
                           std::memory_order_release);
    }

    void CountIn::cancel() noexcept
    {
        frames_left_.store(0, std::memory_order_release);
    }

    bool CountIn::counting() const noexcept
    {
        return frames_left_.load(std::memory_order_acquire) != 0;
    }

    std::uint32_t CountIn::beats_left(const MusicalClock& clock) const noexcept
    {
        const double frames =
            static_cast<double>(frames_left_.load(std::memory_order_acquire)) * counter_.speed();
        const double beat = static_cast<double>(clock.beat_step_q32()) / 4294967296.0;
        return beat > 0.0 ? static_cast<std::uint32_t>(std::ceil(frames / beat)) : 0u;
    }

    std::uint32_t CountIn::frames_due(std::uint32_t frames) const noexcept
    {
        return static_cast<std::uint32_t>(
            std::min<std::uint64_t>(frames_left_.load(std::memory_order_acquire), frames));
    }

    std::uint32_t CountIn::process(float* const* outputs, std::uint32_t channels,
                                   std::uint32_t frames, const MusicalClock& clock) noexcept
    {
        std::uint64_t left = frames_left_.load(std::memory_order_acquire);
        if (left == 0)
        {
            return 0;
        }
        const auto taken = static_cast<std::uint32_t>(std::min<std::uint64_t>(left, frames));
        click_.process(outputs, channels, taken, counter_, clock);
        counter_.advance(taken);
        // A cancel between the load and here wins.
        frames_left_.compare_exchange_strong(left, left - taken, std::memory_order_acq_rel);
        return taken;
    }
} // namespace SushiDSP
