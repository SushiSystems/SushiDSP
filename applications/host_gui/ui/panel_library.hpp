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

#include <cstddef>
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
        Fader,    /**< A vertical fader; its size is the height. */
        Toggle,   /**< A lever with a position a step; its size is the length of its way. */
        Button,   /**< A push button that stays in; its size is the side. */
        Jack,     /**< An input that takes the cable; its size is the radius. */
        Lamp,     /**< A lamp that is a button; its size is the radius. */
        Pull      /**< The collar a knob is pulled out by; its size is the height. */
    };

    /// @brief Counts the kinds of control.
    inline constexpr std::size_t K_CONTROL_KIND_COUNT =
        static_cast<std::size_t>(ControlKind::Pull) + 1;

    /// @brief Names the side the steps of a lever go towards, from its first to its last.
    enum class StepWay : std::uint8_t
    {
        Up,   /**< Its first step is at the bottom, as a switch's off is. */
        Down, /**< Its first step is at the top. */
        Left  /**< Its first step is at the right. */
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
            StepWay way = StepWay::Up;            ///< Holds where a lever's steps go.
            /// @brief Holds the step a button, a jack or a lamp puts a Choice parameter on.
            float step = 1.0f;
            /// @brief Holds the words beside a lever, one a step from the first; empty for none.
            std::vector<const char*> legend{};
    };

    /// @brief Returns the width and the height a control takes on its panel, without its words.
    Vec2 control_extent(const ControlPlacement& control) noexcept;

    /// @brief Returns how far under its centre a control's caption keeps clear of it.
    float control_reach(const ControlPlacement& control) noexcept;

    /// @brief Names what a mark on a plate is drawn as.
    enum class MarkKind : std::uint8_t
    {
        Frame, /**< A line round a group, its word on the upper edge. */
        Bar,   /**< A dark bar with its word in it. */
        Arrow, /**< A dark bar with its word in it, pointed at its left end. */
        Word   /**< The word alone, on the area's centre. */
    };

    /// @brief Holds a mark that groups controls on a plate.
    struct PanelMark
    {
            MarkKind kind = MarkKind::Frame;   ///< Holds what it is drawn as.
            Rect area{0.0f, 0.0f, 0.0f, 0.0f}; ///< Holds where it stands.
            std::string word;                  ///< Holds its word; empty for none.
    };

    /// @brief Names what a product is built as.
    enum class PanelShape : std::uint8_t
    {
        Head,  /**< An amplifier head: cloth above, control plate below. */
        Back,  /**< The rear of a head: the vents above, its plate below. */
        Pedal, /**< A stompbox: controls above, footswitch below. */
        Rack   /**< A rack unit: one wide plate. */
    };

    /// @brief Counts the shapes.
    inline constexpr std::size_t K_PANEL_SHAPE_COUNT =
        static_cast<std::size_t>(PanelShape::Rack) + 1;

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
            std::vector<PanelMark> marks{};         ///< Holds the marks under the controls.
            float caption_size = 18.0f;             ///< Holds the height of the captions.
            /// @brief Holds a head's power switch, a rocker or a lever; its parameter is empty.
            ControlPlacement power{};
    };

    /// @brief Names the side of a head that is looked at.
    enum class GearSide : std::uint8_t
    {
        Front, /**< The side with the name. */
        Rear   /**< The side with the sockets; only a head has controls there. */
    };

    /// @brief Holds the two sides of an amplifier head.
    struct HeadPanels
    {
            PanelDescriptor front; ///< Holds the front.
            PanelDescriptor rear;  ///< Holds the rear.
    };

    /// @brief Lists every front drawn by hand.
    const std::vector<PanelDescriptor>& panel_table();

    /// @brief Looks up the front drawn by hand for a node type.
    /// @return The panel, or nullptr when the table has none.
    const PanelDescriptor* panel_for(const std::string& descriptor_id);

    /// @brief Looks up the rear of a node type.
    /// @return The panel, or nullptr for gear without controls on its rear.
    const PanelDescriptor* rear_panel_for(const std::string& descriptor_id);

    /// @brief Builds a panel for a node type with none drawn by hand: a pedal for up to six
    /// parameters, else a rack unit, its controls on an even grid.
    PanelDescriptor auto_panel(const SushiDSP::NodeDescriptor& node);
} // namespace ui
