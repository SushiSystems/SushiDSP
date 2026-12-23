/**************************************************************************/
/* tape_controls.hpp                                                      */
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
 * @file tape_controls.hpp
 * @brief Declares what the transport's buttons and keys do.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <optional>
#include <string>

#include "arrangement.hpp"
#include "take_desk.hpp"
#include "tape_deck.hpp"

namespace ui
{
    /// @brief Carries out what the buttons and the keys of the transport ask for, so that both do
    /// the same. It keeps the name the next take gets.
    class TapeControls
    {
        public:
            /// @brief Holds the next take's name while it is typed.
            using TakeName = std::array<char, 128>;

            /// @brief Reads and edits the name of the next take.
            TakeName& take_name() noexcept;

            /// @brief Starts the tape, or stops it and the take with it.
            /// @return Why the take did not land, or "".
            std::string toggle_play(TapeDeck& tape, TakeDesk& takes) const;

            /// @brief Starts a take, or ends the one on record and stops the tape.
            /// @return Why there is no take, or "".
            std::string toggle_record(TapeDeck& tape, TakeDesk& takes) const;

            /// @brief Puts what was played in the last minutes on its lane.
            /// @return Why there is nothing to put, or "".
            std::string capture(TakeDesk& takes) const;

            /// @brief Takes the tape back to its beginning.
            static void rewind(TapeDeck& tape);

            /// @brief Has the tape repeat a stretch, or stop repeating.
            /// @param stretch The stretch to repeat; without one the marked stretch is switched, or
            /// the first four bars are marked when there is none.
            static void toggle_loop(TapeDeck& tape, const std::optional<HeardStretch>& stretch);

        private:
            TakeName take_name_{"take"};
    };
} // namespace ui
