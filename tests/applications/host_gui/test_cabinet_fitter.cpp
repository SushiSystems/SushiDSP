/**************************************************************************/
/* test_cabinet_fitter.cpp                                                */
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
 * @file test_cabinet_fitter.cpp
 * @brief Tests the recipes and the boxes the cabinets of a chain are given.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "cabinet_fitter.hpp"
#include "gear_catalogue.hpp"
#include "stock_cabinets.hpp"

namespace
{
    constexpr const char* K_FIRST_AMPLIFIER = "sushidsp.jmc80";
    constexpr const char* K_OTHER_AMPLIFIER = "sushidsp.amp5051";
    constexpr StageAddress K_AMPLIFIER{StageKind::Amplifier, 0};
    constexpr StageAddress K_CABINET{StageKind::Cabinet, 0};

    /// @brief Holds a rig with the starter gear, whose plain 4x12 plays a recording.
    class Small_CabinetFitter : public TestSupport::EditedRig
    {
        protected:
            /// @brief Reads the first slot of a stage.
            SlotId first_of(const StageAddress& address) const
            {
                return chain_.topology().stage(address).at(0);
            }
    };

    /// @brief Holds the same rig for a case that solves a box.
    class Medium_CabinetFitter : public Small_CabinetFitter
    {
    };
} // namespace

TEST_F(Small_CabinetFitter, AnExchangedCabinetStandsOnTheFloor)
{
    const SlotId cabinet = first_of(K_CABINET);

    chain_.exchange(cabinet, gear("sushidsp.cabinet", StockCabinet::OneByTwelve));

    const SushiDSP::Room::Arrangement room =
        rig_.room_arrangement(*editor_.hidden().rooms.at(0).room);
    const SushiDSP::Room::SourcePlacement* const placed = room.find_source(first_of(K_CABINET));
    ASSERT_NE(placed, nullptr);
    EXPECT_DOUBLE_EQ(placed->pose.position.z, 0.5 * placed->cabinet.height_m);
}

TEST_F(Small_CabinetFitter, ANewFourByTwelvePlaysTheRecordingInPlaceOfItsComputedResponse)
{
    const SushiDSP::CabinetDesign design = rig_.cabinet_design(first_of(K_CABINET));

    ASSERT_EQ(design.responses.size(), 1u);
    EXPECT_EQ(design.responses[0].file, "memory/recorded.wav");
    EXPECT_TRUE(design.responses[0].microphone.has_value());
    EXPECT_EQ(design.build, SushiDSP::build_of(SushiDSP::CabinetLayout::FourByTwelve));
}

TEST_F(Medium_CabinetFitter, AnotherBoxIsComputedAndNotTheRecordingOfAFourByTwelve)
{
    const SlotId cabinet = first_of(K_CABINET);

    chain_.exchange(cabinet, gear("sushidsp.cabinet", StockCabinet::OneByTwelve));

    const SushiDSP::CabinetDesign design = rig_.cabinet_design(cabinet);
    EXPECT_TRUE(design.responses.at(0).is_computed());
    ASSERT_TRUE(design.build.has_value());
    EXPECT_EQ(design.build->layout, SushiDSP::CabinetLayout::OneByTwelve);
}

TEST_F(Medium_CabinetFitter, TheRoomTakesTheBoxOfTheRecipe)
{
    const SlotId cabinet = first_of(K_CABINET);
    SushiDSP::CabinetDesign design = rig_.cabinet_design(cabinet);
    design.build->height_m = 0.9f;
    design.build->back_opening = 0.5f;
    std::string reason;

    ASSERT_TRUE(rig_.set_cabinet_design(cabinet, design, reason)) << reason;

    const SushiDSP::Room::Arrangement room =
        rig_.room_arrangement(*editor_.hidden().rooms.at(0).room);
    ASSERT_NE(room.find_source(cabinet), nullptr);
    EXPECT_DOUBLE_EQ(room.find_source(cabinet)->cabinet.height_m, 0.9);
    EXPECT_DOUBLE_EQ(room.find_source(cabinet)->cabinet.back_opening, 0.5);
}

