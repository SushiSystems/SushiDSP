/**************************************************************************/
/* head_front.hpp                                                         */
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
 * @file head_front.hpp
 * @brief Declares the builder of an amplifier head's front.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>
#include <vector>

#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Builds a head from the places its controls have on the amplifier. The plate holds the
    /// amplifier's front panel; a band under it holds the controls of its rear panel between the
    /// host's input trim and output level, which stand in the same place on every head.
    class HeadFront
    {
        public:
            /// @brief Starts a head.
            /// @param front_height The height of the front panel's part of the plate.
            /// @param caption_size The height of the captions.
            HeadFront(const char* descriptor_id, const PanelSkin& skin, float front_height,
                      float caption_size);

            /// @brief Places a control on the front panel, its caption under it.
            /// @param control Its centre is measured from the front's left and the plate's upper
            /// edge; a caption height of 0 is replaced by the one under the control.
            void place(ControlPlacement control);

            /// @brief Places the power switch.
            void place_power(ControlKind kind, Vec2 centre, float size);

            /// @brief Places a control of the amplifier's rear panel on the band.
            /// @param x Its centre, between 230 and 860, the part the trim and the output leave.
            void place_rear(ControlPlacement control, float x);

            /// @brief Marks a group of controls; the area is measured as a control's centre.
            void mark(MarkKind kind, Rect area, const std::string& word);

            /// @brief Writes a word on the plate.
            void write(Vec2 centre, const std::string& word);

            /// @brief Returns the finished panel, with the trim and the output on the band.
            PanelDescriptor finish() const;

            /// @brief Returns the panel as it stands, for an amplifier without a trim and an
            /// output.
            const PanelDescriptor& bare() const noexcept;

        private:
            /// @brief Returns a control's caption height under the control.
            float caption_under(const ControlPlacement& control) const;

            /// @brief Holds the panel so far.
            PanelDescriptor panel_;

            /// @brief Holds the band's upper edge.
            float band_y_;

            /// @brief Holds whether the band has a control of the rear panel.
            bool has_rear_ = false;
    };
} // namespace ui
