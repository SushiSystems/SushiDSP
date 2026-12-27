/**************************************************************************/
/* modifiable_gear.hpp                                                    */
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
 * @file modifiable_gear.hpp
 * @brief Declares the interface of a node whose circuit can be changed.
 * @author Mustafa Garip
 */

#pragma once

#include <vector>

#include <SushiDSP/foundation/core/gear_modification.hpp>

namespace SushiDSP
{
    /// @brief A node that is built from parts a person can change and has sockets for programs. A
    /// host discovers it with dynamic_cast<ModifiableGear*> on an AudioNode. A change takes a new
    /// node, so the audio thread runs the same code over other numbers.
    struct ModifiableGear
    {
            virtual ~ModifiableGear() = default;

            /// @brief Hands over what differs from the stock gear. An id the gear does not have is
            /// ignored and a value outside its part's range is held at the end.
            /// @pre Called before prepare().
            virtual void modify(GearModification modification) = 0;

            /// @brief Lists the parts, in the order the signal meets them.
            /// @pre Called after prepare().
            virtual const std::vector<Part>& parts() const = 0;

            /// @brief Lists the sockets, in the order the signal meets them.
            /// @pre Called after prepare().
            virtual const std::vector<GearSocket>& sockets() const = 0;

            /// @brief Reports whether a program broke off; its socket is silent since. Any thread.
            virtual bool has_stopped_program() const = 0;
    };
} // namespace SushiDSP
