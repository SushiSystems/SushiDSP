/**************************************************************************/
/* bottom_bar.hpp                                                         */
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
 * @file bottom_bar.hpp
 * @brief Declares the bar under the rig: the levels, the tuner, the tracks and the transport.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <functional>

#include "audio_levels.hpp"
#include "take_desk.hpp"
#include "tape_deck.hpp"
#include "track_list.hpp"
#include "tuner.hpp"
#include "ui/canvas.hpp"
#include "ui/falling_level.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"
#include "ui/tap_tempo.hpp"
#include "ui/tape_controls.hpp"

namespace ui
{
    /// @brief Shows the input and the output, plays and records, and keeps the time.
    class BottomBar
    {
        public:
            /// @brief Holds what the bar shows and changes outside itself.
            struct Surroundings
            {
                    AudioLevels& levels;    ///< Holds the input's and the output's level.
                    TrackList& tracks;      ///< Holds the tracks.
                    TapeDeck& tape;         ///< Holds the transport and the tempo.
                    TakeDesk& takes;        ///< Records.
                    TapeControls& controls; ///< Carries out the transport's buttons.
                    const Tuner& tuner;     ///< Holds the note played.
                    Notice& notice;         ///< Takes what was refused.
                    Page& page;             ///< Holds the page on show.
            };

            /// @brief Holds the bar's height, in design units.
            static constexpr float K_HEIGHT = 60.0f;

            /// @brief Holds the narrowest the bar is laid out for, in design units.
            static constexpr float K_WIDTH = 1440.0f;

            /// @brief Draws the bar across the canvas's top.
            void draw(const Canvas& canvas, float width, const Surroundings& around);

        private:
            /// @brief Draws a meter with the slider of its level under it.
            void draw_level(const Canvas& canvas, float x, const char* name, FallingLevel& level,
                            float peak, float decibels,
                            const std::function<void(float)>& set) const;

            /// @brief Draws the tuner's button with the note beside it.
            void draw_tuner(const Canvas& canvas, const Surroundings& around) const;

            /// @brief Draws the tracks' switch and the button of every track.
            void draw_tracks(const Canvas& canvas, const Surroundings& around) const;

            /// @brief Draws record, play, rewind, loop and capture.
            void draw_transport(const Canvas& canvas, const Surroundings& around);

            /// @brief Draws the menu of the next take while it is open: its name, its folder, the
            /// count-in and whether it keeps the marked stretch alone.
            void draw_take_menu(const Surroundings& around);

            /// @brief Draws the menu that sets the bars of the marked stretch while it is open.
            static void draw_loop_menu(TapeDeck& tape);

            /// @brief Draws the position and the speed of the tape.
            void draw_position(const Canvas& canvas, float right, const Surroundings& around) const;

            /// @brief Draws the metronome, the time signature and the tempo.
            void draw_clock(const Canvas& canvas, float right, TapeDeck& tape);

            FallingLevel input_;
            FallingLevel output_;
            TapTempo taps_;
            std::array<char, 256> take_folder_{};
    };
} // namespace ui
