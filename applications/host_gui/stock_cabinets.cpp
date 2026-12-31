/**************************************************************************/
/* stock_cabinets.cpp                                                     */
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
 * @file stock_cabinets.cpp
 * @brief Holds the measures of the ready-made cabinets and the pairs they form with amplifiers.
 * @author Mustafa Garip
 */

#include "stock_cabinets.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include <SushiDSP/nodes/amp5051/amp5051.hpp>
#include <SushiDSP/nodes/hv4/hv4.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/jmc90/jmc90.hpp>
#include <SushiDSP/nodes/mark2k/mark2k.hpp>
#include <SushiDSP/nodes/mark5k/mark5k.hpp>
#include <SushiDSP/nodes/rektifier/rektifier.hpp>
#include <SushiDSP/nodes/triple_krown/triple_krown.hpp>

#include "cabinet_shape.hpp"

namespace
{
    using SushiDSP::CabinetLayout;

    // Sources: docs/design/SUSHIDSP/COMPUTED_CABINETS.md, "The ready-made cabinets".
    constexpr std::array<StockCabinetFigures, K_STOCK_CABINET_COUNT> K_CABINETS{{
        {StockCabinet::OneByTwelve, "Cabinet 1x12", "", true, CabinetLayout::OneByTwelve, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f, ""},
        {StockCabinet::TwoByTwelve, "Cabinet 2x12", "", true, CabinetLayout::TwoByTwelve, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f, ""},
        {StockCabinet::FourByTwelve, "Cabinet 4x12", "", true, CabinetLayout::FourByTwelve, 0.0f,
         0.0f, 0.0f, 0.0f, 0.0f, ""},
        {StockCabinet::Jmc, "JMC 4x12", "black_gold", false, CabinetLayout::FourByTwelve, 0.770f,
         0.755f, 0.365f, 0.33f, 0.0f, "arena75"},
        {StockCabinet::HvFour, "HV-4 4x12", "navy", false, CabinetLayout::FourByTwelve, 0.737f,
         0.756f, 0.362f, 0.32f, 0.0f, "vanguard60"},
        {StockCabinet::FiftyFiftyOne, "5051 4x12", "charcoal", false, CabinetLayout::FourByTwelve,
         0.762f, 0.822f, 0.360f, 0.33f, 0.0f, "foundry75"},
        {StockCabinet::MarkTwoKCombo, "Mark IIK 1x12", "hardwood", false,
         CabinetLayout::OneByTwelve, 0.476f, 0.464f, 0.286f, 0.30f, 0.5f, "voyager300"},
        {StockCabinet::MarkFiveKCombo, "Mark VK 1x12", "black", false, CabinetLayout::OneByTwelve,
         0.578f, 0.476f, 0.292f, 0.30f, 0.5f, "onyx90"},
        {StockCabinet::Rektifier, "Rektifier 4x12", "black_steel", false,
         CabinetLayout::FourByTwelve, 0.765f, 0.835f, 0.362f, 0.34f, 0.0f, "vanguard60"},
    }};

    /// @brief Ties an amplifier to the cabinet it is played through.
    struct Pair
    {
            const char* product;
            StockCabinet cabinet;
    };

    /// @brief Lists the amplifiers with their cabinets.
    const std::array<Pair, 9>& pairs()
    {
        static const std::array<Pair, 9> K_PAIRS{{
            {SushiDSP::jmc80_descriptor().id, StockCabinet::Jmc},
            {SushiDSP::jmc90_descriptor().id, StockCabinet::Jmc},
            {SushiDSP::hv4_descriptor().id, StockCabinet::HvFour},
            {SushiDSP::amp5051_descriptor().id, StockCabinet::FiftyFiftyOne},
            {SushiDSP::mark2k_descriptor().id, StockCabinet::MarkTwoKCombo},
            {SushiDSP::mark5k_descriptor().id, StockCabinet::MarkFiveKCombo},
            {SushiDSP::dual_rektifier_descriptor().id, StockCabinet::Rektifier},
            {SushiDSP::triple_rektifier_descriptor().id, StockCabinet::Rektifier},
            {SushiDSP::triple_krown_descriptor().id, StockCabinet::Rektifier},
        }};
        return K_PAIRS;
    }

    /// @brief Reports whether two boxes have one outside and as many speakers.
    bool is_same_box(const SushiDSP::room::CabinetGeometry& left,
                     const SushiDSP::room::CabinetGeometry& right)
    {
        constexpr double K_SAME_M = 0.0005;
        return left.driver_columns == right.driver_columns &&
               left.driver_rows == right.driver_rows &&
               std::fabs(left.baffle_width_m - right.baffle_width_m) < K_SAME_M &&
               std::fabs(left.height_m - right.height_m) < K_SAME_M &&
               std::fabs(left.depth_m - right.depth_m) < K_SAME_M;
    }
} // namespace

const std::array<StockCabinetFigures, K_STOCK_CABINET_COUNT>& stock_cabinets() noexcept
{
    return K_CABINETS;
}

const StockCabinetFigures& stock_figures(StockCabinet cabinet) noexcept
{
    return K_CABINETS[std::min(static_cast<std::size_t>(cabinet), K_STOCK_CABINET_COUNT - 1u)];
}

SushiDSP::CabinetBuild stock_build(StockCabinet cabinet)
{
    const StockCabinetFigures& figures = stock_figures(cabinet);
    SushiDSP::CabinetBuild build = SushiDSP::build_of(figures.layout);
    if (figures.is_plain)
    {
        return build;
    }
    build.width_m = figures.width_m;
    build.height_m = figures.height_m;
    build.depth_m = figures.depth_m;
    build.spacing_m = figures.spacing_m;
    build.back_opening = figures.back_opening;
    for (SushiDSP::CabinetSpeaker& speaker : build.speakers)
    {
        speaker.model = figures.speaker;
    }
    return build;
}

SushiDSP::CabinetBuild stock_build(StockCabinet cabinet, const SushiDSP::CabinetBuild& replaced)
{
    const StockCabinetFigures& figures = stock_figures(cabinet);
    if (figures.is_plain)
    {
        return SushiDSP::with_layout(replaced, figures.layout);
    }
    SushiDSP::CabinetBuild build = stock_build(cabinet);
    build.power_watts = replaced.power_watts;
    return build;
}

StockCabinet nearest_stock(const SushiDSP::room::CabinetGeometry& box)
{
    const auto found =
        std::find_if(K_CABINETS.begin(), K_CABINETS.end(),
                     [&box](const StockCabinetFigures& figures)
                     {
                         return is_same_box(box, geometry_of(stock_build(figures.cabinet)));
                     });
    if (found != K_CABINETS.end())
    {
        return found->cabinet;
    }
    switch (box.driver_count())
    {
    case 1:
        return StockCabinet::OneByTwelve;
    case 2:
        return StockCabinet::TwoByTwelve;
    default:
        return StockCabinet::FourByTwelve;
    }
}

std::optional<StockCabinet> cabinet_of_amplifier(const std::string& product)
{
    const auto found = std::find_if(pairs().begin(), pairs().end(),
                                    [&product](const Pair& pair)
                                    {
                                        return product == pair.product;
                                    });
    return found != pairs().end() ? std::optional<StockCabinet>(found->cabinet) : std::nullopt;
}
