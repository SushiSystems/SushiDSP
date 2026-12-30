/**************************************************************************/
/* head_rear.hpp                                                          */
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
 * @file head_rear.hpp
 * @brief Declares the builder of an amplifier head's rear panel.
 * @author Mustafa Garip
 * @see head_front.hpp
 */

#pragma once

#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Builds the rear of a head: the controls the amplifier has there, between the host's
    /// input trim and output level, which stand in the same place on every head.
    class HeadRear
    {
        public:
            /// @brief Starts the rear of a head, as large and in the colors of its front.
            explicit HeadRear(const PanelDescriptor& front);

            /// @brief Places a control of the amplifier's own rear panel.
            /// @param x Its centre, between 200 and 800, the part the trim and the level leave.
            void place(ControlPlacement control, float x);

            /// @brief Returns the finished panel, with the trim and the level.
            PanelDescriptor finish() const;

        private:
            PanelDescriptor panel_;
    };
} // namespace ui
