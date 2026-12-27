/**************************************************************************/
/* splicing_shifter.cpp                                                   */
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
 * @file splicing_shifter.cpp
 * @brief Implements the splicing pitch shifter.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/pitch_shifter/README.md
 */

#include "splicing_shifter.hpp"

#include <algorithm>
#include <cmath>

namespace SushiDSP::PitchShifterParts
{
    namespace
    {
        constexpr double K_SHORTEST_LAG_MS = 2.2, K_LONGEST_LAG_MS = 40.0;
        constexpr double K_LOOK_INTERVAL_MS = 1.3333, K_HISTORY_MS = 130.0;

        /// @brief The fade of a splice, and the milliseconds a raised one may eat of the line.
        constexpr double K_SPLICE_FADE_MS = 10.0, K_RAISED_FADE_MS = 3.5;

        /// @brief The fade into an attack, and the line kept before the attack's first sample.
        constexpr double K_ATTACK_FADE_MS = 2.0, K_ATTACK_GUARD_MS = 1.0;

        /// @brief The period of a low E, which a raised attack has to have recorded before the
        /// reader catches the writer.
        constexpr double K_LONGEST_PERIOD_MS = 13.0;

        /// @brief The delay an attack has to win back to be worth a fade.
        constexpr double K_ATTACK_GAIN_MS = 0.67;

        /// @brief The correlation that lets a lowered reader splice before the line runs out.
        constexpr float K_GOOD_MATCH = 0.985f;

        /// @brief How much better the fine search can score than the coarse one.
        constexpr float K_COARSE_MARGIN = 0.03f;
    } // namespace

    SplicingShifter::SplicingShifter(double sample_rate)
        : samples_per_ms_(sample_rate * 1.0e-3),
          lags_{static_cast<std::size_t>(K_SHORTEST_LAG_MS * samples_per_ms_),
                static_cast<std::size_t>(K_LONGEST_LAG_MS * samples_per_ms_)},
          look_interval_(static_cast<std::uint32_t>(K_LOOK_INTERVAL_MS * samples_per_ms_)),
          history_(static_cast<std::size_t>(K_HISTORY_MS * samples_per_ms_) +
                   2 * FractionalReader::K_TAPS),
          search_(sample_rate, lags_.longest), onset_(sample_rate)
    {
        set_shift(0.0);
        delays_[0] = K_LEAST_DELAY;
    }

    void SplicingShifter::set_shift(double semitones)
    {
        ratio_ = std::exp2(semitones / 12.0);
        cutoff_ = static_cast<std::size_t>(std::ceil(std::max(semitones, 0.0)));
        const double fade_ms = ratio_ > 1.0
                                   ? std::min(K_SPLICE_FADE_MS, K_RAISED_FADE_MS / (ratio_ - 1.0))
                                   : K_SPLICE_FADE_MS;
        splice_samples_ = static_cast<std::uint32_t>(fade_ms * samples_per_ms_);
    }

    double SplicingShifter::least_raised_delay() const
    {
        return K_LEAST_DELAY + (ratio_ - 1.0) * (splice_samples_ + look_interval_);
    }

    double SplicingShifter::attack_delay() const
    {
        if (ratio_ > 1.0)
        {
            return least_raised_delay() +
                   K_LONGEST_PERIOD_MS * samples_per_ms_ * (ratio_ - 1.0) / ratio_;
        }
        return K_LEAST_DELAY + (ratio_ < 1.0 ? K_ATTACK_GUARD_MS * samples_per_ms_ : 0.0);
    }

    float SplicingShifter::process_sample(float input)
    {
        history_.push(input);
        search_.push(input);
        if (onset_.process_sample(input))
        {
            answer_attack();
        }
        else if (++since_look_ >= look_interval_ && readers_ == 1)
        {
            since_look_ = 0;
            if (ratio_ > 1.0)
            {
                send_back();
            }
            else
            {
                bring_forward();
            }
        }
        const float output = mix_readers();
        advance_readers();
        return output;
    }

