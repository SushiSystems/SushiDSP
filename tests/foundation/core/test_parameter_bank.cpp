/**************************************************************************/
/* test_parameter_bank.cpp                                                */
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
 * @file test_parameter_bank.cpp
 * @brief Tests the smoothed store behind a node's parameters and the table built over it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/core/parameter_bank.hpp>

namespace
{
    constexpr std::array<SushiDSP::ParameterDescriptor, 3> K_DESCRIPTORS{{
        {"gain", "Gain", 0.0f, 1.0f, 0.25f, SushiDSP::ParamKind::Linear, ""},
        {"bright", "Bright", 0.0f, 1.0f, 0.0f, SushiDSP::ParamKind::Boolean, ""},
        {"channel", "Channel", 0.0f, 2.0f, 1.0f, SushiDSP::ParamKind::Choice, ""},
    }};

    /// @brief Returns a bank whose values take 480 frames to get 63 % of the way.
    SushiDSP::ParameterBank<3> prepared_bank()
    {
        SushiDSP::ParameterBank<3> bank(K_DESCRIPTORS);
        bank.prepare(48000.0, 10.0);
        return bank;
    }

    /// @brief A node that is nothing but its bank.
    class BankNode
    {
        public:
            SushiDSP::ParameterBank<3>& parameter_bank()
            {
                return bank_;
            }

            const SushiDSP::ParameterBank<3>& parameter_bank() const
            {
                return bank_;
            }

        private:
            SushiDSP::ParameterBank<3> bank_{K_DESCRIPTORS};
    };
} // namespace

TEST(Small_ParameterBank, EveryParameterStartsAtItsDefault)
{
    const SushiDSP::ParameterBank<3> bank(K_DESCRIPTORS);

    EXPECT_EQ(bank.target(0), 0.25f);
    EXPECT_EQ(bank.values()[2], 1.0f);
}

TEST(Small_ParameterBank, ATargetStaysInsideItsDescriptorsRange)
{
    SushiDSP::ParameterBank<3> bank = prepared_bank();

    bank.set(0, 7.0f);
    bank.set(2, -3.0f);

    EXPECT_EQ(bank.target(0), 1.0f);
    EXPECT_EQ(bank.target(2), 0.0f);
}

TEST(Small_ParameterBank, AnIndexPastTheLastParameterChangesNothing)
{
    SushiDSP::ParameterBank<3> bank = prepared_bank();

    bank.set(3, 0.9f);

    EXPECT_EQ(bank.target(0), 0.25f);
    EXPECT_EQ(bank.target(1), 0.0f);
    EXPECT_EQ(bank.target(2), 1.0f);
}

TEST(Small_ParameterBank, AKnobIsSixtyThreePercentThereAfterOneTimeConstant)
{
    SushiDSP::ParameterBank<3> bank = prepared_bank();
    bank.set(0, 1.0f);

    bank.advance(240);
    bank.advance(240);

    EXPECT_NEAR(bank.values()[0], 1.0 - 0.75 * std::exp(-1.0), 1.0e-6);
}

TEST(Small_ParameterBank, ASwitchAndAChoiceMoveAtOnce)
{
    SushiDSP::ParameterBank<3> bank = prepared_bank();
    bank.set(1, 1.0f);
    bank.set(2, 2.0f);

    bank.advance(1);

    EXPECT_EQ(bank.values()[1], 1.0f);
    EXPECT_EQ(bank.values()[2], 2.0f);
}

TEST(Small_ParameterBank, PrepareSettlesEveryValueOnItsTarget)
{
    SushiDSP::ParameterBank<3> bank = prepared_bank();
    bank.set(0, 1.0f);

    bank.prepare(48000.0, 10.0);

    EXPECT_EQ(bank.values()[0], 1.0f);
}

TEST(Small_ParameterBank, ATableOverTheBankReachesEachParameterByItsNameAndItsIndex)
{
    const SushiDSP::ParameterTable<BankNode, 3> table =
        SushiDSP::BankedParameters<BankNode, 3>::table(K_DESCRIPTORS);
    BankNode node;

    table.write(node, "gain", 0.5f);
    table.write(node, static_cast<std::uint16_t>(2), 2.0f);

    EXPECT_EQ(node.parameter_bank().target(0), 0.5f);
    EXPECT_EQ(table.read(node, "channel"), 2.0f);
}
