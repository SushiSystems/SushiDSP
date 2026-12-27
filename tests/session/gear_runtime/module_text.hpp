/**************************************************************************/
/* module_text.hpp                                                        */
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
 * @file module_text.hpp
 * @brief Declares small programs written in the text form of WebAssembly.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

namespace TestSupport
{
    /// @brief Holds the pieces of a program that multiplies by its one knob. A test puts its own
    /// piece in the place of one.
    struct ModuleText
    {
            std::string imports;                                       ///< Asks for things.
            std::string memory = "(memory (export \"memory\") 1)";     ///< Holds the memory.
            std::string abi = "i32.const 1";                           ///< Answers the version.
            std::string oversampling = "i32.const 4";                  ///< Answers the rate.
            std::string knob_count = "i32.const 1";                    ///< Counts the knobs.
            std::string id = "gain";                                   ///< Names the knob.
            std::string label = "Gain";                                ///< Labels the knob.
            std::string unit = "dB";                                   ///< Holds the unit.
            std::string start = "2";                                   ///< Holds the start.
            std::string prepare = "i32.const 1024";                    ///< Answers the block.
            std::string process = "local.get $samples call $multiply"; ///< Renders.
            std::string reset = "(func (export \"sushidsp_reset\"))";  ///< Forgets.

            /// @brief Returns the module.
            std::string compiled() const;
    };
} // namespace TestSupport
