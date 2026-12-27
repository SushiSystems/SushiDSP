/**************************************************************************/
/* test_package_shelf.cpp                                                 */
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
 * @file test_package_shelf.cpp
 * @brief Tests the folder baked gear is kept in.
 * @author Mustafa Garip
 */

#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "package_shelf.hpp"
#include "text_files.hpp"
#include "ui/directory_listing.hpp"

namespace
{
    /// @brief Returns gear with a name and a maker.
    SushiDSP::GearDesign gear(const std::string& name, const std::string& author)
    {
        SushiDSP::GearDesign design;
        design.name = name;
        design.author = author;
        design.base = "sushidsp.jmc80";
        return design;
    }

    /// @brief Holds a shelf over a folder with two packages, a broken one and a text.
    class Small_PackageShelf : public ::testing::Test
    {
        protected:
            Small_PackageShelf() : shelf_(filled())
            {
            }

            /// @brief Fills the folder before the shelf reads it.
            PackageShelf filled()
            {
                files_.add("addons/z.sushidsp", SushiDSP::package_to_bytes(gear("Alpha", "Me")));
                files_.add("addons/a.sushidsp", SushiDSP::package_to_bytes(gear("Beta", "You")));
                files_.add("addons/broken.sushidsp", "no package");
                source_.add_directory("addons", {{"z.sushidsp", false},
                                                 {"a.sushidsp", false},
                                                 {"broken.sushidsp", false},
                                                 {"notes.txt", false}});
                return PackageShelf("addons", files_, source_);
            }

            SushiDSP::host::InMemoryTextFiles files_;
            ui::InMemoryDirectorySource source_;
            PackageShelf shelf_;
            std::string reason_;
    };
} // namespace

TEST_F(Small_PackageShelf, ThePackagesOfTheFolderAreListedByTheirNames)
{
    ASSERT_EQ(shelf_.packages().size(), 2u);
    EXPECT_EQ(shelf_.packages()[0].name, "Alpha");
    EXPECT_EQ(shelf_.packages()[0].author, "Me");
    EXPECT_EQ(shelf_.packages()[0].base, "sushidsp.jmc80");
    EXPECT_EQ(shelf_.packages()[1].name, "Beta");
}

TEST_F(Small_PackageShelf, APackageIsKeptUnderItsNameAndItsMaker)
{
    ASSERT_TRUE(shelf_.put(gear("My lead", "Me"), reason_)) << reason_;

    const auto kept = shelf_.open("addons/My lead (Me).sushidsp", reason_);
    ASSERT_TRUE(kept.has_value()) << reason_;
    EXPECT_EQ(std::get<SushiDSP::GearDesign>(*kept), gear("My lead", "Me"));
}

TEST_F(Small_PackageShelf, GearWithoutANameIsNotKept)
{
    EXPECT_FALSE(shelf_.put(gear("", "Me"), reason_));

    EXPECT_NE(reason_, "");
}

TEST_F(Small_PackageShelf, AFolderThatCannotBeWrittenSaysSo)
{
    files_.refuse_writing("addons/My lead (Me).sushidsp");

    EXPECT_FALSE(shelf_.put(gear("My lead", "Me"), reason_));

    EXPECT_NE(reason_, "");
}

TEST_F(Small_PackageShelf, AFileThatIsNoPackageSaysWhy)
{
    EXPECT_FALSE(shelf_.open("addons/broken.sushidsp", reason_).has_value());

    EXPECT_NE(reason_, "");
}

TEST_F(Small_PackageShelf, ARemovedPackageIsGoneFromTheFolderAndTheList)
{
    EXPECT_EQ(shelf_.remove("addons/z.sushidsp"), "");

    EXPECT_FALSE(files_.exists("addons/z.sushidsp"));
    ASSERT_EQ(shelf_.packages().size(), 1u);
    EXPECT_EQ(shelf_.packages()[0].name, "Beta");
}

TEST_F(Small_PackageShelf, CompiledCodeIsReadUnderTheNameOfItsFile)
{
    const std::string module("\0asm\1\0\0\0", 8);
    files_.add("mine/rack.wasm", module);

    const auto code = shelf_.read_code("mine/rack.wasm", reason_);

    ASSERT_TRUE(code.has_value()) << reason_;
    EXPECT_EQ(code->name, "rack");
    EXPECT_EQ(*code->module, module);
}

TEST_F(Small_PackageShelf, AFileThatIsNoCompiledCodeIsRefusedByItsName)
{
    files_.add("mine/rack.cpp", "int main() {}");

    EXPECT_FALSE(shelf_.read_code("mine/rack.cpp", reason_).has_value());

    EXPECT_NE(reason_.find("rack.cpp"), std::string::npos);
}
