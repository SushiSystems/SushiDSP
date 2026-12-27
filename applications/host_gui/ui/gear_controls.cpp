/**************************************************************************/
/* gear_controls.cpp                                                      */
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
 * @file gear_controls.cpp
 * @brief Implements the working controls of a piece of gear and the bar that names it.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_controls.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>

#include "ui/control_faces.hpp"
#include "ui/gear_art.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Reads and writes a parameter in the unit its knob is marked in: its own, or the
        /// one a person's code gave the knob that stands for it.
        class MarkedParameter
        {
            public:
                /// @param knob The knob of a person's code, or nullptr.
                MarkedParameter(const SushiDSP::ParameterDescriptor& param,
                                const SushiDSP::ProgramKnob* knob)
                    : marks_(param)
                {
                    if (knob != nullptr)
                    {
                        marks_ = {
                            param.id,          knob->label.c_str(), knob->lowest,
                            knob->highest,     knob->default_value, SushiDSP::ParamKind::Linear,
                            knob->unit.c_str()};
                        lowest_ = knob->lowest;
                        travel_ = knob->highest - knob->lowest;
                    }
                }

                /// @brief Describes the parameter as its knob is marked.
                const SushiDSP::ParameterDescriptor& marks() const noexcept
                {
                    return marks_;
                }

                /// @brief Returns what the knob shows for a stored value.
                float shown(float stored) const noexcept
                {
                    return lowest_ + travel_ * stored;
                }

                /// @brief Returns what is stored for a value the knob shows.
                float stored(float shown) const noexcept
                {
                    return travel_ != 0.0f ? (shown - lowest_) / travel_ : 0.0f;
                }

            private:
                SushiDSP::ParameterDescriptor marks_;
                float lowest_ = 0.0f;
                float travel_ = 1.0f;
        };

        /// @brief Draws one control and writes its edit into the slots.
        void work_control(const Canvas& own, const PanelDescriptor& panel,
                          const ControlPlacement& control, const MarkedParameter& param,
                          SlotSettings& slots, SlotId slot)
        {
            const char* const id = param.marks().id;
            float value = param.shown(slots.get_parameter(slot, id));
            if (face_of(control.kind)
                    .work(own, {control, param.marks(), panel.skin.ink, panel.caption_size}, value))
            {
                slots.set_parameter(slot, id, param.stored(value));
            }
        }

        /// @brief Returns the part of a front that turns the gear off, when it has one.
        std::optional<Rect> power_area(const PanelDescriptor& panel)
        {
            switch (panel.shape)
            {
            case PanelShape::Head:
                return rect_around(panel.power.centre, control_extent(panel.power)).inset(-6.0f);
            case PanelShape::Pedal:
                return Rect{22.0f, 222.0f, 176.0f, 118.0f};
            case PanelShape::Rack:
                break;
            }
            return std::nullopt;
        }
    } // namespace

    Canvas gear_canvas(const Canvas& canvas, const Rect& box, Vec2 size)
    {
        const float fit = std::min(box.w / size.x, box.h / size.y);
        return canvas
            .moved({box.x + 0.5f * (box.w - size.x * fit), box.y + 0.5f * (box.h - size.y * fit)})
            .scaled(fit);
    }

    void draw_working_gear(const Canvas& own, const GearFront& front, SlotSettings& slots,
                           ChainEdits& chain, SlotId slot)
    {
        const bool on = !slots.is_bypassed(slot);
        const Canvas face = own.faded(on ? 1.0f : 0.5f);
        GearDrawing drawing;
        drawing.item = front.item;
        drawing.on = on;
        drawing.front = &front;
        draw_gear_body(face, drawing);

        ImGui::PushID(static_cast<int>(slot));
        const PanelDescriptor& panel = front.panel;
        const SushiDSP::NodeDescriptor& node = descriptor_of(*front.item);
        for (std::size_t index = 0; index < panel.controls.size(); ++index)
        {
            const ControlPlacement& control = panel.controls[index];
            if (const SushiDSP::ParameterDescriptor* param = parameter_of(node, control.param_id))
            {
                // Two buttons of one panel may set the same parameter, so its id is not enough.
                ImGui::PushID(static_cast<int>(index));
                const auto place = static_cast<std::size_t>(param - node.parameters);
                const SushiDSP::ProgramKnob* const knob =
                    place < front.knobs.size() ? &front.knobs[place] : nullptr;
                work_control(face, panel, control, {*param, knob}, slots, slot);
                ImGui::PopID();
            }
        }
        if (const std::optional<Rect> area = power_area(panel))
        {
            const Press press = press_area(own, "power", *area);
            tip(on ? "Bypass" : "Turn on");
            if (press.clicked)
            {
                chain.toggle_bypass(slot);
            }
        }
        ImGui::PopID();
    }

    void gear_bar(const Canvas& canvas, const Rect& rect, const std::string& label,
                  SlotSettings& slots, ChainEdits& chain, SlotId slot)
    {
        const Palette& colors = palette();
        const float middle = rect.centre().y;
        if (!label.empty())
        {
            canvas.text({rect.x - 12.0f, middle}, label,
                        {FontFace::Condensed, 15.0f, colors.dim, Align::Right});
        }
        ImGui::PushID("gear_bar");
        ImGui::PushID(static_cast<int>(slot));
        const Rect body{rect.x, rect.y, rect.w - 36.0f, rect.h};
        canvas.fill(body, colors.well, 4.0f);
        const bool on = !slots.is_bypassed(slot);
        const Rect power{body.x, body.y, 38.0f, body.h};
        const Press press = press_area(canvas, "power", power);
        tip(on ? "Bypass" : "Turn on");
        draw_icon(canvas, Icon::Power, power.centre(),
                  on              ? colors.accent
                  : press.hovered ? colors.ink
                                  : colors.dim);
        const std::optional<std::size_t> gear = chain.gear_of(slot);
        const std::string name =
            gear.has_value() ? gear_catalogue()[*gear].name : slots.descriptor_id(slot);
        const float space = body.w - 46.0f;
        TextStyle style{FontFace::Condensed, 17.0f, colors.ink};
        style.size *= std::clamp(space / canvas.text_width(name, style), 0.72f, 1.0f);
        canvas.text_within({body.x + 40.0f, middle}, space, name, style);
        const int step =
            step_buttons(canvas, "step", {rect.x + rect.w - 32.0f, rect.y, 32.0f, rect.h},
                         "Step through gear of this kind");
        ImGui::PopID();
        ImGui::PopID();
        if (press.clicked)
        {
            chain.toggle_bypass(slot);
        }
        if (step != 0)
        {
            chain.step_gear(slot, step);
        }
    }
} // namespace ui
