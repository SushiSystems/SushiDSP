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

#include "ui/gear_art.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Draws one control and writes its edit into the slots.
        void work_control(const Canvas& own, const PanelDescriptor& panel,
                          const ControlPlacement& control,
                          const SushiDSP::ParameterDescriptor& param, SlotSettings& slots,
                          SlotId slot)
        {
            float value = slots.get_parameter(slot, param.id);
            bool changed = false;
            KnobSkin skin = panel_knob_skin();
            skin.ticks = panel.skin.ink;
            switch (control.kind)
            {
            case ControlKind::Knob:
            case ControlKind::Selector:
                changed = knob(own, param.id, control.centre, control.size, skin, param, value);
                break;
            case ControlKind::Rocker:
                if (rocker(own, param.id,
                           rect_around(control.centre, {0.64f * control.size, control.size}),
                           value >= 0.5f, param.label))
                {
                    value = value >= 0.5f ? 0.0f : 1.0f;
                    changed = true;
                }
                break;
            case ControlKind::Fader:
                changed = fader(own, param.id, rect_around(control.centre, {26.0f, control.size}),
                                rgba(216, 205, 184), panel.skin.ink, param, value);
                break;
            }
            if (changed)
            {
                slots.set_parameter(slot, param.id, value);
            }
            own.text({control.centre.x, control.caption_y}, control.caption,
                     {FontFace::Condensed, panel.shape == PanelShape::Pedal ? 14.5f : 18.0f,
                      panel.skin.ink, Align::Centre});
        }

        /// @brief Returns the part of a front that turns the gear off, when it has one.
        std::optional<Rect> power_area(const PanelDescriptor& panel)
        {
            switch (panel.shape)
            {
            case PanelShape::Head:
                return rect_around({88.0f, 0.5f * (panel.plate_y + panel.size.y) - 20.0f},
                                   {52.0f, 80.0f});
            case PanelShape::Pedal:
                return Rect{22.0f, 222.0f, 176.0f, 118.0f};
            case PanelShape::Rack:
                break;
            }
            return std::nullopt;
        }
    } // namespace

    Canvas gear_canvas(const Canvas& canvas, const Rect& box, const GearItem& item)
    {
        const Vec2 size = gear_size(item);
        const float fit = std::min(box.w / size.x, box.h / size.y);
        return canvas
            .moved({box.x + 0.5f * (box.w - size.x * fit), box.y + 0.5f * (box.h - size.y * fit)})
            .scaled(fit);
    }

    void draw_working_gear(const Canvas& own, const GearItem& item, SlotSettings& slots,
                           ChainEdits& chain, SlotId slot)
    {
        const bool on = !slots.is_bypassed(slot);
        const Canvas front = own.faded(on ? 1.0f : 0.5f);
        GearDrawing drawing;
        drawing.item = &item;
        drawing.on = on;
        draw_gear_body(front, drawing);

        ImGui::PushID(static_cast<int>(slot));
        const PanelDescriptor& panel = panel_of(item);
        const SushiDSP::NodeDescriptor& node = descriptor_of(item);
        for (const ControlPlacement& control : panel.controls)
        {
            if (const SushiDSP::ParameterDescriptor* param = parameter_of(node, control.param_id))
            {
                work_control(front, panel, control, *param, slots, slot);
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
                  on ? colors.accent : press.hovered ? colors.ink : colors.dim);
        const std::optional<std::size_t> gear = chain.gear_of(slot);
        const std::string name =
            gear.has_value() ? gear_catalogue()[*gear].name : slots.descriptor_id(slot);
        const float space = body.w - 46.0f;
        TextStyle style{FontFace::Condensed, 17.0f, colors.ink};
        style.size *= std::clamp(space / canvas.text_width(name, style), 0.72f, 1.0f);
        canvas.text_within({body.x + 40.0f, middle}, space, name, style);
        const int step = step_buttons(canvas, "step", {rect.x + rect.w - 32.0f, rect.y, 32.0f,
                                                       rect.h},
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
