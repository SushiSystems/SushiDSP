/**************************************************************************/
/* control_faces.hpp                                                      */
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
 * @file control_faces.hpp
 * @brief Declares how each kind of panel control is drawn and worked.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/canvas.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Holds one control of a panel with what its drawing needs.
    struct PanelControl
    {
            const ControlPlacement& place;              ///< Holds its place and its kind.
            const SushiDSP::ParameterDescriptor& param; ///< Holds the parameter it drives.
            Color ink;                                  ///< Holds the color of marks and words.
            float caption_size;                         ///< Holds the height of its caption.
    };

    /// @brief Draws one kind of control and lets the pointer work it.
    class ControlFace
    {
        public:
            virtual ~ControlFace() = default;

            /// @brief Draws the control at a value, without its words and without taking the
            /// pointer.
            virtual void draw(const Canvas& canvas, const PanelControl& control,
                              float value) const = 0;

            /// @brief Draws the control with its words and lets the pointer work it.
            /// @return True on the frames the value changed.
            virtual bool work(const Canvas& canvas, const PanelControl& control,
                              float& value) const = 0;
    };

    /// @brief Returns the face of a kind of control.
    const ControlFace& face_of(ControlKind kind);
} // namespace ui
