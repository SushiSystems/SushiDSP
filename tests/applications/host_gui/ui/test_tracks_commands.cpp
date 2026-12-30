/**************************************************************************/
/* test_tracks_commands.cpp                                               */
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
 * @file test_tracks_commands.cpp
 * @brief Tests what each command does to the session.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/tracks_commands.hpp"

namespace
{
    using ui::Command;

    /// @brief Holds the state of a page whose windows and messages are on the screen.
    class Medium_TracksCommands : public TestSupport::TracksPage
    {
        protected:
            /// @brief Carries a command out and shows what came of it.
            void ask(Command command)
            {
                ui::carry_out(command, desks(), state_);
                screen_.show();
            }

            ui::TracksState state_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    project_files_.draw(project_, notice_);
                    notice_.draw(canvas, {720.0f, 80.0f}, 900.0f);
                }};
    };
} // namespace

TEST_F(Medium_TracksCommands, SplitCutsAtThePlayheadAndUndoJoinsAgain)
{
    place(0, "riff", 0, 9600);
    session_.timeline().transport().seek(4800);

    ask(Command::Split);
    const std::size_t cut = clips_on(0).size();
    ask(Command::Undo);

    EXPECT_EQ(cut, 2u);
    EXPECT_EQ(clips_on(0).size(), 1u);
}

TEST_F(Medium_TracksCommands, RedoTakesTheUndoneEditBack)
{
    state_.editor.select({place(0, "riff", 0, 9600)});
    ask(Command::Remove);
    ask(Command::Undo);
    const std::size_t undone = clips_on(0).size();

    ask(Command::Redo);

    EXPECT_EQ(undone, 1u);
    EXPECT_TRUE(clips_on(0).empty());
}

TEST_F(Medium_TracksCommands, PasteGoesToTheSelectedTrackAtThePlayhead)
{
    state_.editor.select({place(0, "riff", 0, 9600)});
    ask(Command::Copy);
    session_.select(1);
    session_.timeline().transport().seek(24000);

    ask(Command::Paste);

    ASSERT_EQ(clips_on(1).size(), 1u);
    EXPECT_EQ(clips_on(1)[0].start_frame, 24000u);
}

TEST_F(Medium_TracksCommands, LoopRepeatsTheSelectedClips)
{
    state_.editor.select({place(0, "riff", 4800, 9600)});

    ask(Command::Loop);

    EXPECT_EQ(session_.timeline().transport().loop_begin_frames(), 4800u);
    EXPECT_EQ(session_.timeline().transport().loop_end_frames(), 14400u);
}

TEST_F(Medium_TracksCommands, ZoomingInHoldsThePlayheadStill)
{
    session_.timeline().transport().seek(96000);
    const float before = state_.look.scale.x_of(96000);

    ask(Command::ZoomIn);

    EXPECT_GT(state_.look.scale.pixels_per_frame(), 0.002);
    EXPECT_NEAR(state_.look.scale.x_of(96000), before, 0.01f);
}

TEST_F(Medium_TracksCommands, ShowAllFitsTheWholeSong)
{
    place(0, "late", 48000u * 60u, 4800);

    ask(Command::ShowAll);

    EXPECT_EQ(state_.look.scale.scroll_frames(), 0u);
    EXPECT_LT(state_.look.scale.x_of(48000u * 60u + 4800u), state_.lanes_width);
}

TEST_F(Medium_TracksCommands, SavingAProjectWithoutAFileAsksForOne)
{
    ask(Command::Save);

    EXPECT_TRUE(screen_.shows("Save the project"));
}

TEST_F(Medium_TracksCommands, ImportAsksForAnAudioFile)
{
    ask(Command::Import);

    EXPECT_TRUE(state_.import.is_open());
}

TEST_F(Medium_TracksCommands, ARefusedTakeIsSaidOnTheScreen)
{
    controls_.take_name()[0] = '\0';

    ask(Command::Record);

    EXPECT_TRUE(screen_.shows("a take needs a name"));
}

TEST_F(Medium_TracksCommands, ATrackWithoutClipsIsRemovedWithoutAQuestion)
{
    session_.select(1);

    ask(Command::RemoveTrack);

    EXPECT_EQ(session_.track_count(), 1u);
    EXPECT_FALSE(state_.removal.has_value());
}

TEST_F(Medium_TracksCommands, ATrackWithClipsIsAskedAboutFirst)
{
    place(1, "riff", 0, 9600);
    session_.select(1);

    ask(Command::RemoveTrack);

    EXPECT_EQ(session_.track_count(), 2u);
    EXPECT_EQ(state_.removal, std::optional<std::size_t>(1));
}

TEST_F(Medium_TracksCommands, CutClipsArePutDownAtAFrame)
{
    state_.editor.select({place(0, "riff", 0, 9600)});
    ask(Command::Cut);
    const std::size_t left = clips_on(0).size();
    session_.select(1);

    ui::carry_out(Command::Paste, desks(), state_, 36000u);

    EXPECT_EQ(left, 0u);
    ASSERT_EQ(clips_on(1).size(), 1u);
    EXPECT_EQ(clips_on(1)[0].start_frame, 36000u);
}

TEST_F(Medium_TracksCommands, SelectAllTakesTheClipsOfEveryLane)
{
    const std::uint64_t first = place(0, "riff", 0, 9600);
    const std::uint64_t second = place(1, "solo", 0, 9600);

    ask(Command::SelectAll);

    EXPECT_EQ(state_.editor.selection(), (ClipSelection{first, second}));
}

TEST_F(Medium_TracksCommands, TheStripsSwitchesWorkOnTheSelectedTrack)
{
    session_.select(1);

    ask(Command::Mute);
    ask(Command::Solo);
    ask(Command::RigSwitch);

    EXPECT_TRUE(session_.strip(1).muted && session_.strip(1).soloed);
    EXPECT_TRUE(session_.strip(1).rig_bypassed);
    EXPECT_FALSE(session_.strip(0).muted);
}

TEST_F(Medium_TracksCommands, FreezingATrackWithoutClipsSaysWhyNot)
{
    ask(Command::Freeze);

    EXPECT_TRUE(screen_.shows("This track holds no clip to freeze."));
}

TEST_F(Medium_TracksCommands, OpeningTheRigTurnsToTheGear)
{
    ask(Command::OpenRig);

    EXPECT_EQ(page_, ui::Page::Gear);
}

TEST_F(Medium_TracksCommands, ASwitchReadsAsItStands)
{
    const bool snapped = ui::state_of(Command::Snap, desks(), state_).is_on;

    ask(Command::Snap);

    EXPECT_TRUE(snapped);
    EXPECT_FALSE(ui::state_of(Command::Snap, desks(), state_).is_on);
}

TEST_F(Medium_TracksCommands, WhatWouldDoNothingIsNotOffered)
{
    session_.remove_track(1, false, error_);

    for (const Command command :
         {Command::Undo, Command::Paste, Command::Remove, Command::Punch, Command::RemoveTrack})
    {
        EXPECT_FALSE(ui::state_of(command, desks(), state_).is_available)
            << ui::name_of(command);
    }
}
