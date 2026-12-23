/**************************************************************************/
/* panel_library.hpp                                                      */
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
 * @file panel_library.hpp
 * @brief Declares each product's front panel: its shape, its colors and the place of each control.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Names what a control is drawn as.
    enum class ControlKind : std::uint8_t
    {
        Knob,     /**< A knob; its size is the radius. */
        Selector, /**< A knob that snaps from step to step; its size is the radius. */
        Rocker,   /**< A two-way switch; its size is the height. */
        Fader     /**< A vertical fader; its size is the height. */
    };

    /// @brief Holds one control's place on a panel, in the panel's own units.
    struct ControlPlacement
    {
            const char* param_id = "";            ///< Holds the parameter it drives.
            ControlKind kind = ControlKind::Knob; ///< Holds what it is drawn as.
            Vec2 centre{0.0f, 0.0f};              ///< Holds its centre.
            float size = 0.0f;                    ///< Holds its size, as its kind reads it.
            std::string caption;                  ///< Holds the word under it.
            float caption_y = 0.0f;               ///< Holds the height of that word.
    };

    /// @brief Names what a product is built as.
    enum class PanelShape : std::uint8_t
    {
        Head,  /**< An amplifier head: cloth above, control plate below. */
        Pedal, /**< A stompbox: controls above, footswitch below. */
        Rack   /**< A rack unit: one wide plate. */
    };

    /// @brief Holds a product's colors.
    struct PanelSkin
    {
            Color body;         ///< Holds the box.
            Color cloth;        ///< Holds the grille cloth.
            Color plate_top;    ///< Holds the control plate's upper edge.
            Color plate_bottom; ///< Holds the control plate's lower edge.
            Color ink;          ///< Holds the lettering on the plate.
            Color name;         ///< Holds the product's name.
    };

    /// @brief Holds everything needed to draw one product's front.
    struct PanelDescriptor
    {
            const char* descriptor_id = "";         ///< Holds the node type's id.
            PanelShape shape = PanelShape::Pedal;   ///< Holds the shape.
            Vec2 size{0.0f, 0.0f};                  ///< Holds the front's width and height.
            float plate_y = 0.0f;                   ///< Holds a head's plate's upper edge.
            PanelSkin skin{};                       ///< Holds the colors.
            std::vector<ControlPlacement> controls; ///< Holds the controls, left to right.
    };

    /// @brief Lists every panel drawn by hand.
    const std::vector<PanelDescriptor>& panel_table();

    /// @brief Looks up the panel drawn by hand for a node type.
    /// @return The panel, or nullptr when the table has none.
    const PanelDescriptor* panel_for(const std::string& descriptor_id);

    /// @brief Builds a panel for a node type with none drawn by hand: a pedal for up to six
    /// parameters, else a rack unit, its controls on an even grid.
    PanelDescriptor auto_panel(const SushiDSP::NodeDescriptor& node);
} // namespace ui
