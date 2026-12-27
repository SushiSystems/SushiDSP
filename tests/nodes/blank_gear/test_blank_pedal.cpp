/**************************************************************************/
/* test_blank_pedal.cpp                                                   */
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
 * @file test_blank_pedal.cpp
 * @brief Tests the pedal a person writes from nothing.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>

#include "scaled_sine.hpp"
#include "support/in_memory_program.hpp"

TEST(Small_BlankPedal, WithoutAProgramItIsAWire)
{
    SushiDSP::BlankPedal pedal;

    EXPECT_EQ(TestSupport::played_sine(pedal), TestSupport::scaled_sine(1.0f));
}

TEST(Small_BlankPedal, ItRunsItsProgram)
{
    SushiDSP::BlankPedal pedal;
    pedal.modify({{}, {{"pedal", TestSupport::scaling_program(2.0f)}}});

    EXPECT_EQ(TestSupport::played_sine(pedal), TestSupport::scaled_sine(2.0f));
}
