/**************************************************************************/
/* temp_fixture_path.hpp                                                  */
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
 * @file temp_fixture_path.hpp
 * @brief Names the files a test writes in the test temporary folder.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <string>

#include <gtest/gtest.h>

namespace TestSupport
{
    /// @brief Names a fixture file after the running case, so two cases ctest schedules in
    /// parallel never write the same path.
    /// @param name The file's name inside the test temporary directory.
    /// @return The full path, with the running case's name prefixed. A parameterised case's name
    /// holds a '/' before its row, which would name a folder that does not exist, so each '/'
    /// reads as '_'.
    inline std::string temp_fixture_path(const std::string& name)
    {
        const ::testing::TestInfo* info = ::testing::UnitTest::GetInstance()->current_test_info();
        std::string prefix = info != nullptr ? std::string(info->name()) + "_" : "";
        std::replace(prefix.begin(), prefix.end(), '/', '_');
        return std::string(::testing::TempDir()) + "sushidsp_" + prefix + name;
    }
} // namespace TestSupport
