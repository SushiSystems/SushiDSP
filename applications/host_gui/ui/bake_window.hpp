/**************************************************************************/
/* bake_window.hpp                                                        */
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
 * @file bake_window.hpp
 * @brief Declares the window a person signs gear in before it is baked.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <string>

namespace ui
{
    /// @brief Holds the four texts a package is signed with.
    struct PackageLabels
    {
            std::string& name;    ///< Names it.
            std::string& author;  ///< Names who made it.
            std::string& licence; ///< Holds what others may do with it.
            std::string& notes;   ///< Holds a sentence about it.
    };

    /// @brief Holds what a person did in the window.
    struct BakeAnswer
    {
            bool changed = false; ///< True when a text was changed.
            bool bakes = false;   ///< True on the frame the button was pressed.
    };

    /// @brief Asks for a name, an author, a licence and a sentence, and shows how the bake went.
    class BakeWindow
    {
        public:
            /// @brief Opens the window on the next draw.
            void open();

            /// @brief Draws the window while it is open.
            BakeAnswer draw(const PackageLabels& labels);

            /// @brief Shows how the bake went under the button.
            void report(const std::string& line, bool succeeded);

        private:
            /// @brief Draws one text.
            /// @return True on the frames it changed.
            bool field(const char* label, const char* hint, std::size_t place, std::string& text);

            std::array<std::array<char, 200>, 4> buffers_{};
            std::string line_;
            bool succeeded_ = false;
            bool asks_to_open_ = false;
    };
} // namespace ui
