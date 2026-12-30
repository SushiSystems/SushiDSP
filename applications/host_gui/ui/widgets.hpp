/**************************************************************************/
/* widgets.hpp                                                            */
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
 * @file widgets.hpp
 * @brief Declares the GUI's own controls: buttons, knobs, faders, switches and meters.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/icons.hpp"
#include "ui/number_text.hpp"

namespace ui
{
    /// @brief Holds what the pointer did to a part of a canvas this frame.
    struct Press
    {
            bool hovered = false; ///< True while the pointer is over it.
            bool pressed = false; ///< True on the frame the button went down on it.
            bool held = false;    ///< True while the button that went down on it is down.
            bool clicked = false; ///< True on the frame it was clicked.
            bool doubled = false; ///< True on the frame it was double clicked.
            bool menu = false;    ///< True on the frame it was clicked with the right button.
    };

    /// @brief Makes a rectangle of a canvas an item that takes the pointer.
    /// @param id The ImGui id, unique within the window.
    Press press_area(const Canvas& canvas, const char* id, const Rect& rect);

    /// @brief Shows a parameter's name and value while the pointer is on its control.
    void value_tip(const Press& press, const SushiDSP::ParameterDescriptor& param, float value,
                   const NumberForm& form = K_VALUE_FORM);

    /// @brief Returns how many steps the wheel turned over a control this frame: -1, 0 or 1.
    float wheel_step(const Press& press);

    /// @brief Shows a line of help while the last item is hovered.
    void tip(const std::string& text);

    /// @brief Names the side of its button a popup opens on.
    enum class PopupSide : std::uint8_t
    {
        Under,
        Over
    };

    /// @brief Puts the next popup beside the button that opens it, so the button stays in sight.
    /// @pre Called right before the popup begins.
    void place_popup(const Canvas& canvas, const Rect& button, PopupSide side);

    /// @brief Draws a button with an icon.
    /// @param lit True to draw it as switched on.
    /// @param help The line shown on hover.
    /// @return True on the frame it was clicked.
    bool icon_button(const Canvas& canvas, const char* id, const Rect& rect, Icon icon, bool lit,
                     const std::string& help);

    /// @brief Draws the switch that takes a channel out of the sound and back in.
    /// @param on True while the channel is computed.
    /// @param what Names the channel in the line shown on hover.
    /// @return True on the frame it was clicked.
    bool power_button(const Canvas& canvas, const Rect& rect, bool on, const std::string& what);

    /// @brief Draws a button with a word.
    /// @param lit The color of its face while it is on; nullopt while it is off.
    /// @return True on the frame it was clicked.
    bool text_button(const Canvas& canvas, const char* id, const Rect& rect,
                     const std::string& label, std::optional<Color> lit, const std::string& help);

    /// @brief Draws a text on a dark plate, readable over any picture.
    void text_plate(const Canvas& canvas, Vec2 centre, const std::string& text,
                    const TextStyle& style);

    /// @brief Draws an up and a down arrow, one above the other.
    /// @return -1 on the frame the upper one was clicked, 1 for the lower one, else 0.
    int step_buttons(const Canvas& canvas, const char* id, const Rect& rect,
                     const std::string& help);

    /// @brief Holds the colors of a knob.
    struct KnobSkin
    {
            Color ticks;      ///< Holds the marks round it.
            Color rim;        ///< Holds its edge.
            Color cap_top;    ///< Holds the cap's lit side.
            Color cap_bottom; ///< Holds the cap's dark side.
            Color pointer;    ///< Holds the line that shows its position.
    };

    /// @brief Returns the skin of a knob on the GUI's own panels.
    KnobSkin panel_knob_skin();

    /// @brief Draws a knob without taking the pointer.
    /// @param normalized The position along the sweep, from 0 to 1.
    /// @param marks The marks round it, two or more.
    void draw_knob(const Canvas& canvas, Vec2 centre, float radius, float normalized,
                   const KnobSkin& skin, int marks);

    /// @brief Draws a knob for a parameter and lets the pointer turn it: a vertical drag or the
    /// wheel, Shift for fine steps, a double click for the default, the right button to type a
    /// number. A Choice parameter turns the same way and snaps from step to step.
    /// @return True on the frames the value changed.
    bool knob(const Canvas& canvas, const char* id, Vec2 centre, float radius, const KnobSkin& skin,
              const SushiDSP::ParameterDescriptor& param, float& value,
              const NumberForm& form = K_VALUE_FORM);

    /// @brief Returns where the middle of a fader's cap is at a position of its travel, to set
    /// marks beside it.
    float fader_y(const Rect& rect, float normalized) noexcept;

    /// @brief Draws a vertical fader without taking the pointer; clear ticks are left out.
    void draw_fader(const Canvas& canvas, const Rect& rect, float normalized, Color cap,
                    Color ticks);

    /// @brief Draws a vertical fader for a parameter and lets the pointer move it as a knob's.
    /// @return True on the frames the value changed.
    bool fader(const Canvas& canvas, const char* id, const Rect& rect, Color cap, Color ticks,
               const SushiDSP::ParameterDescriptor& param, float& value);

    /// @brief Draws a horizontal slider for a parameter; `middle_out` fills it from its middle.
    /// @return True on the frames the value changed.
    bool slider(const Canvas& canvas, const char* id, const Rect& rect, bool middle_out,
                const SushiDSP::ParameterDescriptor& param, float& value,
                const NumberForm& form = K_VALUE_FORM);

    /// @brief Draws a rocker switch without taking the pointer.
    void draw_rocker(const Canvas& canvas, const Rect& rect, bool on);

    /// @brief Draws a rocker switch.
    /// @return True on the frame it was thrown.
    bool rocker(const Canvas& canvas, const char* id, const Rect& rect, bool on,
                const std::string& help);

    /// @brief Draws a level meter that fills along the rectangle's longer side.
    /// @param peak The linear peak; 1 is full scale.
    void level_meter(const Canvas& canvas, const Rect& rect, float peak);
} // namespace ui
