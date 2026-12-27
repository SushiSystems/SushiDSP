/**************************************************************************/
/* amplifier_profile.hpp                                                  */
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
 * @file amplifier_profile.hpp
 * @brief Checks the zones and counters a multi-channel amplifier records.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/README.md
 */

#pragma once

#include <cstdint>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/benchmark_harness/profiled_node.hpp>

namespace TestSupport
{
    /// @brief Runs a node for four recorded blocks and expects each zone once per block, a clamp
    /// reading per block and solves in every block; skips in a build that records nothing.
    /// @tparam Node A default-constructible AudioNode.
    /// @tparam Regions A type with the five zone names.
    template <typename Node, typename Regions> void expect_a_zone_per_region_and_block()
    {
        constexpr std::uint32_t K_WARMUP = 2;
        constexpr std::uint32_t K_ACTIVE = 4;
        const SushiDSP::profile::ProfiledRun run =
            SushiDSP::bench::profile_node<Node>(K_WARMUP, K_ACTIVE);
        if (!run.start.started())
        {
            GTEST_SKIP() << "this build records nothing";
        }
        for (const char* const zone :
             {Regions::K_INPUT_ZONE, Regions::K_UPSAMPLE_ZONE, Regions::K_LOOP_ZONE,
              Regions::K_DOWNSAMPLE_ZONE, Regions::K_CLAMP_ZONE})
        {
            EXPECT_EQ(run.record.zone_calls(zone), K_ACTIVE) << zone;
        }
        const auto* const clamped = run.record.find("counter:output.clamped");
        ASSERT_NE(clamped, nullptr);
        EXPECT_EQ(clamped->samples.size(), K_ACTIVE);
        const auto* const solves = run.record.find("counter:newton.solves");
        ASSERT_NE(solves, nullptr);
        for (const double count : solves->samples)
        {
            EXPECT_GT(count, 0.0);
        }
    }
} // namespace TestSupport
