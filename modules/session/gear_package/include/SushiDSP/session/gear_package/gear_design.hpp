/**************************************************************************/
/* gear_design.hpp                                                        */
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
 * @file gear_design.hpp
 * @brief Declares a piece of gear as a person made it.
 * @author Mustafa Garip
 */

#pragma once

#include <map>
#include <memory>
#include <string>

#include <SushiDSP/foundation/core/gear_modification.hpp>

namespace SushiDSP
{
    /// @brief Holds the code a person put into one socket.
    struct GearProgramFile
    {
            std::string name; ///< Names the code, such as its source file.

            /// @brief Holds the compiled module, shared by every copy of the design.
            std::shared_ptr<const std::string> module;
    };

    /// @brief Holds a product with everything a person changed in it. Plain data; a ProgramLoader
    /// makes its code run.
    struct GearDesign
    {
            std::string name;    ///< Names the gear; empty for the stock product.
            std::string author;  ///< Names who made it.
            std::string licence; ///< Holds what others may do with it.
            std::string notes;   ///< Holds a sentence about it.
            std::string base;    ///< Holds the id of the product it was made from.
            PartValues parts;    ///< Holds the parts that differ from the drawing.
            std::map<std::string, GearProgramFile> programs; ///< Holds the code by its socket.
            std::map<std::string, float> knobs;              ///< Holds where the knobs start.
    };

    /// @brief Reports whether two programs hold the same code under the same name.
    bool operator==(const GearProgramFile& left, const GearProgramFile& right);

    /// @brief Reports whether two designs are the same in everything.
    bool operator==(const GearDesign& left, const GearDesign& right);

    /// @brief Reports whether a design's circuit is the product's own.
    [[nodiscard]] bool is_stock_circuit(const GearDesign& design);
} // namespace SushiDSP
