/**************************************************************************/
/* test_power_tube_change.cpp                                             */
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
 * @file test_power_tube_change.cpp
 * @brief Tests what another power tube or bias makes of an output stage.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/power_tube_change.hpp>

#include "power_parts.hpp"

namespace
{
    using SushiDSP::PowerTubeKind;
    using SushiDSP::PowerTubePreset;

    /// @brief Returns the EL34 pair the power amplifier tests are drawn with.
    PowerTubePreset drawn()
    {
        return TestSupport::power_parts(1).tube_pairs.front().tubes;
    }

    /// @brief Returns the drawn socket with another tube or another bias.
    PowerTubePreset changed(PowerTubeKind kind, double bias_ratio)
    {
        return SushiDSP::with_power_tubes(drawn(), PowerTubeKind::EL34, kind, bias_ratio);
    }
} // namespace

TEST(Small_PowerTubeChange, TheDrawnTubeAtTheDrawnBiasKeepsTheDrawing)
{
    const PowerTubePreset same = changed(PowerTubeKind::EL34, 1.0);

    EXPECT_EQ(same.gain, drawn().gain);
    EXPECT_EQ(same.cathode_bias_volts, drawn().cathode_bias_volts);
    EXPECT_EQ(same.plate_swing.headroom_to_supply_volts,
              drawn().plate_swing.headroom_to_supply_volts);
}

TEST(Small_PowerTubeChange, ASmallerTubeSwingsThePlateLess)
{
    EXPECT_LT(changed(PowerTubeKind::Type6V6GT, 1.0).plate_swing.headroom_to_bottom_volts,
              drawn().plate_swing.headroom_to_bottom_volts);
}

TEST(Small_PowerTubeChange, ATubeOfLowerAmplificationNeedsMoreBias)
{
    EXPECT_LT(changed(PowerTubeKind::Type6L6GC, 1.0).cathode_bias_volts,
              drawn().cathode_bias_volts);
}

TEST(Small_PowerTubeChange, AColderBiasLowersTheGainAndTheIdleHeadroom)
{
    const PowerTubePreset cold = changed(PowerTubeKind::EL34, 1.1);

    EXPECT_LT(cold.gain, drawn().gain);
    EXPECT_LT(cold.plate_swing.headroom_to_supply_volts,
              drawn().plate_swing.headroom_to_supply_volts);
}

TEST(Small_PowerTubeChange, ABiasPastCutOffStillLeavesATubeThatAmplifies)
{
    EXPECT_GT(changed(PowerTubeKind::EL34, 1.5).gain, 0.0f);
}
