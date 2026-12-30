/**************************************************************************/
/* test_knob_tracker.cpp                                                  */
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
 * @file test_knob_tracker.cpp
 * @brief Tests that a knob's movement is reported once, and that a knob at rest is not.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/knob_tracker.hpp>

TEST(Small_KnobTracker, TheFirstPositionIsAMovement)
{
    SushiDSP::KnobTracker knob;

    EXPECT_TRUE(knob.take(0.0f));
}

TEST(Small_KnobTracker, AKnobAtRestIsNoMovement)
{
    SushiDSP::KnobTracker knob;
    static_cast<void>(knob.take(0.5f));

    EXPECT_FALSE(knob.take(0.5f));
}

TEST(Small_KnobTracker, SmallStepsAddUpToAMovement)
{
    SushiDSP::KnobTracker knob;
    static_cast<void>(knob.take(0.5f));

    EXPECT_FALSE(knob.take(0.50006f));
    EXPECT_TRUE(knob.take(0.50012f));
}
