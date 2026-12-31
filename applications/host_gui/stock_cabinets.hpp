/**************************************************************************/
/* stock_cabinets.hpp                                                     */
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
 * @file stock_cabinets.hpp
 * @brief Declares the cabinets that are offered ready made and the amplifiers they belong to.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

/// @brief Names a cabinet that is offered ready made.
enum class StockCabinet : std::uint8_t
{
    OneByTwelve,    /**< A plain box with one 12 inch speaker. */
    TwoByTwelve,    /**< A plain box with two. */
    FourByTwelve,   /**< A plain box with four. */
    Jmc,            /**< The closed 4x12 of the JMC 80 and the JMC 90. */
    HvFour,         /**< The closed 4x12 of the HV-4. */
    FiftyFiftyOne,  /**< The closed 4x12 of the 5051. */
    MarkTwoKCombo,  /**< The open 1x12 the Mark IIK is built into. */
    MarkFiveKCombo, /**< The open 1x12 the Mark VK is built into. */
    Rektifier       /**< The oversized closed 4x12 of the Rektifiers and the Triple Krown. */
};

/// @brief Counts the ready-made cabinets.
inline constexpr std::size_t K_STOCK_CABINET_COUNT = 9;

/// @brief Holds one ready-made cabinet.
struct StockCabinetFigures
{
        StockCabinet cabinet;           ///< Names the cabinet.
        const char* name;               ///< Names it on screen.
        const char* finish;             ///< Names how it is covered; "" for like its amplifier.
        bool is_plain;                  ///< True for a box of no amplifier, taken as a start.
        SushiDSP::CabinetLayout layout; ///< Holds how its speakers stand.

        /// @brief Holds the outside and the speakers' distance, in metres; unread for a plain box.
        float width_m, height_m, depth_m, spacing_m;
        float back_opening;  ///< Holds the open share of its back; unread for a plain box.
        const char* speaker; ///< Names the speaker in every place; unread for a plain box.
};

/// @brief Lists the ready-made cabinets in the order of the enumeration.
const std::array<StockCabinetFigures, K_STOCK_CABINET_COUNT>& stock_cabinets() noexcept;

/// @brief Returns one ready-made cabinet.
const StockCabinetFigures& stock_figures(StockCabinet cabinet) noexcept;

/// @brief Returns how a ready-made cabinet is built.
SushiDSP::CabinetBuild stock_build(StockCabinet cabinet);

/// @brief Returns a ready-made cabinet put in the place of a build. It keeps that one's power; a
/// plain box keeps the back, the wadding and the speakers as well.
SushiDSP::CabinetBuild stock_build(StockCabinet cabinet, const SushiDSP::CabinetBuild& replaced);

/// @brief Returns the ready-made cabinet a box is: the one with its measures, or the plain one
/// with as many speakers.
StockCabinet nearest_stock(const SushiDSP::room::CabinetGeometry& box);

/// @brief Returns the cabinet an amplifier is played through.
/// @param product The amplifier's node type.
/// @return The cabinet, or nullopt for a product that has none.
std::optional<StockCabinet> cabinet_of_amplifier(const std::string& product);
