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

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>

#include "ui/control_faces.hpp"
#include "ui/enum_table.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the units one metre of a cabinet is drawn as.
        constexpr double K_UNITS_PER_METRE = 400.0;

        /// @brief Holds the margin of a cabinet's cloth inside its box.
        constexpr float K_CLOTH_MARGIN = 18.0f;

        /// @brief Holds the height of the word on a plate's mark.
        constexpr float K_MARK_SIZE = 13.0f;

        /// @brief Returns a panel's skin lit by the active theme.
        PanelSkin lit_skin(const PanelSkin& skin, const ThemeLight& lighting) noexcept
        {
            return {tint_albedo(skin.body, lighting),         tint_albedo(skin.cloth, lighting),
                    tint_albedo(skin.plate_top, lighting),    tint_albedo(skin.plate_bottom, lighting),
                    tint_albedo(skin.ink, lighting),          tint_albedo(skin.name, lighting)};
        }

        /// @brief Lays the theme's light from above over a surface.
        void light(const Canvas& canvas, const Rect& rect, float radius, const ThemeLight& lighting)
        {
            const Rect upper{rect.x, rect.y, rect.w, 0.5f * rect.h};
            const Rect lower{rect.x, rect.y + 0.5f * rect.h, rect.w, 0.5f * rect.h};
            canvas.shade(upper, with_opacity(lighting.key, 0.09f),
                         with_opacity(lighting.key, 0.0f), radius);
            canvas.shade(lower, with_opacity(lighting.shadow, 0.0f),
                         with_opacity(lighting.shadow, 0.36f), radius);
        }

        /// @brief Draws grille cloth: its color, its weave and the light on it.
        void draw_cloth(const Canvas& canvas, const Rect& rect, Color color,
                        const ThemeLight& lighting)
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
                                with_opacity(lighting.shadow, 0.30f), 1.8f);
                    canvas.line({rect.x + at + rect.h, rect.y}, {rect.x + at, rect.y + rect.h},
                                with_opacity(lighting.shadow, 0.22f), 1.8f);
                }
                canvas.draw()->PopClipRect();
            }
            light(canvas, rect, 5.0f, lighting);
        }

        /// @brief Holds what the power switch of a head is drawn for; no node has it.
        constexpr SushiDSP::ParameterDescriptor K_POWER_SWITCH{
            "power", "Power", 0.0f, 1.0f, 1.0f, SushiDSP::ParamKind::Boolean, ""};

        /// @brief Draws the marks that group a plate's controls.
        void draw_marks(const Canvas& canvas, const PanelDescriptor& panel, const PanelSkin& skin,
                        const ThemeLight& lighting)
        {
            const Color bar_fill = tint_albedo(rgba(18, 18, 20), lighting);
            const Color ink = skin.ink;
            const TextStyle on_bar{FontFace::Condensed, K_MARK_SIZE, tint_albedo(rgba(240, 240, 242), lighting),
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
                    canvas.fill(mark.area, bar_fill, 3.0f);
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
                                   bar_fill);
                    canvas.text({middle.x + 0.3f * bar.h, middle.y}, mark.word, on_bar);
                    break;
                }
                }
            }
        }

        /// @brief Draws the box of a head with its handle.
        void draw_box(const Canvas& canvas, const PanelDescriptor& panel, const PanelSkin& skin,
                      const ThemeLight& lighting)
        {
            const Rect box{0.0f, 8.0f, panel.size.x, panel.size.y - 8.0f};
            canvas.fill({6.0f, 16.0f, box.w, box.h}, with_opacity(lighting.shadow, 0.4f), 26.0f);
            canvas.fill({376.0f, -6.0f, 248.0f, 24.0f}, tint_albedo(rgba(14, 14, 16), lighting), 11.0f);
            canvas.shade({386.0f, -4.0f, 228.0f, 9.0f}, tint_albedo(rgba(68, 68, 72), lighting),
                         tint_albedo(rgba(22, 22, 24), lighting), 4.0f);
            canvas.fill(box, skin.body, 24.0f);
            light(canvas, box, 24.0f, lighting);
            canvas.outline(box.inset(5.0f), with_opacity(skin.plate_top, 0.45f), 20.0f, 2.0f);
        }

        /// @brief Returns the part of a head over its plate, inside the box.
        Rect over_the_plate(const PanelDescriptor& panel)
        {
            return {38.0f, 40.0f, panel.size.x - 76.0f, panel.plate_y - 56.0f};
        }

        /// @brief Draws a head's control plate and its marks.
        void draw_plate(const Canvas& canvas, const PanelDescriptor& panel, const PanelSkin& skin,
                        const ThemeLight& lighting)
        {
            const Rect plate{38.0f, panel.plate_y, panel.size.x - 76.0f,
                             panel.size.y - 12.0f - panel.plate_y};
            canvas.shade(plate, skin.plate_top, skin.plate_bottom, 5.0f);
            canvas.fill({plate.x + 5.0f, plate.y + 1.0f, plate.w - 10.0f, 1.5f},
                        with_opacity(lighting.key, 0.4f));
            draw_marks(canvas, panel, skin, lighting);
        }

        /// @brief Draws the front of a head: box, cloth with the name, plate and power switch.
        void draw_head(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                       bool on)
        {
            const ThemeLight lighting = theme_light();
            const PanelSkin skin = lit_skin(panel.skin, lighting);
            draw_box(canvas, panel, skin, lighting);
            const Rect cloth = over_the_plate(panel);
            draw_cloth(canvas, cloth, skin.cloth, lighting);
            canvas.outline(cloth, skin.plate_top, 5.0f, 3.5f);
            canvas.text({cloth.centre().x + 2.0f, cloth.centre().y + 4.0f}, name,
                        {FontFace::Condensed, 84.0f, with_opacity(lighting.shadow, 0.5f),
                         Align::Centre});
            canvas.text(cloth.centre(), name,
                        {FontFace::Condensed, 84.0f, skin.name, Align::Centre});
            draw_plate(canvas, panel, skin, lighting);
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
            const ThemeLight lighting = theme_light();
            const PanelSkin skin = lit_skin(panel.skin, lighting);
            draw_box(canvas, panel, skin, lighting);
            const Rect grille = over_the_plate(panel);
            canvas.fill(grille, tint_albedo(rgba(22, 22, 24), lighting), 5.0f);
            for (float y = grille.y + 14.0f; y + K_SLOT < grille.y + grille.h; y += K_SLOT_STEP)
            {
                canvas.fill({grille.x + 16.0f, y, grille.w - 32.0f, K_SLOT},
                            tint_albedo(rgba(6, 6, 8), lighting), 4.0f);
                canvas.fill({grille.x + 18.0f, y + K_SLOT, grille.w - 36.0f, 1.5f},
                            with_opacity(lighting.key, 0.10f));
            }
            const Rect badge = rect_around(grille.centre(), {K_NAME_WIDTH, 54.0f});
            canvas.shade(badge, tint_albedo(rgba(56, 56, 60), lighting), tint_albedo(rgba(32, 32, 35), lighting),
                         4.0f);
            canvas.text_within(badge.centre(), K_NAME_WIDTH - 20.0f, name,
                               {FontFace::Condensed, 34.0f, tint_albedo(rgba(222, 222, 224), lighting),
                                Align::Centre});
            draw_plate(canvas, panel, skin, lighting);
        }

        /// @brief Holds the plate of a pedal's footswitch.
        constexpr Rect K_FOOTSWITCH{22.0f, 222.0f, 176.0f, 118.0f};

        /// @brief Draws a pedal: box, control field, lamp, name and footswitch.
        void draw_pedal(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                        bool on)
        {
            const ThemeLight lighting = theme_light();
            const PanelSkin skin = lit_skin(panel.skin, lighting);
            const Rect box{0.0f, 0.0f, panel.size.x, panel.size.y};
            canvas.fill({6.0f, 10.0f, box.w, box.h}, with_opacity(lighting.shadow, 0.4f), 18.0f);
            canvas.shade(box, skin.plate_top, skin.plate_bottom, 18.0f);
            canvas.outline(box.inset(4.0f), with_opacity(lighting.key, 0.26f), 15.0f, 2.0f);
            canvas.fill({14.0f, 14.0f, 192.0f, 154.0f}, with_opacity(lighting.shadow, 0.13f),
                        10.0f);
            const Vec2 lamp{110.0f, 30.0f};
            if (on)
            {
                canvas.disc(lamp, 12.0f, rgba(255, 59, 34, 70));
            }
            canvas.disc(lamp, 6.0f, on ? rgba(255, 70, 44) : rgba(65, 17, 10));
            canvas.text_within({110.0f, 198.0f}, 200.0f, name,
                               {FontFace::Condensed, 30.0f, skin.name, Align::Centre});
            const Rect& plate = K_FOOTSWITCH;
            canvas.shade(plate, tint_albedo(rgba(34, 34, 36), lighting), tint_albedo(rgba(14, 14, 16), lighting),
                         10.0f);
            canvas.outline(plate, with_opacity(lighting.key, 0.12f), 10.0f, 1.0f);
            canvas.disc({110.0f, 284.0f}, 25.0f, lighting.shadow);
            canvas.shade_disc({110.0f, 281.0f}, 22.0f, tint_albedo(rgba(194, 194, 198), lighting),
                              tint_albedo(rgba(78, 78, 82), lighting));
            canvas.ring({110.0f, 281.0f}, 14.0f, with_opacity(lighting.shadow, 0.3f), 1.5f);
        }

        /// @brief Draws a rack unit: plate, ears and name.
        void draw_rack(const Canvas& canvas, const PanelDescriptor& panel, const std::string& name,
                       bool)
        {
            const ThemeLight lighting = theme_light();
            const PanelSkin skin = lit_skin(panel.skin, lighting);
            const Rect box{0.0f, 0.0f, panel.size.x, panel.size.y};
            canvas.fill({4.0f, 8.0f, box.w, box.h}, with_opacity(lighting.shadow, 0.4f), 6.0f);
            canvas.shade(box, skin.plate_top, skin.plate_bottom, 6.0f);
            for (const float x : {22.0f, box.w - 22.0f})
            {
                canvas.disc({x, 24.0f}, 7.0f, tint_albedo(rgba(18, 18, 20), lighting));
                canvas.disc({x, box.h - 24.0f}, 7.0f, tint_albedo(rgba(18, 18, 20), lighting));
            }
            canvas.text({46.0f, 18.0f}, name, {FontFace::Condensed, 22.0f, skin.name});
            draw_marks(canvas, panel, skin, lighting);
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

    Vec2 cabinet_extent(const SushiDSP::room::CabinetGeometry& geometry) noexcept
    {
        return {static_cast<float>(geometry.baffle_width_m * K_UNITS_PER_METRE),
                static_cast<float>(geometry.height_m * K_UNITS_PER_METRE)};
    }

    void draw_cabinet_body(const Canvas& canvas, const SushiDSP::room::CabinetGeometry& geometry,
                           const PanelSkin& skin, const std::string& name)
    {
        const ThemeLight lighting = theme_light();
        const PanelSkin lit_dress = lit_skin(skin, lighting);
        const Vec2 size = cabinet_extent(geometry);
        const Rect box{0.0f, 0.0f, size.x, size.y};
        canvas.fill({5.0f, 8.0f, box.w, box.h}, with_opacity(lighting.shadow, 0.4f), 14.0f);
        canvas.fill(box, lit_dress.body, 14.0f);
        light(canvas, box, 14.0f, lighting);
        const Rect cloth = box.inset(K_CLOTH_MARGIN);
        draw_cloth(canvas, cloth, lit_dress.cloth, lighting);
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
            canvas.disc(centre, radius, with_opacity(lighting.shadow, 0.20f));
            canvas.ring(centre, radius, with_opacity(lighting.shadow, 0.32f), 2.0f);
            canvas.disc(centre, 0.32f * radius, with_opacity(lighting.shadow, 0.26f));
        }
        canvas.outline(cloth, with_opacity(lit_dress.plate_top, 0.8f), 5.0f, 2.5f);
        const TextStyle word{FontFace::Condensed, 15.0f, lit_dress.ink, Align::Centre};
        const float wide = std::min(canvas.text_width(name, word) + 22.0f, cloth.w);
        const Rect badge = rect_around({box.centre().x, box.h - 26.0f}, {wide, 18.0f});
        canvas.shade(badge, lit_dress.plate_top, lit_dress.plate_bottom, 3.0f);
        canvas.text(badge.centre(), name, word);
    }
} // namespace ui
