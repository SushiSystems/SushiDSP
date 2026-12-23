/**************************************************************************/
/* input_capture.hpp                                                      */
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
 * @file input_capture.hpp
 * @brief Declares the memory of what was played while nothing recorded.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/nodes/capture/input_history.hpp>
#include <SushiDSP/nodes/capture/roll_log.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

/// @brief Keeps the last minutes of the input in memory with where the tape stood, so a phrase
/// played before anyone pressed Record can be put on a lane. The audio thread writes and the
/// control thread reads.
class InputCapture
{
    public:
        /// @brief Holds what was played, copied out of the memory.
        struct Captured
        {
                std::vector<float> samples;            ///< Holds the sound.
                std::vector<SushiDSP::RolledRun> runs; ///< Holds its runs, counted from samples[0].
        };

        /// @brief Allocates the memory: four bytes a sample.
        InputCapture(double sample_rate, double seconds);

        /// @brief Adds a block. Audio thread: allocates nothing and never waits.
        /// @param rolling True when the tape rolls over the block.
        void write(const float* played, std::uint32_t frames, const SushiDSP::Transport& transport,
                   bool rolling) noexcept;

        /// @brief Copies everything that is still in the memory.
        Captured everything() const;

        /// @brief Counts the frames heard so far.
        std::uint64_t frames_heard() const noexcept;

        /// @brief Copies what was heard from a frame on.
        std::vector<float> since(std::uint64_t frame) const;

    private:
        SushiDSP::InputHistory history_;
        SushiDSP::RollLog runs_;
};
