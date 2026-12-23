/**************************************************************************/
/* notice.hpp                                                             */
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
 * @file notice.hpp
 * @brief Declares the short message that appears over the window and goes away.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <string>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Holds one message for the few seconds it is shown.
    class Notice
    {
        public:
            /// @brief Names how a message is meant.
            enum class Tone : std::uint8_t
            {
                Done,   /**< Something was carried out. */
                Refused /**< Something was refused. */
            };

            /// @brief Shows a message; an empty one is ignored.
            void say(const std::string& text, Tone tone);

            /// @brief Draws the message, faded towards its end; a click sends it away.
            /// @param centre The middle of the message.
            void draw(const Canvas& canvas, Vec2 centre, float most_width);

        private:
            std::string text_;
            Tone tone_ = Tone::Done;
            double until_ = 0.0;
    };
} // namespace ui
