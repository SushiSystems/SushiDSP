/**************************************************************************/
/* cabinet_page.cpp                                                       */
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
 * @file cabinet_page.cpp
 * @brief Implements the page that mixes a cabinet from its responses.
 * @author Mustafa Garip
 */

#include "ui/cabinet_page.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include <imgui.h>

#include "ui/region.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        constexpr float K_TOP = 12.0f;
        constexpr float K_BUTTON_HEIGHT = 32.0f;
        constexpr float K_CURVES_TOP = 54.0f;
        constexpr float K_CURVES_SHARE = 0.27f;
        constexpr float K_HEADS_HEIGHT = 20.0f;

        /// @brief Reports whether a cabinet takes another response.
        bool has_room(const SushiDSP::CabinetDesign& design)
        {
            return design.responses.size() < SushiDSP::CabinetDesign::K_MOST_RESPONSES;
        }
    } // namespace

    CabinetPage::CabinetPage(std::string response_directory)
        : response_directory_(std::move(response_directory))
    {
    }

    void CabinetPage::reset()
    {
        dialog_.close();
        refusal_.clear();
        cabinet_.reset();
    }

    std::string CabinetPage::add_file(CabinetDesk& desk, SlotId cabinet, const std::string& path)
    {
        SushiDSP::CabinetDesign design = desk.cabinet_design(cabinet);
        if (!has_room(design))
        {
            return "A cabinet holds eight responses and no more.";
        }
        std::string refusal;
        std::optional<SushiDSP::CabinetResponse> response = desk.read_response(path, refusal);
        if (response.has_value())
        {
            design.responses.push_back(std::move(*response));
            desk.set_cabinet_design(cabinet, design, refusal);
        }
        return refusal;
    }

    void CabinetPage::ask_for_file(Purpose purpose, const CabinetDesk& desk)
    {
        purpose_ = purpose;
        const bool exports = purpose == Purpose::Export;
        const std::string folder = desk.ir_folder();
        dialog_.open({exports ? "Export the cabinet" : "Choose an impulse response",
                      exports ? "Export" : "Open",
                      folder.empty() ? response_directory_ : folder,
                      {".wav"},
                      exports ? "cabinet" : "",
                      exports});
    }

    bool CabinetPage::draw_dialog(CabinetDesk& desk, SushiDSP::CabinetDesign& design)
    {
        const std::optional<std::string> path = dialog_.draw();
        if (!path.has_value())
        {
            return false;
        }
        desk.set_ir_folder(dialog_.directory());
        refusal_.clear();
        if (purpose_ == Purpose::Export)
        {
            desk.export_design(design, *path, refusal_);
            return false;
        }
        std::optional<SushiDSP::CabinetResponse> read = desk.read_response(*path, refusal_);
        if (!read.has_value())
        {
            return false;
        }
        if (purpose_ == Purpose::Add)
        {
            design.responses.push_back(std::move(*read));
            return true;
        }
        if (replaced_ >= design.responses.size())
        {
            return false;
        }
        // The file changes and everything set on the response stays.
        SushiDSP::CabinetResponse& response = design.responses[replaced_];
        response.name = read->name;
        response.file = read->file;
        response.hash = read->hash;
        return true;
    }

    bool CabinetPage::draw_buttons(const Canvas& canvas, float width, CabinetDesk& desk,
                                   SushiDSP::CabinetDesign& design)
    {
        bool changed = false;
        float x = width - 14.0f - 78.0f;
        if (text_button(canvas, "bake", {x, K_TOP, 78.0f, K_BUTTON_HEIGHT}, "Bake...", std::nullopt,
                        "Put it with its sounds into one file to keep or to hand on") &&
            !design.responses.empty())
        {
            bake_.open();
        }
        x -= 122.0f;
        if (text_button(canvas, "export", {x, K_TOP, 116.0f, K_BUTTON_HEIGHT}, "Export WAV...",
                        std::nullopt, "Write the whole cabinet as one impulse response"))
        {
            ask_for_file(Purpose::Export, desk);
        }
        x -= 74.0f;
        if (text_button(canvas, "align", {x, K_TOP, 68.0f, K_BUTTON_HEIGHT}, "Align", std::nullopt,
                        "Bring every response into step with the first one") &&
            design.responses.size() > 1)
        {
            design = desk.align_design(design);
            changed = true;
        }
        x -= 134.0f;
        if (text_button(canvas, "add", {x, K_TOP, 128.0f, K_BUTTON_HEIGHT}, "+ Add a response",
                        std::nullopt, "Choose a WAV file, or drop one on the window") &&
            has_room(design))
        {
            ask_for_file(Purpose::Add, desk);
        }
        if (!refusal_.empty())
        {
            canvas.text_within({190.0f, K_TOP + 0.5f * K_BUTTON_HEIGHT}, x - 200.0f, refusal_,
                               {FontFace::Regular, 14.0f, palette().refusal});
        }
        return changed;
    }

    bool CabinetPage::draw_bake(CabinetDesk& desk, PackageShelf& shelf,
                                SushiDSP::CabinetDesign& design)
    {
        const BakeAnswer answer =
            bake_.draw({design.name, design.author, design.licence, design.notes});
        if (answer.bakes)
        {
            std::string reason;
            const std::optional<SushiDSP::PackagedCabinet> cabinet =
                desk.pack_design(design, reason);
            const bool is_kept = cabinet.has_value() && shelf.put(*cabinet, reason);
            bake_.report(is_kept ? "Baked. The file is in " + shelf.folder() + "." : reason,
                         is_kept);
        }
        return answer.changed;
    }

    bool CabinetPage::carry_out(ResponseAction action, std::size_t response, CabinetDesk& desk,
                                SushiDSP::CabinetDesign& design)
    {
        std::vector<SushiDSP::CabinetResponse>& responses = design.responses;
        const auto place = responses.begin() + static_cast<std::ptrdiff_t>(response);
        switch (action)
        {
        case ResponseAction::None:
            return false;
        case ResponseAction::MoveUp:
            if (response == 0)
            {
                return false;
            }
            std::iter_swap(place - 1, place);
            return true;
        case ResponseAction::MoveDown:
            if (response + 1 == responses.size())
            {
                return false;
            }
            std::iter_swap(place, place + 1);
            return true;
        case ResponseAction::Copy:
            if (!has_room(design))
            {
                return false;
            }
            responses.insert(place + 1, SushiDSP::CabinetResponse(*place));
            return true;
        case ResponseAction::Replace:
            replaced_ = response;
            ask_for_file(Purpose::Replace, desk);
            return false;
        case ResponseAction::Remove:
            responses.erase(place);
            return true;
        }
        return false;
    }

    bool CabinetPage::draw_rows(const Canvas& canvas, const Rect& rect, CabinetDesk& desk,
                                SushiDSP::CabinetDesign& design)
    {
        if (design.responses.empty())
        {
            canvas.text({rect.x + 0.5f * rect.w, rect.y + 0.5f * rect.h},
                        "Raw: the amplifier plays straight through. Add a response to hear a "
                        "cabinet.",
                        {FontFace::Regular, 15.0f, palette().dim, Align::Centre});
            return false;
        }
        const std::vector<std::size_t> missing = desk.missing_responses(design);
        const float height = K_RESPONSE_ROW_HEIGHT * static_cast<float>(design.responses.size());
        const float width = rect.w - 16.0f;
        const Region rows(canvas, "responses", rect, {0.0f, height});
        bool changed = false;
        std::pair<ResponseAction, std::size_t> asked{ResponseAction::None, 0};
        for (std::size_t index = 0; index < design.responses.size(); ++index)
        {
            const bool lost = std::find(missing.begin(), missing.end(), index) != missing.end();
            const Canvas row =
                rows.canvas().moved({0.0f, K_RESPONSE_ROW_HEIGHT * static_cast<float>(index)});
            const RowEdit edit =
                draw_response_row(row, width, index, lost, design.responses[index]);
            changed = changed || edit.changed;
            if (edit.action != ResponseAction::None)
            {
                asked = {edit.action, index};
            }
        }
        return carry_out(asked.first, asked.second, desk, design) || changed;
    }

    void CabinetPage::draw(const Canvas& canvas, Vec2 size, CabinetDesk& desk, PackageShelf& shelf,
                           SlotId cabinet)
    {
        if (cabinet_ != cabinet)
        {
            reset();
            cabinet_ = cabinet;
        }
        SushiDSP::CabinetDesign design = desk.cabinet_design(cabinet);
        ImGui::PushID("cabinet_page");
        canvas.fill({0.0f, 0.0f, size.x, size.y}, palette().background);
        const float curves = K_CURVES_SHARE * size.y;
        const float heads = K_CURVES_TOP + curves + 4.0f;
        const float rows = heads + K_HEADS_HEIGHT;
        const float whole = size.y - K_RESPONSE_ROW_HEIGHT;
        curves_.draw(canvas, {10.0f, K_CURVES_TOP, size.x - 20.0f, curves}, desk, design);

        bool changed = draw_buttons(canvas, size.x, desk, design);
        draw_response_heads(canvas.moved({0.0f, heads}), size.x - 16.0f);
        changed = draw_rows(canvas, {0.0f, rows, size.x, whole - rows}, desk, design) || changed;
        changed = draw_whole_row(canvas.moved({0.0f, whole}), size.x, design) || changed;
        changed = draw_dialog(desk, design) || changed;
        changed = draw_bake(desk, shelf, design) || changed;
        if (changed)
        {
            desk.set_cabinet_design(cabinet, design, refusal_);
        }
        ImGui::PopID();
    }
} // namespace ui
