/**************************************************************************/
/* cabinet_convolver.hpp                                                  */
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
 * @file cabinet_convolver.hpp
 * @brief Convolves a stream with a cabinet's response, which may change while it plays.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/rt_swap_slot.hpp>
#include <SushiDSP/foundation/math/input_spectra.hpp>
#include <SushiDSP/foundation/math/response_spectra.hpp>

namespace SushiDSP
{
    /// @brief Convolves blocks of any length with the response last published. The past input
    /// outlives a response, so a new one sounds at once and is faded in over one partition.
    /// publish() and reclaim() belong to the control thread, process() to the audio thread.
    class CabinetConvolver
    {
        public:
            /// @brief Holds the longest response a cabinet plays, in milliseconds.
            static constexpr double K_LONGEST_RESPONSE_MS = 200.0;

            /// @brief Counts the samples of the longest response at a rate.
            static std::uint32_t longest_response(double sample_rate);

            /// @brief Makes room for the longest response at a rate; nothing plays yet.
            explicit CabinetConvolver(double sample_rate);

            /// @brief Hands a response to the audio thread.
            /// @param samples The response, longest_response() samples at the most.
            void publish(const std::vector<float>& samples);

            /// @brief Frees the responses the audio thread has moved past.
            void reclaim();

            /// @brief Reports whether a response was published.
            bool has_response() const noexcept;

            /// @brief Convolves a block; the output lags the input by latency_samples().
            /// @pre has_response()
            void process(const float* input, float* output, std::uint32_t frames);

            /// @brief Forgets the past input and keeps the response.
            void reset();

            /// @brief Returns the delay from input to output: one partition.
            std::uint32_t latency_samples() const noexcept;

        private:
            /// @brief Turns the gathered partition into the one that is played next.
            void play_partition();

            InputSpectra past_;
            RtSwapSlot<ResponseSpectra> slot_;
            const ResponseSpectra* playing_ = nullptr;
            std::vector<float> gathered_;
            std::vector<float> played_;
            std::vector<float> incoming_;
            std::uint32_t fill_ = 0;
    };
} // namespace SushiDSP
