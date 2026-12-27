/**************************************************************************/
/* test_output.cpp                                                        */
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
 * @file test_output.cpp
 * @brief Compares the Rektifier node with its golden files.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/rektifier/rektifier.hpp>

#include "support/amplifier_goldens.hpp"

/// @brief Holds one golden file of the Dual Rektifier.
class Medium_DualRektifierGolden : public ::testing::TestWithParam<TestSupport::GoldenPanel>
{
};

TEST_P(Medium_DualRektifierGolden, ThePanelMatchesItsFile)
{
    EXPECT_LE(TestSupport::golden_residual_db(SushiDSP::dual_rektifier_descriptor(),
                                              SUSHIDSP_GOLDEN_DIR, GetParam()),
              TestSupport::K_GOLDEN_RESIDUAL_BOUND_DB);
}

INSTANTIATE_TEST_SUITE_P(
    Files, Medium_DualRektifierGolden,
    ::testing::Values(
        TestSupport::GoldenPanel{"dual_rektifier_clean_48k", 48000.0, {{"channel", 0.0f}}},
        TestSupport::GoldenPanel{"dual_rektifier_vintage_48k", 48000.0, {{"channel", 1.0f}}},
        TestSupport::GoldenPanel{"dual_rektifier_modern_48k", 48000.0, {}},
        TestSupport::GoldenPanel{"dual_rektifier_modern_96k", 96000.0, {}}),
    TestSupport::golden_name);

/// @brief Holds one golden file of the Triple Rektifier.
class Medium_TripleRektifierGolden : public ::testing::TestWithParam<TestSupport::GoldenPanel>
{
};

TEST_P(Medium_TripleRektifierGolden, ThePanelMatchesItsFile)
{
    EXPECT_LE(TestSupport::golden_residual_db(SushiDSP::triple_rektifier_descriptor(),
                                              SUSHIDSP_GOLDEN_DIR, GetParam()),
              TestSupport::K_GOLDEN_RESIDUAL_BOUND_DB);
}

INSTANTIATE_TEST_SUITE_P(Files, Medium_TripleRektifierGolden,
                         ::testing::Values(TestSupport::GoldenPanel{
                             "triple_rektifier_modern_48k", 48000.0, {}}),
                         TestSupport::golden_name);
