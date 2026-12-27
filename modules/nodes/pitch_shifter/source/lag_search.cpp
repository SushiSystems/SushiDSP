/**************************************************************************/
/* lag_search.cpp                                                         */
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
 * @file lag_search.cpp
 * @brief Implements the coarse and fine lag search.
 * @author Mustafa Garip & Sushi Systems
 */

#include "lag_search.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace SushiDSP::PitchShifterParts
{
    namespace
    {
        constexpr double K_WINDOW_SECONDS = 0.020, K_COARSE_RATE_HZ = 6000.0;

        /// @brief How much correlation a shorter lag may give away to a longer one.
        constexpr float K_SHORTER_LAG_TOLERANCE = 0.02f;

        /// @brief The mean square under which a window is silent.
        constexpr float K_SILENCE = 1.0e-10f;

        /// @brief Returns the sum of products of two arrays.
        float dot_product(const float* left, const float* right, std::size_t count)
        {
            constexpr std::size_t K_LANES = 8;
            std::array<float, K_LANES> sums{};
            std::size_t index = 0;
            for (; index + K_LANES <= count; index += K_LANES)
            {
                for (std::size_t lane = 0; lane < K_LANES; ++lane)
                {
                    sums[lane] += left[index + lane] * right[index + lane];
                }
            }
            float total = 0.0f;
            for (const float sum : sums)
            {
                total += sum;
            }
            for (; index < count; ++index)
            {
                total += left[index] * right[index];
            }
            return total;
        }

        /// @brief Returns a correlation over the energies of its two windows, 0 below zero.
        float normalised(float product, float energy, float other_energy)
        {
            const float scale = std::sqrt(energy * std::max(other_energy, 0.0f)) + 1.0e-12f;
            return std::clamp(product / scale, 0.0f, 1.0f);
        }

        /// @brief Returns the sample number a signed distance from another one.
        std::uint64_t moved(std::uint64_t from, std::size_t distance, int direction)
        {
            return direction > 0 ? from + distance : from - distance;
        }
    } // namespace

    LagSearch::LagSearch(double sample_rate, std::size_t longest_lag)
        : decimation_(std::max<std::size_t>(
              1, static_cast<std::size_t>(std::lround(sample_rate / K_COARSE_RATE_HZ)))),
          window_(static_cast<std::size_t>(K_WINDOW_SECONDS * sample_rate)),
          coarse_window_(window_ / decimation_), coarse_(4 * (longest_lag + window_) / decimation_),
          scores_(longest_lag / decimation_ + 2), peaks_(scores_.size())
    {
    }

    void LagSearch::push(float sample)
    {
        partial_sum_ += sample;
        if (++partial_count_ == decimation_)
        {
            coarse_.push(partial_sum_ / static_cast<float>(decimation_));
            partial_sum_ = 0.0f;
            partial_count_ = 0;
        }
    }

    std::size_t LagSearch::score(std::uint64_t end, const LagRange& range, int direction)
    {
        const std::uint64_t window_start = end - coarse_window_;
        const float* window = coarse_.at(window_start);
        const float energy = dot_product(window, window, coarse_window_);
        if (energy < K_SILENCE * static_cast<float>(coarse_window_))
        {
            return 0;
        }

        const std::size_t count = std::min(range.longest - range.shortest + 1, scores_.size());
        const float* first = coarse_.at(moved(window_start, range.shortest, direction));
        float other_energy = dot_product(first, first, coarse_window_);
        for (std::size_t index = 0; index < count; ++index)
        {
            const std::size_t lag = range.shortest + index;
            const float* other = coarse_.at(moved(window_start, lag, direction));
            scores_[index] =
                normalised(dot_product(window, other, coarse_window_), energy, other_energy);
            // Slide the other window's energy to the next lag.
            const float* next = coarse_.at(moved(window_start, lag + 1, direction));
            const float entering = direction > 0 ? next[coarse_window_ - 1] : next[0];
            const float leaving = direction > 0 ? other[0] : other[coarse_window_ - 1];
            other_energy += entering * entering - leaving * leaving;
        }
        return count;
    }

    const std::vector<float>& LagSearch::rank(std::size_t count)
    {
        float highest = 0.0f;
        for (std::size_t index = 0; index < count; ++index)
        {
            const bool is_peak = index > 0 && index + 1 < count &&
                                 scores_[index] > scores_[index - 1] &&
                                 scores_[index] >= scores_[index + 1];
            peaks_[index] = is_peak ? scores_[index] : 0.0f;
            highest = std::max(highest, peaks_[index]);
        }
        return highest > 0.0f ? peaks_ : scores_;
    }

    LagMatch LagSearch::refine(const SampleHistory& history, std::uint64_t end,
                               const LagRange& range, std::size_t coarse_lag, int direction) const
    {
        const std::uint64_t window_start = end - window_;
        const float* window = history.at(window_start);
        const float energy = dot_product(window, window, window_);
        const std::size_t centre = coarse_lag * decimation_;
        const std::size_t first = std::max(range.shortest, centre - decimation_);
        const std::size_t last = std::min(range.longest, centre + decimation_);

        const auto correlation_at = [&](std::size_t lag)
        {
            const float* other = history.at(moved(window_start, lag, direction));
            return normalised(dot_product(window, other, window_), energy,
                              dot_product(other, other, window_));
        };

        std::size_t best = first;
        float highest = correlation_at(first);
        float before = highest, after = highest, previous = highest;
        bool awaits_after = true;
        for (std::size_t lag = first + 1; lag <= last; ++lag)
        {
            const float correlation = correlation_at(lag);
            if (awaits_after)
            {
                after = correlation;
                awaits_after = false;
            }
            if (correlation > highest)
            {
                best = lag;
                highest = correlation;
                before = previous;
                awaits_after = true;
            }
            previous = correlation;
        }

        const float curvature = before - 2.0f * highest + after;
        const bool is_inside = best > first && best < last && curvature < 0.0f;
        const float offset = is_inside ? 0.5f * (before - after) / curvature : 0.0f;
        return {static_cast<double>(best) + std::clamp(offset, -0.5f, 0.5f), highest, is_inside};
    }

    LagMatch LagSearch::find_newer(const SampleHistory& history, std::uint64_t end,
                                   const LagRange& range, float worthwhile)
    {
        const LagRange coarse{std::max<std::size_t>(1, range.shortest / decimation_),
                              range.longest / decimation_};
        const std::uint64_t coarse_end =
            coarse_.written() - (history.written() - end) / decimation_;
        const std::size_t count = score(coarse_end - 1, {coarse.shortest, coarse.longest - 1}, 1);
        if (count == 0)
        {
            return {static_cast<double>(range.longest), 1.0f, true};
        }
        const std::vector<float>& ranked = rank(count);
        const auto best = std::max_element(ranked.begin(), ranked.begin() + count);
        const std::size_t lag = coarse.shortest + static_cast<std::size_t>(best - ranked.begin());
        if (*best < worthwhile)
        {
            return {static_cast<double>(lag * decimation_), *best, false};
        }
        return refine(history, end, range, lag, 1);
    }

    LagMatch LagSearch::find_older(const SampleHistory& history, std::uint64_t end,
                                   const LagRange& range)
    {
        const LagRange coarse{std::max<std::size_t>(1, range.shortest / decimation_),
                              range.longest / decimation_};
        const std::uint64_t coarse_end =
            coarse_.written() - (history.written() - end) / decimation_;
        const std::size_t count = score(coarse_end, coarse, -1);
        if (count == 0)
        {
            return {static_cast<double>(range.shortest), 1.0f, true};
        }
        const std::vector<float>& ranked = rank(count);
        const auto last = ranked.begin() + count;
        const float enough = *std::max_element(ranked.begin(), last) - K_SHORTER_LAG_TOLERANCE;
        const auto place = std::find_if(ranked.begin(), last,
                                        [enough](float score)
                                        {
                                            return score >= enough;
                                        });
        return refine(history, end, range,
                      coarse.shortest + static_cast<std::size_t>(place - ranked.begin()), -1);
    }

    void LagSearch::reset()
    {
        coarse_.reset();
        partial_sum_ = 0.0f;
        partial_count_ = 0;
    }
} // namespace SushiDSP::PitchShifterParts
