/**************************************************************************/
/* workbench_page.cpp                                                     */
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
 * @file workbench_page.cpp
 * @brief Implements the page a person opens a piece of gear on.
 * @author Mustafa Garip
 */

#include "ui/workbench_page.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <utility>

#include <imgui.h>

#include "ui/part_tile.hpp"
#include "ui/region.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        constexpr float K_TOP = 12.0f;
        constexpr float K_BUTTON_HEIGHT = 32.0f;
        constexpr float K_BODY_TOP = 56.0f;
        constexpr float K_SOCKETS = 340.0f;
        constexpr float K_SOCKET_HEIGHT = 50.0f;
        constexpr float K_HEADING_HEIGHT = 26.0f;

        /// @brief Returns a button's color while it is on.
        std::optional<Color> lit(bool on)
        {
            return on ? std::optional<Color>(palette().accent) : std::nullopt;
        }

        /// @brief Writes what a passed bake measured.
        std::string measured(const SushiDSP::BakeReport& report, const std::string& folder)
        {
            char line[120];
            std::snprintf(
                line, sizeof(line), "Baked. It plays at %.1f dB and takes %.0f %% of the time. ",
                static_cast<double>(report.loudness_db), static_cast<double>(100.0f * report.load));
            return line + std::string("The file is in ") + folder + ".";
        }

        /// @brief Writes what stopped a bake.
        std::string found(const SushiDSP::BakeReport& report)
        {
            char rate[40];
            std::snprintf(rate, sizeof(rate), " (at %.1f kHz)", report.sample_rate / 1000.0);
            return SushiDSP::message_of(report.verdict) + std::string(rate);
        }
    } // namespace

    void WorkbenchPage::reset()
    {
        slot_.reset();
        is_turning_ = false;
        dialog_.close();
        code_paths_.clear();
        refusal_.clear();
    }

    void WorkbenchPage::apply(GearDesk& desk, SlotId slot)
    {
        is_turning_ = false;
        desk.set_plays_stock(slot, false);
        desk.set_gear_design(slot, draft_, refusal_);
    }

    void WorkbenchPage::load(const std::string& socket, const std::string& path, GearDesk& desk,
                             const PackageShelf& shelf, SlotId slot)
    {
        std::optional<SushiDSP::GearProgramFile> code = shelf.read_code(path, refusal_);
        if (code.has_value())
        {
            draft_.programs[socket] = std::move(*code);
            code_paths_[socket] = path;
            apply(desk, slot);
        }
    }

    void WorkbenchPage::draw_parts(const Canvas& canvas, const Rect& rect,
                                   const std::vector<SushiDSP::Part>& parts)
    {
        if (parts.empty())
        {
            canvas.text(rect.centre(), "There is no circuit in here. Load your code on the right.",
                        {FontFace::Regular, 15.0f, palette().dim, Align::Centre});
            return;
        }
        const Region region(canvas, "parts", rect, {0.0f, std::max(parts_height_, 1.0f)});
        const Canvas& list = region.canvas();
        const auto columns =
            std::max<std::size_t>(1, static_cast<std::size_t>((rect.w - 14.0f) / K_PART_TILE.x));
        float y = 0.0f;
        std::size_t column = 0;
        const std::string* group = nullptr;
        for (const SushiDSP::Part& part : parts)
        {
            if (group == nullptr || *group != part.group)
            {
                y += column != 0 ? K_PART_TILE.y : 0.0f;
                column = 0;
                list.fill({4.0f, y + 2.0f, rect.w - 20.0f, K_HEADING_HEIGHT - 4.0f}, palette().bar,
                          3.0f);
                list.text({14.0f, y + 0.5f * K_HEADING_HEIGHT}, part.group,
                          {FontFace::Condensed, 15.0f, palette().ink});
                y += K_HEADING_HEIGHT;
                group = &part.group;
            }
            const Vec2 at{K_PART_TILE.x * static_cast<float>(column), y};
            is_turning_ = part_tile(list.moved(at), part, draft_.parts) || is_turning_;
            if (++column == columns)
            {
                column = 0;
                y += K_PART_TILE.y;
            }
        }
        parts_height_ = y + (column != 0 ? K_PART_TILE.y : 0.0f) + 8.0f;
    }

    WorkbenchPage::CodeAction WorkbenchPage::draw_socket(const Canvas& canvas, float width,
                                                         const SushiDSP::GearSocket& socket) const
    {
        const Palette& colors = palette();
        const auto held = draft_.programs.find(socket.id);
        const bool is_filled = held != draft_.programs.end();
        const bool is_known = code_paths_.count(socket.id) != 0;
        const float right = width - 24.0f;
        const float space = right - (is_filled ? (is_known ? 164.0f : 112.0f) : 80.0f);
        canvas.fill({4.0f, 1.0f, width - 20.0f, K_SOCKET_HEIGHT - 4.0f}, colors.well, 4.0f);
        canvas.text_within({14.0f, 15.0f}, space, socket.label,
                           {FontFace::Regular, 14.0f, colors.ink});
        const std::string state = is_filled          ? held->second.name
                                  : socket.is_insert ? "empty"
                                                     : "the stock circuit";
        canvas.text_within({14.0f, 33.0f}, space, state,
                           {FontFace::Condensed, 12.5f, is_filled ? colors.accent : colors.dim});
        CodeAction action = CodeAction::None;
        if (text_button(canvas, "load", {right - 62.0f, 10.0f, 58.0f, 28.0f}, "Load...",
                        std::nullopt, "Choose the .wasm file \"sd gear build\" made"))
        {
            action = CodeAction::Choose;
        }
        if (is_filled && icon_button(canvas, "remove", {right - 94.0f, 10.0f, 28.0f, 28.0f},
                                     Icon::Close, false, "Take the code out"))
        {
            action = CodeAction::Remove;
        }
        if (is_filled && is_known &&
            text_button(canvas, "again", {right - 146.0f, 10.0f, 48.0f, 28.0f}, "Again",
                        std::nullopt, "Read the file again after you built it"))
        {
            action = CodeAction::Reread;
        }
        return action;
    }

    void WorkbenchPage::draw_sockets(const Canvas& canvas, const Rect& rect, const Opened& gear,
                                     GearDesk& desk, const PackageShelf& shelf)
    {
        canvas.text({rect.x + 12.0f, rect.y + 12.0f}, "Your code",
                    {FontFace::Regular, 15.0f, palette().ink});
        const Rect frame{rect.x, rect.y + K_HEADING_HEIGHT, rect.w, rect.h - K_HEADING_HEIGHT};
        const float height = K_SOCKET_HEIGHT * static_cast<float>(gear.inside.sockets.size());
        const Region region(canvas, "sockets", frame, {0.0f, height});
        CodeAction asked = CodeAction::None;
        std::string socket_id;
        float y = 0.0f;
        for (const SushiDSP::GearSocket& socket : gear.inside.sockets)
        {
            ImGui::PushID(socket.id.c_str());
            const CodeAction action =
                draw_socket(region.canvas().moved({0.0f, y}), frame.w, socket);
            ImGui::PopID();
            if (action != CodeAction::None)
            {
                asked = action;
                socket_id = socket.id;
            }
            y += K_SOCKET_HEIGHT;
        }
        // The edits come after the loop: they build the gear anew and end what it reads.
        switch (asked)
        {
        case CodeAction::None:
            break;
        case CodeAction::Choose:
            asked_socket_ = socket_id;
            dialog_.open({"Load your code",
                          "Load",
                          code_folder_.empty() ? shelf.folder() : code_folder_,
                          {".wasm"},
                          "",
                          false});
            break;
        case CodeAction::Reread:
            load(socket_id, std::string(code_paths_.at(socket_id)), desk, shelf, gear.slot);
            break;
        case CodeAction::Remove:
            draft_.programs.erase(socket_id);
            code_paths_.erase(socket_id);
            apply(desk, gear.slot);
            break;
        }
    }

    void WorkbenchPage::draw_buttons(const Canvas& canvas, float width, const Opened& gear,
                                     GearDesk& desk)
    {
        const SlotId slot = gear.slot;
        const bool is_stock = desk.plays_stock(slot);
        const bool is_changed = !SushiDSP::is_stock_circuit(draft_);
        float x = width - 14.0f - 78.0f;
        if (text_button(canvas, "bake", {x, K_TOP, 78.0f, K_BUTTON_HEIGHT}, "Bake...", std::nullopt,
                        "Put it into one file to keep or to hand on"))
        {
            bake_.open();
        }
        x -= 106.0f;
        if (text_button(canvas, "reset", {x, K_TOP, 100.0f, K_BUTTON_HEIGHT}, "All stock",
                        std::nullopt, "Put every part back and take all code out") &&
            is_changed)
        {
            draft_.parts.clear();
            draft_.programs.clear();
            apply(desk, slot);
        }
        x -= 66.0f;
        if (text_button(canvas, "mine", {x, K_TOP, 58.0f, K_BUTTON_HEIGHT}, "Mine", lit(!is_stock),
                        "Hear it with your changes"))
        {
            desk.set_plays_stock(slot, false);
        }
        x -= 62.0f;
        if (text_button(canvas, "stock", {x, K_TOP, 58.0f, K_BUTTON_HEIGHT}, "Stock", lit(is_stock),
                        "Hear it as it came"))
        {
            desk.set_plays_stock(slot, true);
        }
        const bool has_stopped = desk.has_stopped_program(slot);
        const std::string line = !refusal_.empty() ? refusal_
                                 : has_stopped     ? "Your code broke off and is silent now."
                                                   : gear.name;
        const bool is_warning = has_stopped || !refusal_.empty();
        canvas.text_within(
            {190.0f, K_TOP + 0.5f * K_BUTTON_HEIGHT}, x - 200.0f, line,
            {FontFace::Regular, 15.0f, is_warning ? palette().refusal : palette().ink});
    }

    void WorkbenchPage::draw_bake(GearDesk& desk, PackageShelf& shelf, SlotId slot)
    {
        const BakeAnswer answer =
            bake_.draw({draft_.name, draft_.author, draft_.licence, draft_.notes});
        if (answer.changed)
        {
            desk.set_gear_design(slot, draft_, refusal_);
        }
        if (!answer.bakes)
        {
            return;
        }
        std::string reason;
        const std::optional<SushiDSP::BakeReport> report = desk.check_gear(slot, reason);
        if (!report.has_value() || report->verdict != SushiDSP::BakeVerdict::Passed)
        {
            bake_.report(report.has_value() ? found(*report) : reason, false);
            return;
        }
        const bool is_kept = shelf.put(desk.gear_design(slot), reason);
        bake_.report(is_kept ? measured(*report, shelf.folder()) : reason, is_kept);
    }

    void WorkbenchPage::draw(const Canvas& canvas, Vec2 size, const Opened& gear, GearDesk& desk,
                             PackageShelf& shelf)
    {
        const SlotId slot = gear.slot;
        if (slot_ != slot)
        {
            reset();
            slot_ = slot;
        }
        if (!is_turning_)
        {
            draft_ = desk.gear_design(slot);
        }
        ImGui::PushID("workbench");
        canvas.fill({0.0f, 0.0f, size.x, size.y}, palette().background);
        draw_buttons(canvas, size.x, gear, desk);
        const float height = size.y - K_BODY_TOP - 8.0f;
        draw_parts(canvas, {8.0f, K_BODY_TOP, size.x - K_SOCKETS - 16.0f, height},
                   gear.inside.parts);
        draw_sockets(canvas, {size.x - K_SOCKETS, K_BODY_TOP, K_SOCKETS - 6.0f, height}, gear, desk,
                     shelf);
        if (is_turning_ && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            apply(desk, slot);
        }
        draw_bake(desk, shelf, slot);
        if (const std::optional<std::string> path = dialog_.draw())
        {
            code_folder_ = dialog_.directory();
            load(asked_socket_, *path, desk, shelf, slot);
        }
        ImGui::PopID();
    }
} // namespace ui
