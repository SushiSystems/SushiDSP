/**************************************************************************/
/* test_master_codec.cpp                                                  */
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
 * @file test_master_codec.cpp
 * @brief Tests what a project keeps of the master strip.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>

#include "master_codec.hpp"

namespace
{
    /// @brief Returns a strip that differs from one at rest in every part.
    MasterSettings worked_strip()
    {
        MasterSettings master = default_master_settings();
        master.equalizer.is_on = true;
        master.equalizer.values.front() = SushiDSP::program_eq_descriptor().parameters[0].max;
        master.limiter.is_on = true;
        master.limiter.values.front() = SushiDSP::fet_limiter_descriptor().parameters[0].max;
        master.level_db = -4.5f;
        master.ceiling_on = false;
        master.ceiling_db = -0.25f;
        return master;
    }
} // namespace

TEST(Small_MasterCodec, AStripIsReadBackAsItWasWritten)
{
    const MasterSettings written = worked_strip();

    const MasterSettings read = master_from_json(master_to_json(written));

    EXPECT_TRUE(read.equalizer.is_on);
    EXPECT_EQ(read.equalizer.values, written.equalizer.values);
    EXPECT_TRUE(read.limiter.is_on);
    EXPECT_EQ(read.limiter.values, written.limiter.values);
    EXPECT_EQ(read.level_db, -4.5f);
    EXPECT_FALSE(read.ceiling_on);
    EXPECT_EQ(read.ceiling_db, -0.25f);
}

TEST(Small_MasterCodec, AMissingKeyKeepsTheValueOfAStripAtRest)
{
    const MasterSettings read = master_from_json({{"level_db", -6.0f}});

    EXPECT_EQ(read.level_db, -6.0f);
    EXPECT_TRUE(read.ceiling_on);
    EXPECT_EQ(read.ceiling_db, -1.0f);
    EXPECT_EQ(read.limiter.values, default_master_settings().limiter.values);
}

TEST(Small_MasterCodec, AControlPastItsRangeIsHeldToIt)
{
    const SushiDSP::ParameterDescriptor& control = SushiDSP::fet_limiter_descriptor().parameters[0];
    nlohmann::json object = master_to_json(default_master_settings());
    object["limiter"]["values"][control.id] = control.max + 100.0f;

    const MasterSettings read = master_from_json(object);

    EXPECT_EQ(read.limiter.values.front(), control.max);
}
