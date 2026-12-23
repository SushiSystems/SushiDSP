/**************************************************************************/
/* input_capture.cpp                                                      */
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
 * @file input_capture.cpp
 * @brief Implements the memory of what was played while nothing recorded.
 * @author Mustafa Garip & Sushi Systems
 */

#include "input_capture.hpp"

#include <algorithm>

InputCapture::InputCapture(double sample_rate, double seconds) : history_(sample_rate, seconds)
{

}

void InputCapture::write(const float* played, std::uint32_t frames,
                         const SushiDSP::Transport& transport, bool rolling) noexcept
{
    if (rolling)
    {
        runs_.note(history_.frames_heard(), transport, frames);
    }
    history_.write(played, frames);
}

InputCapture::Captured InputCapture::everything() const
{
    const std::uint64_t first = history_.oldest_frame();
    Captured captured{history_.copy_from(first), {}};
    const std::uint64_t end = first + captured.samples.size();
    for (SushiDSP::RolledRun run : runs_.runs())
    {
        const std::uint64_t begin = std::max(run.stream_frame, first);
        const std::uint64_t stop = std::min(run.stream_frame + run.frames, end);
        if (begin < stop)
        {
            captured.runs.push_back({begin - first,
                                     run.timeline_frame + (begin - run.stream_frame),
                                     stop - begin});
        }
    }
    return captured;
}

std::uint64_t InputCapture::frames_heard() const noexcept
{
    return history_.frames_heard();
}

std::vector<float> InputCapture::since(std::uint64_t frame) const
{
    return history_.copy_from(frame);
}
