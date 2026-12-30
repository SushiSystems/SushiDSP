/**************************************************************************/
/* gear_bodies.cpp                                                        */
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
 * @file gear_bodies.cpp
 * @brief Draws the bodies gear is built in, one row of a table a shape.
 * @author Mustafa Garip
 */

#include "ui/gear_bodies.hpp"

#include <cstddef>
#include <iterator>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "ui/control_faces.hpp"
#include "ui/enum_table.hpp"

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
            constexpr Color K_BAR = rgba(18, 16, 16);
            const Color ink = panel.skin.ink;
            const TextStyle on_bar{FontFace::Condensed, K_MARK_SIZE, rgba(240, 238, 234),
                                   Align::Centre};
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
                    canvas.fill(mark.area, K_BAR, 3.0f);
                    canvas.text(middle, mark.word, on_bar);
                    break;
                case MarkKind::Word:
                    canvas.text(middle, mark.word,
                                {FontFace::Condensed, panel.caption_size, ink, Align::Centre});
                    break;
                case MarkKind::Arrow:
                {
                    const Rect& bar = mark.area;
                    canvas.polygon({{bar.x, middle.y},
                                    {bar.x + 0.6f * bar.h, bar.y},
                                    {bar.x + bar.w, bar.y},
                                    {bar.x + bar.w, bar.y + bar.h},
                                    {bar.x + 0.6f * bar.h, bar.y + bar.h}},
                                   K_BAR);
                    canvas.text({middle.x + 0.3f * bar.h, middle.y}, mark.word, on_bar);
                    break;
                }
                }
            }
        }

        /// @brief Draws the box of a head with its handle.
        void draw_box(const Canvas& canvas, const PanelDescriptor& panel)
        {
            const Rect box{0.0f, 8.0f, panel.size.x, panel.size.y - 8.0f};
            canvas.fill({6.0f, 16.0f, box.w, box.h}, with_opacity(K_SHADE, 0.4f), 26.0f);
            canvas.fill({376.0f, -6.0f, 248.0f, 24.0f}, rgba(16, 12, 11), 11.0f);
            canvas.shade({386.0f, -4.0f, 228.0f, 9.0f}, rgba(74, 64, 58), rgba(24, 18, 17), 4.0f);
            canvas.fill(box, panel.skin.body, 24.0f);
            light(canvas, box, 24.0f);
            canvas.outline(box.inset(5.0f), with_opacity(panel.skin.plate_top, 0.45f), 20.0f, 2.0f);
        }

        /// @brief Returns the part of a head over its plate, inside the box.
        Rect over_the_plate(const PanelDescriptor& panel)
        {
            return {38.0f, 40.0f, panel.size.x - 76.0f, panel.plate_y - 56.0f};
        }

        /// @brief Draws a head's control plate and its marks.
        void draw_plate(const Canvas& canvas, const PanelDescriptor& panel)
        {
            const Rect plate{38.0f, panel.plate_y, panel.size.x - 76.0f,
                             panel.size.y - 12.0f - panel.plate_y};
            canvas.shade(plate, panel.skin.plate_top, panel.skin.plate_bottom, 5.0f);
            canvas.fill({plate.x + 5.0f, plate.y + 1.0f, plate.w - 10.0f, 1.5f},
                        with_opacity(K_LIGHT, 0.4f));
            draw_marks(canvas, panel);
        }

        /// @brief Draws the front of a head: box, cloth with the name, plate and power switch.
        void draw_head(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                       bool on)
        {
            const PanelSkin& skin = panel.skin;
            draw_box(canvas, panel);
            const Rect cloth = over_the_plate(panel);
            draw_cloth(canvas, cloth, skin.cloth);
            canvas.outline(cloth, skin.plate_top, 5.0f, 3.5f);
            canvas.text({cloth.centre().x + 2.0f, cloth.centre().y + 4.0f}, name,
                        {FontFace::Condensed, 84.0f, with_opacity(K_SHADE, 0.5f), Align::Centre});
            canvas.text(cloth.centre(), name,
                        {FontFace::Condensed, 84.0f, skin.name, Align::Centre});
            draw_plate(canvas, panel);
            face_of(panel.power.kind)
                .draw(canvas, {panel.power, K_POWER_SWITCH, skin.ink, panel.caption_size},
                      on ? 1.0f : 0.0f);
            canvas.text({panel.power.centre.x, panel.power.caption_y}, panel.power.caption,
                        {FontFace::Condensed, panel.caption_size, skin.ink, Align::Centre});
        }

        /// @brief Draws the rear of a head: box, the vents over the chassis and the plate.
        void draw_back(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                       bool)
        {
            constexpr float K_SLOT_STEP = 22.0f, K_SLOT = 9.0f, K_NAME_WIDTH = 300.0f;
            draw_box(canvas, panel);
            const Rect grille = over_the_plate(panel);
            canvas.fill(grille, rgba(24, 22, 22), 5.0f);
            for (float y = grille.y + 14.0f; y + K_SLOT < grille.y + grille.h; y += K_SLOT_STEP)
            {
                canvas.fill({grille.x + 16.0f, y, grille.w - 32.0f, K_SLOT}, rgba(6, 5, 5), 4.0f);
                canvas.fill({grille.x + 18.0f, y + K_SLOT, grille.w - 36.0f, 1.5f},
                            with_opacity(K_LIGHT, 0.10f));
            }
            const Rect badge = rect_around(grille.centre(), {K_NAME_WIDTH, 54.0f});
            canvas.shade(badge, rgba(58, 55, 54), rgba(34, 32, 32), 4.0f);
            canvas.text_within(badge.centre(), K_NAME_WIDTH - 20.0f, name,
                               {FontFace::Condensed, 34.0f, rgba(222, 218, 212), Align::Centre});
            draw_plate(canvas, panel);
        }

        /// @brief Holds the plate of a pedal's footswitch.
        constexpr Rect K_FOOTSWITCH{22.0f, 222.0f, 176.0f, 118.0f};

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
            const Rect& plate = K_FOOTSWITCH;
            canvas.shade(plate, rgba(38, 30, 27), rgba(16, 11, 10), 10.0f);
            canvas.outline(plate, with_opacity(K_LIGHT, 0.12f), 10.0f, 1.0f);
            canvas.disc({110.0f, 284.0f}, 25.0f, rgba(0, 0, 0));
            canvas.shade_disc({110.0f, 281.0f}, 22.0f, rgba(196, 188, 180), rgba(82, 74, 69));
            canvas.ring({110.0f, 281.0f}, 14.0f, with_opacity(K_SHADE, 0.3f), 1.5f);
        }

        /// @brief Draws a rack unit: plate, ears and name.
        void draw_rack(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                       bool)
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

        /// @brief Returns the part of a head's front that switches it.
        std::optional<Rect> head_switch(const PanelDescriptor& panel)
        {
            return rect_around(panel.power.centre, control_extent(panel.power)).inset(-6.0f);
        }

        /// @brief Returns the part of a pedal that switches it.
        std::optional<Rect> pedal_switch(const PanelDescriptor&)
        {
            return K_FOOTSWITCH;
        }

        /// @brief Returns nothing: this front has no switch.
        std::optional<Rect> no_switch(const PanelDescriptor&)
        {
            return std::nullopt;
        }

        /// @brief Lists the bodies in PanelShape order.
        constexpr GearBody K_BODIES[] = {
            {PanelShape::Head, draw_head, head_switch, false},
            {PanelShape::Back, draw_back, no_switch, false},
            {PanelShape::Pedal, draw_pedal, pedal_switch, true},
            {PanelShape::Rack, draw_rack, no_switch, false},
        };

        static_assert(is_in_enum_order(K_BODIES, &GearBody::shape) &&
                          std::size(K_BODIES) == K_PANEL_SHAPE_COUNT,
                      "every panel shape has one body, in the enum's order");
    } // namespace

    const GearBody& body_of(PanelShape shape) noexcept
    {
        return K_BODIES[static_cast<std::size_t>(shape)];
    }

    Vec2 cabinet_extent(SushiDSP::room::CabinetKind kind) noexcept
    {
        const SushiDSP::room::CabinetGeometry& geometry =
            SushiDSP::room::cabinet_preset(kind).geometry;
        return Vec2{static_cast<float>(geometry.baffle_width_m * K_UNITS_PER_METRE),
                    static_cast<float>(geometry.height_m * K_UNITS_PER_METRE)};
    }

    void draw_cabinet_body(const Canvas& canvas, SushiDSP::room::CabinetKind kind,
                           const PanelSkin& skin, const std::string& name)
    {
        const SushiDSP::room::CabinetPreset& preset = SushiDSP::room::cabinet_preset(kind);
        const SushiDSP::room::CabinetGeometry& geometry = preset.geometry;
        const Vec2 size = cabinet_extent(kind);
        const Rect box{0.0f, 0.0f, size.x, size.y};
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
} // namespace ui
