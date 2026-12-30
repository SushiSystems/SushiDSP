/**************************************************************************/
/* test_workspace.cpp                                                     */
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
 * @file test_workspace.cpp
 * @brief Checks the way from the first start to a playing rig and back to it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/in_memory_audio_device.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "audio_engine.hpp"
#include "host_folders.hpp"
#include "session.hpp"
#include "ui/workspace.hpp"

namespace
{
    /// @brief Points at the button of the top bar that changes the look.
    constexpr ui::Vec2 K_LOOK_BUTTON{1358.0f, 26.0f};

    /// @brief Names folders that do not exist, so that nothing on the disk is read.
    HostFolders no_folders()
    {
        HostFolders folders;
        folders.responses = "no such folder/ir";
        folders.cabinet = "no such folder/ir/none.wav";
        folders.hrtf = "no such folder/none.sofa";
        folders.fonts = "no such folder/fonts";
        folders.presets = "no such folder/presets";
        folders.rooms = "no such folder/rooms";
        folders.imports = "no such folder/imports";
        folders.takes = "no such folder/takes";
        folders.projects = "no such folder/projects";
        folders.frozen = "no such folder/frozen";
        folders.recovery = "recovery.sdproject";
        folders.settings = "settings.json";
        return folders;
    }

    /// @brief Opens a device in memory with two inputs and two outputs.
    std::unique_ptr<SushiDSP::AudioDevice> open_in_memory(const DeviceChoice&)
    {
        SushiDSP::DeviceFormat format;
        format.sample_rate = 48000.0;
        format.block_size = 64;
        format.input_channels = 2;
        format.output_channels = 2;
        return std::make_unique<SushiDSP::InMemoryAudioDevice>(format);
    }

    /// @brief Builds a session that reads each take within the call that names it.
    std::unique_ptr<Session> make_session(const SushiDSP::PrepareInfo& info)
    {
        return std::make_unique<Session>(info);
    }

    /// @brief Holds one run of the host: an engine, the workspace over it and its screen.
    struct HostRun
    {
            explicit HostRun(SushiDSP::host::TextFiles& files)
                : workspace(no_folders(), engine, {"First Driver"}, files)
            {
            }

            AudioEngine engine{open_in_memory, make_session};
            ui::Workspace workspace;
            TestSupport::InMemoryScreen screen{
                [this](const ui::Canvas&)
                {
                    workspace.draw(TestSupport::InMemoryScreen::K_SIZE, 1.0f, {});
                },
                TestSupport::InMemoryScreen::K_SIZE, TestSupport::InMemoryScreen::Frame::None};
    };

    /// @brief Holds the files a run leaves for the next one.
    class Medium_Workspace : public ::testing::Test
    {
        protected:
            ~Medium_Workspace() override
            {
                ui::set_theme(ui::ThemeKind::Urushi);
            }

            SushiDSP::host::InMemoryTextFiles files_;
    };
} // namespace

TEST_F(Medium_Workspace, TheFirstStartAsksForAnAudioDevice)
{
    const HostRun run(files_);

    EXPECT_TRUE(run.screen.shows("Connect an audio device to play."));
    EXPECT_TRUE(run.screen.shows("First Driver"));
}

TEST_F(Medium_Workspace, ConnectingADeviceOpensARigWithGearInIt)
{
    HostRun run(files_);

    run.screen.click("Connect");

    ASSERT_NE(run.engine.session(), nullptr);
    EXPECT_NE(run.engine.session()->selected_rig().save_rig_to_json().find("sushidsp.jmc80"),
              std::string::npos);
    EXPECT_TRUE(run.screen.shows("48 kHz, 64 frames"));
}

TEST_F(Medium_Workspace, TheDeviceOfTheLastRunIsConnectedByItself)
{
    {
        HostRun first(files_);
        first.screen.click("Connect");
    }

    const HostRun second(files_);

    EXPECT_EQ(second.engine.connections(), 1u);
}

TEST_F(Medium_Workspace, TheLookOfTheLastRunIsWornAgain)
{
    {
        HostRun first(files_);
        first.screen.click(K_LOOK_BUTTON);
    }

    AudioEngine engine{open_in_memory, make_session};
    const ui::Workspace second(no_folders(), engine, {}, files_);

    EXPECT_EQ(ui::theme(), ui::ThemeKind::Hinoki);
}

TEST_F(Medium_Workspace, GearChosenInTheListReplacesTheAmplifier)
{
    HostRun run(files_);
    run.screen.click("Connect");

    run.screen.double_click(run.screen.place_of("HV-4"));

    EXPECT_NE(run.engine.session()->selected_rig().save_rig_to_json().find("sushidsp.hv4"),
              std::string::npos);
}

TEST_F(Medium_Workspace, ClosingWithoutUnsavedWorkEndsTheProgram)
{
    HostRun run(files_);
    run.screen.click("Connect");

    run.workspace.ask_to_close();
    run.screen.show();

    EXPECT_TRUE(run.workspace.is_finished());
}

TEST_F(Medium_Workspace, ClosingWithUnsavedWorkAsksFirst)
{
    HostRun run(files_);
    run.screen.click("Connect");
    std::string error;
    run.engine.session()->add_track(error);

    run.workspace.ask_to_close();
    run.screen.show();
    const bool ended_at_once = run.workspace.is_finished();
    run.screen.click("Don't save");

    EXPECT_FALSE(ended_at_once);
    EXPECT_TRUE(run.workspace.is_finished());
}

TEST_F(Medium_Workspace, SpaceStartsTheTapeOnThePageOfTheRigToo)
{
    HostRun run(files_);
    run.screen.click("Connect");

    run.screen.press(ImGuiKey_Space);

    EXPECT_NE(run.engine.session()->timeline().transport().state(),
              SushiDSP::TransportState::Stopped);
}

TEST_F(Medium_Workspace, AnEditsKeyWorksOnThePageOfTracksAlone)
{
    HostRun run(files_);
    run.screen.click("Connect");
    ArrangementDesk& clips = run.engine.session()->timeline();
    Arrangement next = clips.arrangement();
    next.lanes.at(0).choices = {{0, 100, 0}};
    clips.commit(next);

    run.screen.hold(ImGuiMod_Ctrl);
    run.screen.press(ImGuiKey_Z);

    EXPECT_TRUE(clips.can_undo());
}

TEST_F(Medium_Workspace, WorkTheLastRunLeftBehindIsOfferedAgain)
{
    std::string error;
    ASSERT_TRUE(files_.write("recovery.sdproject", "{}", error)) << error;
    HostRun run(files_);

    run.screen.click("Connect");

    EXPECT_TRUE(run.screen.shows("Bring it back"));
}
