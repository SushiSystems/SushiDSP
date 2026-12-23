/**************************************************************************/
/* test_project_keeper.cpp                                                */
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
 * @file test_project_keeper.cpp
 * @brief Tests what ProjectKeeper remembers and when it writes a copy.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "project_keeper.hpp"
#include "text_files.hpp"

namespace
{
    constexpr const char* K_COPY = "memory/recovery.sdproject";

    /// @brief Holds a keeper whose earlier run ended in order.
    class Small_ProjectKeeper : public ::testing::Test
    {
        protected:
            /// @brief Runs a frame with a project that reads as a text.
            void poll(ProjectKeeper& keeper, double now, const std::string& text)
            {
                keeper.poll(now,
                            [text]
                            {
                                return text;
                            });
            }

            /// @brief Reads the copy, or "" when there is none.
            std::string copy() const
            {
                std::string text;
                std::string missing;
                files_.read(K_COPY, text, missing);
                return text;
            }

            SushiDSP::host::InMemoryTextFiles files_;
    };
} // namespace

TEST_F(Small_ProjectKeeper, AProjectIsUnsavedWhenItDiffersFromItsFile)
{
    ProjectKeeper keeper(K_COPY, files_);

    keeper.settle("song.sdproject", "one");

    EXPECT_EQ(keeper.path(), "song.sdproject");
    EXPECT_FALSE(keeper.is_unsaved("one"));
    EXPECT_TRUE(keeper.is_unsaved("two"));
}

TEST_F(Small_ProjectKeeper, UnsavedWorkIsCopiedAfterAMinute)
{
    ProjectKeeper keeper(K_COPY, files_);
    keeper.settle("", "one");

    poll(keeper, 59.0, "two");
    EXPECT_EQ(copy(), "");
    poll(keeper, 60.0, "two");

    EXPECT_EQ(copy(), "two");
}

TEST_F(Small_ProjectKeeper, AProjectThatStandsInItsFileIsNotCopied)
{
    ProjectKeeper keeper(K_COPY, files_);
    keeper.settle("song.sdproject", "one");

    poll(keeper, 60.0, "one");

    EXPECT_FALSE(files_.exists(K_COPY));
}

TEST_F(Small_ProjectKeeper, SavingDeletesTheCopy)
{
    ProjectKeeper keeper(K_COPY, files_);
    poll(keeper, 60.0, "two");

    keeper.settle("song.sdproject", "two");

    EXPECT_FALSE(files_.exists(K_COPY));
}

TEST_F(Small_ProjectKeeper, AnOrderlyEndDeletesTheCopy)
{
    ProjectKeeper keeper(K_COPY, files_);
    poll(keeper, 60.0, "two");

    keeper.close();

    EXPECT_FALSE(files_.exists(K_COPY));
}

TEST_F(Small_ProjectKeeper, WhatAnEarlierRunLeftStaysUntilItIsDropped)
{
    files_.add(K_COPY, "lost");
    ProjectKeeper keeper(K_COPY, files_);

    poll(keeper, 60.0, "new");
    keeper.settle("", "new");
    keeper.close();

    EXPECT_EQ(keeper.left_behind(), "lost");
    EXPECT_EQ(copy(), "lost");
}

TEST_F(Small_ProjectKeeper, DroppingWhatWasLeftDeletesItAndCopiesAgain)
{
    files_.add(K_COPY, "lost");
    ProjectKeeper keeper(K_COPY, files_);

    keeper.drop_left_behind();
    EXPECT_FALSE(files_.exists(K_COPY));
    poll(keeper, 60.0, "new");

    EXPECT_EQ(keeper.left_behind(), "");
    EXPECT_EQ(copy(), "new");
}

TEST_F(Small_ProjectKeeper, AProjectThatCannotBeWrittenOutIsTriedAgain)
{
    ProjectKeeper keeper(K_COPY, files_);
    keeper.poll(60.0,
                []() -> std::string
                {
                    throw std::runtime_error("the project is being edited");
                });

    poll(keeper, 120.0, "two");

    EXPECT_EQ(copy(), "two");
}
