/**************************************************************************/
/* arrangement_history.hpp                                                */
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
 * @file arrangement_history.hpp
 * @brief Declares the steps an arrangement can go back and forth.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <vector>

#include "arrangement.hpp"

/// @brief Keeps the states an arrangement went through, whole. A state names its files and holds
/// no audio, so a step costs a few kilobytes.
class ArrangementHistory
{
    public:
        /// @brief Holds how many steps back are kept.
        static constexpr std::size_t K_STEPS = 200;

        /// @brief Notes the state an edit replaces, which ends what could be redone.
        void note(Arrangement before);

        /// @brief Reports whether there is a step back.
        bool can_undo() const noexcept;

        /// @brief Reports whether there is a step forth.
        bool can_redo() const noexcept;

        /// @brief Goes a step back.
        /// @param present The state on show, kept for redo().
        /// @pre can_undo() is true.
        Arrangement undo(Arrangement present);

        /// @brief Goes a step forth.
        /// @param present The state on show, kept for undo().
        /// @pre can_redo() is true.
        Arrangement redo(Arrangement present);

        /// @brief Returns the state one step back and the one forth, those there are, so that their
        /// files are kept at hand.
        std::vector<const Arrangement*> neighbours() const;

        /// @brief Gives every step an empty lane at the end, after one was added.
        void add_lane();

        /// @brief Takes a lane out of every step, after it was removed.
        void remove_lane(std::size_t lane);

        /// @brief Forgets every step.
        void clear() noexcept;

    private:
        std::vector<Arrangement> back_;
        std::vector<Arrangement> forth_;
};
