/**************************************************************************/
/* test_project_format.cpp                                                */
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
 * @file test_project_format.cpp
 * @brief Tests how an older project document is brought up to date.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>
#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "project_format.hpp"

TEST(Small_ProjectFormat, TheLoopOfVersionOneBecomesALoopedSpan)
{
    const nlohmann::json document = {{"loop", {{"begin_frames", 480}, {"end_frames", 960}}}};

    const nlohmann::json upgraded = upgraded_project(document);

    EXPECT_FALSE(upgraded.contains("loop"));
    EXPECT_EQ(upgraded.at("span").at("begin_frame"), 480);
    EXPECT_EQ(upgraded.at("span").at("end_frame"), 960);
    EXPECT_EQ(upgraded.at("span").at("looped"), true);
    EXPECT_EQ(upgraded.at("format_version"), K_PROJECT_FORMAT_VERSION);
}

TEST(Small_ProjectFormat, ADocumentWithoutALoopGetsNoSpan)
{
    EXPECT_FALSE(upgraded_project({{"format_version", 1}}).contains("span"));
}

TEST(Small_ProjectFormat, ADocumentOfVersionTwoChangesOnlyItsNumber)
{
    const nlohmann::json upgraded =
        upgraded_project({{"format_version", 2}, {"span", {{"begin_frame", 1}}}});

    EXPECT_EQ(upgraded, (nlohmann::json{{"format_version", K_PROJECT_FORMAT_VERSION},
                                        {"span", {{"begin_frame", 1}}}}));
}

TEST(Small_ProjectFormat, ATrackVersionThreeSwitchedOffHasItsRigOffAndIsMuted)
{
    const nlohmann::json strip = {{"rig_bypassed", false},
                                  {"muted", false},
                                  {"soloed", true},
                                  {"switched_off", true}};
    const nlohmann::json row = {{"index", 0}, {"strip", strip}};

    const nlohmann::json upgraded = upgraded_project(
        {{"format_version", 3}, {"track_rigs", nlohmann::json::array({row})}});

    EXPECT_EQ(upgraded.at("track_rigs").at(0).at("strip"),
              (nlohmann::json{{"rig_bypassed", true}, {"muted", true}, {"soloed", false}}));
}

TEST(Small_ProjectFormat, ATrackVersionThreeLeftOnKeepsItsSwitches)
{
    const nlohmann::json strip = {{"rig_bypassed", false},
                                  {"muted", false},
                                  {"soloed", true},
                                  {"switched_off", false}};
    const nlohmann::json row = {{"index", 0}, {"strip", strip}};

    const nlohmann::json upgraded = upgraded_project(
        {{"format_version", 3}, {"track_rigs", nlohmann::json::array({row})}});

    EXPECT_EQ(upgraded.at("track_rigs").at(0).at("strip"),
              (nlohmann::json{{"rig_bypassed", false}, {"muted", false}, {"soloed", true}}));
}

TEST(Small_ProjectFormat, ADocumentOfTheCurrentVersionStaysAsItIs)
{
    const nlohmann::json document = {{"format_version", K_PROJECT_FORMAT_VERSION},
                                     {"span", {{"begin_frame", 1}}}};

    EXPECT_EQ(upgraded_project(document), document);
}

TEST(Small_ProjectFormat, ANewerVersionIsRefusedAndBothVersionsAreNamed)
{
    std::string refusal;
    try
    {
        upgraded_project({{"format_version", 90}});
    }
    catch (const std::runtime_error& problem)
    {
        refusal = problem.what();
    }

    EXPECT_NE(refusal.find("90"), std::string::npos);
    EXPECT_NE(refusal.find(std::to_string(K_PROJECT_FORMAT_VERSION)), std::string::npos);
}
