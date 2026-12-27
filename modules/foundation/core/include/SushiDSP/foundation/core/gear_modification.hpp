/**************************************************************************/
/* gear_modification.hpp                                                  */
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
 * @file gear_modification.hpp
 * @brief Declares what can be changed in a piece of gear and what a person changed in it.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/gear_program.hpp>

namespace SushiDSP
{
    /// @brief Names what a part is, and so how its value reads.
    enum class PartKind : std::uint8_t
    {
        Resistor,      /**< In ohms. */
        Potentiometer, /**< The whole track, in ohms. */
        Capacitor,     /**< In farads. */
        Inductor,      /**< In henries. */
        Voltage,       /**< In volts. */
        Frequency,     /**< In hertz. */
        Amount,        /**< Without a unit. */
        Choice         /**< One of a list, such as the kind of a tube. */
    };

    /// @brief One part a piece of gear is built from, as the drawing has it.
    struct Part
    {
            std::string id;    ///< Names the part, e.g. "v1a.plate_resistor".
            std::string group; ///< Holds where it stands, e.g. "V1A".
            std::string label; ///< Holds what it is, e.g. "Plate resistor".
            PartKind kind;     ///< Says how the value reads.
            double stock;      ///< Holds the value in the drawing, or the choice's place.
            float lowest;      ///< Holds the smallest allowed value over the stock one.
            float highest;     ///< Holds the largest allowed value over the stock one.
            std::vector<std::string> choices; ///< Holds the names of a Choice's steps.
    };

    /// @brief Holds the parts that differ from the drawing by their ids: the value over the stock
    /// one, or the place of a Choice.
    using PartValues = std::map<std::string, float>;

    /// @brief One place in a piece of gear that a program can stand in.
    struct GearSocket
    {
            std::string id;    ///< Names the socket, e.g. "channel_1".
            std::string label; ///< Holds what a person reads.
            bool is_insert;    ///< Tells that nothing stands there in the stock gear.
    };

    /// @brief Holds everything a person changed in a piece of gear.
    struct GearModification
    {
            PartValues parts; ///< Holds the parts that differ from the drawing.

            /// @brief Holds the programs, by the id of the socket each stands in.
            std::map<std::string, std::shared_ptr<const GearProgram>> programs;
    };
} // namespace SushiDSP
