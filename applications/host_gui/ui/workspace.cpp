/**************************************************************************/
/* workspace.cpp                                                          */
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
 * @file workspace.cpp
 * @brief Implements the whole window.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/workspace.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <utility>

#include <imgui.h>

#include <SushiDSP/foundation/log/log.hpp>

#include "gear_catalogue.hpp"
#include "host_gui_log_category.hpp"
#include "session_file.hpp"
#include "session_presets.hpp"
#include "ui/chain_view.hpp"
#include "ui/command.hpp"
#include "ui/gear_view.hpp"
#include "ui/region.hpp"
#include "ui/studio_edits.hpp"
#include "ui/theme.hpp"
#include "ui/tuner_view.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the width of the list of gear.
        constexpr float K_SELECTOR = 310.0f;

        /// @brief Holds the chain's height at the design size, and its share of any more.
        constexpr float K_CHAIN = 298.0f;
        constexpr float K_CHAIN_SHARE = 0.3f;

        /// @brief Holds the height of the gear and the chain together at the design size.
        constexpr float K_MIDDLE = 788.0f;
    } // namespace

    Workspace::Workspace(const HostFolders& folders, AudioEngine& engine,
                         std::vector<std::string> drivers, SushiDSP::host::TextFiles& files)
        : engine_(engine), files_(files), memory_(folders.settings, files), folders_(folders),
          editor_(folders.cabinet), library_(folders.presets, disk_), studio_(folders.responses),
          tracks_(folders.imports), keeper_(folders.recovery, files),
          project_files_(folders.projects), settings_(std::move(drivers), memory_.settings())
    {
        for (std::size_t index = 0; index < K_THEME_COUNT; ++index)
        {
            const auto kind = static_cast<ThemeKind>(index);
            if (memory_.settings().look == palette_of(kind).name)
            {
                set_theme(kind);
            }
        }
    }

    void Workspace::remember()
    {
        HostSettings settings = memory_.settings();
        settings.look = palette_of(theme()).name;
        settings.extra_latency_ms = settings_.extra_latency_ms();
        engine_.set_extra_latency(settings.extra_latency_ms / 1000.0);
        if (Session* const session = engine_.session())
        {
            settings.device = opened_;
            settings.count_in_bars = session->timeline().recorder().count_in_bars();
        }
        memory_.keep(settings);
    }

    SessionProject Workspace::project_of(Session& session)
    {
        return SessionProject(session, bounce_, keeper_, folders_.hrtf, files_);
    }

    void Workspace::set_up(Session& session)
    {
        std::string refusal;
        if (!session.set_hrtf_path(folders_.hrtf, refusal))
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "no bundled HRTF set: {}; rooms use the spherical-head fallback, so front "
                        "and back sound alike (see assets/hrtf/README.md)",
                        refusal);
        }
        SessionRecorder& recorder = session.timeline().recorder();
        recorder.set_default_take_folder(folders_.takes);
        recorder.set_count_in_bars(memory_.settings().count_in_bars);
        freezer_.emplace(session, folders_.frozen, folders_.hrtf);
    }

    void Workspace::connect()
    {
        Session* const before = engine_.session();
        const bool was_saved = before != nullptr && !project_of(*before).has_unsaved_work();
        // The freezer plays files into the session that goes, so it goes first.
        freezer_.reset();
        if (!engine_.connect(settings_.choice(), device_problem_))
        {
            return;
        }
        notice_.say(std::exchange(device_problem_, ""), Notice::Tone::Refused);
        settings_open_ = false;
        opened_ = settings_.choice();
        Session& session = *engine_.session();
        set_up(session);
        if (was_saved)
        {
            // Another rate writes other frames, which is no change of the user's.
            keeper_.settle(keeper_.path(), session_to_json(session));
        }
    }

    void Workspace::follow_rig(Session& session)
    {
        const bool connected = engine_.connections() != seen_connection_;
        if (!connected && session.rig_revision() == seen_revision_)
        {
            return;
        }
        const bool first = seen_connection_ == 0;
        seen_connection_ = engine_.connections();
        seen_revision_ = session.rig_revision();
        notice_.say(editor_.open(session.selected_rig()),
                    editor_.error().empty() ? Notice::Tone::Done : Notice::Tone::Refused);
        if (first)
        {
            editor_.place_starter_gear();
            keeper_.settle(std::string(), session_to_json(session));
        }
        studio_.reset();
        shown_.reset();
        if (page_ != Page::Tracks)
        {
            page_ = Page::Gear;
        }
    }

    void Workspace::follow_recorder(Session& session)
    {
        const double now = ImGui::GetTime();
        std::string problem;
        session.timeline().recorder().poll_recording(problem);
        notice_.say(problem, Notice::Tone::Refused);
        problem.clear();
        freezer_->poll(now, problem);
        notice_.say(problem, Notice::Tone::Refused);
        keeper_.poll(now,
                     [&session]
                     {
                         return session_to_json(session);
                     });
    }

    TracksDesks Workspace::tracks_of(Session& session, ProjectDesk& project)
    {
        SessionTimeline& timeline = session.timeline();
        return {session,  timeline, timeline,       timeline,  timeline.recorder(), session.master(),
                *freezer_, project, project_files_, controls_, notice_,             page_};
    }

    void Workspace::take_files(const TracksDesks& desks,
                               const std::vector<SushiDSP::host::FileDrop>& drops)
    {
        for (const SushiDSP::host::FileDrop& drop : drops)
        {
            notice_.say(tracks_.take_file(desks, drop, page_ == Page::Tracks),
                        Notice::Tone::Refused);
        }
        notice_.say(tracks_.take_imports(desks.lanes), Notice::Tone::Refused);
    }

    void Workspace::work_keys(const TracksDesks& desks)
    {
        const std::optional<Command> command = pressed_command();
        if (command.has_value() && (page_ == Page::Tracks || works_everywhere(*command)))
        {
            tracks_.carry_out(*command, desks);
        }
    }

    void Workspace::ask_to_close()
    {
        Session* const session = engine_.session();
        if (session == nullptr)
        {
            // Without a session nothing can be asked, and the copy of its work stays on disk.
            is_finished_ = true;
            return;
        }
        SessionProject project = project_of(*session);
        project_files_.close(project);
    }

    bool Workspace::is_finished() const noexcept
    {
        return is_finished_;
    }

    bool Workspace::cabinet_selected() const
    {
        const std::optional<SlotId> selected = editor_.selected();
        if (!selected.has_value())
        {
            return false;
        }
        const std::optional<StageAddress> address = editor_.topology().find(*selected);
        return address.has_value() && address->kind == StageKind::Cabinet;
    }

    void Workspace::draw_stage(const Canvas& canvas, Vec2 size, RigController& rig)
    {
        switch (page_)
        {
        case Page::Mixer:
            mixer_.draw(canvas, size, rig, editor_, page_);
            return;
        case Page::Tuner:
        {
            bool muted = engine_.muted();
            draw_tuner_view(canvas, size, tuner_, muted, page_);
            engine_.set_muted(muted && page_ == Page::Tuner);
            return;
        }
        case Page::Gear:
        case Page::Tracks:
            break;
        }
        if (cabinet_selected())
        {
            studio_.draw(canvas, size, {editor_, editor_, rig, rig}, page_);
            return;
        }
        draw_gear_view(canvas, size, rig, editor_);
    }

    void Workspace::draw_selector(const Canvas& canvas, Vec2 size)
    {
        const std::optional<SlotId> selected = editor_.selected();
        SelectorMarks marks;
        if (selected.has_value())
        {
            marks.gear = editor_.gear_of(*selected);
        }
        if (selected != shown_ && marks.gear.has_value())
        {
            selector_.show(gear_catalogue()[*marks.gear].kind);
        }
        shown_ = selected;
        marks.room = selected_room_kind(editor_, studio_.selection());
        marks.microphone = selected_microphone_kind(editor_, studio_.selection());
        const SelectorChoice choice = selector_.draw(canvas, size, marks);
        if (choice.gear.has_value())
        {
            editor_.add(gear_catalogue()[*choice.gear]);
            page_ = Page::Gear;
        }
        if (choice.room.has_value())
        {
            studio_.move_into(editor_, *choice.room);
        }
        if (choice.microphone.has_value())
        {
            choose_microphone(editor_, studio_.selection(), *choice.microphone);
        }
    }

    void Workspace::draw_rig(const Canvas& canvas, const Rect& rect, Session& session)
    {
        RigController& rig = session.selected_rig();
        const float wide = rect.w - K_SELECTOR;
        const float chain =
            K_CHAIN + std::max(0.0f, K_CHAIN_SHARE * (rect.h - K_MIDDLE));
        {
            const Region stage(canvas, "stage", {rect.x, rect.y, wide, rect.h - chain});
            draw_stage(stage.canvas(), {wide, rect.h - chain}, rig);
        }
        {
            const Region region(canvas, "chain",
                                {rect.x, rect.y + rect.h - chain, wide, chain});
            draw_chain_view(region.canvas(), {wide, chain}, rig, editor_, page_);
        }
        {
            const Region list(canvas, "selector", {rect.x + wide, rect.y, K_SELECTOR, rect.h});
            draw_selector(list.canvas(), {K_SELECTOR, rect.h});
        }
    }

    std::string Workspace::device_line() const
    {
        if (engine_.connections() == 0)
        {
            return "No audio device";
        }
        char line[64];
        std::snprintf(line, sizeof(line), "%.4g kHz, %u frames",
                      engine_.format().sample_rate / 1000.0, engine_.format().block_size);
        return line;
    }

    void Workspace::draw_session(const Canvas& canvas, const Rect& middle, Session& session,
                                 const TracksDesks& desks)
    {
        if (page_ == Page::Tracks)
        {
            const Region region(canvas, "tracks_page", middle);
            tracks_.draw(region.canvas(), {middle.w, middle.h}, desks);
        }
        else
        {
            draw_rig(canvas, middle, session);
        }
        bottom_bar_.draw(canvas.moved({0.0f, middle.y + middle.h}), middle.w,
                         {engine_, desks.tracks, desks.tape, desks.takes, controls_, tuner_,
                          notice_, page_});
    }

    void Workspace::draw(Vec2 size, float scale,
                         const std::vector<SushiDSP::host::FileDrop>& drops)
    {
        if (std::exchange(starting_, false) && memory_.settings().device.has_value())
        {
            connect();
        }
        Session* session = engine_.session();
        std::optional<SessionProject> project;
        std::optional<SessionPresets> presets;
        if (session != nullptr)
        {
            follow_rig(*session);
            follow_recorder(*session);
            project.emplace(project_of(*session));
            presets.emplace(*session);
            take_files(tracks_of(*session, *project), drops);
            work_keys(tracks_of(*session, *project));
            tuner_.update(
                [this](std::vector<float>& samples)
                {
                    engine_.input_tap().latest(samples);
                },
                engine_.format().sample_rate, ImGui::GetTime());
        }

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(size.x, size.y));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::Begin("workspace", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
                         ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar(3);

        const Canvas canvas(ImGui::GetWindowDrawList(), ImVec2(0.0f, 0.0f), scale);
        const Vec2 units{size.x / scale, size.y / scale};
        const float bottom = units.y - BottomBar::K_HEIGHT;
        canvas.fill({0.0f, 0.0f, units.x, units.y}, palette().background);
        top_bar_.draw(canvas, units.x,
                      {presets.has_value() ? &*presets : nullptr, library_, notice_, device_line(),
                       page_, settings_open_});
        const Rect middle{0.0f, TopBar::K_HEIGHT, units.x, bottom - TopBar::K_HEIGHT};
        if (session == nullptr)
        {
            canvas.text(middle.centre(), "Connect an audio device to play.",
                        {FontFace::Condensed, 23.0f, palette().dim, Align::Centre});
        }
        else
        {
            draw_session(canvas, middle, *session, tracks_of(*session, *project));
        }
        if (page_ != Page::Tuner && engine_.muted())
        {
            engine_.set_muted(false);
        }
        notice_.draw(canvas, {0.5f * units.x, TopBar::K_HEIGHT + 34.0f}, 0.7f * units.x);
        ImGui::End();

        if (project.has_value())
        {
            project_files_.draw(*project, notice_);
            if (project_files_.is_closed())
            {
                keeper_.close();
                is_finished_ = true;
            }
        }
        if (settings_.draw(settings_open_, device_problem_))
        {
            connect();
        }
        remember();
    }
} // namespace ui
