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
#include <cmath>
#include <cstddef>
#include <map>
#include <stdexcept>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "ui/control_faces.hpp"
#include "ui/gear_fronts.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the units one metre of a cabinet is drawn as.
        constexpr double K_UNITS_PER_METRE = 400.0;

        /// @brief Holds the height of the word on a plate's mark.
        constexpr float K_MARK_SIZE = 13.0f;

        /// @brief Holds the margin of a cabinet's cloth inside its box.
        constexpr float K_CLOTH_MARGIN = 18.0f;

        /// @brief Holds white and black at an opacity.
        constexpr Color K_LIGHT = rgba(255, 255, 255);
        constexpr Color K_SHADE = rgba(0, 0, 0);

        /// @brief Lays the light from above over a surface.
        void light(const Canvas& canvas, const Rect& rect, float radius)
        {
            const Rect upper{rect.x, rect.y, rect.w, 0.5f * rect.h};
            const Rect lower{rect.x, rect.y + 0.5f * rect.h, rect.w, 0.5f * rect.h};
            canvas.shade(upper, with_opacity(K_LIGHT, 0.09f), with_opacity(K_LIGHT, 0.0f), radius);
            canvas.shade(lower, with_opacity(K_SHADE, 0.0f), with_opacity(K_SHADE, 0.36f), radius);
        }

        /// @brief Draws grille cloth: its color, its weave and the light on it.
        void draw_cloth(const Canvas& canvas, const Rect& rect, Color color)
        {
            canvas.fill(rect, color, 5.0f);
            constexpr float K_THREAD = 9.0f;
            // A weave under three pixels a thread turns into noise.
            if (K_THREAD * canvas.scale() >= 3.0f)
            {
                canvas.draw()->PushClipRect(canvas.at({rect.x, rect.y}),
                                            canvas.at({rect.x + rect.w, rect.y + rect.h}), true);
                for (float at = -rect.h; at < rect.w; at += K_THREAD)
                {
                    canvas.line({rect.x + at, rect.y}, {rect.x + at + rect.h, rect.y + rect.h},
                                with_opacity(K_SHADE, 0.30f), 1.8f);
                    canvas.line({rect.x + at + rect.h, rect.y}, {rect.x + at, rect.y + rect.h},
                                with_opacity(K_SHADE, 0.22f), 1.8f);
                }
                canvas.draw()->PopClipRect();
            }
            light(canvas, rect, 5.0f);
        }

        /// @brief Holds what the power switch of a head is drawn for; no node has it.
        constexpr SushiDSP::ParameterDescriptor K_POWER_SWITCH{
            "power", "Power", 0.0f, 1.0f, 1.0f, SushiDSP::ParamKind::Boolean, ""};

        /// @brief Draws the marks that group a plate's controls.
        void draw_marks(const Canvas& canvas, const PanelDescriptor& panel)
        {
            const Color ink = panel.skin.ink;
            for (const PanelMark& mark : panel.marks)
            {
                const Vec2 middle = mark.area.centre();
                const TextStyle word{FontFace::Condensed, K_MARK_SIZE, ink, Align::Centre};
                switch (mark.kind)
                {
                case MarkKind::Frame:
                    canvas.outline(mark.area, with_opacity(ink, 0.55f), 8.0f, 1.5f);
                    canvas.text({middle.x, mark.area.y + 0.75f * K_MARK_SIZE}, mark.word, word);
                    break;
                case MarkKind::Bar:
                    canvas.fill(mark.area, rgba(18, 16, 16), 3.0f);
                    canvas.text(
                        middle, mark.word,
                        {FontFace::Condensed, K_MARK_SIZE, rgba(240, 238, 234), Align::Centre});
                    break;
                case MarkKind::Word:
                    canvas.text(middle, mark.word,
                                {FontFace::Condensed, panel.caption_size, ink, Align::Centre});
                    break;
                case MarkKind::Band:
                    canvas.fill(mark.area, with_opacity(K_SHADE, 0.12f), 6.0f);
                    canvas.text({mark.area.x + 10.0f, middle.y}, mark.word,
                                {FontFace::Condensed, K_MARK_SIZE, with_opacity(ink, 0.7f)});
                    break;
                }
            }
        }

        /// @brief Draws a head: handle, box, cloth with the name, control plate and power switch.
        void draw_head(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                       bool on)
        {
            const PanelSkin& skin = panel.skin;
            const Rect box{0.0f, 8.0f, panel.size.x, panel.size.y - 8.0f};
            canvas.fill({6.0f, 16.0f, box.w, box.h}, with_opacity(K_SHADE, 0.4f), 26.0f);
            canvas.fill({376.0f, -6.0f, 248.0f, 24.0f}, rgba(16, 12, 11), 11.0f);
            canvas.shade({386.0f, -4.0f, 228.0f, 9.0f}, rgba(74, 64, 58), rgba(24, 18, 17), 4.0f);
            canvas.fill(box, skin.body, 24.0f);
            light(canvas, box, 24.0f);
            canvas.outline(box.inset(5.0f), with_opacity(skin.plate_top, 0.45f), 20.0f, 2.0f);
            const Rect cloth{38.0f, 40.0f, panel.size.x - 76.0f, panel.plate_y - 56.0f};
            draw_cloth(canvas, cloth, skin.cloth);
            canvas.outline(cloth, skin.plate_top, 5.0f, 3.5f);
            canvas.text({cloth.centre().x + 2.0f, cloth.centre().y + 4.0f}, name,
                        {FontFace::Condensed, 84.0f, with_opacity(K_SHADE, 0.5f), Align::Centre});
            canvas.text(cloth.centre(), name,
                        {FontFace::Condensed, 84.0f, skin.name, Align::Centre});
            const Rect plate{38.0f, panel.plate_y, panel.size.x - 76.0f,
                             panel.size.y - 12.0f - panel.plate_y};
            canvas.shade(plate, skin.plate_top, skin.plate_bottom, 5.0f);
            canvas.fill({plate.x + 5.0f, plate.y + 1.0f, plate.w - 10.0f, 1.5f},
                        with_opacity(K_LIGHT, 0.4f));
            draw_marks(canvas, panel);
            face_of(panel.power.kind)
                .draw(canvas, {panel.power, K_POWER_SWITCH, skin.ink, panel.caption_size},
                      on ? 1.0f : 0.0f);
            canvas.text({panel.power.centre.x, panel.power.caption_y}, panel.power.caption,
                        {FontFace::Condensed, panel.caption_size, skin.ink, Align::Centre});
        }

        /// @brief Draws a pedal: box, control field, lamp, name and footswitch.
        void draw_pedal(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                        bool on)
        {
            const PanelSkin& skin = panel.skin;
            const Rect box{0.0f, 0.0f, panel.size.x, panel.size.y};
            canvas.fill({6.0f, 10.0f, box.w, box.h}, with_opacity(K_SHADE, 0.4f), 18.0f);
            canvas.shade(box, skin.plate_top, skin.plate_bottom, 18.0f);
            canvas.outline(box.inset(4.0f), with_opacity(K_LIGHT, 0.26f), 15.0f, 2.0f);
            canvas.fill({14.0f, 14.0f, 192.0f, 154.0f}, with_opacity(K_SHADE, 0.13f), 10.0f);
            const Vec2 lamp{110.0f, 30.0f};
            if (on)
            {
                canvas.disc(lamp, 12.0f, rgba(255, 59, 34, 70));
            }
            canvas.disc(lamp, 6.0f, on ? rgba(255, 70, 44) : rgba(65, 17, 10));
            canvas.text_within({110.0f, 198.0f}, 200.0f, name,
                               {FontFace::Condensed, 30.0f, skin.name, Align::Centre});
            const Rect plate{22.0f, 222.0f, 176.0f, 118.0f};
            canvas.shade(plate, rgba(38, 30, 27), rgba(16, 11, 10), 10.0f);
            canvas.outline(plate, with_opacity(K_LIGHT, 0.12f), 10.0f, 1.0f);
            canvas.disc({110.0f, 284.0f}, 25.0f, rgba(0, 0, 0));
            canvas.shade_disc({110.0f, 281.0f}, 22.0f, rgba(196, 188, 180), rgba(82, 74, 69));
            canvas.ring({110.0f, 281.0f}, 14.0f, with_opacity(K_SHADE, 0.3f), 1.5f);
        }

        /// @brief Draws a rack unit: plate, ears and name.
        void draw_rack(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name)
        {
            const Rect box{0.0f, 0.0f, panel.size.x, panel.size.y};
            canvas.fill({4.0f, 8.0f, box.w, box.h}, with_opacity(K_SHADE, 0.4f), 6.0f);
            canvas.shade(box, panel.skin.plate_top, panel.skin.plate_bottom, 6.0f);
            for (const float x : {22.0f, box.w - 22.0f})
            {
                canvas.disc({x, 24.0f}, 7.0f, rgba(20, 16, 15));
                canvas.disc({x, box.h - 24.0f}, 7.0f, rgba(20, 16, 15));
            }
            canvas.text({46.0f, 18.0f}, name, {FontFace::Condensed, 22.0f, panel.skin.name});
            draw_marks(canvas, panel);
        }

        /// @brief Draws a cabinet: box, cloth, the cones behind it and its badge.
        void draw_cabinet(const Canvas& canvas, SushiDSP::room::CabinetKind kind,
                          const PanelSkin& skin, const std::string& name)
        {
            const SushiDSP::room::CabinetPreset& preset = SushiDSP::room::cabinet_preset(kind);
            const SushiDSP::room::CabinetGeometry& geometry = preset.geometry;
            const Rect box{0.0f, 0.0f,
                           static_cast<float>(geometry.baffle_width_m * K_UNITS_PER_METRE),
                           static_cast<float>(geometry.height_m * K_UNITS_PER_METRE)};
            canvas.fill({5.0f, 8.0f, box.w, box.h}, with_opacity(K_SHADE, 0.4f), 14.0f);
            canvas.fill(box, skin.body, 14.0f);
            light(canvas, box, 14.0f);
            const Rect cloth = box.inset(K_CLOTH_MARGIN);
            draw_cloth(canvas, cloth, skin.cloth);
            for (std::uint32_t driver = 0; driver < geometry.driver_count(); ++driver)
            {
                // The cabinet's own left is the right of whoever looks at its front.
                const Vec2 centre{
                    box.centre().x +
                        static_cast<float>(geometry.driver_left_m(driver) * K_UNITS_PER_METRE),
                    box.centre().y -
                        static_cast<float>(geometry.driver_up_m(driver) * K_UNITS_PER_METRE)};
                const float radius =
                    static_cast<float>(geometry.cone_radius_m * K_UNITS_PER_METRE) + 6.0f;
                canvas.disc(centre, radius, with_opacity(K_SHADE, 0.20f));
                canvas.ring(centre, radius, with_opacity(K_SHADE, 0.32f), 2.0f);
                canvas.disc(centre, 0.32f * radius, with_opacity(K_SHADE, 0.26f));
            }
            canvas.outline(cloth, with_opacity(skin.plate_top, 0.8f), 5.0f, 2.5f);
            const Rect badge = rect_around({box.centre().x, box.h - 26.0f}, {92.0f, 18.0f});
            canvas.shade(badge, skin.plate_top, skin.plate_bottom, 3.0f);
            canvas.text(badge.centre(), name,
                        {FontFace::Condensed, 15.0f, skin.ink, Align::Centre});
        }

        /// @brief Returns the panel a drawing shows.
        const PanelDescriptor& panel_in(const GearDrawing& gear)
        {
            return gear.front != nullptr ? gear.front->panel : panel_of(*gear.item);
        }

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
                    .draw(canvas, {control, *param, panel.skin.ink, panel.caption_size},
                          value ? value(*param) : param->default_value);
            }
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

    Vec2 gear_size(const GearItem& item)
    {
        if (item.cabinet.has_value())
        {
            const SushiDSP::room::CabinetGeometry& geometry =
                SushiDSP::room::cabinet_preset(*item.cabinet).geometry;
            return Vec2{static_cast<float>(geometry.baffle_width_m * K_UNITS_PER_METRE),
                        static_cast<float>(geometry.height_m * K_UNITS_PER_METRE)};
        }
        return panel_of(item).size;
    }

    void draw_gear_body(const Canvas& canvas, const GearDrawing& gear)
    {
        const GearItem& item = *gear.item;
        if (item.cabinet.has_value())
        {
            const PanelSkin& dress =
                gear.dress != nullptr ? *gear.dress : panel_table().front().skin;
            draw_cabinet(canvas, *item.cabinet, dress,
                         SushiDSP::room::cabinet_preset(*item.cabinet).name);
            return;
        }
        const PanelDescriptor& panel = panel_in(gear);
        const std::string& name = gear.front != nullptr ? gear.front->name : item.name;
        switch (panel.shape)
        {
        case PanelShape::Head:
            draw_head(canvas, panel, name, gear.on);
            break;
        case PanelShape::Pedal:
            draw_pedal(canvas, panel, name, gear.on);
            break;
        case PanelShape::Rack:
            draw_rack(canvas, panel, name);
            break;
        }
    }

    void draw_gear(const Canvas& canvas, const Rect& box, const GearDrawing& gear)
    {
        const Vec2 size =
            gear.item->cabinet.has_value() ? gear_size(*gear.item) : panel_in(gear).size;
        const float fit = std::min(box.w / size.x, box.h / size.y);
        const Canvas own = canvas
                               .moved({box.x + 0.5f * (box.w - size.x * fit),
                                       box.y + 0.5f * (box.h - size.y * fit)})
                               .scaled(fit)
                               .faded(gear.on ? 1.0f : 0.45f);
        draw_gear_body(own, gear);
        if (!gear.item->cabinet.has_value())
        {
            draw_controls(own, panel_in(gear), descriptor_of(*gear.item), gear.value);
        }
    }
} // namespace ui
