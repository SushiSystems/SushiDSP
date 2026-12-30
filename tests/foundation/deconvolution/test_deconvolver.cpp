/**************************************************************************/
/* test_deconvolver.cpp                                                   */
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
 * @file test_deconvolver.cpp
 * @brief Tests the division of a recording by its sweep against responses that are known.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/deconvolution/deconvolver.hpp>
#include <SushiDSP/foundation/deconvolution/test_tone.hpp>

#include "known_cabinet.hpp"

namespace
{
    constexpr std::size_t K_TAIL = 12000;

    /// @brief Returns a one-second sweep without the silence round it.
    std::vector<float> short_sweep()
    {
        SushiDSP::SweepDesign design;
        design.seconds = 1.0;
        const SushiDSP::TestTone tone = SushiDSP::make_test_tone(design);
        const auto begin = tone.samples.begin() + static_cast<std::ptrdiff_t>(tone.sweep_begin);
        return {begin, begin + static_cast<std::ptrdiff_t>(tone.sweep_length)};
    }

    /// @brief Returns a sweep with silence behind it.
    std::vector<float> with_tail(std::vector<float> sweep)
    {
        sweep.resize(sweep.size() + K_TAIL, 0.0f);
        return sweep;
    }
} // namespace

TEST(Small_Deconvolver, ASweepDividedByItselfIsOneSample)
{
    const std::vector<float> sweep = short_sweep();
    const std::vector<float> recording = with_tail(sweep);
    const SushiDSP::Deconvolver deconvolver(sweep, recording.size());
    std::vector<float> one_sample(K_TAIL, 0.0f);
    one_sample[0] = 1.0f;

    const std::vector<float> response = deconvolver.respond(recording, K_TAIL);

    // The band the sweep leaves out below 20 Hz rings on both sides, and one side is cut off.
    EXPECT_LT(TestSupport::response_error(response, one_sample).null_db, -45.0);
}

TEST(Small_Deconvolver, AKnownCabinetComesBack)
{
    const std::vector<float> sweep = short_sweep();
    const std::vector<float> recording = TestSupport::through_cabinet(with_tail(sweep));
    const SushiDSP::Deconvolver deconvolver(sweep, recording.size());

    const std::vector<float> response = deconvolver.respond(recording, K_TAIL);

    const TestSupport::ResponseError error =
        TestSupport::response_error(response, TestSupport::cabinet_response(K_TAIL));
    EXPECT_LT(error.null_db, -80.0);
    EXPECT_LT(error.magnitude_db, 0.01);
}
