/**************************************************************************/
/* build_page.cpp                                                         */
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
 * @file build_page.cpp
 * @brief Implements the page a cabinet is built on.
 * @author Mustafa Garip
 */

#include "ui/build_page.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

#include <imgui.h>

#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

#include "ui/cabinet_finish.hpp"
#include "ui/setting_knob.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::CabinetBuild;
        using SushiDSP::CabinetDesign;
        using SushiDSP::CabinetLayoutFigures;
        using SushiDSP::CabinetSpeaker;
        using SushiDSP::ParamKind;

        constexpr float K_LAYOUTS_TOP = 58.0f;
        constexpr float K_STAGE_TOP = 104.0f;
        constexpr float K_KNOBS_HEIGHT = 84.0f;
        constexpr float K_REFUSAL_X = 272.0f;
        constexpr const char* K_MENU = "speaker_menu";

        constexpr std::array<SettingKnob<CabinetBuild>, 7> K_KNOBS{{
            {{"width", "Width", CabinetBuild::K_SMALLEST_M, CabinetBuild::K_LARGEST_M, 0.75f,
              ParamKind::Linear, "m"},
             &CabinetBuild::width_m,
             false},
            {{"height", "Height", CabinetBuild::K_SMALLEST_M, CabinetBuild::K_LARGEST_M, 0.75f,
              ParamKind::Linear, "m"},
             &CabinetBuild::height_m,
             false},
            {{"depth", "Depth", CabinetBuild::K_SHALLOWEST_M, CabinetBuild::K_DEEPEST_M, 0.36f,
              ParamKind::Linear, "m"},
             &CabinetBuild::depth_m,
             false},
            {{"spacing", "Speaker distance", CabinetBuild::K_CLOSEST_M, CabinetBuild::K_WIDEST_M,
              0.30f, ParamKind::Linear, "m"},
             &CabinetBuild::spacing_m,
             false},
            {{"back", "Open back", 0.0f, 1.0f, 0.0f, ParamKind::Linear, ""},
             &CabinetBuild::back_opening,
             false},
            {{"lining", "Wadding", 0.0f, 1.0f, 0.0f, ParamKind::Linear, ""},
             &CabinetBuild::lining,
             false},
            {{"power", "Power", 0.0f, CabinetBuild::K_MOST_WATTS, 0.0f, ParamKind::Linear, "W"},
             &CabinetBuild::power_watts,
             true},
        }};

        /// @brief Draws a covering as its box beside its cloth.
        void draw_swatch(const Canvas& canvas, const Rect& rect, const PanelSkin& skin)
        {
            canvas.fill(rect, skin.body, 4.0f);
            canvas.fill(
                {rect.x + 0.5f * rect.w, rect.y + 3.0f, 0.5f * rect.w - 3.0f, rect.h - 6.0f},
                skin.cloth, 2.0f);
            canvas.fill({rect.x + 3.0f, rect.y + 0.5f * rect.h - 1.5f, 0.5f * rect.w - 5.0f, 3.0f},
                        skin.plate_top, 1.0f);
        }
    } // namespace

    BuildPage::BuildPage(std::string response_directory) : files_(std::move(response_directory))
    {
    }

    void BuildPage::reset()
    {
        files_.close();
        refusal_.clear();
        cabinet_.reset();
        held_.reset();
        stage_ = CabinetStage();
        chosen_ = 0;
    }

    bool BuildPage::draw_layouts(const Canvas& canvas, CabinetDesign& design) const
    {
        constexpr const char* K_LAYOUTS = "layout_menu";
        const Rect button{14.0f, K_LAYOUTS_TOP, 190.0f, 32.0f};
        const std::string shown = design.build.has_value()
                                      ? SushiDSP::layout_figures(design.build->layout).name
                                      : "Choose";
        if (text_button(canvas, "layout", button, "Speakers: " + shown + "...", std::nullopt,
                        "Build the box for other speakers"))
        {
            ImGui::OpenPopup(K_LAYOUTS);
        }
        place_popup(canvas, button, PopupSide::Under);
        if (!ImGui::BeginPopup(K_LAYOUTS))
        {
            return false;
        }
        bool changed = false;
        for (const CabinetLayoutFigures& figures : SushiDSP::cabinet_layouts())
        {
            const bool stands = design.build.has_value() && design.build->layout == figures.layout;
            if (!ImGui::MenuItem(figures.name, nullptr, stands) || stands)
            {
                continue;
            }
            design.build = design.build.has_value()
                               ? SushiDSP::with_layout(*design.build, figures.layout)
                               : SushiDSP::build_of(figures.layout);
            if (design.responses.empty())
            {
                design.responses.push_back(SushiDSP::computed_response({}));
            }
            changed = true;
        }
        ImGui::EndPopup();
        return changed;
    }

    bool BuildPage::draw_menu(CabinetDesk& desk, CabinetBuild& build)
    {
        if (!ImGui::BeginPopup(K_MENU))
        {
            return false;
        }
        bool changed = false;
        CabinetSpeaker& speaker = build.speakers[std::min(chosen_, build.speakers.size() - 1u)];
        for (const SushiDSP::SpeakerModel& model : SushiDSP::speaker_models())
        {
            if (model.inches != SushiDSP::layout_figures(build.layout).inches)
            {
                continue;
            }
            const bool plays = speaker.file.empty() && speaker.model == model.id;
            if (ImGui::MenuItem(model.name, model.character, plays) && !plays)
            {
                speaker = {model.id, "", ""};
                changed = true;
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Impulse response...", nullptr, !speaker.file.empty()))
        {
            files_.ask_for_speaker(desk, chosen_);
        }
        if (build.speakers.size() > 1 && ImGui::MenuItem("Put it in every place"))
        {
            const CabinetSpeaker same = speaker;
            std::fill(build.speakers.begin(), build.speakers.end(), same);
            changed = true;
        }
        ImGui::EndPopup();
        return changed;
    }

    bool BuildPage::draw_finishes(const Canvas& canvas, float right, const PanelSkin& amplifier,
                                  CabinetDesign& design)
    {
        constexpr float K_SWATCH = 24.0f, K_STEP = 30.0f;
        struct Choice
        {
                const char* id;
                const char* name;
                const PanelSkin* skin;
        };
        std::vector<Choice> choices{{"", "Like the amplifier", &amplifier}};
        for (const CabinetFinish& finish : cabinet_finishes())
        {
            choices.push_back({finish.id, finish.name, &finish.skin});
        }
        bool changed = false;
        float x = right - K_STEP * static_cast<float>(choices.size());
        ImGui::PushID("finishes");
        for (const Choice& choice : choices)
        {
            const Rect rect{x, K_LAYOUTS_TOP + 4.0f, K_SWATCH, K_SWATCH};
            ImGui::PushID(choice.id);
            const Press press = press_area(canvas, "finish", rect);
            const bool worn = design.finish == choice.id;
            draw_swatch(canvas, rect, *choice.skin);
            canvas.outline(rect.inset(-2.0f),
                           worn            ? palette().accent
                           : press.hovered ? palette().ink
                                           : palette().edge,
                           5.0f, worn ? 2.0f : 1.0f);
            tip(choice.name);
            if (press.clicked)
            {
                design.finish = choice.id;
                // The cloth is half of what was chosen.
                stage_.show_cloth(true);
                changed = !worn || changed;
            }
            ImGui::PopID();
            x += K_STEP;
        }
        ImGui::PopID();
        return changed;
    }

    bool BuildPage::draw_knobs(const Canvas& canvas, float width, CabinetBuild& build)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, width, K_KNOBS_HEIGHT}, colors.bar);
        canvas.fill({0.0f, 0.0f, width, 1.0f}, colors.edge);
        const float step = width / static_cast<float>(K_KNOBS.size());
        bool changed = false;
        ImGui::PushID("box");
        for (std::size_t index = 0; index < K_KNOBS.size(); ++index)
        {
            // One speaker has no neighbour to stand away from.
            const bool spaces = K_KNOBS[index].setting == &CabinetBuild::spacing_m;
            if (spaces && build.speakers.size() < 2)
            {
                continue;
            }
            const float x = step * (static_cast<float>(index) + 0.5f);
            canvas.text({x, 13.0f}, K_KNOBS[index].param.label,
                        {FontFace::Condensed, 14.0f, colors.dim, Align::Centre});
            changed = turn_setting(canvas, {x, 40.0f}, K_KNOBS[index], build) || changed;
            if (spaces && ImGui::IsItemHovered())
            {
                ImGui::SetTooltip("From middle to middle. The box says how far apart they can "
                                  "stand");
            }
        }
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("What a full-scale sine carries. The speakers are driven as hard as "
                              "that, and off leaves them clean");
        }
        ImGui::PopID();
        return changed;
    }

    void BuildPage::draw(const Canvas& canvas, Vec2 size, CabinetDesk& desk, SlotId cabinet,
                         const PanelSkin& amplifier)
    {
        if (cabinet_ != cabinet)
        {
            reset();
            cabinet_ = cabinet;
        }
        CabinetDesign design = held_.value_or(desk.cabinet_design(cabinet));
        ImGui::PushID("build_page");
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, size.x, size.y}, colors.background);
        if (!refusal_.empty())
        {
            canvas.text_within({K_REFUSAL_X, 28.0f}, size.x - K_REFUSAL_X - 14.0f, refusal_,
                               {FontFace::Regular, 14.0f, colors.refusal});
        }
        bool changed = draw_layouts(canvas, design);
        changed = draw_finishes(canvas, size.x - 8.0f, amplifier, design) || changed;
        const float knobs = size.y - K_KNOBS_HEIGHT;
        if (design.build.has_value())
        {
            const std::vector<std::size_t> missing = desk.missing_speakers(design);
            const std::optional<std::size_t> clicked = stage_.draw(
                canvas, {14.0f, K_STAGE_TOP, size.x - 28.0f, knobs - K_STAGE_TOP - 8.0f},
                {design, skin_of(design.finish, amplifier), missing});
            if (clicked.has_value())
            {
                chosen_ = *clicked;
                ImGui::OpenPopup(K_MENU);
            }
            changed = draw_menu(desk, *design.build) || changed;
            changed = draw_knobs(canvas.moved({0.0f, knobs}), size.x, *design.build) || changed;
            changed = files_.draw(desk, design, refusal_) || changed;
        }
        else
        {
            canvas.text(
                {0.5f * size.x, 0.5f * size.y},
                "This cabinet is made of recorded responses alone. Choose a layout to build "
                "a computed one beside them.",
                {FontFace::Regular, 15.0f, colors.dim, Align::Centre});
        }
        if (changed)
        {
            held_ = SushiDSP::within_limits(std::move(design));
        }
        // Solving a box takes too long for every step of a knob.
        if (held_.has_value() && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            desk.set_cabinet_design(cabinet, *held_, refusal_);
            held_.reset();
        }
        ImGui::PopID();
    }
} // namespace ui
