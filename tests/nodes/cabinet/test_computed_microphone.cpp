/**************************************************************************/
/* test_computed_microphone.cpp                                           */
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
 * @file test_computed_microphone.cpp
 * @brief Tests the limits of a computed microphone.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/computed_microphone.hpp>

using SushiDSP::ComputedMicrophone;

TEST(Small_ComputedMicrophone, WithinLimitsHoldsEveryPlaceInItsRange)
{
    ComputedMicrophone microphone;
    microphone.offset_mm = -400.0f;
    microphone.distance_mm = 0.0f;
    microphone.angle_deg = 180.0f;

    const ComputedMicrophone held = SushiDSP::within_limits(microphone, 1);

    EXPECT_EQ(held.offset_mm, -ComputedMicrophone::K_WIDEST_OFFSET_MM);
    EXPECT_EQ(held.distance_mm, ComputedMicrophone::K_NEAREST_MM);
    EXPECT_EQ(held.angle_deg, ComputedMicrophone::K_WIDEST_ANGLE_DEG);
}

TEST(Small_ComputedMicrophone, WithinLimitsPointsItAtASpeakerThatIsThere)
{
    ComputedMicrophone microphone;
    microphone.speaker = 3;

    EXPECT_LT(SushiDSP::within_limits(microphone, 2).speaker, 2u);
}
