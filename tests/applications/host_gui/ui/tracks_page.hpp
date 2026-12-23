/**************************************************************************/
/* tracks_page.hpp                                                        */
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
 * @file tracks_page.hpp
 * @brief Declares the fixture that holds all the tracks page works on.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "session.hpp"
#include "session_project.hpp"
#include "track_freezer.hpp"
#include "ui/tracks_desks.hpp"

namespace TestSupport
{
    /// @brief Holds a session of two tracks whose files live in memory, and what the tracks page
    /// shows and changes of it.
    class TracksPage : public RigProductsInMemoryFiles
    {
        protected:
            TracksPage()
                : session_({48000.0, 64, 2}, catalogue(), files()),
                  keeper_("memory/recovery.sdproject", text_files()),
                  project_(session_, bounce_, keeper_, "", text_files()),
                  freezer_(session_, "memory/frozen", "", files())
            {
                session_.add_track(error_);
            }

            /// @brief Returns what the page works on.
            ui::TracksDesks desks()
            {
                SessionTimeline& timeline = session_.timeline();
                return {session_,          timeline, timeline,       timeline,
                        timeline.recorder(), session_.master(), freezer_, project_,
                        project_files_,    controls_, notice_,       page_};
            }

            /// @brief Puts a new take of a level on a track.
            /// @return The clip's id.
            std::uint64_t place(std::size_t track, const std::string& name, std::uint64_t start,
                                std::size_t frames, float level = 0.5f)
            {
                const std::string path =
                    add_wav(name + ".wav", std::vector<float>(frames, level), 48000.0);
                session_.timeline().place_clip(track, path, start, error_);
                std::uint64_t newest = 0;
                for (const ClipPlacement& clip : clips_on(track))
                {
                    newest = clip.path == path ? clip.id : newest;
                }
                return newest;
            }

            /// @brief Reads the clips of a track.
            const std::vector<ClipPlacement>& clips_on(std::size_t track) const
            {
                return session_.timeline().arrangement().lanes.at(track).clips;
            }

            Session session_;
            SessionBounce bounce_;
            ProjectKeeper keeper_;
            SessionProject project_;
            TrackFreezer freezer_;
            ui::ProjectFiles project_files_{"no such folder"};
            ui::TapeControls controls_;
            ui::Notice notice_;
            ui::Page page_ = ui::Page::Tracks;
            std::string error_;
    };
} // namespace TestSupport
