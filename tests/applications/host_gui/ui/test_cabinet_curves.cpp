/**************************************************************************/
/* test_cabinet_curves.cpp                                                */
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
 * @file test_cabinet_curves.cpp
 * @brief Tests when the curves of a cabinet are computed and how they are told apart.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/cabinet_curves.hpp"

namespace
{
    /// @brief Gives every recipe one flat response and counts how often it was asked.
    class CountingSound final : public CabinetSound
    {
        public:
            SushiDSP::Ir render_design(const SushiDSP::CabinetDesign&) override
            {
                ++asked;
                SushiDSP::Ir response;
                response.samples = {1.0f};
                response.sample_rate = 48000.0;
                return response;
            }

            int asked = 0; ///< How often a sound was computed.
    };

    /// @brief Holds the curves of a cabinet with two responses on a screen.
    class Small_CabinetCurves : public ::testing::Test
    {
        protected:
            Small_CabinetCurves()
            {
                design_.responses.resize(2);
                screen_.show();
            }

            CountingSound sound_;
            SushiDSP::CabinetDesign design_;
            ui::CabinetCurves curves_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    curves_.draw(canvas, {0.0f, 0.0f, 600.0f, 200.0f}, sound_, design_);
                }};
    };
} // namespace

TEST_F(Small_CabinetCurves, NothingIsComputedAgainWhileTheRecipeStands)
{
    const int before = sound_.asked;

    screen_.show();

    EXPECT_EQ(sound_.asked, before);
}

TEST_F(Small_CabinetCurves, AChangedRecipeIsComputedOnceForTheWholeAndEveryResponse)
{
    const int before = sound_.asked;
    design_.responses[0].level_db = -6.0f;

    screen_.show();

    EXPECT_EQ(sound_.asked, before + 3);
}

TEST_F(Small_CabinetCurves, AMutedResponseHasNoCurve)
{
    const int before = sound_.asked;
    design_.responses[0].muted = true;

    screen_.show();

    EXPECT_EQ(sound_.asked, before + 2);
}
