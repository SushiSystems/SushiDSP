/**************************************************************************/
/* test_gear_kind.cpp                                                     */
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
 * @file test_gear_kind.cpp
 * @brief Checks which kind of gear the rig takes a product for.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "gear_kind.hpp"

namespace
{
    /// @brief Holds a product and the kind the rig takes it for.
    struct KindRow
    {
            const char* name;  ///< Names the case.
            const char* id;    ///< Holds the descriptor's id.
            GearKind expected; ///< Holds the kind.
    };

    class Small_GearKind : public ::testing::TestWithParam<KindRow>
    {
    };
} // namespace

TEST_P(Small_GearKind, AProductIsTakenForWhatItsRoleSays)
{
    EXPECT_EQ(gear_kind_of(GetParam().id), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_GearKind,
    ::testing::Values(KindRow{"Amplifier", "sushidsp.jmc80", GearKind::Amplifier},
                      KindRow{"Cabinet", "sushidsp.cabinet", GearKind::Cabinet},
                      KindRow{"Overdrive", "sushidsp.tubedreamer", GearKind::Pedal},
                      KindRow{"Delay", "sushidsp.dt3", GearKind::Pedal},
                      KindRow{"Equalizer", "sushidsp.program_eq", GearKind::Rack},
                      KindRow{"Limiter", "sushidsp.fet_limiter", GearKind::Rack},
                      KindRow{"Strip", "sushidsp.channel_strip", GearKind::Hidden},
                      KindRow{"Microphone", "sushidsp.microphone", GearKind::Hidden},
                      KindRow{"Bus", "sushidsp.bus", GearKind::Hidden},
                      KindRow{"Room", "sushidsp.room", GearKind::Hidden},
                      KindRow{"UnknownGear", "sushidsp.no_such_gear", GearKind::Pedal}),
    [](const ::testing::TestParamInfo<KindRow>& info)
    {
        return std::string(info.param.name);
    });

TEST(Small_GearExchange, ARackUnitTakesAPedalsPlace)
{
    EXPECT_TRUE(is_exchangeable(GearKind::Pedal, GearKind::Rack));
    EXPECT_TRUE(is_exchangeable(GearKind::Rack, GearKind::Pedal));
}

TEST(Small_GearExchange, AnAmplifierTakesOnlyAnAmplifiersPlace)
{
    EXPECT_TRUE(is_exchangeable(GearKind::Amplifier, GearKind::Amplifier));
    EXPECT_FALSE(is_exchangeable(GearKind::Amplifier, GearKind::Rack));
    EXPECT_FALSE(is_exchangeable(GearKind::Cabinet, GearKind::Amplifier));
}

TEST(Small_BlankGear, OnlyTheBlankProductsAreBlank)
{
    EXPECT_TRUE(is_blank_gear("sushidsp.blank_pedal"));
    EXPECT_TRUE(is_blank_gear("sushidsp.blank_amplifier"));
    EXPECT_FALSE(is_blank_gear("sushidsp.jmc80"));
}
