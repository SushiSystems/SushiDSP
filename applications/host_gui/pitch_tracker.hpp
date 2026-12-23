/**************************************************************************/
/* pitch_tracker.hpp                                                      */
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
 * @file pitch_tracker.hpp
 * @brief Declares the tuner's parts: the tap on the live input, the pitch search and the note.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/// @brief Carries the live input's latest samples from the audio thread to the GUI thread.
class InputTap
{
    public:
        /// @brief Holds how many samples latest() returns.
        static constexpr std::size_t K_WINDOW = 4096;

        /// @brief Appends a block. Audio thread only: allocates nothing and never waits.
        /// @param samples The block; may be nullptr when count is 0.
        void write(const float* samples, std::uint32_t count) noexcept;

        /// @brief Copies the latest K_WINDOW samples, oldest first. GUI thread only.
        /// @param samples_out Resized to K_WINDOW.
        void latest(std::vector<float>& samples_out) const;

    private:
        /// @brief Holds the ring's length; twice the window, so a copy outruns the writer.
        static constexpr std::size_t K_LENGTH = 2 * K_WINDOW;

        std::array<std::atomic<float>, K_LENGTH> ring_{};
        std::atomic<std::uint64_t> written_{0};
};

/// @brief Finds the pitch of one string.
/// @param samples The signal, oldest first; InputTap::K_WINDOW samples at least.
/// @param sample_rate The rate in Hz.
/// @return The frequency between 40 Hz and 1300 Hz, or nullopt when nothing periodic sounds.
std::optional<double> detect_pitch(const std::vector<float>& samples, double sample_rate);

/// @brief Holds the note nearest a frequency.
struct Note
{
        std::string name;   ///< Holds the letter, with a sharp sign when it has one.
        int octave = 4;     ///< Holds the octave; A4 is 440 Hz.
        double cents = 0.0; ///< Holds how far the frequency is above the note, -50 to 50.
};

/// @brief Names the equal-tempered note nearest a frequency.
/// @param frequency_hz The frequency; above zero.
Note nearest_note(double frequency_hz);
