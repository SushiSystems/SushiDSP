/**************************************************************************/
/* benchmark_tracks_view.cpp                                              */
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
 * @file benchmark_tracks_view.cpp
 * @brief Times a frame of the tracks page with eight full lanes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <imgui.h>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>

#include "audio_files.hpp"
#include "project_keeper.hpp"
#include "session.hpp"
#include "session_bounce.hpp"
#include "session_project.hpp"
#include "text_files.hpp"
#include "track_freezer.hpp"
#include "ui/theme.hpp"
#include "ui/tracks_view.hpp"

namespace
{
    constexpr double K_RATE = 48000.0;

    /// @brief Holds how many clips lie on a lane, end to end.
    constexpr std::size_t K_CLIPS = 16;

    /// @brief Holds the frames of a clip: ten seconds.
    constexpr std::uint64_t K_CLIP_FRAMES = 480000;

    /// @brief Holds the samples a frame of 60 a second lasts, so that a row's share of one core is
    /// its share of that frame.
    constexpr std::uint32_t K_SAMPLES_A_FRAME = 800;

    /// @brief Holds the size of the window.
    constexpr ImVec2 K_WINDOW{1440.0f, 900.0f};

    /// @brief Holds the page over a session whose eight lanes are full, and draws it into ImGui's
    /// draw lists.
    class FullPage
    {
        public:
            FullPage() : context_(ImGui::CreateContext())
            {
                ImGui::SetCurrentContext(context_);
                ImGuiIO& io = ImGui::GetIO();
                io.IniFilename = nullptr;
                io.LogFilename = nullptr;
                io.DisplaySize = K_WINDOW;
                io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
                io.Fonts->AddFontDefault();
                io.Fonts->Build();
                ui::apply_theme(1.0f);

                std::vector<float> samples(static_cast<std::size_t>(K_CLIP_FRAMES));
                for (std::size_t frame = 0; frame < samples.size(); ++frame)
                {
                    samples[frame] = 0.8f * std::sin(0.0001f * static_cast<float>(frame)) *
                                     std::sin(0.03f * static_cast<float>(frame));
                }
                files_.add("take.wav", K_RATE, {samples});
                std::string error;
                while (session_.track_count() < Session::K_MAX_TRACKS)
                {
                    session_.add_track(error);
                }
                for (std::size_t track = 0; track < session_.track_count(); ++track)
                {
                    for (std::size_t clip = 0; clip < K_CLIPS; ++clip)
                    {
                        session_.timeline().place_clip(track, "take.wav", clip * K_CLIP_FRAMES,
                                                       error);
                    }
                }
                draw();
            }

            ~FullPage()
            {
                ImGui::DestroyContext(context_);
            }

            FullPage(const FullPage&) = delete;
            FullPage& operator=(const FullPage&) = delete;
            FullPage(FullPage&&) = delete;
            FullPage& operator=(FullPage&&) = delete;

            /// @brief Brings all the lanes hold into view.
            void show_all()
            {
                view_.carry_out(ui::Command::ShowAll, desks());
            }

            /// @brief Draws one frame of the window.
            void draw()
            {
                ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
                ImGui::NewFrame();
                ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
                ImGui::SetNextWindowSize(K_WINDOW);
                ImGui::Begin("window", nullptr, ImGuiWindowFlags_NoDecoration);
                const ui::Canvas canvas(ImGui::GetWindowDrawList(), ImVec2(0.0f, 0.0f), 1.0f);
                view_.draw(canvas, {K_WINDOW.x, K_WINDOW.y}, desks());
                ImGui::End();
                ImGui::Render();
            }

        private:
            /// @brief Returns what the page works on.
            ui::TracksDesks desks()
            {
                SessionTimeline& timeline = session_.timeline();
                return {session_,       timeline,          timeline, timeline,
                        timeline.recorder(), session_.master(), freezer_, project_,
                        project_files_, controls_,         notice_,  page_};
            }

            ImGuiContext* context_;
            SushiDSP::host::InMemoryAudioFiles files_;
            SushiDSP::host::InMemoryTextFiles text_files_;
            Session session_{{K_RATE, 256, 2}, SushiDSP::registry_node_catalogue(), files_};
            SessionBounce bounce_;
            ProjectKeeper keeper_{"recovery.sdproject", text_files_};
            SessionProject project_{session_, bounce_, keeper_, "", text_files_};
            TrackFreezer freezer_{session_, "frozen", "", files_};
            ui::ProjectFiles project_files_{""};
            ui::TapeControls controls_;
            ui::Notice notice_;
            ui::Page page_ = ui::Page::Tracks;
            ui::TracksView view_{""};
    };

    /// @brief Times the page and prints its row.
    void report(const char* name, FullPage& page)
    {
        const auto draw = [&page]
        {
            page.draw();
        };
        SushiDSP::bench::print(
            SushiDSP::bench::measure_unrecorded(name, K_SAMPLES_A_FRAME, K_RATE, draw));
    }

    const SushiDSP::bench::BenchmarkRegistration K_TRACKS_VIEW_CASES{
        "TracksView",
        []
        {
            FullPage page;
            report("Tracks page, 8 lanes, close up", page);
            page.show_all();
            report("Tracks page, 8 lanes, 128 clips", page);
        }};
} // namespace
