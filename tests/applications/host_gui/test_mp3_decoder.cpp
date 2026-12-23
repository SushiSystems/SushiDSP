/**************************************************************************/
/* test_mp3_decoder.cpp                                                   */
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
 * @file test_mp3_decoder.cpp
 * @brief Checks that a file no MPEG audio is in is refused.
 * @author Mustafa Garip & Sushi Systems
 */

#include <fstream>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/remove_at_exit.hpp"
#include "mp3_decoder.hpp"

TEST(Medium_Mp3Decoder, AFileThatIsNotThereIsRefused)
{
    EXPECT_THROW(SushiDSP::host::decode_mp3(::testing::TempDir() + "sushidsp_none.mp3"),
                 std::runtime_error);
}

TEST(Medium_Mp3Decoder, AFileWithoutAFrameIsRefused)
{
    const std::string path = ::testing::TempDir() + "sushidsp_mp3_decoder_text.mp3";
    const TestSupport::RemoveAtExit guard(path);
    std::ofstream(path, std::ios::binary) << "this is a line of text and no audio";

    EXPECT_THROW(SushiDSP::host::decode_mp3(path), std::runtime_error);
}
