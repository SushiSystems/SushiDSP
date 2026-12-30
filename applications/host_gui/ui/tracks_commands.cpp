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

#include <array>
#include <cstddef>
#include <string>

#include <SushiDSP/nodes/capture/metronome.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

#include "arrangement.hpp"
#include "audio_formats.hpp"
#include "ui/strip_controls.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the shortest song the whole of which is shown, in seconds.
        constexpr double K_LEAST_SONG_SECONDS = 20.0;

        /// @brief Holds the share of a view left free after the song.
        constexpr double K_ROOM_AFTER = 1.08;

        /// @brief Holds what a command works on.
        struct Work
        {
                const TracksDesks& desks;        ///< Holds the parts of the session.
                TracksState& state;              ///< Holds what the page keeps.
                std::string& refusal;            ///< Takes why the command was refused.
                std::optional<std::uint64_t> at; ///< Holds the frame clips and files are put at.

                /// @brief Returns the frame a clip is cut or put at.
                std::uint64_t frame() const
                {
                    return at.value_or(desks.tape.transport().position_frames());
                }

                /// @brief Names the track the command is for.
                std::size_t track() const
                {
                    return desks.tracks.selected();
                }
        };

        /// @brief Holds what a command does and how it stands.
        struct CommandRow
        {
                /// @brief Names the command.
                Command command;

                /// @brief Carries it out.
                void (*carry_out)(const Work& work);

                /// @brief Reads how it stands.
                CommandState (*state)(const TracksDesks& desks, const TracksState& state);
        };

        /// @brief Returns the point a zoom holds still: the playhead, or the middle without it.
        float zoom_centre(const Work& work)
        {
            const float playhead =
                work.state.look.scale.x_of(work.desks.tape.transport().position_frames());
            return playhead >= 0.0f && playhead <= work.state.lanes_width
                       ? playhead
                       : 0.5f * work.state.lanes_width;
        }

        /// @brief Zooms by a factor.
        void zoom(const Work& work, double factor)
        {
            zoom_about(work.state.look.scale, zoom_centre(work), factor);
        }

        /// @brief Zooms so that the whole song is in view.
        void show_all(const Work& work)
        {
            const double song =
                static_cast<double>(arrangement_end(work.desks.clips.arrangement()));
            const double least = K_LEAST_SONG_SECONDS * work.desks.tape.sample_rate();
            show_first(work.state.look.scale,
                       static_cast<std::uint64_t>(K_ROOM_AFTER * (song > least ? song : least)),
                       work.state.lanes_width);
        }

        /// @brief Opens the window that asks for an audio file.
        void import_file(const Work& work)
        {
            FileDialog& dialog = work.state.import;
            work.state.import_frame = work.at;
            dialog.open({"Put an audio file on the track", "Place",
                         dialog.directory().empty() ? work.desks.takes.take_folder()
                                                    : dialog.directory(),
                         SushiDSP::host::audio_extensions(), "", false});
        }

        /// @brief Turns a switch the other way.
        void turn(bool& is_on)
        {
            is_on = !is_on;
        }

        /// @brief Turns one of the switches of the selected track's strip the other way.
        void turn_strip(const Work& work, bool TrackStrip::* is_on)
        {
            TrackStrip strip = work.desks.tracks.strip(work.track());
            strip.*is_on = !(strip.*is_on);
            work.desks.tracks.set_strip(work.track(), strip);
        }

        /// @brief Shows the takes of the selected track, or hides them.
        void turn_takes(const Work& work)
        {
            if (work.state.look.open_lanes.erase(work.track()) == 0)
            {
                work.state.look.open_lanes.insert(work.track());
            }
        }

        /// @brief Freezes the selected track, or thaws it.
        void turn_freeze(const Work& work)
        {
            if (work.desks.freezer.freeze_state(work.track()) == FreezeState::Frozen)
            {
                work.desks.freezer.thaw(work.track());
            }
            else
            {
                work.desks.freezer.freeze(work.track(), work.refusal);
            }
        }

        /// @brief Removes the selected track, or asks about its files first when it has clips.
        void remove_track(const Work& work)
        {
            const std::size_t track = work.track();
            if (!work.desks.clips.arrangement().lanes[track].clips.empty())
            {
                work.state.removal = track;
                return;
            }
            if (work.desks.tracks.remove_track(track, false, work.refusal))
            {
                work.state.look.open_lanes.clear();
            }
        }

        /// @brief Reads a command that can always be asked for.
        CommandState always(const TracksDesks&, const TracksState&)
        {
            return {};
        }

        /// @brief Reads a command that needs a selected clip.
        CommandState with_selection(const TracksDesks&, const TracksState& state)
        {
            return {!state.editor.selection().empty(), false};
        }

        /// @brief Reads a command that needs a clip anywhere.
        CommandState with_clips(const TracksDesks& desks, const TracksState&)
        {
            return {arrangement_end(desks.clips.arrangement()) > 0, false};
        }

        /// @brief Lists every command, in the order of the enumeration: what it does, then how it
        /// stands.
        constexpr std::array<CommandRow, K_COMMAND_COUNT> K_ROWS = {{
            {Command::Play,
             [](const Work& work)
             {
                 work.refusal = work.desks.controls.toggle_play(work.desks.tape, work.desks.takes);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.takes.recording() || desks.tape.transport().state() !=
                                                              SushiDSP::TransportState::Stopped};
             }},
            {Command::Record,
             [](const Work& work)
             {
                 work.refusal =
                     work.desks.controls.toggle_record(work.desks.tape, work.desks.takes);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.takes.recording()};
             }},
            {Command::Rewind,
             [](const Work& work)
             {
                 TapeControls::rewind(work.desks.tape);
             },
             always},
            {Command::Capture,
             [](const Work& work)
             {
                 work.refusal = work.desks.controls.capture(work.desks.takes);
             },
             always},
            {Command::Loop,
             [](const Work& work)
             {
                 TapeControls::toggle_loop(
                     work.desks.tape, work.state.editor.extent(work.desks.clips.arrangement()));
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.tape.span().is_marked() && desks.tape.span().looped};
             }},
            {Command::Punch,
             [](const Work& work)
             {
                 RulerSpan span = work.desks.tape.span();
                 span.punched = !span.punched;
                 work.desks.tape.set_span(span);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 const RulerSpan& span = desks.tape.span();
                 return {span.is_marked(), span.is_marked() && span.punched};
             }},
            {Command::ClearSpan,
             [](const Work& work)
             {
                 work.desks.tape.set_span({});
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {desks.tape.span().is_marked(), false};
             }},
            {Command::Metronome,
             [](const Work& work)
             {
                 SushiDSP::Metronome& metronome = work.desks.tape.metronome();
                 metronome.set_enabled(!metronome.enabled());
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.tape.metronome().enabled()};
             }},
            {Command::NewProject,
             [](const Work& work)
             {
                 work.desks.files.start_new(work.desks.project);
             },
             always},
            {Command::Open,
             [](const Work& work)
             {
                 work.desks.files.open(work.desks.project);
             },
             always},
            {Command::Save,
             [](const Work& work)
             {
                 work.desks.files.save(work.desks.project, work.desks.notice);
             },
             always},
            {Command::SaveAs,
             [](const Work& work)
             {
                 work.desks.files.save_as(work.desks.project);
             },
             always},
            {Command::Import,
             import_file,
             always},
            {Command::Export,
             [](const Work& work)
             {
                 work.desks.files.export_mix(work.desks.project);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {!desks.project.exporting(), false};
             }},
            {Command::Undo,
             [](const Work& work)
             {
                 work.desks.clips.undo();
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {desks.clips.can_undo(), false};
             }},
            {Command::Redo,
             [](const Work& work)
             {
                 work.desks.clips.redo();
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {desks.clips.can_redo(), false};
             }},
            {Command::Split,
             [](const Work& work)
             {
                 work.state.editor.split(work.desks.clips, work.frame());
             },
             with_clips},
            {Command::Duplicate,
             [](const Work& work)
             {
                 work.state.editor.duplicate(work.desks.clips);
             },
             with_selection},
            {Command::Cut,
             [](const Work& work)
             {
                 work.state.editor.copy(work.desks.clips);
                 work.state.editor.remove(work.desks.clips);
             },
             with_selection},
            {Command::Copy,
             [](const Work& work)
             {
                 work.state.editor.copy(work.desks.clips);
             },
             with_selection},
            {Command::Paste,
             [](const Work& work)
             {
                 work.state.editor.paste(work.desks.clips, work.track(), work.frame());
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {state.editor.has_copies(), false};
             }},
            {Command::Remove,
             [](const Work& work)
             {
                 work.state.editor.remove(work.desks.clips);
             },
             with_selection},
            {Command::SelectAll,
             [](const Work& work)
             {
                 work.state.editor.select_all(work.desks.clips.arrangement());
             },
             with_clips},
            {Command::ClipSettings,
             [](const Work& work)
             {
                 turn(work.state.has_clip_window);
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {true, state.has_clip_window};
             }},
            {Command::ZoomIn,
             [](const Work& work)
             {
                 zoom(work, K_ZOOM_STEP);
             },
             always},
            {Command::ZoomOut,
             [](const Work& work)
             {
                 zoom(work, 1.0 / K_ZOOM_STEP);
             },
             always},
            {Command::ShowAll,
             show_all,
             always},
            {Command::Follow,
             [](const Work& work)
             {
                 turn(work.state.look.is_following);
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {true, state.look.is_following};
             }},
            {Command::Master,
             [](const Work& work)
             {
                 turn(work.state.has_master);
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {true, state.has_master};
             }},
            {Command::Snap,
             [](const Work& work)
             {
                 turn(work.state.look.is_snapping);
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {true, state.look.is_snapping};
             }},
            {Command::Triplets,
             [](const Work& work)
             {
                 GridFeel& feel = work.state.look.feel;
                 feel = feel == GridFeel::Triplet ? GridFeel::Straight : GridFeel::Triplet;
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {true, state.look.feel == GridFeel::Triplet};
             }},
            {Command::AddTrack,
             [](const Work& work)
             {
                 work.desks.tracks.add_track(work.refusal);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {desks.tracks.track_count() < TrackList::K_MAX_TRACKS, false};
             }},
            {Command::TrackSettings,
             [](const Work& work)
             {
                 turn(work.state.has_track_window);
             },
             [](const TracksDesks&, const TracksState& state) -> CommandState
             {
                 return {true, state.has_track_window};
             }},
            {Command::OpenRig,
             [](const Work& work)
             {
                 work.desks.page = Page::Gear;
             },
             always},
            {Command::RecordHere,
             [](const Work& work)
             {
                 toggle_record_track(work.desks.tracks, work.desks.lanes, work.track());
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.lanes.record_track() == desks.tracks.selected()};
             }},
            {Command::Mute,
             [](const Work& work)
             {
                 turn_strip(work, &TrackStrip::muted);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.tracks.strip(desks.tracks.selected()).muted};
             }},
            {Command::Solo,
             [](const Work& work)
             {
                 turn_strip(work, &TrackStrip::soloed);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, desks.tracks.strip(desks.tracks.selected()).soloed};
             }},
            {Command::RigSwitch,
             [](const Work& work)
             {
                 turn_strip(work, &TrackStrip::rig_bypassed);
             },
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {true, !desks.tracks.strip(desks.tracks.selected()).rig_bypassed};
             }},
            {Command::Freeze,
             turn_freeze,
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 const FreezeState freeze = desks.freezer.freeze_state(desks.tracks.selected());
                 return {freeze != FreezeState::Rendering, freeze == FreezeState::Frozen};
             }},
            {Command::ShowTakes,
             turn_takes,
             [](const TracksDesks& desks, const TracksState& state) -> CommandState
             {
                 const std::size_t track = desks.tracks.selected();
                 return {layer_count(desks.clips.arrangement().lanes[track]) > 1,
                         state.look.open_lanes.count(track) != 0};
             }},
            {Command::RemoveTrack,
             remove_track,
             [](const TracksDesks& desks, const TracksState&) -> CommandState
             {
                 return {desks.tracks.track_count() > 1, false};
             }},
        }};

        /// @brief Reports whether every row stands where its command's number says.
        constexpr bool is_in_order()
        {
            for (std::size_t index = 0; index < K_ROWS.size(); ++index)
            {
                if (static_cast<std::size_t>(K_ROWS[index].command) != index)
                {
                    return false;
                }
            }
            return true;
        }

        static_assert(is_in_order(), "a command has no row, or its row stands elsewhere");
    } // namespace

    CommandState state_of(Command command, const TracksDesks& desks, const TracksState& state)
    {
        return K_ROWS[static_cast<std::size_t>(command)].state(desks, state);
    }

    void carry_out(Command command, const TracksDesks& desks, TracksState& state,
                   std::optional<std::uint64_t> at)
    {
        std::string refusal;
        K_ROWS[static_cast<std::size_t>(command)].carry_out({desks, state, refusal, at});
        desks.notice.say(refusal, Notice::Tone::Refused);
    }
} // namespace ui
