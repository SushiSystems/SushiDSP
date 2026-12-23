/**************************************************************************/
/* cabinet_responses.hpp                                                  */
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
 * @file cabinet_responses.hpp
 * @brief Declares the interface that gives cabinets their impulse responses.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "ui/geometry.hpp"

/// @brief Gives cabinets their impulse responses. GUI thread only.
class CabinetResponses
{
    public:
        virtual ~CabinetResponses() = default;

        /// @brief Reads a cabinet's impulse response file, or "" when it passes the raw sound.
        virtual std::string cabinet_path(ui::SlotId cabinet) const = 0;

        /// @brief Gives a cabinet an impulse response.
        /// @param reason_out Receives why it was refused.
        /// @return True when the cabinet took the file.
        /// @throws std::runtime_error when the file cannot be opened or read.
        virtual bool set_cabinet(ui::SlotId cabinet, const std::string& path,
                                 std::string& reason_out) = 0;

        /// @brief Reads the folder the files were last chosen from, or "" for none.
        virtual std::string ir_folder() const = 0;

        /// @brief Remembers the folder the files are chosen from.
        virtual void set_ir_folder(const std::string& path) = 0;
};
