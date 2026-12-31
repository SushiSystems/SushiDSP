/**************************************************************************/
/* test_package_file.cpp                                                  */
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
 * @file test_package_file.cpp
 * @brief Tests the .sushidsp file against what people and strangers put into it.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>
#include <SushiDSP/session/gear_package/package_file.hpp>

namespace
{
    using SushiDSP::GearPackage;
    using SushiDSP::PackageStatus;

    /// @brief Returns a cabinet of one response with its sound.
    SushiDSP::PackagedCabinet cabinet()
    {
        const std::vector<float> samples{1.0f, -0.5f, 0.25f};
        SushiDSP::PackagedCabinet packaged;
        packaged.design = SushiDSP::cabinet_of("cone.wav");
        packaged.design.name = "Old cone";
        packaged.design.responses[0].hash = SushiDSP::response_hash(samples);
        packaged.sounds[packaged.design.responses[0].hash] = {44100.0, samples};
        return packaged;
    }

    /// @brief Returns the cabinet's file as a document to spoil.
    nlohmann::json cabinet_document()
    {
        return nlohmann::json::parse(SushiDSP::package_to_bytes(cabinet()));
    }

    /// @brief Returns a computed 1x12 whose speaker plays the one sound of cabinet().
    SushiDSP::PackagedCabinet computed_cabinet()
    {
        SushiDSP::PackagedCabinet packaged = cabinet();
        const std::string hash = packaged.design.responses[0].hash;
        packaged.design = SushiDSP::computed_cabinet(SushiDSP::CabinetLayout::OneByTwelve);
        packaged.design.build->speakers[0].file = "cone.wav";
        packaged.design.build->speakers[0].hash = hash;
        return packaged;
    }

    /// @brief Returns a computed cabinet's file without the sound its speaker plays.
    std::string without_speaker_sound()
    {
        nlohmann::json document =
            nlohmann::json::parse(SushiDSP::package_to_bytes(computed_cabinet()));
        document["sounds"] = nlohmann::json::object();
        return document.dump();
    }

    /// @brief Returns the cabinet's file as the first version of the format wrote it.
    std::string first_version()
    {
        nlohmann::json document = cabinet_document();
        document["format_version"] = 1;
        return document.dump();
    }

    /// @brief Returns what a reader says to some bytes.
    PackageStatus status_of(const std::string& bytes)
    {
        GearPackage package;
        return SushiDSP::package_from_bytes(bytes, package);
    }

    /// @brief One file that is refused.
    struct Refused
    {
            const char* name;     ///< The name a failure is reported under.
            std::string bytes;    ///< The file.
            PackageStatus status; ///< Why it is refused.
    };

    class Small_RefusedPackage : public ::testing::TestWithParam<Refused>
    {
    };

    /// @brief Returns the cabinet's file with another sound under the same hash.
    std::string forged_sound()
    {
        nlohmann::json document = cabinet_document();
        for (auto& [hash, sound] : document["sounds"].items())
        {
            sound["samples"] = "AAAAAA==";
        }
        return document.dump();
    }

    /// @brief Returns the cabinet's file without its sounds.
    std::string without_sounds()
    {
        nlohmann::json document = cabinet_document();
        document.erase("sounds");
        return document.dump();
    }
} // namespace

TEST(Small_PackageFile, AGearReadsBackAsItWasWritten)
{
    SushiDSP::GearDesign design;
    design.name = "Mine";
    design.base = "sushidsp.jmc80";
    design.parts = {{"v1a.tube", 1.0f}};
    GearPackage package;

    ASSERT_EQ(SushiDSP::package_from_bytes(SushiDSP::package_to_bytes(design), package),
              PackageStatus::Read);
    EXPECT_EQ(std::get<SushiDSP::GearDesign>(package), design);
}

TEST(Small_PackageFile, ACabinetBringsItsSounds)
{
    GearPackage package;

    ASSERT_EQ(SushiDSP::package_from_bytes(SushiDSP::package_to_bytes(cabinet()), package),
              PackageStatus::Read);
    const auto& read = std::get<SushiDSP::PackagedCabinet>(package);
    EXPECT_EQ(read.design, cabinet().design);
    EXPECT_EQ(read.sounds.begin()->second.samples, cabinet().sounds.begin()->second.samples);
    EXPECT_EQ(read.sounds.begin()->second.sample_rate, 44100.0);
}

TEST_P(Small_RefusedPackage, TheReaderSaysWhy)
{
    EXPECT_EQ(status_of(GetParam().bytes), GetParam().status);
}

INSTANTIATE_TEST_SUITE_P(
    Files, Small_RefusedPackage,
    ::testing::Values(
        Refused{"Empty", "", PackageStatus::NotAPackage},
        Refused{"Noise", "RIFF....WAVE", PackageStatus::NotAPackage},
        Refused{"List", "[1, 2]", PackageStatus::NotAPackage},
        Refused{"NoVersion", R"({"kind": "gear"})", PackageStatus::NotAPackage},
        Refused{"WordForVersion", R"({"format_version": "1"})", PackageStatus::NotAPackage},
        Refused{"Newer", R"({"format_version": 3, "kind": "gear"})", PackageStatus::NewerFormat},
        Refused{"NoKind", R"({"format_version": 1})", PackageStatus::UnknownKind},
        Refused{"OtherKind", R"({"format_version": 1, "kind": "room"})",
                PackageStatus::UnknownKind},
        Refused{"GearWithoutAProduct", R"({"format_version": 1, "kind": "gear", "gear": {}})",
                PackageStatus::Incomplete},
        Refused{"GearThatIsANumber", R"({"format_version": 1, "kind": "gear", "gear": 5})",
                PackageStatus::Incomplete},
        Refused{"ForgedSound", forged_sound(), PackageStatus::Incomplete},
        Refused{"NoSounds", without_sounds(), PackageStatus::Incomplete},
        Refused{"NoSpeakerSound", without_speaker_sound(), PackageStatus::Incomplete}),
    [](const ::testing::TestParamInfo<Refused>& row)
    {
        return std::string(row.param.name);
    });

TEST(Small_PackageFile, ARefusedFileLeavesThePackageAlone)
{
    SushiDSP::GearDesign design;
    design.base = "kept";
    GearPackage package = design;

    EXPECT_NE(SushiDSP::package_from_bytes("{", package), PackageStatus::Read);
    EXPECT_EQ(std::get<SushiDSP::GearDesign>(package).base, "kept");
}

TEST(Small_PackageFile, AComputedCabinetBringsItsBoxAndItsSpeakersSound)
{
    GearPackage package;

    ASSERT_EQ(SushiDSP::package_from_bytes(SushiDSP::package_to_bytes(computed_cabinet()), package),
              PackageStatus::Read);
    const auto& read = std::get<SushiDSP::PackagedCabinet>(package);
    EXPECT_EQ(read.design, computed_cabinet().design);
    EXPECT_EQ(read.sounds.size(), 1u);
}

TEST(Small_PackageFile, ACabinetOfTheFirstVersionIsRead)
{
    EXPECT_EQ(status_of(first_version()), PackageStatus::Read);
}
