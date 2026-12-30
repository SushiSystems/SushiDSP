/**************************************************************************/
/* capture_window.hpp                                                     */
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
 * @file capture_window.hpp
 * @brief Declares the window that makes a cabinet's responses from recordings of a test tone.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/deconvolution/response_finish.hpp>

#include "audio_files.hpp"
#include "capture_worker.hpp"
#include "response_capture.hpp"
#include "ui/file_dialog.hpp"

namespace ui
{
    /// @brief Saves the test tone, takes the files it was recorded into and writes a response for
    /// each. The responses are computed on a thread of their own while the window keeps drawing.
    class CaptureWindow
    {
        public:
            /// @brief Adds a written response to a cabinet and says why it could not, or "".
            using Adder = std::function<std::string(const std::string& path)>;

            /// @param files Reads and writes the files; it outlives the window, and only the
            /// window's own thread uses it while is_working().
            explicit CaptureWindow(SushiDSP::host::AudioFiles& files);

            /// @brief Opens the window.
            /// @param folder The folder its file windows start in.
            void open(std::string folder);

            /// @brief Closes the window. Responses in the making are still written, and none is
            /// added to a cabinet.
            void close() noexcept;

            /// @brief Reports whether the window is open.
            bool is_open() const noexcept;

            /// @brief Takes the tone the recordings were made with.
            void set_tone(const std::string& path);

            /// @brief Takes one more recording; one that is there already stays once.
            void add_recording(const std::string& path);

            /// @brief Draws the window while it is open and carries out what was asked in it.
            /// @param add Receives the responses when they are to go into the cabinet.
            void draw(const Adder& add);

            /// @brief Reports whether responses are being computed.
            bool is_working() const noexcept;

            /// @brief Blocks until no response is being computed.
            void wait_until_idle() const;

        private:
            /// @brief Names what the file window chooses a file for.
            enum class Purpose : std::uint8_t
            {
                SaveTone,
                ChooseTone,
                AddRecording
            };

            /// @brief Draws the settings of a new tone and the tone in use.
            void draw_tone();

            /// @brief Draws a row for each recording with what was found in it.
            void draw_recordings();

            /// @brief Draws the choice of the result and the buttons that make it.
            void draw_result(const Adder& add);

            /// @brief Opens the file window.
            void ask_for_file(Purpose purpose);

            /// @brief Draws the file window and carries out the choice made in it.
            void draw_dialog();

            /// @brief Writes a tone with the settings on show and uses it.
            void save_tone(const std::string& path);

            /// @brief Starts to compute.
            void start();

            /// @brief Takes the finished responses over from the thread.
            void collect(const Adder& add);

            /// @brief Hands every written response to the cabinet.
            void hand_over(const Adder& add);

            /// @brief Forgets the responses, which no longer belong to what is on show.
            void forget_result();

            ResponseCapture capture_;
            FileDialog dialog_;
            Purpose purpose_ = Purpose::AddRecording;
            std::string folder_;
            std::string tone_path_;
            std::vector<std::string> recordings_;
            CaptureResult result_;
            std::string line_;
            float seconds_ = 15.0f;
            int rate_choice_ = 1;
            SushiDSP::ResponseMode mode_ = SushiDSP::ResponseMode::Ready;
            bool is_open_ = false;
            bool has_result_ = false;
            bool adds_when_done_ = false;

            /// @brief Runs the computation; declared last, so it ends before what it uses.
            CaptureWorker worker_;
    };
} // namespace ui
