/**************************************************************************/
/* workspace.hpp                                                          */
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
 * @file workspace.hpp
 * @brief Declares the whole window: the bars, the gear, the chain and the list of gear.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "audio_engine.hpp"
#include "file_drop_queue.hpp"
#include "host_folders.hpp"
#include "preset_library.hpp"
#include "project_keeper.hpp"
#include "remembered_settings.hpp"
#include "rig_editor.hpp"
#include "session_bounce.hpp"
#include "session_project.hpp"
#include "track_freezer.hpp"
#include "tuner.hpp"
#include "ui/bottom_bar.hpp"
#include "ui/directory_listing.hpp"
#include "ui/gear_selector.hpp"
#include "ui/mixer_view.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"
#include "ui/project_files.hpp"
#include "ui/settings_window.hpp"
#include "ui/studio_view.hpp"
#include "ui/tape_controls.hpp"
#include "ui/top_bar.hpp"
#include "ui/tracks_desks.hpp"
#include "ui/tracks_view.hpp"

namespace ui
{
    /// @brief Draws one rig at a time: the selected gear above, its chain below, the gear to
    /// choose from on the right, and the bars over and under them.
    class Workspace
    {
        public:
            /// @brief Builds the window's views.
            /// @param engine Plays what the window edits; it outlives the workspace.
            /// @param drivers The ASIO drivers the settings offer.
            /// @param files Holds the settings file; it outlives the workspace.
            Workspace(const HostFolders& folders, AudioEngine& engine,
                      std::vector<std::string> drivers,
                      SushiDSP::host::TextFiles& files = SushiDSP::host::disk_text_files());

            /// @brief Draws one frame and carries out its edits.
            /// @param size The drawing area, in pixels.
            /// @param scale How many pixels one design unit takes.
            /// @param drops The files dropped on the window since the last frame.
            void draw(Vec2 size, float scale, const std::vector<SushiDSP::host::FileDrop>& drops);

            /// @brief Ends the program, after asking about unsaved work.
            void ask_to_close();

            /// @brief Reports whether the program is to end; no frame is drawn after that.
            bool is_finished() const noexcept;

        private:
            /// @brief Opens the chosen device and gives its session the measured ears.
            void connect();

            /// @brief Hands a new session what the host remembers for it.
            void set_up(Session& session);

            /// @brief Returns the project of a session.
            SessionProject project_of(Session& session);

            /// @brief Writes the settings file when what it holds changed, and has the engine
            /// follow the settings.
            void remember();

            /// @brief Lays the editor over the rig on show when it became another one.
            void follow_rig(Session& session);

            /// @brief Follows the take on record, the frozen tracks and the copy of unsaved work.
            void follow_recorder(Session& session);

            /// @brief Takes the dropped and the decoded files to the tracks.
            void take_files(const TracksDesks& desks,
                            const std::vector<SushiDSP::host::FileDrop>& drops);

            /// @brief Carries out the key that went down, where its command works.
            void work_keys(const TracksDesks& desks);

            /// @brief Draws the gear, or the page over it.
            void draw_stage(const Canvas& canvas, Vec2 size, RigController& rig);

            /// @brief Names the parts of the session the page of tracks works on.
            TracksDesks tracks_of(Session& session, ProjectDesk& project);

            /// @brief Draws the page on show and the bar under it.
            void draw_session(const Canvas& canvas, const Rect& middle, Session& session,
                              const TracksDesks& desks);

            /// @brief Draws the list of gear and carries out what was chosen in it.
            void draw_selector(const Canvas& canvas, Vec2 size);

            /// @brief Draws the middle of the window for a rig.
            void draw_rig(const Canvas& canvas, const Rect& rect, Session& session);

            /// @brief Reports whether the selected slot is a cabinet.
            bool cabinet_selected() const;

            /// @brief Describes the device in one line.
            std::string device_line() const;

            AudioEngine& engine_;
            SushiDSP::host::TextFiles& files_;
            RememberedSettings memory_;
            HostFolders folders_;
            RigEditor editor_;
            FileSystemDirectorySource disk_;
            PresetLibrary library_;
            Tuner tuner_;

            StudioView studio_;
            MixerView mixer_;
            GearSelector selector_;
            TracksView tracks_;
            SessionBounce bounce_;
            ProjectKeeper keeper_;
            ProjectFiles project_files_;
            TapeControls controls_;

            /// @brief Freezes the session's tracks; a new session gets a new one.
            std::optional<TrackFreezer> freezer_;
            TopBar top_bar_;
            BottomBar bottom_bar_;
            SettingsWindow settings_;
            Notice notice_;

            Page page_ = Page::Gear;
            bool settings_open_ = true;
            bool starting_ = true;
            bool is_finished_ = false;
            std::string device_problem_;
            DeviceChoice opened_;
            std::optional<SlotId> shown_;
            std::uint64_t seen_connection_ = 0;
            std::uint64_t seen_revision_ = 0;
    };
} // namespace ui
