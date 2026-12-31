/**************************************************************************/
/* gear_art.hpp                                                           */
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
 * @file gear_art.hpp
 * @brief Declares the drawing of a piece of gear, from a thumbnail to the large view.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <functional>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "gear_catalogue.hpp"
#include "ui/cabinet_picture.hpp"
#include "ui/canvas.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    struct GearFront;

    /// @brief Reads a parameter's value for the drawing of its control.
    using ValueReader = std::function<float(const SushiDSP::ParameterDescriptor& param)>;

    /// @brief Holds one piece of gear as a view draws it.
    struct GearDrawing
    {
            const GearItem* item = nullptr;   ///< Holds the catalogue entry.
            bool on = true;                   ///< False draws it bypassed.
            ValueReader value;                ///< Reads the controls; empty shows the defaults.

            /// @brief Holds a cabinet as it is built; without one the ready-made one is drawn.
            const CabinetPicture* cabinet = nullptr;

            /// @brief Holds the front of gear a person changed; without one the product's is drawn.
            const GearFront* front = nullptr;

            GearSide side = GearSide::Front; ///< Holds the side looked at.
    };

    /// @brief Returns the node type a catalogue entry places.
    const SushiDSP::NodeDescriptor& descriptor_of(const GearItem& item);

    /// @brief Finds one parameter of a node type.
    /// @return The parameter, or nullptr when the type has none of that id.
    const SushiDSP::ParameterDescriptor* parameter_of(const SushiDSP::NodeDescriptor& node,
                                                      const std::string& param_id);

    /// @brief Returns a product's panel: the one drawn by hand, or one built from its parameters.
    const PanelDescriptor& panel_of(const GearItem& item);

    /// @brief Returns the panel a drawing shows; gear without a rear shows its front.
    const PanelDescriptor& panel_in(const GearDrawing& gear);

    /// @brief Draws gear with a panel without its controls, from the canvas's origin, in the
    /// panel's units.
    void draw_gear_body(const Canvas& canvas, const GearDrawing& gear);

    /// @brief Draws a piece of gear with its controls, fitted into a rectangle and centred.
    void draw_gear(const Canvas& canvas, const Rect& box, const GearDrawing& gear);
} // namespace ui
