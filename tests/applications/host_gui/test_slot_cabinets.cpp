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
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>

#include "audio_files.hpp"
#include "guarded_audio_files.hpp"
#include "slot_cabinets.hpp"

namespace
{
    constexpr const char* K_FILE = "memory/impulse.wav";
    constexpr const char* K_SHARED = "//studio/irs/impulse.wav";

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
            }

            /// @brief Tells whether the slot holds one response, of the file it was given and with
            /// the sum of its sound.
            bool holds_the_file() const
            {
                return slot_.cabinet.responses.size() == 1u &&
                       slot_.cabinet.responses.front().file == K_FILE &&
                       !slot_.cabinet.responses.front().hash.empty();
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SushiDSP::host::GuardedAudioFiles guard_{files_};
            SlotCabinets cabinets_;
            SushiDSP::CabinetNode node_;
            SlotStore::Slot slot_;
    };

    /// @brief Holds the same loader for a case that solves a box.
    class Medium_SlotCabinets : public Small_SlotCabinets
    {
    };
} // namespace

TEST_F(Small_SlotCabinets, AnInstalledRecipeIsStoredInTheSlotAndSounds)
{
    std::string reason;

    EXPECT_TRUE(cabinets_.install(5, slot_, SushiDSP::cabinet_of(K_FILE), &node_, reason))
        << reason;

    EXPECT_TRUE(holds_the_file());
    EXPECT_TRUE(node_.has_cabinet());
}

TEST_F(Small_SlotCabinets, WithoutALiveNodeTheRecipeWaitsForTheNextOne)
{
    std::string reason;

    EXPECT_TRUE(cabinets_.install(5, slot_, SushiDSP::cabinet_of(K_FILE), nullptr, reason))
        << reason;

    EXPECT_TRUE(holds_the_file());
}

TEST_F(Small_SlotCabinets, AReadFileBecomesAResponseNamedAfterIt)
{
    std::string reason;

    const auto response = cabinets_.read(K_FILE, reason);

    ASSERT_TRUE(response.has_value()) << reason;
    EXPECT_EQ(response->name, "impulse");
    EXPECT_EQ(response->file, K_FILE);
    EXPECT_EQ(response->hash.size(), 64u);
}

TEST_F(Small_SlotCabinets, AFileThatCannotBeReadIsNoResponseAndTheReasonSaysWhy)
{
    std::string reason;

    EXPECT_FALSE(cabinets_.read("memory/none.wav", reason).has_value());

    EXPECT_FALSE(reason.empty());
}

TEST_F(Small_SlotCabinets, ARebuiltSlotKeepsAResponseWhoseFileIsGone)
{
    slot_.cabinet = SushiDSP::cabinet_of("memory/none.wav");

    cabinets_.restore(5, slot_, node_);

    EXPECT_EQ(slot_.cabinet, SushiDSP::cabinet_of("memory/none.wav"));
    EXPECT_EQ(cabinets_.missing(slot_.cabinet), std::vector<std::size_t>{0});
}

TEST_F(Small_SlotCabinets, AWrittenCabinetHoldsWhatItSoundsLike)
{
    SushiDSP::CabinetDesign design = SushiDSP::cabinet_of(K_FILE);
    design.responses[0].inverted = true;
    std::string reason;

    ASSERT_TRUE(cabinets_.write(design, "memory/out.wav", reason)) << reason;

    const SushiDSP::Take written = files_.read("memory/out.wav");
    EXPECT_EQ(std::vector<float>(written.channel(0), written.channel(0) + written.frames()),
              cabinets_.render(design).samples);
}

TEST_F(Small_SlotCabinets, APackageCarriesTheSoundsItsRecipeNames)
{
    std::string reason;

    const auto packaged = cabinets_.pack(SushiDSP::cabinet_of(K_FILE), reason);

    ASSERT_TRUE(packaged.has_value()) << reason;
    const SushiDSP::CabinetResponse& response = packaged->design.responses[0];
    EXPECT_EQ(response.file, "impulse.wav");
    EXPECT_EQ(packaged->sounds.at(response.hash).samples.size(), 64u);
}

