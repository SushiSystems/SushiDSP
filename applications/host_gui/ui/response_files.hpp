/**************************************************************************/
/* response_files.hpp                                                     */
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
 * @file response_files.hpp
 * @brief Declares the file window that reads a cabinet's responses and writes the cabinet.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "cabinet_desk.hpp"
#include "ui/file_dialog.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Asks for the files of a cabinet, reads the chosen ones into its recipe and writes it
    /// out as one response.
    class ResponseFiles
    {
        public:
            /// @brief Binds the window to the folder responses are looked for in at first.
            explicit ResponseFiles(std::string directory);

            /// @brief Returns the folder responses are looked for in.
            std::string folder(const CabinetDesk& desk) const;

            /// @brief Asks for another response.
            void ask_to_add(const CabinetDesk& desk);

            /// @brief Asks for the file one response is to read; its settings stay.
            void ask_to_replace(const CabinetDesk& desk, std::size_t response);

            /// @brief Asks for the file one speaker of a built cabinet plays.
            void ask_for_speaker(const CabinetDesk& desk, std::size_t speaker);

            /// @brief Asks where the cabinet is written as one response.
            void ask_to_export(const CabinetDesk& desk);

            /// @brief Closes the window without a choice.
            void close() noexcept;

            /// @brief Draws the window while it is open and carries out the choice made in it.
            /// @param refusal Takes why the file was refused; a file that was taken empties it.
            /// @return True when the recipe changed.
            bool draw(CabinetDesk& desk, SushiDSP::CabinetDesign& design, std::string& refusal);

            /// @brief Adds a file to a cabinet as another response.
            /// @return Why it was not added, or "".
            static std::string add(CabinetDesk& desk, SlotId cabinet, const std::string& path);

        private:
            /// @brief Names what the window chooses a file for.
            enum class Purpose : std::uint8_t
            {
                Add,
                Replace,
                Speaker,
                Export
            };

            /// @brief Opens the window.
            void ask(Purpose purpose, const CabinetDesk& desk);

            std::string directory_;
            FileDialog dialog_;
            Purpose purpose_ = Purpose::Add;
            std::size_t replaced_ = 0; ///< Holds the response or the speaker that is asked for.
    };
} // namespace ui
