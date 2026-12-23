/**************************************************************************/
/* tape_controls.cpp                                                      */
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
 * @file tape_controls.cpp
 * @brief Implements what the transport's buttons and keys do.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/tape_controls.hpp"

#include <SushiDSP/nodes/capture/transport.hpp>

namespace ui
{
    namespace
    {
        /// @brief Holds the bar the first loop ends before.
        constexpr std::uint64_t K_FIRST_LOOP_END = 5;
    } // namespace

    TapeControls::TakeName& TapeControls::take_name() noexcept
    {
        return take_name_;
    }

    std::string TapeControls::toggle_play(TapeDeck& tape, TakeDesk& takes) const
    {
        SushiDSP::Transport& transport = tape.transport();
        std::string refusal;
        if (takes.recording())
        {
            takes.stop_recording(&refusal);
            transport.stop();
        }
        else if (transport.state() == SushiDSP::TransportState::Stopped)
        {
            transport.play();
        }
        else
        {
            transport.stop();
        }
        return refusal;
    }

    std::string TapeControls::toggle_record(TapeDeck& tape, TakeDesk& takes) const
    {
        std::string refusal;
        if (takes.recording())
        {
            takes.stop_recording(&refusal);
            tape.transport().stop();
        }
        else
        {
            takes.arm_recording(take_name_.data(), refusal);
        }
        return refusal;
    }

    std::string TapeControls::capture(TakeDesk& takes) const
    {
        std::string refusal;
        takes.capture_input(take_name_.data(), refusal);
        return refusal;
    }

    void TapeControls::rewind(TapeDeck& tape)
    {
        tape.transport().seek(0);
    }

    void TapeControls::toggle_loop(TapeDeck& tape, const std::optional<HeardStretch>& stretch)
    {
        RulerSpan span = tape.span();
        const bool is_new = stretch.has_value() && (span.begin_frame != stretch->begin_frame ||
                                                    span.end_frame != stretch->end_frame);
        if (is_new)
        {
            span.begin_frame = stretch->begin_frame;
            span.end_frame = stretch->end_frame;
        }
        else if (!span.is_marked())
        {
            span.begin_frame = 0;
            span.end_frame = tape.musical_clock().frame_of(K_FIRST_LOOP_END, 1);
        }
        span.looped = is_new || !span.looped;
        tape.set_span(span);
    }
} // namespace ui
