/**************************************************************************/
/* test_drawn_triode.cpp                                                  */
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
 * @file test_drawn_triode.cpp
 * @brief Tests that a measured triode's figures follow a change in its circuit.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>

namespace
{
    using SushiDSP::DrawnInverter;
    using SushiDSP::DrawnTriode;
    using SushiDSP::PartBench;
    using SushiDSP::PartValues;

    /// @brief The JMC 80's V2a: 100 kOhm over a bypassed 820 ohms at 360 V.
    constexpr DrawnTriode K_DRAWN{{360.0, 100000.0, 820.0, 0.0},
                                  0.0,
                                  true,
                                  68000.0f,
                                  470000.0f,
                                  -1.245863f,
                                  67.001549f,
                                  SushiDSP::PlateSwing{151.934560f, 88.104683f}};

    /// @brief Returns the drawn stage with a person's changes.
    DrawnTriode changed(const PartValues& changes)
    {
        PartBench bench(changes);
        return SushiDSP::fitted(bench, "V2A", K_DRAWN);
    }

    /// @brief Returns the 82 kOhm inverter with a person's changes.
    DrawnInverter changed_inverter(const PartValues& changes)
    {
        PartBench bench(changes);
        return SushiDSP::fitted(bench,
                                SushiDSP::drawn_inverter(SushiDSP::K_TRIODE12_AX7_INVERTER82K_PLATE,
                                                         10000.0f, 1000000.0f));
    }
} // namespace

TEST(Small_DrawnTriode, AnUnchangedStageKeepsTheMeasuredFigures)
{
    const DrawnTriode same = changed({});

    EXPECT_EQ(same.gain, K_DRAWN.gain);
    EXPECT_EQ(same.cathode_bias_volts, K_DRAWN.cathode_bias_volts);
    EXPECT_EQ(same.plate_swing.headroom_to_supply_volts,
              K_DRAWN.plate_swing.headroom_to_supply_volts);
}

TEST(Small_DrawnTriode, A12AU7GivesAboutAFifthOfTheGain)
{
    const float gain = changed({{"v2a.tube", 4.0f}}).gain;

    EXPECT_GT(gain, 0.15f * K_DRAWN.gain);
    EXPECT_LT(gain, 0.30f * K_DRAWN.gain);
}

TEST(Small_DrawnTriode, ALargerCathodeResistorBiasesTheStageColder)
{
    EXPECT_LT(changed({{"v2a.cathode_resistor", 3.0f}}).cathode_bias_volts,
              K_DRAWN.cathode_bias_volts);
}

TEST(Small_DrawnTriode, AHigherSupplyGivesThePlateMoreRoom)
{
    const DrawnTriode raised = changed({{"v2a.supply", 1.3f}});

    EXPECT_GT(raised.plate_swing.headroom_to_supply_volts,
              K_DRAWN.plate_swing.headroom_to_supply_volts);
}

TEST(Small_DrawnTriode, TheInverterKeepsItsPresetUntilAPartMoves)
{
    const DrawnInverter same = changed_inverter({});

    EXPECT_EQ(same.triode.gain, SushiDSP::K_TRIODE12_AX7_INVERTER82K_PLATE.gain);
    EXPECT_EQ(same.input_degeneration,
              SushiDSP::K_TRIODE12_AX7_INVERTER82K_PLATE.input_degeneration);
}

TEST(Small_DrawnTriode, AShorterTailTakesLessOfTheInput)
{
    EXPECT_LT(changed_inverter({{"phase_inverter.tail_resistor", 0.2f}}).input_degeneration,
              SushiDSP::K_TRIODE12_AX7_INVERTER82K_PLATE.input_degeneration);
}
