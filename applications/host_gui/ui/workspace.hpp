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
#include <string>
#include <vector>

#include "audio_engine.hpp"
#include "file_drop_queue.hpp"
#include "host_folders.hpp"
#include "package_shelf.hpp"
#include "preset_library.hpp"
#include "rig_editor.hpp"
#include "room_shelf.hpp"
#include "session_caretaker.hpp"
#include "tuner.hpp"
#include "ui/bottom_bar.hpp"
#include "ui/directory_listing.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"
#include "ui/project_files.hpp"
#include "ui/rig_view.hpp"
#include "ui/settings_panel.hpp"
#include "ui/tape_controls.hpp"
#include "ui/top_bar.hpp"
#include "ui/tracks_desks.hpp"
#include "ui/tracks_view.hpp"

namespace ui
{
    /// @brief Puts the window together: the bars, the page of the rig or of the tracks between
    /// them, and the order in which a frame works them.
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
            /// @brief Opens a device and has its session looked after.
            void connect(const DeviceChoice& device);

            /// @brief Keeps the settings and has the engine follow them.
            void remember();

            /// @brief Lays the editor over the rig on show when it became another one.
            void follow_rig(Session& session);

            /// @brief Names the parts of the session the page of tracks works on.
            TracksDesks tracks_of(Session& session);

            /// @brief Takes the dropped files to what is on show, and the decoded to the tracks.
            void take_files(Session& session, const std::vector<SushiDSP::host::FileDrop>& drops);

            /// @brief Names the parts of a rig its view works on.
            RigView::Surroundings surroundings_of(RigController& rig, bool& muted);

            /// @brief Carries out the key that went down, where its command works.
            void work_keys(const TracksDesks& desks);

            /// @brief Works the session once, before it is drawn.
            void work_session(Session& session, const std::vector<SushiDSP::host::FileDrop>& drops);

            /// @brief Draws the page on show and the bar under it.
            void draw_session(const Canvas& canvas, const Rect& middle, Session& session);

            /// @brief Describes the device in one line.
            std::string device_line() const;

            AudioEngine& engine_;
            SettingsPanel settings_;
            SessionCaretaker caretaker_;
            RigEditor editor_;
            FileSystemDirectorySource disk_;
            PresetLibrary library_;
            PackageShelf shelf_;
            RoomShelf saved_rooms_;
            Tuner tuner_;

            RigView rig_view_;
            TracksView tracks_;
            ProjectFiles project_files_;
            TapeControls controls_;
            TopBar top_bar_;
            BottomBar bottom_bar_;
            Notice notice_;

            Page page_ = Page::Gear;
            bool is_finished_ = false;
            std::uint64_t seen_connection_ = 0;
            std::uint64_t seen_revision_ = 0;
    };
} // namespace ui
