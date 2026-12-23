/**************************************************************************/
/* slot_settings.hpp                                                      */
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
 * @file slot_settings.hpp
 * @brief Declares the interface that reads and writes the settings of a rig's slots.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "ui/geometry.hpp"

/// @brief Reads and writes the settings of a rig's slots. GUI thread only.
class SlotSettings
{
    public:
        virtual ~SlotSettings() = default;

        /// @brief Names the product a slot holds.
        /// @return The product's id, or "" for a slot that is not live.
        virtual std::string descriptor_id(ui::SlotId slot) const = 0;

        /// @brief Reports whether a slot is bypassed.
        virtual bool is_bypassed(ui::SlotId slot) const = 0;

        /// @brief Reads a parameter.
        virtual float get_parameter(ui::SlotId slot, const char* param_id) const = 0;

        /// @brief Writes a parameter.
        virtual void set_parameter(ui::SlotId slot, const char* param_id, float value) = 0;
};
