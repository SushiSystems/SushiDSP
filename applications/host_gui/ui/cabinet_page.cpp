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

#include <utility>

#include <imgui.h>

#include "ui/response_list.hpp"
#include "ui/response_row.hpp"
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
    } // namespace

    CabinetPage::CabinetPage(std::string response_directory, SushiDSP::host::AudioFiles& files)
        : files_(std::move(response_directory)), capture_(files)
    {
    }

    void CabinetPage::reset()
    {
        files_.close();
        capture_.close();
        refusal_.clear();
        cabinet_.reset();
    }

    std::string CabinetPage::add_file(CabinetDesk& desk, SlotId cabinet, const std::string& path)
    {
        if (capture_.is_open())
        {
            capture_.add_recording(path);
            return {};
        }
        return ResponseFiles::add(desk, cabinet, path);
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
            files_.ask_to_export(desk);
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
            takes_response(design))
        {
            files_.ask_to_add(desk);
        }
        x -= 124.0f;
        if (design.build.has_value() &&
            text_button(canvas, "listen", {x, K_TOP, 118.0f, K_BUTTON_HEIGHT}, "+ Microphone",
                        std::nullopt, "Hear the computed cabinet from another place") &&
            takes_response(design))
        {
            design.responses.push_back(SushiDSP::computed_response({}));
            changed = true;
        }
        x -= 88.0f;
        if (text_button(canvas, "capture", {x, K_TOP, 82.0f, K_BUTTON_HEIGHT}, "Capture...",
                        std::nullopt, "Make a response from a recording of the test tone"))
        {
            capture_.open(files_.folder(desk));
        }
        if (!refusal_.empty())
        {
            canvas.text_within({268.0f, K_TOP + 0.5f * K_BUTTON_HEIGHT}, x - 278.0f, refusal_,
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
        const float whole = size.y - K_WHOLE_ROW_HEIGHT;
        curves_.draw(canvas, {10.0f, K_CURVES_TOP, size.x - 20.0f, curves}, desk, design);

        bool changed = draw_buttons(canvas, size.x, desk, design);
        draw_response_heads(canvas.moved({0.0f, heads}), size.x - 16.0f);
        const ListEdit list =
            draw_response_list(canvas, {0.0f, rows, size.x, whole - rows}, desk, design);
        if (list.replaced.has_value())
        {
            files_.ask_to_replace(desk, *list.replaced);
        }
        changed = list.changed || changed;
        changed = draw_whole_row(canvas.moved({0.0f, whole}), size.x, design) || changed;
        changed = files_.draw(desk, design, refusal_) || changed;
        changed = draw_bake(desk, shelf, design) || changed;
        if (changed)
        {
            desk.set_cabinet_design(cabinet, design, refusal_);
        }
        // It edits the cabinet by itself, so it follows the page's own edits.
        capture_.draw(
            [&desk, cabinet](const std::string& path)
            {
                return ResponseFiles::add(desk, cabinet, path);
            });
        ImGui::PopID();
    }
} // namespace ui
