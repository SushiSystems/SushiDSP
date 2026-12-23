/**************************************************************************/
/* response_field.hpp                                                     */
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
 * @file response_field.hpp
 * @brief Declares the field that names a cabinet's impulse response and the browser behind it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>
#include <string>

#include "cabinet_responses.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Shows which impulse response a cabinet plays through and lets a person choose
    /// another file.
    class ResponseField
    {
        public:
            /// @brief Draws the field at the cursor, over the window's width.
            /// @param default_directory The folder the browser opens the first time.
            void draw(CabinetResponses& responses, SlotId cabinet,
                      const std::string& default_directory);

        private:
            /// @brief Draws the browser's window while it is open.
            void draw_browser(CabinetResponses& responses, SlotId cabinet);

            std::optional<SlotId> cabinet_;
            std::string directory_;
            std::string refusal_;
            bool open_ = false;
    };
} // namespace ui
