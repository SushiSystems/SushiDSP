/**************************************************************************/
/* test_slot_cabinets.cpp                                                 */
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
 * @file test_slot_cabinets.cpp
 * @brief Checks how impulse responses reach the cabinet nodes and their slots.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

#include "audio_files.hpp"
#include "slot_cabinets.hpp"

namespace
{
    constexpr const char* K_FILE = "memory/impulse.wav";

    /// @brief Holds a loader over one impulse response and a prepared cabinet in slot 5.
    class Small_SlotCabinets : public ::testing::Test
    {
        protected:
            Small_SlotCabinets() : cabinets_(48000.0, files_)
            {
                std::vector<float> samples(64, 0.0f);
                samples[0] = 0.5f;
                files_.add(K_FILE, 48000.0, {samples});
                node_.prepare({48000.0, 64, 1});
                cabinets_.node_built(5, node_);
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SlotCabinets cabinets_;
            SushiDSP::CabinetNode node_;
            SlotStore::Slot slot_;
    };
} // namespace

TEST_F(Small_SlotCabinets, OnlyACabinetNodeMarksItsSlotAsOneThatHosts)
{
    SushiDSP::TubeDreamer pedal;
    cabinets_.node_built(6, pedal);

    EXPECT_TRUE(cabinets_.hosts(5));
    EXPECT_FALSE(cabinets_.hosts(6));
}

TEST_F(Small_SlotCabinets, AnInstalledResponseIsStoredInTheSlot)
{
    std::string reason;

    EXPECT_TRUE(cabinets_.install(5, slot_, K_FILE, &node_, reason)) << reason;

    EXPECT_EQ(slot_.cabinet_path, K_FILE);
}

TEST_F(Small_SlotCabinets, WithoutALiveNodeThePathWaitsForTheNextOne)
{
    std::string reason;

    EXPECT_TRUE(cabinets_.install(5, slot_, K_FILE, nullptr, reason)) << reason;

    EXPECT_EQ(slot_.cabinet_path, K_FILE);
}

TEST_F(Small_SlotCabinets, AFileThatCannotBeReadIsReportedAndTheOldPathStays)
{
    std::string reason;
    ASSERT_TRUE(cabinets_.install(5, slot_, K_FILE, &node_, reason));

    EXPECT_THROW(cabinets_.install(5, slot_, "memory/none.wav", &node_, reason),
                 std::runtime_error);

    EXPECT_EQ(slot_.cabinet_path, K_FILE);
}

TEST_F(Small_SlotCabinets, ARebuiltSlotForgetsAResponseThatIsGone)
{
    slot_.cabinet_path = "memory/none.wav";

    cabinets_.restore(5, slot_, node_);

    EXPECT_EQ(slot_.cabinet_path, "");
}

TEST_F(Small_SlotCabinets, AForgottenSlotHostsNone)
{
    cabinets_.forget(5);

    EXPECT_FALSE(cabinets_.hosts(5));
}