    void SplicingShifter::splice_to(double delay, std::uint32_t fade_samples, float correlation)
    {
        delays_[readers_] = delay;
        fades_[readers_ - 1] = {0, std::max(fade_samples, 1u), correlation};
        ++readers_;
    }

    void SplicingShifter::answer_attack()
    {
        const double target = attack_delay();
        const double behind = delays_[readers_ - 1] - target;
        if (readers_ < K_READERS && behind > K_ATTACK_GAIN_MS * samples_per_ms_)
        {
            splice_to(target, static_cast<std::uint32_t>(K_ATTACK_FADE_MS * samples_per_ms_), 0.0f);
        }
    }

    void SplicingShifter::bring_forward()
    {
        const double room = delays_[0] - K_LEAST_DELAY;
        const LagRange range{lags_.shortest,
                             std::min(lags_.longest, static_cast<std::size_t>(room))};
        if (range.longest <= range.shortest + 2 * search_.decimation())
        {
            return;
        }
        const bool line_ran_out = room >= static_cast<double>(lags_.longest);
        const std::uint64_t end = history_.written() - static_cast<std::uint64_t>(delays_[0]);
        const LagMatch match = search_.find_newer(
            history_, end, range, line_ran_out ? 0.0f : K_GOOD_MATCH - K_COARSE_MARGIN);
        if (line_ran_out || (match.is_peak && match.correlation >= K_GOOD_MATCH))
        {
            splice_to(delays_[0] - match.lag, splice_samples_, match.correlation);
        }
    }

    void SplicingShifter::send_back()
    {
        if (delays_[0] > least_raised_delay())
        {
            return;
        }
        // The new reader has to outlast its own fade before it is sent back again.
        const double eaten = (ratio_ - 1.0) * (splice_samples_ + 2.0 * look_interval_);
        const LagRange range{
            std::max(lags_.shortest,
                     static_cast<std::size_t>(eaten + K_ATTACK_GUARD_MS * samples_per_ms_)),
            lags_.longest};
        const std::uint64_t end = history_.written() - static_cast<std::uint64_t>(delays_[0]);
        const LagMatch match = search_.find_older(history_, end, range);
        splice_to(delays_[0] + match.lag, splice_samples_, match.correlation);
    }

    float SplicingShifter::mix_readers() const
    {
        const double newest = static_cast<double>(history_.written() - 1);
        float mix = reader_.read(history_, newest - delays_[0], cutoff_);
        for (std::size_t index = 1; index < readers_; ++index)
        {
            const Fade& fade = fades_[index - 1];
            const float in =
                (static_cast<float>(fade.position) + 0.5f) / static_cast<float>(fade.length);
            const float out = 1.0f - in;
            // Hold the power of a sum whose two sides are only partly alike.
            const float level =
                1.0f / std::sqrt(in * in + out * out + 2.0f * fade.correlation * in * out);
            mix =
                level * (out * mix + in * reader_.read(history_, newest - delays_[index], cutoff_));
        }
        return mix;
    }

    void SplicingShifter::advance_readers()
    {
        for (std::size_t index = 0; index < readers_; ++index)
        {
            delays_[index] = std::max<double>(delays_[index] + 1.0 - ratio_, K_LEAST_DELAY);
        }
        std::size_t finished = 0;
        for (std::size_t index = 0; index + 1 < readers_; ++index)
        {
            Fade& fade = fades_[index];
            if (++fade.position >= fade.length)
            {
                finished = index + 1;
            }
        }
        if (finished > 0)
        {
            std::copy(delays_.begin() + finished, delays_.end(), delays_.begin());
            std::copy(fades_.begin() + finished, fades_.end(), fades_.begin());
            readers_ -= finished;
        }
    }

    void SplicingShifter::reset()
    {
        history_.reset();
        search_.reset();
        onset_.reset();
        delays_[0] = ratio_ > 1.0 ? least_raised_delay() : K_LEAST_DELAY;
        readers_ = 1;
        since_look_ = 0;
    }
} // namespace SushiDSP::PitchShifterParts
