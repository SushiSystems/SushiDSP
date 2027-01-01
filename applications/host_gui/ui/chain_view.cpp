/**************************************************************************/
/* chain_view.cpp                                                         */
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
 * @file chain_view.cpp
 * @brief Implements the chain: cables, gear, drops, menus and the chain types.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/chain_view.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>

#include <imgui.h>

#include "ui/chain_layout.hpp"
#include "ui/enum_table.hpp"
#include "ui/gear_art.hpp"
#include "ui/gear_drag.hpp"
#include "ui/region.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the width the chain-type buttons take.
        constexpr float K_TYPES_WIDTH = 96.0f;

        /// @brief Holds the smallest the chain is drawn; a longer one scrolls.
        constexpr float K_SMALLEST = 0.62f;

        /// @brief Holds the side of a fixed box.
        constexpr float K_BOX = 38.0f;

        /// @brief Holds one chain type's button.
        struct TypeButton
        {
                ChainType type;   ///< Holds the type.
                Icon icon;        ///< Holds its icon.
                const char* help; ///< Holds the line shown on hover.
        };

        /// @brief Lists the chain types in the order of their buttons.
        constexpr std::array<TypeButton, 4> K_TYPES = {{
            {ChainType::Single, Icon::ChainSingle, "One amplifier, up to two cabinets"},
            {ChainType::TwoWay, Icon::ChainTwoWay, "Two amplifiers side by side"},
            {ChainType::ThreeWay, Icon::ChainThreeWay, "Three amplifiers side by side"},
            {ChainType::Parallel, Icon::ChainParallel,
             "Two separate rigs, one for each input of the device"},
        }};

        /// @brief Returns a cable's color.
        Color color_of(CableKind kind)
        {
            const Palette& colors = palette();
            switch (kind)
            {
            case CableKind::Other:
                return colors.other_cable;
            case CableKind::Direct:
                return colors.direct_cable;
            case CableKind::First:
                break;
            }
            return colors.first_cable;
        }

        /// @brief Draws one cable with its glow.
        void draw_cable(const Canvas& canvas, const ChainCable& cable)
        {
            const Color color = color_of(cable.kind);
            canvas.rounded(cable.corners, 9.0f, with_opacity(color, 0.16f), 9.0f);
            canvas.rounded(cable.corners, 9.0f, with_opacity(color, 0.32f), 5.5f);
            canvas.rounded(cable.corners, 9.0f, color, 2.6f);
        }

        /// @brief Names what a drop does to the chain.
        struct DropTarget
        {
                std::optional<std::size_t> node; ///< Holds the place it lands on.
                std::optional<std::size_t> gap;  ///< Holds the place between two effects.
        };

        /// @brief Reads what kind of gear is being dragged.
        std::optional<GearKind> dragged_kind(const SlotSettings& slots,
                                             const std::optional<GearDrag>& drag)
        {
            if (!drag.has_value())
            {
                return std::nullopt;
            }
            return drag->gear.has_value() ? gear_catalogue()[*drag->gear].kind
                                          : gear_kind_of(slots.descriptor_id(*drag->slot));
        }

        /// @brief Finds where a drag over a point would land, or nullopt.
        std::optional<DropTarget> target_at(const ChainLayout& layout, Vec2 point, GearKind kind)
        {
            const std::optional<std::size_t> node = node_at(layout, point);
            if (node.has_value() && is_exchangeable(layout.nodes[*node].kind, kind))
            {
                return DropTarget{node, std::nullopt};
            }
            const std::optional<std::size_t> gap = gap_at(layout, point);
            if (is_effect(kind) && gap.has_value())
            {
                return DropTarget{std::nullopt, gap};
            }
            return std::nullopt;
        }

        /// @brief Marks every place a drag can land and the one it would.
        void draw_targets(const Canvas& canvas, const ChainLayout& layout, GearKind kind,
                          const std::optional<DropTarget>& target)
        {
            const Palette& colors = palette();
            for (std::size_t index = 0; index < layout.nodes.size(); ++index)
            {
                const ChainNode& node = layout.nodes[index];
                if (!is_exchangeable(node.kind, kind))
                {
                    continue;
                }
                const Rect box = rect_around(node.centre, node.size).inset(-5.0f);
                const bool landing = target.has_value() && target->node == index;
                canvas.fill(box, with_opacity(colors.ink, landing ? 0.18f : 0.0f), 6.0f);
                canvas.dashes(box, landing ? colors.accent : colors.ink, 1.8f);
            }
            for (std::size_t index = 0; is_effect(kind) && index < layout.gaps.size(); ++index)
            {
                if (layout.gaps[index].open)
                {
                    const bool landing = target.has_value() && target->gap == index;
                    canvas.disc(layout.gaps[index].centre, landing ? 9.0f : 5.0f,
                                landing ? colors.accent : colors.ink);
                }
            }
        }

        /// @brief Tells whether letting a drag go at a point takes its gear out of the chain.
        bool is_taken_out(const ChainLayout& layout, const GearDrag& drag, Vec2 point)
        {
            return drag.slot.has_value() && is_clear(layout, point);
        }

        /// @brief Says under the pointer that the dragged gear leaves the chain here.
        void draw_leaving(const Canvas& drawing, Vec2 point)
        {
            const TextStyle style{FontFace::Condensed, 16.0f, palette().refusal, Align::Centre};
            const std::string word = "Let go to remove";
            const Rect box =
                rect_around({point.x, point.y + 48.0f}, {drawing.text_width(word, style) + 20.0f,
                                                         24.0f});
            const Canvas over(ImGui::GetForegroundDrawList(), drawing.at({0.0f, 0.0f}),
                              drawing.scale());
            over.fill(box, palette().well, 5.0f);
            over.outline(box, palette().refusal, 5.0f);
            over.text(box.centre(), word, style);
        }

        /// @brief Carries out a drop on a place of the chain.
        void land(ChainEdits& chain, const ChainLayout& layout, const GearDrag& drag,
                  const DropTarget& target)
        {
            if (target.gap.has_value())
            {
                const ChainGap& gap = layout.gaps[*target.gap];
                if (drag.gear.has_value())
                {
                    chain.place(gear_catalogue()[*drag.gear], gap.address, gap.index);
                }
                else
                {
                    chain.move(*drag.slot, gap.address, gap.index);
                }
                return;
            }
            const ChainNode& node = layout.nodes[*target.node];
            if (drag.gear.has_value() && node.slot.has_value())
            {
                chain.exchange(*node.slot, gear_catalogue()[*drag.gear]);
            }
            else if (drag.gear.has_value())
            {
                chain.place(gear_catalogue()[*drag.gear], node.address, 0);
            }
            else if (node.slot.has_value())
            {
                chain.swap(*drag.slot, *node.slot);
            }
            else
            {
                chain.move(*drag.slot, node.address, 0);
            }
        }

        /// @brief Draws a slot's menu while it is open.
        void draw_slot_menu(SlotSettings& slots, ChainEdits& chain, SlotId slot)
        {
            if (!ImGui::BeginPopup("slot_menu"))
            {
                return;
            }
            if (ImGui::MenuItem(slots.is_bypassed(slot) ? "Turn on" : "Bypass"))
            {
                chain.toggle_bypass(slot);
            }
            if (ImGui::MenuItem("Copy settings"))
            {
                chain.copy_settings(slot);
            }
            if (ImGui::MenuItem("Paste settings", nullptr, false, chain.can_paste_settings(slot)))
            {
                chain.paste_settings(slot);
            }
            ImGui::Separator();
            // Removal comes last: the slot is gone after it.
            if (ImGui::MenuItem("Remove"))
            {
                chain.remove(slot);
            }
            ImGui::EndPopup();
        }

        /// @brief Draws one place of the chain and handles its clicks.
        void draw_node(const Canvas& canvas, const ChainNode& node, SlotSettings& slots,
                       ChainEdits& chain, const FrontOf& front_of, const PictureOf& picture_of,
                       Page& page)
        {
            const Palette& colors = palette();
            const Rect box = rect_around(node.centre, node.size);
            if (!node.slot.has_value())
            {
                canvas.fill(box, colors.background, 6.0f);
                canvas.dashes(box, with_opacity(colors.dim, 0.8f), 1.4f);
                draw_icon(canvas, node.kind == GearKind::Cabinet ? Icon::Cabinet : Icon::Amplifier,
                          node.centre, colors.dim);
                press_area(canvas, "free", box);
                tip(node.kind == GearKind::Cabinet
                        ? "Drag a cabinet here. Without one the amplifier is heard as a line."
                        : "Drag an amplifier here.");
                return;
            }
            const SlotId slot = *node.slot;
            ImGui::PushID(static_cast<int>(slot));
            const Press press = press_area(canvas, "node", box);
            const std::optional<std::size_t> gear = chain.gear_of(slot);
            if (gear.has_value())
            {
                offer_slot(canvas, slot, *gear);
            }
            if (page == Page::Gear && chain.selected() == slot)
            {
                canvas.fill(box.inset(-6.0f), with_opacity(colors.accent, 0.26f), 7.0f);
                canvas.outline(box.inset(-6.0f), colors.accent, 7.0f, 2.0f);
            }
            else if (press.hovered)
            {
                canvas.outline(box.inset(-6.0f), with_opacity(colors.ink, 0.5f), 7.0f, 1.5f);
            }
            if (gear.has_value())
            {
                GearDrawing drawing;
                drawing.item = &gear_catalogue()[*gear];
                std::optional<CabinetPicture> picture;
                if (drawing.item->cabinet.has_value())
                {
                    picture = picture_of(slot, *drawing.item->cabinet);
                    drawing.cabinet = &*picture;
                }
                else
                {
                    drawing.front = &front_of(slot, *drawing.item);
                }
                drawing.on = !slots.is_bypassed(slot);
                drawing.value = [&slots, slot](const SushiDSP::ParameterDescriptor& param)
                {
                    return slots.get_parameter(slot, param.id);
                };
                // Gear that is off is drawn faint, and the cable must not shine through it.
                canvas.fill(box.inset(1.0f), colors.background, 5.0f);
                draw_gear(canvas, box, drawing);
                tip(drawing.front != nullptr ? drawing.front->name : drawing.item->name);
            }
            else
            {
                canvas.fill(box, colors.button, 5.0f);
                canvas.text(node.centre, "?",
                            {FontFace::Condensed, 23.0f, colors.dim, Align::Centre});
                tip("Not in this build: " + slots.descriptor_id(slot));
            }
            if (press.menu)
            {
                ImGui::OpenPopup("slot_menu");
            }
            if (press.clicked || press.menu)
            {
                chain.select(slot);
                page = Page::Gear;
            }
            draw_slot_menu(slots, chain, slot);
            ImGui::PopID();
        }

        /// @brief Names the menu of a fixed box.
        constexpr const char* K_BOX_MENU = "box_menu";

        /// @brief Draws the menu that says where the direct path leaves the chain.
        void draw_direct_menu(ChainEdits& chain)
        {
            if (!ImGui::BeginPopup(K_BOX_MENU))
            {
                return;
            }
            const DiTap tap = chain.topology().di_tap();
            if (ImGui::MenuItem("Direct from the input", nullptr, tap == DiTap::Input))
            {
                chain.set_di_tap(DiTap::Input);
            }
            if (ImGui::MenuItem("Direct after the pedals", nullptr, tap == DiTap::Effects))
            {
                chain.set_di_tap(DiTap::Effects);
            }
            ImGui::EndPopup();
        }

        /// @brief Draws the icon of a box that has one of its own.
        template <Icon Shown>
        void draw_box_icon(const Canvas& canvas, Vec2 centre, Color color, const ChainEdits&)
        {
            draw_icon(canvas, Shown, centre, color);
        }

        /// @brief Draws the icon of the chain's type.
        void draw_type_icon(const Canvas& canvas, Vec2 centre, Color color,
                            const ChainEdits& chain)
        {
            for (const TypeButton& type : K_TYPES)
            {
                if (type.type == chain.topology().chain_type())
                {
                    draw_icon(canvas, type.icon, centre, color);
                }
            }
        }

        /// @brief Draws the letters of the direct path.
        void draw_direct_word(const Canvas& canvas, Vec2 centre, Color color, const ChainEdits&)
        {
            canvas.text(centre, "DI", {FontFace::Condensed, 17.0f, color, Align::Centre});
        }

        /// @brief Shows a page, or goes back from it to the gear.
        template <Page Shown>
        void turn_page(ChainEdits&, Page& page)
        {
            page = page == Shown ? Page::Gear : Shown;
        }

        /// @brief Mutes the direct path, or lets it be heard.
        void mute_direct(ChainEdits& chain, Page&)
        {
            chain.toggle_direct_mute();
        }

        /// @brief Returns the color of a box that leads to a page.
        template <Page Shown>
        Color page_color(const ChainEdits&, Page page)
        {
            return page == Shown ? palette().accent : palette().ink;
        }

        /// @brief Returns the color of the direct path's box.
        Color direct_color(const ChainEdits& chain, Page)
        {
            return chain.is_direct_muted() ? palette().dim : palette().direct_cable;
        }

        /// @brief Returns the color of a box that only shows something.
        Color still_color(const ChainEdits&, Page)
        {
            return palette().dim;
        }

        /// @brief Holds everything one kind of fixed box looks like and does.
        struct BoxRow
        {
                ChainBoxKind kind; ///< Names the kind.
                const char* help;  ///< Holds the line shown on hover; "" for none.

                /// @brief Returns the color of its frame and its sign.
                Color (*color)(const ChainEdits& chain, Page page);

                /// @brief Draws its sign.
                void (*draw)(const Canvas& canvas, Vec2 centre, Color color,
                             const ChainEdits& chain);

                /// @brief Does what a click asks for; nullptr for a box that takes none.
                void (*click)(ChainEdits& chain, Page& page);

                /// @brief Draws the menu of the right button; nullptr for a box without one.
                void (*menu)(ChainEdits& chain);
        };

        /// @brief Lists the fixed boxes in the enum's order.
        constexpr BoxRow K_BOXES[] = {
            {ChainBoxKind::Tuner, "Tuner", page_color<Page::Tuner>, draw_box_icon<Icon::Tuner>,
             turn_page<Page::Tuner>, nullptr},
            {ChainBoxKind::Split, "", still_color, draw_type_icon, nullptr, nullptr},
            {ChainBoxKind::Direct,
             "Direct path. Click to hear it or to mute it. Right button: where it leaves the "
             "chain",
             direct_color, draw_direct_word, mute_direct, draw_direct_menu},
            {ChainBoxKind::Mixer, "Mixer", page_color<Page::Mixer>, draw_box_icon<Icon::Mixer>,
             turn_page<Page::Mixer>, nullptr},
        };

        static_assert(is_in_enum_order(K_BOXES, &BoxRow::kind) &&
                          std::size(K_BOXES) == K_CHAIN_BOX_KIND_COUNT,
                      "every fixed box has one row, in the enum's order");

        /// @brief Draws one fixed box and handles its clicks.
        void draw_box(const Canvas& canvas, const ChainBox& box, ChainEdits& chain, Page& page)
        {
            const Palette& colors = palette();
            const BoxRow& row = K_BOXES[static_cast<std::size_t>(box.kind)];
            const Rect face = rect_around(box.centre, {K_BOX, K_BOX});
            ImGui::PushID(static_cast<int>(box.kind));
            const Press press = press_area(canvas, "box", face);
            const bool is_ready = press.hovered && row.click != nullptr;
            const Color line = row.color(chain, page);
            canvas.fill(face, is_ready ? colors.button : colors.background, 6.0f);
            canvas.outline(face, line, 6.0f, 1.8f);
            row.draw(canvas, box.centre, line, chain);
            if (row.help[0] != '\0')
            {
                tip(row.help);
            }
            if (press.clicked && row.click != nullptr)
            {
                row.click(chain, page);
            }
            if (row.menu != nullptr)
            {
                if (press.menu)
                {
                    ImGui::OpenPopup(K_BOX_MENU);
                }
                row.menu(chain);
            }
            ImGui::PopID();
        }

        /// @brief Draws the numbers of the cabinets and the arrow the chain leaves by.
        void draw_marks(const Canvas& canvas, const ChainLayout& layout)
        {
            const Palette& colors = palette();
            for (const ChainBadge& badge : layout.badges)
            {
                canvas.disc(badge.centre, 10.0f,
                            badge.lane == 0 ? colors.first_cable : colors.other_cable);
                canvas.text(badge.centre, std::to_string(badge.lane + 1),
                            {FontFace::Condensed, 14.0f, palette_of(ThemeKind::Dark).background,
                             Align::Centre});
            }
            draw_icon(canvas, Icon::Speaker, {layout.output.x + 14.0f, layout.output.y},
                      colors.dim);
        }

        /// @brief Draws the four chain types.
        void draw_types(const Canvas& canvas, Vec2 size, ChainEdits& chain)
        {
            constexpr float K_STEP = 58.0f;
            const float top =
                0.5f * (size.y - K_STEP * static_cast<float>(K_TYPES.size()) + (K_STEP - 46.0f));
            for (std::size_t index = 0; index < K_TYPES.size(); ++index)
            {
                const TypeButton& type = K_TYPES[index];
                const Rect box{28.0f, top + K_STEP * static_cast<float>(index), 46.0f, 46.0f};
                ImGui::PushID(static_cast<int>(index));
                const bool lit = chain.topology().chain_type() == type.type;
                if (icon_button(canvas, "type", box, type.icon, lit, type.help) && !lit)
                {
                    chain.set_chain_type(type.type);
                }
                ImGui::PopID();
            }
        }

        /// @brief Draws the reason the last edit was refused, over the chain, until it is clicked
        /// away.
        void draw_refusal(const Canvas& canvas, Vec2 size, ChainEdits& chain)
        {
            if (chain.error().empty())
            {
                return;
            }
            const TextStyle style{FontFace::Regular, 15.0f, palette().refusal, Align::Centre};
            const float width =
                std::min(canvas.text_width(chain.error(), style) + 60.0f, size.x - 40.0f);
            const Rect box = rect_around({0.5f * size.x, 24.0f}, {width, 30.0f});
            // The chain is a region, which covers whatever the window under it draws and takes.
            const Region over(canvas, "refusal", box);
            const Rect whole{0.0f, 0.0f, box.w, box.h};
            over.canvas().fill(whole, palette().well, 5.0f);
            over.canvas().outline(whole, palette().refusal, 5.0f);
            over.canvas().text_within({whole.centre().x - 10.0f, whole.centre().y}, width - 50.0f,
                                      chain.error(), style);
            draw_icon(over.canvas(), Icon::Close, {whole.w - 16.0f, whole.centre().y},
                      palette().dim);
            if (press_area(over.canvas(), "refusal", whole).clicked)
            {
                chain.clear_error();
            }
        }
    } // namespace

    void draw_chain_view(const Canvas& canvas, Vec2 size, SlotSettings& slots, ChainEdits& chain,
                         const FrontOf& front_of, const PictureOf& picture_of, Page& page)
    {
        canvas.fill({0.0f, 0.0f, size.x, size.y}, palette().background);
        const ChainLayout layout = lay_out_chain(chain.topology(),
                                                 [&slots](SlotId slot)
                                                 {
                                                     return gear_kind_of(slots.descriptor_id(slot));
                                                 });
        const Vec2 room{size.x - K_TYPES_WIDTH, size.y};
        const float fit =
            std::clamp(std::min(room.x / layout.width, room.y / K_CHAIN_HEIGHT), K_SMALLEST, 1.25f);
        const float drawn = layout.width * fit;
        {
            const Region region(canvas, "chain", {K_TYPES_WIDTH, 0.0f, room.x, room.y},
                                {drawn > room.x + 0.5f ? drawn : 0.0f, 0.0f});
            const Canvas drawing =
                region.canvas()
                    .moved({std::max(0.0f, 0.5f * (room.x - drawn)),
                            std::max(0.0f, 0.5f * (room.y - K_CHAIN_HEIGHT * fit))})
                    .scaled(fit);
            const bool is_direct_muted = chain.is_direct_muted();
            for (const ChainCable& cable : layout.cables)
            {
                if (cable.kind != CableKind::Direct || !is_direct_muted)
                {
                    draw_cable(drawing, cable);
                }
            }
            for (const ChainBox& box : layout.boxes)
            {
                draw_box(drawing, box, chain, page);
            }
            for (std::size_t index = 0; index < layout.nodes.size(); ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                draw_node(drawing, layout.nodes[index], slots, chain, front_of, picture_of, page);
                ImGui::PopID();
            }
            draw_marks(drawing, layout);

            const std::optional<GearDrag> drag = current_drag();
            const std::optional<GearKind> kind = dragged_kind(slots, drag);
            if (kind.has_value())
            {
                const Vec2 point = drawing.from_screen(ImGui::GetIO().MousePos);
                const Rect whole{K_TYPES_WIDTH, 0.0f, room.x, room.y};
                const std::optional<DropTarget> target = target_at(layout, point, *kind);
                const bool leaves = whole.holds(canvas.from_screen(ImGui::GetIO().MousePos)) &&
                                    is_taken_out(layout, *drag, point);
                draw_targets(drawing, layout, *kind, target);
                if (leaves)
                {
                    draw_leaving(drawing, point);
                }
                const std::optional<GearDrag> drop =
                    take_drop(canvas, "chain_drop", whole, target.has_value() || leaves);
                if (drop.has_value() && target.has_value())
                {
                    land(chain, layout, *drop, *target);
                    page = Page::Gear;
                }
                else if (drop.has_value())
                {
                    chain.remove(*drop->slot);
                }
            }
        }
        draw_types(canvas, size, chain);
        draw_refusal(canvas, size, chain);
    }
} // namespace ui
