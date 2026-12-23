/**************************************************************************/
/* loudness_meter.cpp                                                     */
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
 * @file loudness_meter.cpp
 * @brief Implements the meter of a mix's loudness and true peak.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/master/loudness_meter.hpp>

#include <algorithm>
#include <cmath>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Holds the loudness of a mean square of one, as BS.1770-5 sets it.
        constexpr double K_OFFSET = -0.691;

        /// @brief Holds the loudness under which a block never counts, in LUFS.
        constexpr double K_ABSOLUTE_GATE = -70.0;

        /// @brief Holds how far under the mean a block still counts, in LU.
        constexpr double K_RELATIVE_GATE = -10.0;

        /// @brief Returns the loudness of a mean square.
        double loudness_of(double mean_square) noexcept
        {
            return mean_square > 0.0 ? std::max(static_cast<double>(K_LOUDNESS_FLOOR),
                                                K_OFFSET + 10.0 * std::log10(mean_square))
                                     : static_cast<double>(K_LOUDNESS_FLOOR);
        }

        /// @brief Sets the first stage of the K-weighting: the shelf of a head.
        void set_head_shelf(Biquad& filter, double sample_rate)
        {
            constexpr double K_CORNER_HZ = 1681.974450955533;
            constexpr double K_GAIN_DB = 3.999843853973347;
            constexpr double K_Q = 0.7071752369554196;
            const double k = std::tan(K_PI * K_CORNER_HZ / sample_rate);
            const double high = std::pow(10.0, K_GAIN_DB / 20.0);
            const double band = std::pow(high, 0.4996667741545416);
            const double a0 = 1.0 + k / K_Q + k * k;
            filter.set_coefficients((high + band * k / K_Q + k * k) / a0, 2.0 * (k * k - high) / a0,
                                    (high - band * k / K_Q + k * k) / a0,
                                    2.0 * (k * k - 1.0) / a0, (1.0 - k / K_Q + k * k) / a0);
        }

        /// @brief Sets the second stage of the K-weighting: the high-pass.
        void set_low_cut(Biquad& filter, double sample_rate)
        {
            constexpr double K_CORNER_HZ = 38.13547087602444;
            constexpr double K_Q = 0.5003270373238773;
            const double k = std::tan(K_PI * K_CORNER_HZ / sample_rate);
            const double a0 = 1.0 + k / K_Q + k * k;
            filter.set_coefficients(1.0, -2.0, 1.0, 2.0 * (k * k - 1.0) / a0,
                                    (1.0 - k / K_Q + k * k) / a0);
        }
    } // namespace

    void LoudnessMeter::prepare(double sample_rate)
    {
        for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
        {
            set_head_shelf(shelf_[channel], sample_rate);
            set_low_cut(high_pass_[channel], sample_rate);
            shelf_[channel].reset();
            high_pass_[channel].reset();
            peaks_[channel].reset();
        }
        piece_frames_ = static_cast<std::uint32_t>(std::max(1L, std::lround(sample_rate / 10.0)));
        pieces_.fill(0.0);
        piece_count_ = 0;
        frames_in_piece_ = 0;
        sum_in_piece_ = 0.0;
        momentary_.store(0.0, std::memory_order_relaxed);
        short_term_.store(0.0, std::memory_order_relaxed);
        restart();
    }

    void LoudnessMeter::restart() noexcept
    {
        restart_.store(true, std::memory_order_release);
    }

    double LoudnessMeter::mean_of_last(std::size_t pieces) const noexcept
    {
        double sum = 0.0;
        for (std::size_t back = 1; back <= pieces && back <= piece_count_; ++back)
        {
            sum += pieces_[static_cast<std::size_t>((piece_count_ - back) % pieces_.size())];
        }
        return sum / static_cast<double>(pieces);
    }

    void LoudnessMeter::end_piece() noexcept
    {
        pieces_[static_cast<std::size_t>(piece_count_ % pieces_.size())] =
            sum_in_piece_ / static_cast<double>(piece_frames_);
        ++piece_count_;
        counted_pieces_ = piece_counts_ ? counted_pieces_ + 1u : 0u;
        sum_in_piece_ = 0.0;
        frames_in_piece_ = 0;
        piece_counts_ = true;

        const double block = mean_of_last(K_MOMENTARY_PIECES);
        momentary_.store(block, std::memory_order_relaxed);
        short_term_.store(mean_of_last(K_SHORT_TERM_PIECES), std::memory_order_relaxed);
        const double loudness = loudness_of(block);
        if (counted_pieces_ >= K_MOMENTARY_PIECES && loudness > K_ABSOLUTE_GATE)
        {
            const auto index = static_cast<std::size_t>((loudness - K_ABSOLUTE_GATE) * 10.0);
            Bin& bin = bins_[std::min(index, K_BINS - 1)];
            bin.energy.store(bin.energy.load(std::memory_order_relaxed) + block,
                             std::memory_order_relaxed);
            bin.blocks.fetch_add(1, std::memory_order_release);
        }
    }

    void LoudnessMeter::process(const float* const* channels, std::uint32_t frames,
                                bool counts) noexcept
    {
        if (restart_.exchange(false, std::memory_order_acq_rel))
        {
            for (Bin& bin : bins_)
            {
                bin.blocks.store(0, std::memory_order_relaxed);
                bin.energy.store(0.0, std::memory_order_relaxed);
            }
            for (TruePeak& peak : peaks_)
            {
                peak.reset();
            }
            highest_peak_.store(0.0f, std::memory_order_relaxed);
            counted_pieces_ = 0;
            sum_in_piece_ = 0.0;
            frames_in_piece_ = 0;
        }
        float highest = 0.0f;
        for (std::uint32_t frame = 0; frame < frames; ++frame)
        {
            for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
            {
                const float sample = channels[channel][frame];
                const double weighted = high_pass_[channel].process_sample(
                    shelf_[channel].process_sample(sample));
                sum_in_piece_ += weighted * weighted;
                highest = std::max(highest, peaks_[channel].push(sample));
            }
            piece_counts_ = piece_counts_ && counts;
            if (++frames_in_piece_ == piece_frames_)
            {
                end_piece();
            }
        }
        if (counts && highest > highest_peak_.load(std::memory_order_relaxed))
        {
            highest_peak_.store(highest, std::memory_order_relaxed);
        }
    }

    LoudnessReading LoudnessMeter::read() const noexcept
    {
        const auto mean_from = [this](std::size_t first_bin)
        {
            std::uint64_t blocks = 0;
            double energy = 0.0;
            for (std::size_t index = first_bin; index < K_BINS; ++index)
            {
                blocks += bins_[index].blocks.load(std::memory_order_acquire);
                energy += bins_[index].energy.load(std::memory_order_relaxed);
            }
            return blocks > 0 ? energy / static_cast<double>(blocks) : 0.0;
        };
        const double gate = loudness_of(mean_from(0)) + K_RELATIVE_GATE;
        const auto first = static_cast<std::size_t>(std::max(0.0, (gate - K_ABSOLUTE_GATE) * 10.0));

        LoudnessReading reading;
        reading.momentary =
            static_cast<float>(loudness_of(momentary_.load(std::memory_order_relaxed)));
        reading.short_term =
            static_cast<float>(loudness_of(short_term_.load(std::memory_order_relaxed)));
        reading.integrated = static_cast<float>(loudness_of(mean_from(first)));
        const float peak = highest_peak_.load(std::memory_order_relaxed);
        reading.true_peak =
            peak > 0.0f ? std::max(K_LOUDNESS_FLOOR, 20.0f * std::log10(peak)) : K_LOUDNESS_FLOOR;
        return reading;
    }
} // namespace SushiDSP
