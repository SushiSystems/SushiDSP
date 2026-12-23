/**************************************************************************/
/* held_arrangement.hpp                                                   */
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
 * @file held_arrangement.hpp
 * @brief Declares an arrangement that takes edits and plays nothing.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>
#include <utility>

#include "arrangement_desk.hpp"

namespace TestSupport
{
    /// @brief Holds an arrangement and counts the edits it takes. It keeps no steps to undo.
    class HeldArrangement final : public ArrangementDesk
    {
        public:
            const Arrangement& arrangement() const noexcept override
            {
                return lanes;
            }

            void commit(Arrangement next) override
            {
                lanes = std::move(next);
                ++commits;
            }

            bool can_undo() const noexcept override
            {
                return false;
            }

            bool can_redo() const noexcept override
            {
                return false;
            }

            void undo() override
            {

            }

            void redo() override
            {

            }

            const StoredTake* take(const std::string&) const override
            {
                return nullptr;
            }

            Arrangement lanes; ///< Holds the clips.
            int commits = 0;   ///< Counts the edits.
    };
} // namespace TestSupport
