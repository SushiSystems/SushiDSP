/**************************************************************************/
/* looped_amplifier.hpp                                                   */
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
 * @file looped_amplifier.hpp
 * @brief Declares the interface of an amplifier that can run as two nodes, its loop between them.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/EFFECTS_LOOP.md
 */

#pragma once

#include <cstdint>

namespace SushiDSP
{
    /// @brief Names the part of an amplifier one node runs.
    enum class AmplifierSection : std::uint8_t
    {
        Whole,   /**< From the input to the speaker output. */
        Preamp,  /**< From the input to the loop's send. */
        PowerAmp /**< From the loop's return to the speaker output. */
    };

    /// @brief An amplifier with an effects loop. A host discovers it with
    /// dynamic_cast<LoopedAmplifier*> on an AudioNode and runs two of them, one per part, with the
    /// loop's effects between them; both take every parameter, and each part reads its own.
    struct LoopedAmplifier
    {
            virtual ~LoopedAmplifier() = default;

            /// @brief Chooses the part this node runs; a new node runs the whole amplifier.
            /// @pre Called before prepare().
            virtual void set_section(AmplifierSection section) = 0;

            /// @brief Reads the part this node runs.
            virtual AmplifierSection section() const = 0;
    };
} // namespace SushiDSP
