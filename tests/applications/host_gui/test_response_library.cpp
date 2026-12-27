/**************************************************************************/
/* test_response_library.cpp                                              */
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
 * @file test_response_library.cpp
 * @brief Checks which file a response is read from when files have moved.
 * @author Mustafa Garip
 */

#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "response_library.hpp"

namespace
{
    /// @brief Holds a library over files in memory.
    class Small_ResponseLibrary : public ::testing::Test
    {
        protected:
            Small_ResponseLibrary()
            {
                library_.set_folder("library");
            }

            /// @brief Adds a file with one short sound.
            void add(const std::string& path, float level)
            {
                files_.add(path, 48000.0, {std::vector<float>{level, 0.25f}});
            }

            /// @brief Returns a response made from a file while that file held a level.
            SushiDSP::CabinetResponse made_from(const std::string& path, float level)
            {
                add("elsewhere/original.wav", level);
                SushiDSP::CabinetResponse response = SushiDSP::cabinet_of(path).responses[0];
                response.hash = library_.read("elsewhere/original.wav", 48000.0).hash;
                return response;
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            ResponseLibrary library_{files_};
    };
} // namespace

TEST_F(Small_ResponseLibrary, TheFileItNamesComesFirst)
{
    const SushiDSP::CabinetResponse response = made_from("mine/one.wav", 0.5f);
    add("mine/one.wav", 0.5f);
    add("library/one.wav", 0.5f);

    EXPECT_EQ(library_.find(response), "mine/one.wav");
}

TEST_F(Small_ResponseLibrary, AMovedFileIsFoundByWhatItHolds)
{
    const SushiDSP::CabinetResponse response = made_from("mine/one.wav", 0.5f);
    add("library/renamed.wav", 0.5f);
    add("library/one.wav", 0.9f);

    EXPECT_EQ(library_.find(response), "library/renamed.wav");
}

TEST_F(Small_ResponseLibrary, AFileThatChangedIsUsedWhenNothingElseMatches)
{
    const SushiDSP::CabinetResponse response = made_from("mine/one.wav", 0.5f);
    add("mine/one.wav", 0.9f);

    EXPECT_EQ(library_.find(response), "mine/one.wav");
}

TEST_F(Small_ResponseLibrary, AFileThatIsNowhereIsNotFound)
{
    EXPECT_EQ(library_.find(SushiDSP::cabinet_of("mine/none.wav").responses[0]), "");
}

TEST_F(Small_ResponseLibrary, TheChannelsOfAFileAreAveraged)
{
    files_.add("mine/wide.wav", 48000.0, {{1.0f, 0.5f}, {0.0f, 0.5f}});
    files_.add("mine/narrow.wav", 48000.0, {{0.5f, 0.5f}});

    EXPECT_EQ(library_.read("mine/wide.wav", 48000.0).samples,
              library_.read("mine/narrow.wav", 48000.0).samples);
}

TEST_F(Small_ResponseLibrary, AFileThatCannotBeReadIsAnError)
{
    EXPECT_THROW(library_.read("mine/none.wav", 48000.0), std::runtime_error);
}
