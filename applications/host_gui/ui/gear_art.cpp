/**************************************************************************/
/* gear_art.cpp                                                           */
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
 * @file gear_art.cpp
 * @brief Implements the drawing of heads, pedals, rack units and cabinets.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_art.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <stdexcept>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>

#include "ui/control_faces.hpp"
#include "ui/gear_bodies.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Draws every control of a panel at the value a reader gives.
        void draw_controls(const Canvas& canvas, const PanelDescriptor& panel,
                           const SushiDSP::NodeDescriptor& node, const ValueReader& value)
        {
            for (const ControlPlacement& control : panel.controls)
            {
                const SushiDSP::ParameterDescriptor* param = parameter_of(node, control.param_id);
                if (param == nullptr)
                {
                    continue;
                }
                face_of(control.kind)
                    .draw(canvas,
                          {control, *param, tint_albedo(panel.skin.ink, theme_light()),
                           panel.caption_size},
                          value ? value(*param) : param->default_value);
            }
        }

        /// @brief Draws gear with a panel and its controls, fitted into a rectangle and centred.
        void draw_panel_gear(const Canvas& canvas, const Rect& box, const GearDrawing& gear)
        {
            const PanelDescriptor& panel = panel_in(gear);
            const float fit = std::min(box.w / panel.size.x, box.h / panel.size.y);
            const Canvas own = canvas
                                   .moved({box.x + 0.5f * (box.w - panel.size.x * fit),
                                           box.y + 0.5f * (box.h - panel.size.y * fit)})
                                   .scaled(fit);
            draw_gear_body(own, gear);
            draw_controls(own, panel, descriptor_of(*gear.item), gear.value);
        }
    } // namespace

    const SushiDSP::NodeDescriptor& descriptor_of(const GearItem& item)
    {
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            if (item.product == entry.descriptor->id)
            {
                return *entry.descriptor;
            }
        }
        throw std::logic_error("the catalogue lists '" + item.product + "', the registry does not");
    }

    const SushiDSP::ParameterDescriptor* parameter_of(const SushiDSP::NodeDescriptor& node,
                                                      const std::string& param_id)
    {
        for (std::size_t index = 0; index < node.parameter_count; ++index)
        {
            if (param_id == node.parameters[index].id)
            {
                return &node.parameters[index];
            }
        }
        return nullptr;
    }

    const PanelDescriptor& panel_of(const GearItem& item)
    {
        if (const PanelDescriptor* panel = panel_for(item.product))
        {
            return *panel;
        }
        static std::map<std::string, PanelDescriptor> built;
        const auto found = built.find(item.product);
        return found != built.end()
                   ? found->second
                   : built.emplace(item.product, auto_panel(descriptor_of(item))).first->second;
    }

    const PanelDescriptor& panel_in(const GearDrawing& gear)
    {
        const PanelDescriptor* const rear =
            gear.side == GearSide::Rear ? rear_panel_for(gear.item->product) : nullptr;
        if (rear != nullptr)
        {
            return *rear;
        }
        return gear.front != nullptr ? gear.front->panel : panel_of(*gear.item);
    }

    void draw_gear_body(const Canvas& canvas, const GearDrawing& gear)
    {
        const PanelDescriptor& panel = panel_in(gear);
        const std::string& name = gear.front != nullptr ? gear.front->name : gear.item->name;
        body_of(panel.shape).draw(canvas, panel, name, gear.on);
    }

    void draw_gear(const Canvas& canvas, const Rect& box, const GearDrawing& gear)
    {
        const Canvas shown = canvas.faded(gear.on ? 1.0f : 0.45f);
        if (gear.item->cabinet.has_value())
        {
            draw_cabinet(shown, box,
                         gear.cabinet != nullptr ? *gear.cabinet : picture_of(*gear.item->cabinet),
                         gear.item->name);
        }
        else
        {
            draw_panel_gear(shown, box, gear);
        }
    }
} // namespace ui