TEST_F(Medium_CabinetFitter, AnAmplifierBringsItsCabinetToAPathWithoutOne)
{
    chain_.remove(first_of(K_CABINET));

    chain_.exchange(first_of(K_AMPLIFIER), gear("sushidsp.mark2k"));

    ASSERT_EQ(chain_.error(), "");
    ASSERT_EQ(chain_.topology().stage(K_CABINET).size(), 1u);
    const SushiDSP::CabinetDesign design = rig_.cabinet_design(first_of(K_CABINET));
    EXPECT_EQ(design.build, stock_build(StockCabinet::MarkTwoKCombo));
    EXPECT_EQ(design.finish, stock_figures(StockCabinet::MarkTwoKCombo).finish);
    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
}

TEST_F(Medium_CabinetFitter, AnAmplifierWhoseCabinetStandsThereAsksNothing)
{
    chain_.remove(first_of(K_CABINET));
    chain_.exchange(first_of(K_AMPLIFIER), gear(K_FIRST_AMPLIFIER));

    chain_.exchange(first_of(K_AMPLIFIER), gear("sushidsp.jmc90"));

    ASSERT_EQ(chain_.error(), "");
    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
    EXPECT_EQ(rig_.cabinet_design(first_of(K_CABINET)).build, stock_build(StockCabinet::Jmc));
}

TEST_F(Small_CabinetFitter, AnAmplifierBeforeAnotherCabinetAsksAndLeavesItThere)
{
    const SlotId cabinet = first_of(K_CABINET);
    const SushiDSP::CabinetDesign before = rig_.cabinet_design(cabinet);

    chain_.exchange(first_of(K_AMPLIFIER), gear(K_OTHER_AMPLIFIER));

    const std::optional<CabinetOffer> offer = cabinets_.cabinet_offer();
    ASSERT_TRUE(offer.has_value());
    EXPECT_EQ(offer->amplifier, first_of(K_AMPLIFIER));
    EXPECT_EQ(offer->cabinet, cabinet);
    EXPECT_EQ(offer->stock, StockCabinet::FiftyFiftyOne);
    EXPECT_TRUE(rig_.cabinet_design(cabinet) == before);
}

TEST_F(Small_CabinetFitter, AKeptCabinetEndsTheQuestion)
{
    const SushiDSP::CabinetDesign before = rig_.cabinet_design(first_of(K_CABINET));
    chain_.exchange(first_of(K_AMPLIFIER), gear(K_OTHER_AMPLIFIER));

    cabinets_.keep_cabinet();

    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
    EXPECT_TRUE(rig_.cabinet_design(first_of(K_CABINET)) == before);
}

TEST_F(Medium_CabinetFitter, TheStockCabinetTakesTheSlotOfTheOldOne)
{
    const SlotId cabinet = first_of(K_CABINET);
    chain_.exchange(first_of(K_AMPLIFIER), gear(K_OTHER_AMPLIFIER));

    cabinets_.take_stock_cabinet();

    ASSERT_EQ(chain_.error(), "");
    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
    EXPECT_EQ(first_of(K_CABINET), cabinet);
    const SushiDSP::CabinetDesign design = rig_.cabinet_design(cabinet);
    EXPECT_EQ(design.build, stock_build(StockCabinet::FiftyFiftyOne));
    EXPECT_TRUE(design.responses.at(0).is_computed());
    EXPECT_EQ(gear_catalogue()[chain_.gear_of(cabinet).value()].cabinet,
              StockCabinet::FiftyFiftyOne);
}

TEST_F(Small_CabinetFitter, AnAmplifierWithoutACabinetOfItsOwnAsksNothing)
{
    chain_.exchange(first_of(K_AMPLIFIER), gear("sushidsp.blank_amplifier"));

    ASSERT_EQ(chain_.error(), "");
    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
}

TEST_F(Small_CabinetFitter, TheQuestionEndsWithTheCabinetItIsAbout)
{
    chain_.exchange(first_of(K_AMPLIFIER), gear(K_OTHER_AMPLIFIER));

    chain_.remove(first_of(K_CABINET));

    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
}
