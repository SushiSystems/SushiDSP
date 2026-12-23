/**************************************************************************/
/* wave_peaks.cpp                                                         */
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
 * @file wave_peaks.cpp
 * @brief Implements the lowest and highest samples of a sound.
 * @author Mustafa Garip & Sushi Systems
 */

#include "wave_peaks.hpp"

#include <algorithm>

namespace
{
    /// @brief Returns the extent that covers two.
    WaveExtent joined(WaveExtent left, WaveExtent right) noexcept
    {
        return {std::min(left.low, right.low), std::max(left.high, right.high)};
    }
} // namespace

void WavePeaks::append(const float* samples, const float* second, std::size_t frames)
{
    std::size_t done = 0;
    while (done < frames)
    {
        const std::uint64_t base_index = frames_ / K_BASE_FRAMES;
        const std::size_t room = K_BASE_FRAMES - static_cast<std::size_t>(frames_ % K_BASE_FRAMES);
        const std::size_t count = std::min(room, frames - done);
        WaveExtent extent{samples[done], samples[done]};
        for (std::size_t frame = done; frame < done + count; ++frame)
        {
            extent = joined(extent, {samples[frame], samples[frame]});
            if (second != nullptr)
            {
                extent = joined(extent, {second[frame], second[frame]});
            }
        }
        widen(base_index, extent);
        frames_ += count;
        done += count;
    }
}

void WavePeaks::widen(std::uint64_t base_index, WaveExtent extent)
{
    std::size_t index = static_cast<std::size_t>(base_index);
    for (std::size_t level = 0; level < levels_.size() || index > 0 || level == 0; ++level)
    {
        if (level == levels_.size())
        {
            levels_.emplace_back();
            // A level opened late covers what the one below already holds.
            const std::vector<WaveExtent> empty;
            const std::vector<WaveExtent>& below = level == 0 ? empty : levels_[level - 1];
            for (std::size_t entry = 0; entry < below.size(); ++entry)
            {
                std::vector<WaveExtent>& opened = levels_[level];
                if (entry % K_STEP == 0)
                {
                    opened.push_back(below[entry]);
                }
                opened.back() = joined(opened.back(), below[entry]);
            }
        }
        std::vector<WaveExtent>& entries = levels_[level];
        if (index == entries.size())
        {
            entries.push_back(extent);
        }
        entries[index] = joined(entries[index], extent);
        index /= K_STEP;
    }
}

std::uint64_t WavePeaks::frames() const noexcept
{
    return frames_;
}

WaveExtent WavePeaks::over(std::uint64_t begin, std::uint64_t end) const noexcept
{
    if (begin >= frames_ || levels_.empty())
    {
        return {};
    }
    end = std::clamp(end, begin + 1, frames_);
    std::size_t level = 0;
    std::uint64_t entry_frames = K_BASE_FRAMES;
    while (level + 1 < levels_.size() && entry_frames * K_STEP <= end - begin)
    {
        ++level;
        entry_frames *= K_STEP;
    }
    const std::vector<WaveExtent>& entries = levels_[level];
    const auto first = static_cast<std::size_t>(begin / entry_frames);
    const auto last = std::min(static_cast<std::size_t>((end - 1) / entry_frames),
                               entries.size() - 1);
    WaveExtent extent = entries[std::min(first, last)];
    for (std::size_t entry = first; entry <= last; ++entry)
    {
        extent = joined(extent, entries[entry]);
    }
    return extent;
}
