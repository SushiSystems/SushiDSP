/**************************************************************************/
/* tracks_view.cpp                                                        */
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
 * @file tracks_view.cpp
 * @brief Implements the page of tracks.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/tracks_view.hpp"

#include <imgui.h>

#include "audio_import_cache.hpp"

namespace ui
{
    TracksView::TracksView(const std::string& import_folder)
        : imports_(SushiDSP::host::AudioImportCache(import_folder))
    {

    }

    void TracksView::draw(const Canvas& canvas, Vec2 size, const TracksDesks& desks)
    {
        arrangement_.draw(canvas, size, desks, imports_);
    }

    void TracksView::carry_out(Command command, const TracksDesks& desks)
    {
        arrangement_.carry_out(command, desks);
    }

    std::string TracksView::take_file(const TracksDesks& desks,
                                      const SushiDSP::host::FileDrop& drop, bool shown)
    {
        return shown ? arrangement_.take_file(desks, imports_, drop.path,
                                              ImVec2(static_cast<float>(drop.screen_x),
                                                     static_cast<float>(drop.screen_y)))
                     : "Open the tracks and drop the file on a lane.";
    }

    std::string TracksView::take_imports(ClipLanes& lanes)
    {
        std::string refusal;
        imports_.drain(finished_);
        for (const SushiDSP::host::AudioImport& import : finished_)
        {
            std::string problem = import.error;
            if (!problem.empty() || !lanes.place_clip(import.track, import.wav_path,
                                                      import.start_frame, problem))
            {
                refusal = problem;
            }
        }
        finished_.clear();
        return refusal;
    }
} // namespace ui
