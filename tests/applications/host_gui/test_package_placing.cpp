/**************************************************************************/
/* test_package_placing.cpp                                               */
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
 * @file test_package_placing.cpp
 * @brief Tests how a package comes into the chain.
 * @author Mustafa Garip
 */

#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "gear_maker.hpp"
#include "package_placing.hpp"
#include "rig_editor.hpp"

namespace
{
    /// @brief Holds the starter rig, whose files are in memory.
    class Small_PackagePlacing : public TestSupport::RigProductsInMemoryRoomFiles
    {
        protected:
            using SlotId = RigController::SlotId;

            Small_PackagePlacing()
                : rig_(rig({48000.0, 64, 2})),
                  editor_(add_wav("recorded.wav", {0.5f, 0.25f}, 48000.0), files())
            {
                editor_.open(rig_);
                editor_.place_starter_gear();
            }

            /// @brief Returns the slot that stands first in a stage.
            SlotId first_in(StageKind kind) const
            {
                return chain_.topology().stage({kind, 0}).at(0);
            }

            /// @brief Returns the id of a product's first part.
            std::string part_of(const std::string& product)
            {
                std::string ignored;
                const GearMaker maker({48000.0, 64, 2}, catalogue(), programs());
                return maker.open(product, {}, ignored).value().parts.front().id;
            }

            RigController rig_;
            RigEditor editor_;
            ChainEdits& chain_ = editor_.chain();
            PackageTarget target_{chain_, rig_, rig_, rig_};
    };
} // namespace

TEST_F(Small_PackagePlacing, GearComesWithItsPartsAndItsKnobs)
{
    SushiDSP::GearDesign gear;
    gear.name = "Mine";
    gear.base = "sushidsp.jmc80";
    gear.parts = {{part_of(gear.base), 1.25f}};
    gear.knobs = {{"master", 0.125f}};

    EXPECT_EQ(place_package(gear, target_), "");

    const SlotId slot = chain_.selected().value();
    EXPECT_EQ(rig_.descriptor_id(slot), "sushidsp.jmc80");
    EXPECT_EQ(rig_.gear_design(slot).parts, gear.parts);
    EXPECT_FLOAT_EQ(rig_.get_parameter(slot, "master"), 0.125f);
}

TEST_F(Small_PackagePlacing, GearFromAProductThisBuildLacksIsRefused)
{
    SushiDSP::GearDesign gear;
    gear.base = "sushidsp.no_such_amp";

    EXPECT_NE(place_package(gear, target_).find("sushidsp.no_such_amp"), std::string::npos);
}

TEST_F(Small_PackagePlacing, GearWhoseCodeDoesNotRunLeavesTheChainAsItWas)
{
    SushiDSP::GearDesign gear;
    gear.base = "sushidsp.blank_amplifier";
    gear.programs["preamp"] = TestSupport::code_file("unknown");
    const SlotId amplifier = first_in(StageKind::Amplifier);
    const std::string before = rig_.descriptor_id(amplifier);

    EXPECT_NE(place_package(gear, target_), "");

    EXPECT_EQ(rig_.descriptor_id(first_in(StageKind::Amplifier)), before);
}

TEST_F(Small_PackagePlacing, ACabinetGoesIntoTheCabinetThatIsThere)
{
    std::string reason;
    const std::string file = add_wav("cone.wav", {0.5f, 0.25f, 0.0f, 0.0f}, 48000.0);
    SushiDSP::CabinetDesign design = SushiDSP::cabinet_of(file);
    design.name = "Old cone";
    const auto packaged = rig_.pack_design(design, reason);
    ASSERT_TRUE(packaged.has_value()) << reason;
    chain_.select(first_in(StageKind::Amplifier));

    EXPECT_EQ(place_package(*packaged, target_), "");

    const SlotId cabinet = first_in(StageKind::Cabinet);
    EXPECT_EQ(rig_.cabinet_design(cabinet).name, "Old cone");
    EXPECT_EQ(chain_.selected(), cabinet);
    EXPECT_TRUE(rig_.missing_responses(rig_.cabinet_design(cabinet)).empty());
}
