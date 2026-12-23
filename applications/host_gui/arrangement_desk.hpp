/**************************************************************************/
/* arrangement_desk.hpp                                                   */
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
 * @file arrangement_desk.hpp
 * @brief Declares the interface that edits what the lanes play.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "arrangement.hpp"
#include "take_store.hpp"

/// @brief Shows and edits what the lanes play. An edit is worked out on a copy, by the functions
/// of arrangement_edits.hpp, and taken over whole; each is a step that can be undone. GUI thread
/// only.
class ArrangementDesk
{
    public:
        virtual ~ArrangementDesk() = default;

        /// @brief Returns what the lanes play now.
        virtual const Arrangement& arrangement() const noexcept = 0;

        /// @brief Takes an edited copy over and plays it.
        /// @pre next has as many lanes as arrangement().
        virtual void commit(Arrangement next) = 0;

        /// @brief Reports whether there is an edit to undo.
        virtual bool can_undo() const noexcept = 0;

        /// @brief Reports whether there is an undone edit to do again.
        virtual bool can_redo() const noexcept = 0;

        /// @brief Undoes the last edit; does nothing when there is none.
        virtual void undo() = 0;

        /// @brief Does the last undone edit again; does nothing when there is none.
        virtual void redo() = 0;

        /// @brief Returns what is known of a clip's file, or nullptr when no clip names it.
        virtual const StoredTake* take(const std::string& path) const = 0;
};
