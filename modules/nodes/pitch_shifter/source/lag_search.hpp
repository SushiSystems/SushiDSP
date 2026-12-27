/**************************************************************************/
/* lag_search.hpp                                                         */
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
 * @file lag_search.hpp
 * @brief Declares the search for the lag at which a history repeats itself.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "sample_history.hpp"

namespace SushiDSP::PitchShifterParts
{
    /// @brief A lag, and how alike the history is on both of its ends.
    struct LagMatch
    {
            double lag;        ///< In samples, between two of them where the peak lies there.
            float correlation; ///< Normalised, in [0, 1].
            bool is_peak;      ///< Whether a longer and a shorter lag are both less alike.
    };

    /// @brief The lags a search may answer with, in samples.
    struct LagRange
    {
            std::size_t shortest; ///< The least lag.
            std::size_t longest;  ///< The greatest lag.
    };

    /// @brief Finds the lag at which 20 ms of a history look most like the 20 ms before a point,
    /// first on a copy near 6 kHz and then on the history itself.
    class LagSearch
    {
        public:
            /// @brief Sizes the copy and the scores. Control thread only.
            /// @param sample_rate The history's rate, in hertz.
            /// @param longest_lag The greatest lag any search will ask for, in samples.
            LagSearch(double sample_rate, std::size_t longest_lag);

            /// @brief Takes the sample the history took.
            void push(float sample);

            /// @brief Returns the likest peak from a point toward the newer samples.
            /// @param end The number of the sample after the point.
            /// @param worthwhile The correlation under which the coarse answer is returned as is.
            [[nodiscard]] LagMatch find_newer(const SampleHistory& history, std::uint64_t end,
                                              const LagRange& range, float worthwhile);

            /// @brief Returns the shortest lag toward the older samples nearly as alike as the
            /// likest one.
            /// @param end The number of the sample after the point.
            [[nodiscard]] LagMatch find_older(const SampleHistory& history, std::uint64_t end,
                                              const LagRange& range);

            /// @brief Returns the copy's spacing in samples.
            [[nodiscard]] std::size_t decimation() const
            {
                return decimation_;
            }

            /// @brief Silences the copy.
            void reset();

        private:
            /// @brief Scores every coarse lag of a range into scores_.
            /// @param direction 1 toward the newer samples, -1 toward the older ones.
            /// @return The count of lags scored, 0 where the window is silent.
            std::size_t score(std::uint64_t end, const LagRange& range, int direction);

            /// @brief Returns the first @p count scores with everything but their peaks at 0, or as
            /// they are where none of them is a peak.
            const std::vector<float>& rank(std::size_t count);

            /// @brief Returns the peak around a coarse lag on the history itself.
            [[nodiscard]] LagMatch refine(const SampleHistory& history, std::uint64_t end,
                                          const LagRange& range, std::size_t coarse_lag,
                                          int direction) const;

            /// @brief The history's samples per sample of the copy.
            std::size_t decimation_;

            /// @brief The window's length, on the history and on the copy.
            std::size_t window_, coarse_window_;

            /// @brief The copy, each sample the mean of decimation_ of the history's.
            SampleHistory coarse_;

            /// @brief The sum and the count of the mean under way.
            float partial_sum_ = 0.0f;
            std::size_t partial_count_ = 0;

            /// @brief The correlation of every coarse lag, shortest first, and only its peaks.
            std::vector<float> scores_, peaks_;
    };
} // namespace SushiDSP::PitchShifterParts
