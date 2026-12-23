/**************************************************************************/
/* loudness_meter.hpp                                                     */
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
 * @file loudness_meter.hpp
 * @brief Declares the meter of a mix's loudness and true peak.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/nodes/master/true_peak.hpp>

namespace SushiDSP
{
    /// @brief Holds what a loudness meter shows. A level of silence reads K_LOUDNESS_FLOOR.
    struct LoudnessReading
    {
            float momentary = 0.0f;  ///< Holds the loudness of the last 400 ms, in LUFS.
            float short_term = 0.0f; ///< Holds the loudness of the last 3 seconds, in LUFS.
            float integrated = 0.0f; ///< Holds the gated loudness since restart(), in LUFS.
            float true_peak = 0.0f;  ///< Holds the highest true peak since restart(), in dBTP.
    };

    /// @brief Holds what a meter shows for silence.
    inline constexpr float K_LOUDNESS_FLOOR = -100.0f;

    /// @brief Measures a stereo mix as ITU-R BS.1770-5 defines: K-weighted, in blocks of 400 ms
    /// that overlap by three quarters, the whole gated at -70 LUFS and at 10 LU under its mean.
    /// The audio thread measures and the control thread reads.
    /// @see modules/nodes/master/README.md, "The loudness"
    class LoudnessMeter
    {
        public:
            /// @brief Counts the channels.
            static constexpr std::uint32_t K_CHANNELS = 2;

            /// @brief Sets the filters up for a rate and starts over. Control thread.
            void prepare(double sample_rate);

            /// @brief Measures a block. Audio thread: allocates nothing, locks nothing.
            /// @param channels K_CHANNELS buffers of frames samples.
            /// @param counts True when the block belongs to the song that is measured whole.
            void process(const float* const* channels, std::uint32_t frames, bool counts) noexcept;

            /// @brief Starts integrated and true_peak over with the next block. Any thread.
            void restart() noexcept;

            /// @brief Reads the meter. Control thread.
            LoudnessReading read() const noexcept;

        private:
            /// @brief Holds the pieces of 100 ms a short-term reading spans.
            static constexpr std::size_t K_SHORT_TERM_PIECES = 30;

            /// @brief Holds the pieces of 100 ms a momentary reading spans.
            static constexpr std::size_t K_MOMENTARY_PIECES = 4;

            /// @brief Counts the bins the blocks are kept in, a tenth of a LU each from -70 up.
            static constexpr std::size_t K_BINS = 1000;

            /// @brief Holds the blocks of one tenth of a LU.
            struct Bin
            {
                    std::atomic<std::uint64_t> blocks{0}; ///< Counts them.
                    std::atomic<double> energy{0.0};      ///< Sums their mean squares.
            };

            static_assert(std::atomic<double>::is_always_lock_free,
                          "LoudnessMeter::process runs on the audio thread, which must not block");

            /// @brief Ends a piece of 100 ms: publishes the readings and counts the block.
            void end_piece() noexcept;

            /// @brief Returns the mean square of the last pieces.
            double mean_of_last(std::size_t pieces) const noexcept;

            std::array<Biquad, K_CHANNELS> shelf_;
            std::array<Biquad, K_CHANNELS> high_pass_;
            std::array<TruePeak, K_CHANNELS> peaks_;

            std::array<double, K_SHORT_TERM_PIECES> pieces_{};
            std::uint64_t piece_count_ = 0;
            std::uint32_t piece_frames_ = 4800;
            std::uint32_t frames_in_piece_ = 0;
            double sum_in_piece_ = 0.0;

            /// @brief Counts the last pieces in a row that belong to the song.
            std::uint32_t counted_pieces_ = 0;
            bool piece_counts_ = true;

            std::array<Bin, K_BINS> bins_;
            std::atomic<double> momentary_{0.0};
            std::atomic<double> short_term_{0.0};
            std::atomic<float> highest_peak_{0.0f};
            std::atomic<bool> restart_{false};
    };
} // namespace SushiDSP
