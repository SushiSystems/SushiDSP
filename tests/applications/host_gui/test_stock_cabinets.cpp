/**************************************************************************/
/* test_stock_cabinets.cpp                                                */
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
 * @file test_stock_cabinets.cpp
 * @brief Checks the ready-made cabinets and the amplifiers they belong to.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "cabinet_shape.hpp"
#include "stock_cabinets.hpp"

namespace
{
    using SushiDSP::room::CabinetKind;

    /// @brief Holds a plain box and the shipped cabinet of the rooms it stands for.
    struct PlainRow
    {
            const char* name;
            StockCabinet cabinet;
            CabinetKind kind;
    };

    class Small_PlainCabinet : public ::testing::TestWithParam<PlainRow>
    {
    };

    class Small_StockCabinet : public ::testing::TestWithParam<StockCabinetFigures>
    {
    };
} // namespace

TEST_P(Small_PlainCabinet, APlainBoxIsTheShippedCabinetOfTheRooms)
{
    EXPECT_TRUE(same_geometry(geometry_of(stock_build(GetParam().cabinet)),
                              SushiDSP::room::cabinet_preset(GetParam().kind).geometry));
}

INSTANTIATE_TEST_SUITE_P(
    Kinds, Small_PlainCabinet,
    ::testing::Values(PlainRow{"OneByTwelve", StockCabinet::OneByTwelve, CabinetKind::OneByTwelve},
                      PlainRow{"TwoByTwelve", StockCabinet::TwoByTwelve, CabinetKind::TwoByTwelve},
                      PlainRow{"FourByTwelve", StockCabinet::FourByTwelve,
                               CabinetKind::FourByTwelve}),
    [](const ::testing::TestParamInfo<PlainRow>& row)
    {
        return std::string(row.param.name);
    });

TEST_P(Small_StockCabinet, ItIsFoundAgainByItsBox)
{
    const SushiDSP::room::CabinetGeometry box = geometry_of(stock_build(GetParam().cabinet));

    EXPECT_EQ(nearest_stock(box), GetParam().cabinet);
}

TEST_P(Small_StockCabinet, ItsSpeakersExistAndFitItsBox)
{
    const SushiDSP::CabinetBuild build = stock_build(GetParam().cabinet);

    EXPECT_EQ(SushiDSP::within_limits(build), build);
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_StockCabinet, ::testing::ValuesIn(stock_cabinets()),
                         [](const ::testing::TestParamInfo<StockCabinetFigures>& row)
                         {
                             return "Row" +
                                    std::to_string(static_cast<std::size_t>(row.param.cabinet));
                         });

TEST(Small_StockCabinets, ABoxOfItsOwnMeasuresIsClosestToThePlainOneWithAsManySpeakers)
{
    SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET2X12;
    box.height_m = 0.9;

    EXPECT_EQ(nearest_stock(box), StockCabinet::TwoByTwelve);
}

TEST(Small_StockCabinets, AnOpenedBackLeavesACabinetWhatItIs)
{
    SushiDSP::CabinetBuild build = stock_build(StockCabinet::Rektifier);
    build.back_opening = 0.5f;

    EXPECT_EQ(nearest_stock(geometry_of(build)), StockCabinet::Rektifier);
}

TEST(Small_StockCabinets, ACabinetInThePlaceOfAnotherKeepsOnlyItsPower)
{
    SushiDSP::CabinetBuild replaced = SushiDSP::build_of(SushiDSP::CabinetLayout::OneByTwelve);
    replaced.power_watts = 40.0f;
    replaced.lining = 0.5f;
    SushiDSP::CabinetBuild expected = stock_build(StockCabinet::Jmc);
    expected.power_watts = 40.0f;

    EXPECT_EQ(stock_build(StockCabinet::Jmc, replaced), expected);
}

TEST(Small_StockCabinets, APlainBoxInThePlaceOfAnotherKeepsItsSpeakersAndItsBack)
{
    SushiDSP::CabinetBuild replaced = SushiDSP::build_of(SushiDSP::CabinetLayout::FourByTwelve);
    replaced.back_opening = 0.5f;
    replaced.speakers[0].model = "moss50";

    const SushiDSP::CabinetBuild build = stock_build(StockCabinet::OneByTwelve, replaced);

    EXPECT_EQ(build.back_opening, 0.5f);
    EXPECT_EQ(build.speakers.at(0).model, "moss50");
}

TEST(Small_StockCabinets, AnAmplifierNamesItsCabinetAndAPedalNone)
{
    EXPECT_EQ(cabinet_of_amplifier("sushidsp.jmc80"), StockCabinet::Jmc);
    EXPECT_EQ(cabinet_of_amplifier("sushidsp.tubedreamer"), std::nullopt);
}
