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

#include <cstdio>
#include <optional>
#include <utility>

#include <imgui.h>

#include "ui/command.hpp"
#include "ui/region.hpp"
#include "ui/theme.hpp"

namespace ui
{
    Workspace::Workspace(const HostFolders& folders, AudioEngine& engine,
                         std::vector<std::string> drivers, SushiDSP::host::TextFiles& files)
        : engine_(engine), settings_(std::move(drivers), folders.settings, files),
          caretaker_(folders, files), editor_(folders.cabinet), library_(folders.presets, disk_),
          shelf_(folders.addons, files, disk_), saved_rooms_(folders.rooms, files, disk_),
          rig_view_(folders.responses), tracks_(folders.imports), project_files_(folders.projects)
    {
    }

    void Workspace::connect(const DeviceChoice& device)
    {
        // What works on the session that goes lets go of it first.
        caretaker_.let_go();
        std::string note;
        if (!engine_.connect(device, note))
        {
            settings_.refuse(std::move(note));
            return;
        }
        settings_.accept(device);
        notice_.say(note, Notice::Tone::Refused);
        caretaker_.take_over(*engine_.session(), settings_.settings().count_in_bars);
    }

    void Workspace::remember()
    {
        std::optional<std::uint32_t> count_in_bars;
        if (Session* const session = engine_.session())
        {
            count_in_bars = session->timeline().recorder().count_in_bars();
        }
        settings_.keep(count_in_bars);
        engine_.set_extra_latency(settings_.settings().extra_latency_ms / 1000.0);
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
                    editor_.chain().error().empty() ? Notice::Tone::Done : Notice::Tone::Refused);
        if (first)
        {
            editor_.place_starter_gear();
            caretaker_.begin_project();
        }
        rig_view_.reset();
        if (page_ != Page::Tracks)
        {
            page_ = Page::Gear;
        }
    }

    TracksDesks Workspace::tracks_of(Session& session)
    {
        SessionTimeline& timeline = session.timeline();
        return {session,
                timeline,
                timeline,
                timeline,
                timeline.recorder(),
                session.master(),
                caretaker_.freezer(),
                caretaker_.project(),
                project_files_,
                controls_,
                notice_,
                page_};
    }

    RigView::Surroundings Workspace::surroundings_of(RigController& rig, bool& muted)
    {
        return {
            editor_.chain(), editor_.cabinets(), editor_.rooms(), editor_.mixer(), rig,   rig,  rig,
            shelf_,          saved_rooms_,       notice_,         tuner_,          muted, page_};
    }

    void Workspace::take_files(Session& session, const std::vector<SushiDSP::host::FileDrop>& drops)
    {
        const TracksDesks desks = tracks_of(session);
        bool muted = engine_.muted();
        for (const SushiDSP::host::FileDrop& drop : drops)
        {
            const std::optional<std::string> answer =
                rig_view_.take_file(surroundings_of(session.selected_rig(), muted), drop.path);
            notice_.say(answer.has_value() ? *answer
                                           : tracks_.take_file(desks, drop, page_ == Page::Tracks),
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

    void Workspace::work_session(Session& session,
                                 const std::vector<SushiDSP::host::FileDrop>& drops)
    {
        follow_rig(session);
        notice_.say(caretaker_.poll(ImGui::GetTime()), Notice::Tone::Refused);
        take_files(session, drops);
        work_keys(tracks_of(session));
        tuner_.update(
            [this](std::vector<float>& samples)
            {
                engine_.input_tap().latest(samples);
            },
            engine_.format().sample_rate, ImGui::GetTime());
    }

    void Workspace::ask_to_close()
    {
        if (engine_.session() == nullptr)
        {
            // Without a session nothing can be asked, and the copy of its work stays on disk.
            is_finished_ = true;
            return;
        }
        project_files_.close(caretaker_.project());
    }

    bool Workspace::is_finished() const noexcept
    {
        return is_finished_;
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

    void Workspace::draw_session(const Canvas& canvas, const Rect& middle, Session& session)
    {
        const TracksDesks desks = tracks_of(session);
        if (page_ == Page::Tracks)
        {
            const Region region(canvas, "tracks_page", middle);
            tracks_.draw(region.canvas(), {middle.w, middle.h}, desks);
        }
        else
        {
            RigController& rig = session.selected_rig();
            bool muted = engine_.muted();
            rig_view_.draw(canvas.moved({middle.x, middle.y}), {middle.w, middle.h},
                           surroundings_of(rig, muted));
            engine_.set_muted(muted);
        }
        bottom_bar_.draw(
            canvas.moved({0.0f, middle.y + middle.h}), middle.w,
            {engine_, desks.tracks, desks.tape, desks.takes, controls_, tuner_, notice_, page_});
    }

    void Workspace::draw(Vec2 size, float scale, const std::vector<SushiDSP::host::FileDrop>& drops)
    {
        if (const std::optional<DeviceChoice> device = settings_.take_first_device())
        {
            connect(*device);
        }
        Session* const session = engine_.session();
        if (session != nullptr)
        {
            work_session(*session, drops);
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
                      {session != nullptr ? &caretaker_.presets() : nullptr, library_, notice_,
                       device_line(), settings_.open()});
        const Rect middle{0.0f, TopBar::K_HEIGHT, units.x, bottom - TopBar::K_HEIGHT};
        if (session == nullptr)
        {
            canvas.text(middle.centre(), "Connect an audio device to play.",
                        {FontFace::Condensed, 23.0f, palette().dim, Align::Centre});
        }
        else
        {
            draw_session(canvas, middle, *session);
        }
        if (page_ != Page::Tuner && engine_.muted())
        {
            engine_.set_muted(false);
        }
        notice_.draw(canvas, {0.5f * units.x, TopBar::K_HEIGHT + 34.0f}, 0.7f * units.x);
        ImGui::End();

        if (session != nullptr)
        {
            project_files_.draw(caretaker_.project(), notice_);
            if (project_files_.is_closed())
            {
                caretaker_.close();
                is_finished_ = true;
            }
        }
        if (const std::optional<DeviceChoice> device = settings_.draw())
        {
            connect(*device);
        }
        remember();
    }
} // namespace ui
