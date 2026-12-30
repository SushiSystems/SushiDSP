/**************************************************************************/
/* bottom_bar.cpp                                                         */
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
 * @file bottom_bar.cpp
 * @brief Implements the bar under the tape.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/bottom_bar.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/capture/musical_clock.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

#include "ui/command.hpp"
#include "ui/field_frame.hpp"
#include "ui/musical_time_text.hpp"
#include "ui/number_entry.hpp"
#include "ui/text_field.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the slowest and the fastest tempo, in quarter notes a minute.
        constexpr float K_MIN_TEMPO = 30.0f;
        constexpr float K_MAX_TEMPO = 300.0f;

        /// @brief Describes the input's and the output's level.
        constexpr SushiDSP::ParameterDescriptor K_LEVEL = {
            "level", "Level", -24.0f, 24.0f, 0.0f, SushiDSP::ParamKind::Decibel, "dB"};

        /// @brief Describes the tape's speed.
        constexpr SushiDSP::ParameterDescriptor K_SPEED = {
            "speed",
            "Speed",
            static_cast<float>(SushiDSP::Transport::K_MIN_SPEED),
            static_cast<float>(SushiDSP::Transport::K_MAX_SPEED),
            1.0f,
            SushiDSP::ParamKind::Linear,
            "x"};

        /// @brief Returns the frame a bar begins on; a bar below 1 counts as 1.
        std::uint64_t frame_of_bar(int bar, const SushiDSP::MusicalClock& clock)
        {
            return clock.frame_of(static_cast<std::uint64_t>(std::max(bar, 1)), 1u);
        }
    } // namespace

    void BottomBar::draw_level(const Canvas& canvas, float x, const char* name,
                               FallingLevel& level, float peak, float decibels,
                               const std::function<void(float)>& set) const
    {
        const Palette& colors = palette();
        float value = decibels;
        canvas.text({x, 13.0f}, name, {FontFace::Condensed, 14.0f, colors.dim});
        ImGui::PushID(name);
        const bool typed =
            value_reading(canvas, "number", {x + 134.0f, 13.0f}, value_text(K_LEVEL, value),
                          {FontFace::Regular, 12.5f, colors.dim, Align::Right}, K_LEVEL, value);
        level_meter(canvas, {x, 23.0f, 134.0f, 8.0f}, level.update(peak));
        if (slider(canvas, "slider", {x, 36.0f, 134.0f, 18.0f}, true, K_LEVEL, value) || typed)
        {
            set(value);
        }
        ImGui::PopID();
    }

    void BottomBar::draw_tuner(const Canvas& canvas, const Surroundings& around) const
    {
        const Palette& colors = palette();
        if (icon_button(canvas, "tuner", {170.0f, 10.0f, 44.0f, 40.0f}, Icon::Tuner,
                        around.page == Page::Tuner, "Tuner"))
        {
            around.page = around.page == Page::Tuner ? Page::Gear : Page::Tuner;
        }
        const Rect box{218.0f, 10.0f, 78.0f, 40.0f};
        canvas.fill(box, colors.well, 4.0f);
        const std::optional<Note> note = around.tuner.note();
        if (!note.has_value())
        {
            canvas.text(box.centre(), "--",
                        {FontFace::Condensed, 18.0f, colors.dim, Align::Centre});
            return;
        }
        const bool tuned = std::fabs(note->cents) <= 3.0;
        const Color color = tuned ? colors.meter : colors.accent;
        canvas.text({box.centre().x, 25.0f}, note->name,
                    {FontFace::Condensed, 23.0f, color, Align::Centre});
        const float at = box.centre().x + static_cast<float>(note->cents / 50.0) * 32.0f;
        canvas.fill({box.x + 7.0f, 43.0f, 64.0f, 1.5f}, colors.edge);
        canvas.fill({at - 1.5f, 40.0f, 3.0f, 7.0f}, color, 1.0f);
    }

    void BottomBar::draw_tracks(const Canvas& canvas, const Surroundings& around) const
    {
        const Palette& colors = palette();
        TrackList& tracks = around.tracks;
        if (icon_button(canvas, "tracks", {314.0f, 10.0f, 46.0f, 40.0f}, Icon::Tracks,
                        around.page == Page::Tracks, "Record and arrange tracks"))
        {
            around.page = around.page == Page::Tracks ? Page::Gear : Page::Tracks;
        }
        for (std::size_t track = 0; track < TrackList::K_MAX_TRACKS; ++track)
        {
            const Rect box{366.0f + 28.0f * static_cast<float>(track % 4),
                           track < 4 ? 9.0f : 31.0f, 25.0f, 20.0f};
            const bool there = track < tracks.track_count();
            const bool next = track == tracks.track_count();
            if (!there && !next)
            {
                canvas.fill(box, with_opacity(colors.button, 0.35f), 3.0f);
                continue;
            }
            ImGui::PushID(static_cast<int>(track));
            const bool lit = there && track == tracks.selected();
            const bool clicked = text_button(
                canvas, "track", box, there ? std::to_string(track + 1) : "+",
                lit ? std::optional<Color>(colors.first_cable) : std::nullopt,
                there ? "Play track " + std::to_string(track + 1) + " and its rig" : "Add a track");
            ImGui::PopID();
            if (clicked && there)
            {
                tracks.select(track);
            }
            else if (clicked)
            {
                std::string refusal;
                if (tracks.add_track(refusal))
                {
                    tracks.select(track);
                }
                around.notice.say(refusal, Notice::Tone::Refused);
            }
        }
    }

    void BottomBar::draw_take_menu(const Surroundings& around)
    {
        if (!ImGui::BeginPopup("take"))
        {
            return;
        }
        TakeDesk& takes = around.takes;
        TapeControls::TakeName& name = around.controls.take_name();
        ImGui::TextDisabled("The next take");
        ImGui::InputText("Name", name.data(), name.size());
        if (TextField("Folder", take_folder_.data(), take_folder_.size(), takes.take_folder()))
        {
            takes.set_take_folder(take_folder_.data());
        }
        int bars = static_cast<int>(takes.count_in_bars());
        if (ImGui::Combo("Count-in", &bars, "None\0One bar\0Two bars\0"))
        {
            takes.set_count_in_bars(static_cast<std::uint32_t>(bars));
        }
        RulerSpan span = around.tape.span();
        ImGui::BeginDisabled(!span.is_marked());
        if (ImGui::Checkbox("Keep the marked bars only", &span.punched))
        {
            around.tape.set_span(span);
        }
        ImGui::EndDisabled();
        ImGui::EndPopup();
    }

    void BottomBar::draw_loop_menu(TapeDeck& tape)
    {
        if (!ImGui::BeginPopup("loop"))
        {
            return;
        }
        const SushiDSP::MusicalClock& clock = tape.musical_clock();
        RulerSpan span = tape.span();
        int begin = 1;
        int end = 5;
        if (span.is_marked())
        {
            begin = static_cast<int>(clock.position_of(span.begin_frame).bar);
            end = static_cast<int>(clock.position_of(span.end_frame).bar);
        }
        ImGui::TextDisabled("The bars the loop plays");
        const bool begin_changed = ImGui::InputInt("From", &begin);
        if (ImGui::InputInt("To", &end) || begin_changed)
        {
            begin = std::max(begin, 1);
            span.begin_frame = frame_of_bar(begin, clock);
            span.end_frame = frame_of_bar(std::max(end, begin + 1), clock);
            tape.set_span(span);
        }
        ImGui::EndPopup();
    }

    void BottomBar::draw_transport(const Canvas& canvas, const Surroundings& around)
    {
        TapeDeck& tape = around.tape;
        const TapeControls& controls = around.controls;
        const bool recording = around.takes.recording();
        const bool running =
            recording || tape.transport().state() != SushiDSP::TransportState::Stopped;
        const auto place = [](float index)
        {
            return Rect{498.0f + 40.0f * index, 10.0f, 37.0f, 40.0f};
        };
        std::string refusal;

        const Rect record = place(0.0f);
        if (icon_button(canvas, "record", record, Icon::Record, recording,
                        with_key("Record", Command::Record) +
                            ". Right button: name, folder, count-in"))
        {
            refusal = controls.toggle_record(tape, around.takes);
        }
        ImGui::OpenPopupOnItemClick("take", ImGuiPopupFlags_MouseButtonRight);
        place_popup(canvas, record, PopupSide::Over);
        draw_take_menu(around);
        if (icon_button(canvas, "play", place(1.0f), running ? Icon::Stop : Icon::Play, running,
                        with_key(running ? "Stop" : "Play", Command::Play)))
        {
            refusal = controls.toggle_play(tape, around.takes);
        }
        if (icon_button(canvas, "rewind", place(2.0f), Icon::Rewind, false,
                        with_key("Back to the beginning", Command::Rewind)))
        {
            TapeControls::rewind(tape);
        }
        const Rect loop = place(3.0f);
        const bool loops = tape.span().is_marked() && tape.span().looped;
        if (icon_button(canvas, "loop_switch", loop, Icon::Loop, loops,
                        with_key("Loop", Command::Loop) + ". Right button: which bars"))
        {
            TapeControls::toggle_loop(tape, std::nullopt);
        }
        ImGui::OpenPopupOnItemClick("loop", ImGuiPopupFlags_MouseButtonRight);
        place_popup(canvas, loop, PopupSide::Over);
        draw_loop_menu(tape);
        if (icon_button(canvas, "capture", place(4.0f), Icon::Capture, false,
                        "Keep what you just played, though nothing was recording"))
        {
            refusal = controls.capture(around.takes);
        }
        around.notice.say(refusal, Notice::Tone::Refused);
    }

    void BottomBar::draw_position(const Canvas& canvas, float right,
                                  const Surroundings& around) const
    {
        const Palette& colors = palette();
        TapeDeck& tape = around.tape;
        SushiDSP::Transport& transport = tape.transport();
        const std::uint64_t position = transport.position_frames();
        const Rect box{702.0f, 10.0f, 152.0f, 40.0f};
        canvas.fill(box, colors.well, 4.0f);
        const std::uint64_t lost = around.takes.lost_blocks();
        const std::uint32_t beats_left = around.takes.count_in_beats_left();
        canvas.text({box.centre().x, 23.0f},
                    beats_left > 0 ? "Count-in  " + std::to_string(beats_left)
                                   : bar_beat_sixteenth_text(position, tape.musical_clock()),
                    {FontFace::Condensed, 21.0f,
                     beats_left > 0 ? colors.refusal : colors.first_cable, Align::Centre});
        char line[48];
        std::snprintf(line, sizeof(line), lost > 0 ? "%.2f s, %llu blocks lost" : "%.2f s",
                      static_cast<double>(position) / tape.sample_rate(),
                      static_cast<unsigned long long>(lost));
        canvas.text({box.centre().x, 41.0f}, line,
                    {FontFace::Regular, 12.0f, lost > 0 ? colors.refusal : colors.dim,
                     Align::Centre});

        const float x = right - 568.0f;
        auto speed = static_cast<float>(transport.speed());
        std::snprintf(line, sizeof(line), "Speed  %.2fx", static_cast<double>(speed));
        const bool typed =
            value_reading(canvas, "speed_number", {x + 53.0f, 19.0f}, line,
                          {FontFace::Condensed, 14.0f, colors.dim, Align::Centre}, K_SPEED, speed);
        if (slider(canvas, "speed", {x, 28.0f, 106.0f, 20.0f}, false, K_SPEED, speed) || typed)
        {
            transport.set_speed(static_cast<double>(speed));
        }
        tip("Playback speed. The pitch falls with it, as a tape machine's does. Double click: 1x");
    }

    void BottomBar::draw_clock(const Canvas& canvas, float right, TapeDeck& tape)
    {
        SushiDSP::MusicalClock& clock = tape.musical_clock();
        SushiDSP::Metronome& metronome = tape.metronome();
        const Rect click{right - 440.0f, 10.0f, 44.0f, 40.0f};
        if (icon_button(canvas, "metronome", click, Icon::Metronome,
                        metronome.enabled(), "Metronome. Right button: its level"))
        {
            metronome.set_enabled(!metronome.enabled());
        }
        ImGui::OpenPopupOnItemClick("click", ImGuiPopupFlags_MouseButtonRight);
        place_popup(canvas, click, PopupSide::Over);
        if (ImGui::BeginPopup("click"))
        {
            float level = metronome.level();
            if (ImGui::DragFloat("Level", &level, 0.005f, 0.0f, 1.0f, "%.2f",
                                 ImGuiSliderFlags_AlwaysClamp))
            {
                metronome.set_level(level);
            }
            ImGui::EndPopup();
        }
        int beats = static_cast<int>(clock.beats_per_bar());
        int unit = static_cast<int>(clock.beat_unit());
        const Rect meter{right - 392.0f, 10.0f, 52.0f, 40.0f};
        if (text_button(canvas, "meter_button", meter,
                        std::to_string(beats) + "/" + std::to_string(unit), std::nullopt,
                        "Time signature"))
        {
            ImGui::OpenPopup("meter");
        }
        place_popup(canvas, meter, PopupSide::Over);
        if (ImGui::BeginPopup("meter"))
        {
            const float field = 7.0f * ImGui::GetFontSize();
            ImGui::SetNextItemWidth(field);
            const bool beats_changed = ImGui::InputInt("Beats in a bar", &beats);
            ImGui::SetNextItemWidth(field);
            if (ImGui::InputInt("One beat is a 1/n note", &unit) || beats_changed)
            {
                clock.set_meter(static_cast<std::uint32_t>(std::max(beats, 1)),
                                static_cast<std::uint32_t>(std::max(unit, 1)));
            }
            ImGui::EndPopup();
        }
        auto tempo = static_cast<float>(clock.beats_per_minute());
        {
            const FieldFrame frame(canvas, {right - 336.0f, 10.0f, 78.0f, 40.0f}, 17.0f);
            if (ImGui::DragFloat("##tempo", &tempo, 0.25f, K_MIN_TEMPO, K_MAX_TEMPO, "%.1f",
                                 ImGuiSliderFlags_AlwaysClamp))
            {
                clock.set_tempo(static_cast<double>(tempo));
                // A tempo set by hand ends the run of taps.
                taps_.reset();
            }
        }
        tip("Beats a minute. Drag, or double click to type");
        if (text_button(canvas, "tap", {right - 254.0f, 10.0f, 52.0f, 40.0f}, "Tap", std::nullopt,
                        "Tap the beat to set the tempo"))
        {
            if (const std::optional<double> tapped = taps_.tap(ImGui::GetTime()))
            {
                clock.set_tempo(*tapped);
            }
        }
    }

    void BottomBar::draw(const Canvas& canvas, float width, const Surroundings& around)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, width, K_HEIGHT}, colors.bar);
        canvas.fill({0.0f, 0.0f, width, 1.0f}, colors.edge);
        ImGui::PushID("bottom_bar");
        AudioLevels& levels = around.levels;
        draw_level(canvas, 18.0f, "Input", input_, levels.take_input_peak(), levels.input_level_db(),
                   [&levels](float decibels)
                   {
                       levels.set_input_level_db(decibels);
                   });
        draw_tuner(canvas, around);
        draw_tracks(canvas, around);
        draw_transport(canvas, around);
        draw_position(canvas, width, around);
        draw_clock(canvas, width, around.tape);
        draw_level(canvas, width - 152.0f, "Output", output_, levels.take_output_peak(),
                   levels.output_level_db(),
                   [&levels](float decibels)
                   {
                       levels.set_output_level_db(decibels);
                   });
        ImGui::PopID();
    }
} // namespace ui