TEST_F(Small_SlotCabinets, ARecipeWithAMissingSoundIsNotPackaged)
{
    std::string reason;

    EXPECT_FALSE(cabinets_.pack(SushiDSP::cabinet_of("memory/none.wav"), reason).has_value());

    EXPECT_FALSE(reason.empty());
}

TEST_F(Small_SlotCabinets, AnUnpackedCabinetSoundsLikeTheOneThatWasPackaged)
{
    std::string reason;
    const auto packaged = cabinets_.pack(SushiDSP::cabinet_of(K_FILE), reason);
    ASSERT_TRUE(packaged.has_value()) << reason;
    SushiDSP::host::InMemoryAudioFiles elsewhere;
    SlotCabinets other(48000.0, elsewhere);

    const auto design = other.unpack(*packaged, reason);

    ASSERT_TRUE(design.has_value()) << reason;
    EXPECT_TRUE(other.missing(*design).empty());
    EXPECT_EQ(other.render(*design).samples,
              cabinets_.render(SushiDSP::cabinet_of(K_FILE)).samples);
}

TEST_F(Small_SlotCabinets, ASpeakerWhoseFileIsGoneIsNamedByItsPlace)
{
    SushiDSP::CabinetDesign design =
        SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::TwoByTwelve);
    design.build->speakers[0].file = K_FILE;
    design.build->speakers[1].file = "memory/none.wav";

    EXPECT_EQ(cabinets_.missing_speakers(design), std::vector<std::size_t>{1});
}

TEST_F(Small_SlotCabinets, AComputedResponseIsNeverMissing)
{
    EXPECT_TRUE(cabinets_.missing(SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::OneByTwelve))
                    .empty());
}

TEST_F(Medium_SlotCabinets, AComputedCabinetSoundsWithoutAFile)
{
    std::string reason;

    EXPECT_TRUE(cabinets_.install(
        5, slot_, SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::OneByTwelve), &node_, reason))
        << reason;

    EXPECT_TRUE(node_.has_cabinet());
}

TEST_F(Medium_SlotCabinets, ASpeakersFileTravelsInThePackage)
{
    SushiDSP::CabinetDesign design =
        SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::OneByTwelve);
    design.build->speakers[0].file = K_FILE;
    std::string reason;

    const auto packed = cabinets_.pack(design, reason);

    ASSERT_TRUE(packed.has_value()) << reason;
    EXPECT_EQ(packed->design.build->speakers[0].file, "impulse.wav");
    EXPECT_EQ(packed->sounds.count(packed->design.build->speakers[0].hash), 1u);
}

TEST_F(Small_SlotCabinets, ARecipesFileOnAnotherComputerIsNotOpened)
{
    files_.add(K_SHARED, 48000.0, {{0.5f, 0.25f}});
    SlotCabinets guarded(48000.0, guard_);
    SushiDSP::CabinetDesign speakers =
        SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::OneByTwelve);
    speakers.build->speakers[0].file = K_SHARED;

    EXPECT_EQ(guarded.missing(SushiDSP::cabinet_of(K_SHARED)), std::vector<std::size_t>{0});
    EXPECT_EQ(guarded.missing_speakers(speakers), std::vector<std::size_t>{0});
}

TEST_F(Small_SlotCabinets, AFileOnAnotherComputerPlaysOnceAPersonChoosesIt)
{
    files_.add(K_SHARED, 48000.0, {{0.5f, 0.25f}});
    SlotCabinets guarded(48000.0, guard_);
    ASSERT_EQ(guarded.missing(SushiDSP::cabinet_of(K_SHARED)), std::vector<std::size_t>{0});
    std::string reason;

    ASSERT_TRUE(guarded.read(K_SHARED, reason).has_value()) << reason;

    EXPECT_TRUE(guarded.missing(SushiDSP::cabinet_of(K_SHARED)).empty());
}
