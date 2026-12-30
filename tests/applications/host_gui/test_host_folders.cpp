/**************************************************************************/
/* test_host_folders.cpp                                                  */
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
 * @file test_host_folders.cpp
 * @brief Checks where the host looks for its own files.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "host_folders.hpp"

TEST(Small_HostFolders, TheFoldersStandBesideAnExecutableNamedWithBackslashes)
{
    const HostFolders folders = host_folders("C:\\host\\sushidsp_host_gui.exe");
    EXPECT_EQ(folders.fonts, "C:\\host\\assets/fonts");
    EXPECT_EQ(folders.presets, "C:\\host\\presets");
}

TEST(Small_HostFolders, TheFoldersStandBesideAnExecutableNamedWithSlashes)
{
    EXPECT_EQ(host_folders("/opt/host/sushidsp_host_gui").cabinet,
              "/opt/host/assets/ir/default_4x12.wav");
}

TEST(Small_HostFolders, ANameWithoutAPathMeansTheWorkingDirectory)
{
    EXPECT_EQ(host_folders("sushidsp_host_gui").imports, "cache/imported_audio");
}

TEST(Small_HostFolders, AMissingNameMeansTheWorkingDirectory)
{
    EXPECT_EQ(host_folders(nullptr).responses, "assets/ir");
}

TEST(Small_HostFolders, WhatTheHostRemembersStandsBesideTheExecutable)
{
    EXPECT_EQ(host_folders("/opt/host/sushidsp_host_gui").settings, "/opt/host/settings.json");
}

TEST(Small_HostFolders, WhatTheRecorderWritesStandsBesideTheExecutable)
{
    const HostFolders folders = host_folders("/opt/host/sushidsp_host_gui");

    EXPECT_EQ(folders.takes, "/opt/host/takes");
    EXPECT_EQ(folders.projects, "/opt/host/projects");
    EXPECT_EQ(folders.frozen, "/opt/host/cache/frozen_tracks");
    EXPECT_EQ(folders.recovery, "/opt/host/recovery.sdproject");
}

TEST(Small_HostFolders, TheSavedRoomsStandBesideTheExecutable)
{
    EXPECT_EQ(host_folders("/opt/host/sushidsp_host_gui").rooms, "/opt/host/rooms");
}

TEST(Small_HostFolders, WhatPeopleBakeStandsBesideTheExecutable)
{
    EXPECT_EQ(host_folders("/opt/host/sushidsp_host_gui").addons, "/opt/host/addons");
}
