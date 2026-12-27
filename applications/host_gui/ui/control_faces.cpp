/**************************************************************************/
/* control_faces.cpp                                                      */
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
 * @file control_faces.cpp
 * @brief Implements one face for each kind of panel control.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/control_faces.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "ui/knob_math.hpp"
#include "ui/panel_switches.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the color of a fader's cap.
        constexpr Color K_FADER_CAP = rgba(216, 205, 184);

        /// @brief Holds the height of the words beside a lever and their distance from it.
        constexpr float K_LEGEND_SIZE = 12.0f, K_LEGEND_GAP = 5.0f;

        /// @brief Returns the rectangle a control takes.
        Rect area_of(const PanelControl& control)
        {
            return rect_around(control.place.centre, control_extent(control.place));
        }

        /// @brief Draws the word under a control.
        void draw_caption(const Canvas& canvas, const PanelControl& control)
        {
            if (!control.place.caption.empty())
            {
                canvas.text(
                    {control.place.centre.x, control.place.caption_y}, control.place.caption,
                    {FontFace::Condensed, control.caption_size, control.ink, Align::Centre});
            }
        }

        /// @brief Returns how many positions a parameter's switch has.
        int step_count(const SushiDSP::ParameterDescriptor& param)
        {
            return static_cast<int>(param.max - param.min + 0.5f) + 1;
        }

        /// @brief Returns which position of a switch a value is.
        int step_of(const SushiDSP::ParameterDescriptor& param, float value)
        {
            return static_cast<int>(std::lround(value - param.min));
        }

        /// @brief Returns the skin of a knob whose marks are a plate's lettering.
        KnobSkin skin_of(const PanelControl& control)
        {
            KnobSkin skin = panel_knob_skin();
            skin.ticks = control.ink;
            return skin;
        }

        /// @brief Draws a knob, which snaps from step to step on a Choice parameter.
        class KnobFace final : public ControlFace
        {
            public:
                void draw(const Canvas& canvas, const PanelControl& control,
                          float value) const override
                {
                    draw_knob(canvas, control.place.centre, control.place.size,
                              value_to_normalized(control.param, value), skin_of(control),
                              knob_marks(control.param));
                }

                bool work(const Canvas& canvas, const PanelControl& control,
                          float& value) const override
                {
                    draw_caption(canvas, control);
                    return knob(canvas, control.param.id, control.place.centre, control.place.size,
                                skin_of(control), control.param, value);
                }
        };

        /// @brief Draws a vertical fader.
        class FaderFace final : public ControlFace
        {
            public:
                void draw(const Canvas& canvas, const PanelControl& control,
                          float value) const override
                {
                    draw_fader(canvas, area_of(control), value_to_normalized(control.param, value),
                               K_FADER_CAP, control.ink);
                }

                bool work(const Canvas& canvas, const PanelControl& control,
                          float& value) const override
                {
                    draw_caption(canvas, control);
                    return fader(canvas, control.param.id, area_of(control), K_FADER_CAP,
                                 control.ink, control.param, value);
                }
        };

        /// @brief Draws a lever that stands at a position a step.
        class ToggleFace final : public ControlFace
        {
            public:
                void draw(const Canvas& canvas, const PanelControl& control,
                          float value) const override
                {
                    const Rect area = area_of(control);
                    draw_lever(canvas, area,
                               lever_tip(area, control.place.way, step_count(control.param),
                                         step_of(control.param, value)));
                }

                bool work(const Canvas& canvas, const PanelControl& control,
                          float& value) const override
                {
                    const Rect area = area_of(control);
                    const float before = value;
                    const Press press =
                        press_area(canvas, control.param.id, reach_of(area, control.place));
                    throw_lever(canvas, control, area, press, value);
                    draw(canvas, control, value);
                    draw_legend(canvas, control, area, step_of(control.param, value));
                    draw_caption(canvas, control);
                    value_tip(press, control.param, value);
                    return value != before;
                }

            private:
                /// @brief Holds the room the words of a lever take at its side.
                static constexpr float K_LEGEND_ROOM = 32.0f;

                /// @brief Returns the part of the plate that takes the pointer: the lever, a
                /// margin round it, and the words at its side.
                static Rect reach_of(const Rect& area, const ControlPlacement& place)
                {
                    Rect reach = area.inset(-5.0f);
                    if (!place.legend.empty() && place.way != StepWay::Left)
                    {
                        reach.w += K_LEGEND_ROOM;
                    }
                    return reach;
                }

                /// @brief Moves the lever: a click throws one of two positions over, a press
                /// beside one of more takes the lever there, and a wheel notch goes one step.
                static void throw_lever(const Canvas& canvas, const PanelControl& control,
                                        const Rect& area, const Press& press, float& value)
                {
                    const SushiDSP::ParameterDescriptor& param = control.param;
                    const int steps = step_count(param);
                    if (steps == 2 && press.clicked)
                    {
                        value = value > param.min ? param.min : param.max;
                    }
                    else if (steps > 2 && press.held)
                    {
                        const Vec2 at = canvas.from_screen(ImGui::GetIO().MousePos);
                        value = param.min +
                                static_cast<float>(step_beside(area, control.place.way, steps, at));
                    }
                    value = std::clamp(value + wheel_step(press), param.min, param.max);
                }

                /// @brief Writes the positions' words beside the lever, the present one bright.
                static void draw_legend(const Canvas& canvas, const PanelControl& control,
                                        const Rect& area, int step)
                {
                    const std::vector<const char*>& words = control.place.legend;
                    const int steps = static_cast<int>(words.size());
                    for (int index = 0; index < steps; ++index)
                    {
                        const Vec2 tip = lever_tip(area, control.place.way, steps, index);
                        const TextStyle style{
                            FontFace::Condensed, K_LEGEND_SIZE,
                            with_opacity(control.ink, index == step ? 1.0f : 0.68f),
                            side_of(area, control.place.way, tip)};
                        canvas.text(word_place(area, control.place.way, tip), words[index], style);
                    }
                }

                /// @brief Returns how the word of one position is set against its place.
                static Align side_of(const Rect& area, StepWay way, Vec2 tip)
                {
                    const bool in_the_middle = std::fabs(tip.x - area.centre().x) < 1.0f;
                    if (way != StepWay::Left)
                    {
                        return Align::Left;
                    }
                    return in_the_middle ? Align::Centre
                                         : (tip.x > area.centre().x ? Align::Left : Align::Right);
                }

                /// @brief Returns where the word of one position stands.
                static Vec2 word_place(const Rect& area, StepWay way, Vec2 tip)
                {
                    if (way != StepWay::Left)
                    {
                        return {area.x + area.w + K_LEGEND_GAP, tip.y};
                    }
                    switch (side_of(area, way, tip))
                    {
                    case Align::Left:
                        return {tip.x + K_LEGEND_GAP, tip.y};
                    case Align::Right:
                        return {tip.x - K_LEGEND_GAP, tip.y};
                    case Align::Centre:
                        break;
                    }
                    return {tip.x, area.y - 0.6f * K_LEGEND_SIZE};
                }
        };

        /// @brief Draws a control that is in or out: a press turns a Boolean over and puts a
        /// Choice on the control's own step.
        class PressFace : public ControlFace
        {
            public:
                void draw(const Canvas& canvas, const PanelControl& control,
                          float value) const final
                {
                    draw_state(canvas, control, is_in(control, value));
                }

                bool work(const Canvas& canvas, const PanelControl& control,
                          float& value) const final
                {
                    const float before = value;
                    const Press press =
                        press_area(canvas, control.param.id, area_of(control).inset(-3.0f));
                    if (press.clicked)
                    {
                        value = pressed_value(control, value);
                    }
                    draw_state(canvas, control, is_in(control, value));
                    draw_words(canvas, control, is_in(control, value));
                    value_tip(press, control.param, value);
                    return value != before;
                }

            protected:
                /// @brief Draws the control in or out.
                virtual void draw_state(const Canvas& canvas, const PanelControl& control,
                                        bool in) const = 0;

                /// @brief Draws the control's word: its caption, unless a kind says otherwise.
                virtual void draw_words(const Canvas& canvas, const PanelControl& control,
                                        bool /*in*/) const
                {
                    draw_caption(canvas, control);
                }

                /// @brief Returns what a press makes of a value.
                virtual float pressed_value(const PanelControl& control, float value) const
                {
                    return control.param.kind == SushiDSP::ParamKind::Boolean
                               ? (value >= 0.5f ? 0.0f : 1.0f)
                               : control.place.step;
                }

            private:
                /// @brief Reports whether the control is in at a value.
                static bool is_in(const PanelControl& control, float value)
                {
                    return std::fabs(value - control.place.step) < 0.5f;
                }
        };

        /// @brief Draws a two-way rocker switch.
        class RockerFace final : public PressFace
        {
            protected:
                void draw_state(const Canvas& canvas, const PanelControl& control,
                                bool in) const override
                {
                    draw_rocker(canvas, area_of(control), in);
                }
        };

        /// @brief Draws a push button; pressed again, one of two positions lets the other in.
        class ButtonFace final : public PressFace
        {
            protected:
                float pressed_value(const PanelControl& control, float value) const override
                {
                    const bool springs_out =
                        step_count(control.param) == 2 && value == control.place.step;
                    return springs_out ? control.param.min
                                       : PressFace::pressed_value(control, value);
                }

                void draw_state(const Canvas& canvas, const PanelControl& control,
                                bool in) const override
                {
                    draw_push_button(canvas, area_of(control), in);
                }
        };

        /// @brief Draws an input jack.
        class JackFace final : public PressFace
        {
            protected:
                void draw_state(const Canvas& canvas, const PanelControl& control,
                                bool in) const override
                {
                    draw_jack(canvas, control.place.centre, control.place.size, in);
                }
        };

        /// @brief Draws a lamp that is a button.
        class LampFace final : public PressFace
        {
            protected:
                void draw_state(const Canvas& canvas, const PanelControl& control,
                                bool in) const override
                {
                    draw_lamp(canvas, control.place.centre, control.place.size, in);
                }
        };

        /// @brief Draws a knob's pull collar, with its caption on it; a press pulls it out or
        /// pushes it back in.
        class PullFace final : public PressFace
        {
            protected:
                void draw_state(const Canvas& canvas, const PanelControl& control,
                                bool in) const override
                {
                    draw_pull(canvas, area_of(control), in, "", control.ink);
                }

                void draw_words(const Canvas& canvas, const PanelControl& control,
                                bool in) const override
                {
                    draw_pull(canvas, area_of(control), in, control.place.caption, control.ink);
                }

                float pressed_value(const PanelControl& control, float value) const override
                {
                    return value > control.param.min ? control.param.min : control.place.step;
                }
        };
    } // namespace

    const ControlFace& face_of(ControlKind kind)
    {
        static const KnobFace K_KNOB{};
        static const RockerFace K_ROCKER{};
        static const FaderFace K_FADER{};
        static const ToggleFace K_TOGGLE{};
        static const ButtonFace K_BUTTON{};
        static const JackFace K_JACK{};
        static const LampFace K_LAMP{};
        static const PullFace K_PULL{};
        switch (kind)
        {
        case ControlKind::Rocker:
            return K_ROCKER;
        case ControlKind::Fader:
            return K_FADER;
        case ControlKind::Toggle:
            return K_TOGGLE;
        case ControlKind::Button:
            return K_BUTTON;
        case ControlKind::Jack:
            return K_JACK;
        case ControlKind::Lamp:
            return K_LAMP;
        case ControlKind::Pull:
            return K_PULL;
        case ControlKind::Knob:
        case ControlKind::Selector:
            break;
        }
        return K_KNOB;
    }
} // namespace ui
