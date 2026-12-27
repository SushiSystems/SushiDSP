/**************************************************************************/
/* splicing_shifter.hpp                                                   */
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
 * @file splicing_shifter.hpp
 * @brief Declares the engine that moves the pitch by splicing a delay line's reader.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/pitch_shifter/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "fractional_reader.hpp"
#include "lag_search.hpp"
#include "onset_detector.hpp"
#include "sample_history.hpp"

namespace SushiDSP::PitchShifterParts
{
    /// @brief Reads a delay line at the pitch ratio, jumps the reader by a lag the signal repeats
    /// at before it falls too far behind or catches up, and throws it to the front on an attack.
    class SplicingShifter
    {
        public:
            /// @brief The delay between the input and the closest the reader comes to it.
            static constexpr std::uint32_t K_LEAST_DELAY = FractionalReader::K_LOOK_AHEAD + 1;

            /// @brief Sizes every buffer. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            explicit SplicingShifter(double sample_rate);

            /// @brief Moves the pitch. Audio-thread safe.
            /// @param semitones In [-13, 13].
            void set_shift(double semitones);

            /// @brief Takes one sample and returns the shifted one.
            float process_sample(float input);

            /// @brief Returns the input K_LEAST_DELAY samples ago.
            [[nodiscard]] float delayed_input() const
            {
                return *history_.at(history_.written() - 1 - K_LEAST_DELAY);
            }

            /// @brief Silences the line and puts the reader at its front.
            void reset();

        private:
            /// @brief One reader taking over from what sounded before it.
            struct Fade
            {
                    std::uint32_t position; ///< The samples done.
                    std::uint32_t length;   ///< The samples it takes.
                    float correlation;      ///< How alike the two sides are.
            };

            /// @brief How many readers can sound at once: two in a splice and an attack over them.
            static constexpr std::size_t K_READERS = 3;

            /// @brief Returns the delay below which a raised reader has to be sent back.
            [[nodiscard]] double least_raised_delay() const;

            /// @brief Returns the delay an attack is read from.
            [[nodiscard]] double attack_delay() const;

            /// @brief Adds a reader and fades it in.
            void splice_to(double delay, std::uint32_t fade_samples, float correlation);

            /// @brief Throws the newest reader to the front of the line.
            void answer_attack();

            /// @brief Splices a lowered reader forward where a lag matches or the line runs out.
            void bring_forward();

            /// @brief Splices a raised reader back before it catches the writer.
            void send_back();

            /// @brief Returns the sum of the readers under their fades.
            [[nodiscard]] float mix_readers() const;

            /// @brief Moves every reader and fade on by one sample.
            void advance_readers();

            /// @brief One millisecond, in samples.
            double samples_per_ms_;

            /// @brief The lags a splice may take.
            LagRange lags_;

            /// @brief The samples between two looks for a splice.
            std::uint32_t look_interval_;

            /// @brief The input.
            SampleHistory history_;

            FractionalReader reader_; ///< The read between samples.
            LagSearch search_;        ///< The search for lags.
            OnsetDetector onset_;     ///< The attack detector.

            /// @brief How fast the reader runs, 1 being the writer's pace.
            double ratio_ = 1.0;

            /// @brief The kernel for that pace.
            std::size_t cutoff_ = 0;

            /// @brief The length of a splice's fade at that pace, in samples.
            std::uint32_t splice_samples_ = 1;

            /// @brief The readers' distance behind the newest sample, oldest reader first.
            std::array<double, K_READERS> delays_{};

            /// @brief The fades that bring in every reader after the first.
            std::array<Fade, K_READERS - 1> fades_{};

            /// @brief How many readers sound.
            std::size_t readers_ = 1;

            /// @brief The samples since the last look for a splice.
            std::uint32_t since_look_ = 0;
    };
} // namespace SushiDSP::PitchShifterParts
