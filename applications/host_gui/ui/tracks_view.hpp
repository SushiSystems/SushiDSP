/**************************************************************************/
/* tracks_view.hpp                                                        */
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
 * @file tracks_view.hpp
 * @brief Declares the page of tracks.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>
#include <vector>

#include "audio_import_cache.hpp"
#include "audio_import_queue.hpp"
#include "clip_lanes.hpp"
#include "file_drop_queue.hpp"
#include "ui/arrangement_view.hpp"
#include "ui/canvas.hpp"
#include "ui/command.hpp"
#include "ui/tracks_desks.hpp"

namespace ui
{
    /// @brief Shows the tracks on their timeline and takes the audio files dropped on them.
    class TracksView
    {
        public:
            /// @brief Binds the page to the folder a compressed file is decoded to.
            explicit TracksView(const std::string& import_folder);

            /// @brief Draws the page.
            void draw(const Canvas& canvas, Vec2 size, const TracksDesks& desks);

            /// @brief Carries out what a key asks for.
            void carry_out(Command command, const TracksDesks& desks);

            /// @brief Places a file dropped on the window on the lane under it.
            /// @param shown False when the page is not on show, which refuses the file.
            /// @return Why the file was refused, or "".
            std::string take_file(const TracksDesks& desks, const SushiDSP::host::FileDrop& drop,
                                  bool shown);

            /// @brief Places the files whose decoding finished. Call once per frame.
            /// @return Why one was refused, or "".
            std::string take_imports(ClipLanes& lanes);

        private:
            SushiDSP::host::AudioImportCache import_cache_;
            SushiDSP::host::AudioImportQueue imports_;
            std::vector<SushiDSP::host::AudioImport> finished_;
            ArrangementView arrangement_;
    };
} // namespace ui
