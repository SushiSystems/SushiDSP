/**************************************************************************/
/* tracks_commands.cpp                                                    */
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
 * @file tracks_commands.cpp
 * @brief Implements how the recorder's commands are carried out.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/tracks_commands.hpp"

#include <cstdint>
#include <string>

namespace ui
{
    namespace
    {
        /// @brief Holds the shortest song the whole of which is shown, in seconds.
        constexpr double K_LEAST_SONG_SECONDS = 20.0;

        /// @brief Holds the share of a view left free after the song.
        constexpr double K_ROOM_AFTER = 1.08;

        /// @brief Returns the point a zoom holds still: the playhead, or the middle without it.
        float zoom_centre(const TracksDesks& desks, const TracksState& state)
        {
            const float playhead =
                state.look.scale.x_of(desks.tape.transport().position_frames());
            return playhead >= 0.0f && playhead <= state.lanes_width ? playhead
                                                                      : 0.5f * state.lanes_width;
        }

        /// @brief Zooms so that the whole song is in view.
        void show_all(const TracksDesks& desks, TracksState& state)
        {
            const double song = static_cast<double>(arrangement_end(desks.clips.arrangement()));
            const double least = K_LEAST_SONG_SECONDS * desks.tape.sample_rate();
            show_first(state.look.scale,
                       static_cast<std::uint64_t>(K_ROOM_AFTER * (song > least ? song : least)),
                       state.lanes_width);
        }

        /// @brief Carries out a command that changes the clips.
        void edit(Command command, const TracksDesks& desks, TracksState& state)
        {
            const std::uint64_t playhead = desks.tape.transport().position_frames();
            switch (command)
            {
            case Command::Undo:
                desks.clips.undo();
                return;
            case Command::Redo:
                desks.clips.redo();
                return;
            case Command::Split:
                state.editor.split(desks.clips, playhead);
                return;
            case Command::Duplicate:
                state.editor.duplicate(desks.clips);
                return;
            case Command::Copy:
                state.editor.copy(desks.clips);
                return;
            case Command::Paste:
                state.editor.paste(desks.clips, desks.tracks.selected(), playhead);
                return;
            case Command::Remove:
                state.editor.remove(desks.clips);
                return;
            default:
                return;
            }
        }

        /// @brief Carries out a command that reads or writes files.
        void work_files(Command command, const TracksDesks& desks, TracksState& state)
        {
            switch (command)
            {
            case Command::NewProject:
                desks.files.start_new(desks.project);
                return;
            case Command::Open:
                desks.files.open(desks.project);
                return;
            case Command::Save:
                desks.files.save(desks.project, desks.notice);
                return;
            case Command::SaveAs:
                desks.files.save_as(desks.project);
                return;
            case Command::Export:
                desks.files.export_mix(desks.project);
                return;
            case Command::Import:
                state.import.open({"Put an audio file on the track", "Place",
                                   state.import.directory().empty() ? desks.takes.take_folder()
                                                                    : state.import.directory(),
                                   {".wav", ".mp3"}, "", false});
                return;
            default:
                return;
            }
        }
    } // namespace

    void carry_out(Command command, const TracksDesks& desks, TracksState& state)
    {
        std::string refusal;
        switch (command)
        {
        case Command::Play:
            refusal = desks.controls.toggle_play(desks.tape, desks.takes);
            break;
        case Command::Record:
            refusal = desks.controls.toggle_record(desks.tape, desks.takes);
            break;
        case Command::Rewind:
            TapeControls::rewind(desks.tape);
            break;
        case Command::Loop:
            TapeControls::toggle_loop(desks.tape, state.editor.extent(desks.clips.arrangement()));
            break;
        case Command::ZoomIn:
            zoom_about(state.look.scale, zoom_centre(desks, state), K_ZOOM_STEP);
            break;
        case Command::ZoomOut:
            zoom_about(state.look.scale, zoom_centre(desks, state), 1.0 / K_ZOOM_STEP);
            break;
        case Command::ShowAll:
            show_all(desks, state);
            break;
        case Command::NewProject:
        case Command::Open:
        case Command::Save:
        case Command::SaveAs:
        case Command::Import:
        case Command::Export:
            work_files(command, desks, state);
            break;
        case Command::Undo:
        case Command::Redo:
        case Command::Split:
        case Command::Duplicate:
        case Command::Copy:
        case Command::Paste:
        case Command::Remove:
            edit(command, desks, state);
            break;
        }
        desks.notice.say(refusal, Notice::Tone::Refused);
    }
} // namespace ui
