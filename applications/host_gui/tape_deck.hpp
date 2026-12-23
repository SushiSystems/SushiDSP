/**************************************************************************/
/* tape_deck.hpp                                                          */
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
 * @file tape_deck.hpp
 * @brief Declares the interface that runs the tape and keeps the musical time.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/nodes/capture/metronome.hpp>
#include <SushiDSP/nodes/capture/musical_clock.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

/// @brief Holds the stretch marked on the ruler and what it is used for.
struct RulerSpan
{
        std::uint64_t begin_frame = 0; ///< Holds its first frame.
        std::uint64_t end_frame = 0;   ///< Holds the frame after its last; 0 for no stretch.
        bool looped = false;           ///< Marks it as the stretch the tape repeats.
        bool punched = false;          ///< Marks it as the only stretch a recording keeps.

        /// @brief Reports whether a stretch is marked.
        bool is_marked() const noexcept
        {
            return end_frame > begin_frame;
        }
};

/// @brief Runs the tape and keeps the musical time. GUI thread only.
class TapeDeck
{
    public:
        virtual ~TapeDeck() = default;

        /// @brief Returns the transport: play, stop, the position and the speed. The loop is set
        /// through set_span().
        virtual SushiDSP::Transport& transport() noexcept = 0;

        /// @brief Returns the transport, for a reader.
        virtual const SushiDSP::Transport& transport() const noexcept = 0;

        /// @brief Returns the tempo and the meter.
        virtual SushiDSP::MusicalClock& musical_clock() noexcept = 0;

        /// @brief Returns the click.
        virtual SushiDSP::Metronome& metronome() noexcept = 0;

        /// @brief Reads the rate the tape's frames are counted at, in Hz.
        virtual double sample_rate() const noexcept = 0;

        /// @brief Reads the stretch marked on the ruler.
        virtual const RulerSpan& span() const noexcept = 0;

        /// @brief Marks a stretch, and has the tape repeat it when it is looped.
        virtual void set_span(const RulerSpan& span) = 0;
};
