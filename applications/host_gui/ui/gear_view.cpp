/**************************************************************************/
/* gear_view.cpp                                                          */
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
 * @file gear_view.cpp
 * @brief Implements the large view of the selected gear.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_view.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "ui/gear_art.hpp"
#include "ui/gear_bodies.hpp"
#include "ui/gear_controls.hpp"
#include "ui/gear_drag.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Counts the pedals a row shows at once.
        constexpr std::size_t K_ROW = 6;

        /// @brief Holds the least room left of an amplifier, for the button that turns it round.
        constexpr float K_TURN_MARGIN = 86.0f;

        /// @brief Draws the boards the pedals stand on.
        void draw_boards(const Canvas& canvas, Vec2 size)
        {
            const Palette& colors = palette();
            const ThemeLight lighting = theme_light();
            canvas.fill({0.0f, 0.0f, size.x, size.y}, colors.stage_dark);
            constexpr float K_BOARD = 49.0f;
            int row = 0;
            for (float y = 0.0f; y < size.y; y += K_BOARD, ++row)
            {
                const float light = 0.55f + 0.12f * static_cast<float>((row * 3) % 4);
                canvas.fill({0.0f, y, size.x, K_BOARD - 2.0f},
                            with_opacity(colors.stage_light, light));
                for (float x = 140.0f + 95.0f * static_cast<float>(row % 3); x < size.x;
                     x += 300.0f)
                {
                    canvas.fill({x, y, 2.0f, K_BOARD - 2.0f},
                                with_opacity(lighting.shadow, 0.28f));
                }
            }
            canvas.shade({0.0f, 0.0f, size.x, size.y}, with_opacity(lighting.key, 0.05f),
                         with_opacity(lighting.shadow, 0.38f));
        }

        /// @brief Draws the wall and the floor an amplifier stands before.
        void draw_stage(const Canvas& canvas, Vec2 size)
        {
            const Palette& colors = palette();
            const ThemeLight lighting = theme_light();
            const float floor = size.y - 62.0f;
            canvas.shade({0.0f, 0.0f, size.x, floor}, colors.stage_light, colors.stage_dark);
            canvas.fill({0.0f, floor, size.x, size.y - floor},
                        mix(colors.stage_dark, lighting.shadow, 0.35f));
            canvas.fill({0.0f, floor, size.x, 1.5f}, with_opacity(lighting.key, 0.10f));
        }

        /// @brief Draws the bar strip under a view.
        void draw_bar_strip(const Canvas& canvas, Vec2 size)
        {
            const Palette& colors = palette();
            canvas.fill({0.0f, size.y - K_GEAR_BAR_HEIGHT, size.x, K_GEAR_BAR_HEIGHT}, colors.bar);
            canvas.fill({0.0f, size.y - K_GEAR_BAR_HEIGHT, size.x, 1.0f}, colors.edge);
        }

        /// @brief Draws the button that turns an amplifier round, left of it.
        /// @param left The amplifier's left edge.
        void draw_turn(const Canvas& canvas, float left, float middle, GearSide& side)
        {
            const bool is_turned = side == GearSide::Rear;
            const Rect button = rect_around({0.5f * left, middle}, {62.0f, 40.0f});
            if (text_button(canvas, "rear", button, "Rear",
                            is_turned ? std::optional<Color>(palette().accent) : std::nullopt,
                            is_turned ? "Back to the front"
                                      : "The controls on the amplifier's rear"))
            {
                side = is_turned ? GearSide::Front : GearSide::Rear;
            }
        }

        /// @brief Draws one amplifier or rack unit as large as the view allows.
        void draw_single(const Canvas& canvas, Vec2 size, const GearFront& front,
                         SlotSettings& slots, ChainEdits& chain, SlotId slot, GearSide& side)
        {
            const float height = size.y - K_GEAR_BAR_HEIGHT;
            draw_stage(canvas, {size.x, height});
            const bool has_rear = rear_panel_for(front.item->product) != nullptr;
            const float margin = has_rear ? K_TURN_MARGIN : 40.0f;
            const Rect box{margin, 14.0f, size.x - 2.0f * margin, height - 28.0f};
            const Vec2 gear = front.panel.size;
            const float fit = std::min(box.w / gear.x, box.h / gear.y);
            const float bottom = box.centre().y + 0.5f * gear.y * fit;
            canvas.shade({box.centre().x - 0.5f * gear.x * fit, bottom - 6.0f, gear.x * fit, 20.0f},
                         with_opacity(theme_light().shadow, 0.51f),
                         with_opacity(theme_light().shadow, 0.0f), 10.0f);
            draw_working_gear(gear_canvas(canvas, box, gear), front, slots, chain, slot, side);
            if (has_rear)
            {
                draw_turn(canvas, box.centre().x - 0.5f * gear.x * fit, box.centre().y, side);
            }
            draw_bar_strip(canvas, size);
            gear_bar(
                canvas,
                rect_around({0.5f * size.x, size.y - 0.5f * K_GEAR_BAR_HEIGHT}, {330.0f, 38.0f}),
                "", slots, chain, slot);
        }

        /// @brief Draws the cables that come down to a pedal from behind.
        void draw_pedal_cables(const Canvas& canvas, const Rect& pedal)
        {
            const ThemeLight lighting = theme_light();
            for (const float along : {0.24f, 0.76f})
            {
                const float x = pedal.x + along * pedal.w;
                canvas.fill({x - 7.0f, 0.0f, 14.0f, pedal.y},
                            tint_albedo(rgba(10, 10, 12), lighting));
                canvas.fill({x - 3.5f, 0.0f, 3.0f, pedal.y}, with_opacity(lighting.key, 0.08f));
                canvas.shade({x - 9.0f, pedal.y - 36.0f, 18.0f, 38.0f},
                             tint_albedo(rgba(164, 164, 168), lighting),
                             tint_albedo(rgba(88, 88, 92), lighting), 3.0f);
            }
        }

        /// @brief Draws the row's place in a stage that holds more pedals than one row and moves
        /// to another row.
        void draw_row_steps(const Canvas& canvas, Vec2 size, const std::vector<SlotId>& pedals,
                            std::size_t first, std::size_t capacity, ChainEdits& chain)
        {
            if (capacity <= K_ROW || pedals.size() < K_ROW)
            {
                return;
            }
            const std::size_t rows = std::min(capacity, pedals.size() + 1) / K_ROW +
                                     (std::min(capacity, pedals.size() + 1) % K_ROW != 0 ? 1 : 0);
            for (std::size_t row = 0; row < rows; ++row)
            {
                const Rect box{size.x - 14.0f - 30.0f * static_cast<float>(rows - row), 10.0f,
                               26.0f, 24.0f};
                const bool shown = row == first / K_ROW;
                ImGui::PushID(static_cast<int>(row));
                const bool clicked =
                    text_button(canvas, "row", box, std::to_string(row + 1),
                                shown ? std::optional<Color>(palette().first_cable) : std::nullopt,
                                "Show this row of the stage's pedals");
                ImGui::PopID();
                if (clicked && row * K_ROW < pedals.size())
                {
                    chain.select(pedals[row * K_ROW]);
                }
            }
        }

        /// @brief Draws the selected pedal's stage as a row of places.
        void draw_row(const Canvas& canvas, Vec2 size, SlotSettings& slots, ChainEdits& chain,
                      const FrontOf& front_of, SlotId selected)
        {
            const float height = size.y - K_GEAR_BAR_HEIGHT;
            draw_boards(canvas, {size.x, height});
            draw_bar_strip(canvas, size);
            const RigTopology& topology = chain.topology();
            const StageAddress address = *topology.find(selected);
            // A drop or a step below may change the stage, so the row is drawn from a copy.
            const std::vector<SlotId> pedals = topology.stage(address);
            const std::size_t capacity = RigTopology::capacity(topology.chain_type(), address.kind);
            const std::size_t place = static_cast<std::size_t>(
                std::find(pedals.begin(), pedals.end(), selected) - pedals.begin());
            const std::size_t first = place / K_ROW * K_ROW;
            const float step = (size.x - 24.0f) / static_cast<float>(K_ROW);
            const float pedal_height = std::min(height - 104.0f, (step - 18.0f) * 360.0f / 220.0f);
            const float pedal_width = pedal_height * 220.0f / 360.0f;
            const std::optional<GearDrag> drag = current_drag();
            const bool takes = drag.has_value() && drag->gear.has_value() &&
                               is_effect(gear_catalogue()[*drag->gear].kind);

            for (std::size_t column = 0; column < K_ROW && first + column < capacity; ++column)
            {
                const std::size_t index = first + column;
                const Vec2 centre{12.0f + step * (static_cast<float>(column) + 0.5f),
                                  height - 18.0f - 0.5f * pedal_height};
                const Rect box = rect_around(centre, {pedal_width, pedal_height});
                ImGui::PushID(static_cast<int>(column));
                const std::optional<std::size_t> gear =
                    index < pedals.size() ? chain.gear_of(pedals[index]) : std::nullopt;
                if (gear.has_value())
                {
                    draw_pedal_cables(canvas, box);
                    const GearFront& front = front_of(pedals[index], gear_catalogue()[*gear]);
                    draw_working_gear(gear_canvas(canvas, box, front.panel.size), front, slots,
                                      chain, pedals[index]);
                    const Press press = press_area(canvas, "pedal", box);
                    if (press.clicked)
                    {
                        chain.select(pedals[index]);
                    }
                    if (pedals[index] == selected)
                    {
                        canvas.outline(box.inset(-5.0f), palette().accent, 14.0f, 2.0f);
                    }
                    gear_bar(canvas,
                             rect_around({centre.x, size.y - 0.5f * K_GEAR_BAR_HEIGHT},
                                         {step - 14.0f, 38.0f}),
                             "", slots, chain, pedals[index]);
                }
                else
                {
                    canvas.dashes(box, with_opacity(palette().ink, takes ? 0.7f : 0.24f));
                    draw_icon(canvas, Icon::Plus, centre,
                              with_opacity(palette().ink, takes ? 0.8f : 0.28f));
                }
                if (const std::optional<GearDrag> drop = take_drop(canvas, "place", box, takes))
                {
                    if (gear.has_value())
                    {
                        chain.exchange(pedals[index], gear_catalogue()[*drop->gear]);
                    }
                    else
                    {
                        chain.place(gear_catalogue()[*drop->gear], address, index);
                    }
                }
                ImGui::PopID();
            }
            draw_row_steps(canvas, size, pedals, first, capacity, chain);
        }

        /// @brief Draws a slot whose gear this build does not carry.
        void draw_missing(const Canvas& canvas, Vec2 size, SlotSettings& slots, ChainEdits& chain,
                          SlotId slot)
        {
            draw_stage(canvas, {size.x, size.y - K_GEAR_BAR_HEIGHT});
            draw_bar_strip(canvas, size);
            const Vec2 middle{0.5f * size.x, 0.45f * size.y};
            canvas.text(middle, "This gear is not in this build: " + slots.descriptor_id(slot),
                        {FontFace::Condensed, 23.0f, palette().ink, Align::Centre});
            gear_bar(canvas,
                     rect_around({middle.x, size.y - 0.5f * K_GEAR_BAR_HEIGHT}, {330.0f, 38.0f}),
                     "", slots, chain, slot);
        }
    } // namespace

    void draw_gear_view(const Canvas& canvas, Vec2 size, SlotSettings& slots, ChainEdits& chain,
                        const FrontOf& front_of, GearSide& side)
    {
        const std::optional<SlotId> selected = chain.selected();
        if (!selected.has_value())
        {
            draw_stage(canvas, size);
            canvas.text({0.5f * size.x, 0.45f * size.y},
                        "Choose gear in the chain, or double-click it in the list on the right.",
                        {FontFace::Condensed, 23.0f, palette().ink, Align::Centre});
            return;
        }
        const std::optional<std::size_t> gear = chain.gear_of(*selected);
        if (!gear.has_value())
        {
            draw_missing(canvas, size, slots, chain, *selected);
            return;
        }
        const GearItem& item = gear_catalogue()[*gear];
        if (body_of(panel_of(item).shape).stands_in_row)
        {
            draw_row(canvas, size, slots, chain, front_of, *selected);
            return;
        }
        draw_single(canvas, size, front_of(*selected, item), slots, chain, *selected, side);
        const std::optional<GearDrag> drag = current_drag();
        const bool takes = drag.has_value() && drag->gear.has_value() &&
                           is_exchangeable(gear_catalogue()[*drag->gear].kind, item.kind);
        const Rect view{0.0f, 0.0f, size.x, size.y - K_GEAR_BAR_HEIGHT};
        if (takes)
        {
            canvas.outline(view.inset(6.0f), palette().accent, 8.0f, 2.0f);
        }
        if (const std::optional<GearDrag> drop = take_drop(canvas, "amplifier", view, takes))
        {
            chain.exchange(*selected, gear_catalogue()[*drop->gear]);
        }
    }
} // namespace ui
