/**************************************************************************/
/* wave_peaks.hpp                                                         */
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
 * @file wave_peaks.hpp
 * @brief Declares the lowest and highest samples of a sound, for drawing it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

/// @brief Holds the lowest and the highest sample of a stretch.
struct WaveExtent
{
        float low = 0.0f;  ///< Holds the lowest sample.
        float high = 0.0f; ///< Holds the highest sample.
};

/// @brief Holds the lowest and highest samples of a sound over stretches of K_BASE_FRAMES, and
/// over stretches K_STEP times as long, level by level, so that any zoom reads a few of them. A
/// sound may still grow at its end.
class WavePeaks
{
    public:
        /// @brief Holds how many frames one entry of the finest level covers.
        static constexpr std::size_t K_BASE_FRAMES = 64;

        /// @brief Holds how many entries of a level one entry of the next covers.
        static constexpr std::size_t K_STEP = 8;

        /// @brief Adds samples at the end.
        /// @param second A second channel drawn into the same picture, or nullptr.
        void append(const float* samples, const float* second, std::size_t frames);

        /// @brief Counts the frames added.
        std::uint64_t frames() const noexcept;

        /// @brief Returns the extent of a stretch, to the nearest entries that cover it.
        /// @param begin The first frame.
        /// @param end The frame after the last; read as begin + 1 when it is not past it.
        /// @return Zeros past the end of the sound.
        WaveExtent over(std::uint64_t begin, std::uint64_t end) const noexcept;

    private:
        /// @brief Widens the entry of every level that covers a frame of the sound.
        void widen(std::uint64_t base_index, WaveExtent extent);

        /// @brief Holds the levels, the finest first.
        std::vector<std::vector<WaveExtent>> levels_;

        /// @brief Counts the frames added.
        std::uint64_t frames_ = 0;
};
