/**************************************************************************/
/* test_preset.cpp                                                        */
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
 * @file test_preset.cpp
 * @brief Tests what a RigController preset writes and reads back for the chain, the shape, the
 * impulse-response folder and the playback speed.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "rig_controller.hpp"
#include "gear_kind.hpp"
#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "session_timeline.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "applications/host_gui/rig_steps.hpp"

namespace
{
    /// @brief Holds the rigs the preset tests build, on the catalogue of the fixture.
    class Small_RigControllerPreset : public TestSupport::RigProducts
    {
    };

    /// @brief Lists the type of each node of a preset, in document order.
    std::vector<std::string> node_types(const nlohmann::json& document)
    {
        std::vector<std::string> types;
        for (const auto& node : document.at("nodes"))
        {
            types.push_back(node.at("type").get<std::string>());
        }
        return types;
    }

    /// @brief Holds a timeline a rig shares, a rig document without a timeline in it, and the rigs
    /// that load it, on the catalogue of the fixture.
    class Small_RigControllerRigDocument : public TestSupport::RigProducts
    {
        protected:
            Small_RigControllerRigDocument()
                : info_{48000.0, 64, 2}, timeline_(std::make_shared<SessionTimeline>(info_))
            {
                RigController source = rig(info_);
                TestSupport::append_slot(source, "sushidsp.dt3");
                rig_only_ = source.save_rig_to_json();
                std::string error;
                timeline_->remove_track(timeline_->track_count() - 1, error);
                lanes_ = timeline_->track_count();
                timeline_->musical_clock().set_tempo(K_TEMPO);
            }

            /// @brief Builds a rig on the shared timeline.
            RigController target() const
            {
                return RigController(info_, timeline_, {}, catalogue());
            }

            /// @brief Holds the tempo the shared timeline is set to before the rig loads.
            static constexpr double K_TEMPO = 97.0;

            SushiDSP::PrepareInfo info_;
            std::shared_ptr<SessionTimeline> timeline_;
            std::string rig_only_;
            std::size_t lanes_ = 0;
    };

    /// @brief Holds one impulse-response folder and whether a save writes it.
    struct IrFolderRow
    {
            const char* name;
            const char* folder;
            bool written;
    };

    /// @brief Holds the rigs the folder-key rows build, on the catalogue of the fixture.
    class Small_RigControllerIrFolderKey
        : public TestSupport::RigProducts,
          public ::testing::WithParamInterface<IrFolderRow>
    {
    };

    /// @brief Counts the live slots carrying one descriptor id.
    std::size_t count_slots_of_type(const RigController& controller,
                                    const std::string& descriptor_id)
    {
        std::size_t total = 0;
        for (RigController::SlotId slot : controller.slot_order())
        {
            if (controller.descriptor_id(slot) == descriptor_id)
            {
                ++total;
            }
        }
        return total;
    }

    /// @brief Finds the rig's first mixer.
    /// @return The mixer's slot id, or std::nullopt when the rig has none.
    std::optional<RigController::SlotId> find_mixer(const RigController& controller)
    {
        for (RigController::SlotId slot : controller.slot_order())
        {
            if (controller.descriptor_id(slot) == "sushidsp.mixer")
            {
                return slot;
            }
        }
        return std::nullopt;
    }

    const char* const K_PRESET_WITHOUT_IR_FOLDER = R"({"nodes":[
        {"id":0,"type":"sushidsp.tubedreamer","params":{},"inputs":[]},
        {"id":1,"type":"sushidsp.jmc80","params":{},"inputs":[0]}
    ]})";

    /// @brief Holds a chain as format 2 wrote it: one list per path, one behind the mixer.
    const char* const K_FORMAT_TWO_PRESET = R"({"format":2,"nodes":[
        {"id":0,"type":"sushidsp.tubedreamer","params":{},"inputs":[]},
        {"id":1,"type":"sushidsp.jmc80","params":{},"inputs":[]},
        {"id":2,"type":"sushidsp.cabinet","params":{},"inputs":[]},
        {"id":3,"type":"sushidsp.dt3","params":{},"inputs":[]}],
        "edges":[{"from":0,"to":1,"port":0},{"from":1,"to":2,"port":0},
                 {"from":2,"to":3,"port":0}],
        "shape":{"chain_type":"single","di":false,"branches":[[0,1,2]],"post":[3],
                 "hidden":{}}})";

    const char* const K_IR_FOLDER = "D:/irs/closed_back";
} // namespace

TEST_F(Small_RigControllerPreset, SaveAndLoadRoundTripsChainAndParameters)
{
    RigController original = rig({48000.0, 256, 1});
    const RigController::SlotId ts = TestSupport::append_slot(original, "sushidsp.tubedreamer");
    original.set_parameter(ts, "drive", 0.77f);
    TestSupport::append_slot(original, "sushidsp.jmc80");

    RigController reloaded = rig({48000.0, 256, 1});
    reloaded.load_from_json(original.save_to_json());

    const auto order = reloaded.slot_order();
    ASSERT_EQ(order.size(), 2u);
    EXPECT_EQ(reloaded.descriptor_id(order[0]), "sushidsp.tubedreamer");
    EXPECT_EQ(reloaded.descriptor_id(order[1]), "sushidsp.jmc80");
    EXPECT_EQ(reloaded.get_parameter(order[0], "drive"), 0.77f);
}

TEST_F(Small_RigControllerPreset, SaveToJsonUsesOwnStoredValueNotLiveNodeState)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    controller.set_parameter(ts, "drive", 0.9f);

    const nlohmann::json root = nlohmann::json::parse(controller.save_to_json());
    ASSERT_EQ(root.at("nodes").size(), 1u);
    EXPECT_EQ(root.at("nodes")[0].at("params").at("drive").get<float>(), 0.9f);
}

TEST_F(Small_RigControllerPreset, SaveAndLoadRoundTripsAParallelBranch)
{
    RigController original = rig({48000.0, 256, 1});
    TestSupport::append_slot(original, "sushidsp.tubedreamer");
    const RigController::SlotId splitter = TestSupport::append_slot(original, "sushidsp.splitter");
    TestSupport::append_slot(original, "sushidsp.jmc80");
    const RigController::SlotId mixed = TestSupport::append_slot(original, "sushidsp.mixer");
    const RigController::SlotId second = original.add_node("sushidsp.tubedreamer", false);
    original.connect(splitter, second, false);
    original.connect(second, mixed);

    RigController reloaded = rig({48000.0, 256, 1});
    reloaded.load_from_json(original.save_to_json());

    EXPECT_EQ(reloaded.slot_order().size(), 5u);
    EXPECT_EQ(count_slots_of_type(reloaded, "sushidsp.mixer"), 1u);
    EXPECT_EQ(count_slots_of_type(reloaded, "sushidsp.splitter"), 1u);
    const std::optional<RigController::SlotId> mixer = find_mixer(reloaded);
    ASSERT_TRUE(mixer.has_value());
    EXPECT_EQ(reloaded.upstream_of(*mixer).size(), 2u);
}

TEST_P(Small_RigControllerIrFolderKey, SaveToJsonWritesTheIrFolderOnlyWhenOneIsSet)
{
    RigController controller = rig({48000.0, 64, 1});
    TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    controller.set_ir_folder(GetParam().folder);

    const nlohmann::json parsed = nlohmann::json::parse(controller.save_to_json());

    EXPECT_EQ(parsed.contains("ir_folder"), GetParam().written);
    EXPECT_EQ(parsed.value("ir_folder", std::string()), GetParam().folder);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_RigControllerIrFolderKey,
    ::testing::Values(IrFolderRow{"FolderSet", K_IR_FOLDER, true},
                      IrFolderRow{"NoFolder", "", false}),
    [](const ::testing::TestParamInfo<IrFolderRow>& info) { return std::string(info.param.name); });

TEST_F(Small_RigControllerPreset, LoadFromJsonRestoresTheIrFolder)
{
    RigController source = rig({48000.0, 64, 1});
    TestSupport::append_slot(source, "sushidsp.tubedreamer");
    source.set_ir_folder(K_IR_FOLDER);

    RigController target = rig({48000.0, 64, 1});
    target.load_from_json(source.save_to_json());

    EXPECT_EQ(target.ir_folder(), K_IR_FOLDER);
}

TEST_F(Small_RigControllerPreset, LoadsAPresetWithNoIrFolderKeyWithAnEmptyFolder)
{
    RigController controller = rig({48000.0, 64, 1});
    controller.set_ir_folder("D:/irs/left_over");

    controller.load_from_json(K_PRESET_WITHOUT_IR_FOLDER);

    EXPECT_EQ(controller.ir_folder(), "");
}

TEST_F(Small_RigControllerPreset, SavesThePlaybackSpeed)
{
    RigController source = rig({48000.0, 64, 2});
    TestSupport::append_slot(source, "sushidsp.tubedreamer");
    // 0.4 is below the slowest speed the transport takes, so it clamps to 0.5.
    source.transport().set_speed(0.4);
    const std::string saved = source.save_to_json();
    RigController target = rig({48000.0, 64, 2});
    target.transport().set_speed(2.0);

    target.load_from_json(saved);

    EXPECT_NE(saved.find("playback_speed"), std::string::npos) << saved;
    EXPECT_EQ(target.transport().speed(), 0.5);
}

TEST_F(Small_RigControllerPreset, LoadsAPresetWithoutASpeedAtUnity)
{
    RigController source = rig({48000.0, 64, 2});
    TestSupport::append_slot(source, "sushidsp.tubedreamer");
    nlohmann::json document = nlohmann::json::parse(source.save_to_json());
    document.at("tempo").erase("playback_speed");
    RigController target = rig({48000.0, 64, 2});
    target.transport().set_speed(2.0);

    target.load_from_json(document.dump());

    EXPECT_EQ(target.transport().speed(), 1.0);
}

TEST_F(Small_RigControllerPreset, RefusesAPresetOfANewerFormatBeforeTouchingTheRig)
{
    RigController controller = rig({48000.0, 64, 2});
    TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    EXPECT_THROW(controller.load_from_json(R"({"format":4,"nodes":[]})"), std::runtime_error);

    EXPECT_EQ(controller.slot_order().size(), 1u);
}

TEST_F(Small_RigControllerPreset, RoundTripsTheRigsShapeThroughJson)
{
    RigController source = rig({48000.0, 64, 2});
    const RigController::SlotId amplifier = TestSupport::append_slot(source, "sushidsp.jmc80");
    const RigController::SlotId strip = TestSupport::append_slot(source, "sushidsp.stereo_strip");
    RigShape shape;
    shape.topology = RigTopology::from_linear_order({{amplifier, GearKind::Amplifier}});
    shape.topology.set_di_tap(DiTap::Effects);
    shape.hidden.di_strip = strip;
    shape.hidden.amp_bus_feeders = {strip};
    source.set_shape(shape);

    RigController target = rig({48000.0, 64, 2});
    target.load_from_json(source.save_to_json());

    ASSERT_TRUE(target.shape().has_value());
    const RigShape loaded = *target.shape();
    const std::vector<RigController::SlotId> order = target.slot_order();
    ASSERT_EQ(order.size(), 2u);
    EXPECT_EQ(loaded.topology.stage({StageKind::Amplifier, 0}),
              (std::vector<RigController::SlotId>{order[0]}));
    EXPECT_EQ(loaded.topology.di_tap(), DiTap::Effects);
    EXPECT_EQ(loaded.hidden.di_strip, std::optional<RigController::SlotId>(order[1]));
    EXPECT_EQ(loaded.hidden.amp_bus_feeders, (std::vector<RigController::SlotId>{order[1]}));
}

TEST_F(Small_RigControllerPreset, AFormatTwoPresetsPathsBecomeStagesByTheirGear)
{
    RigController controller = rig({48000.0, 64, 2});

    controller.load_from_json(K_FORMAT_TWO_PRESET);

    ASSERT_TRUE(controller.shape().has_value());
    const RigTopology& topology = controller.shape()->topology;
    const std::vector<RigController::SlotId> order = controller.slot_order();
    ASSERT_EQ(order.size(), 4u);
    EXPECT_EQ(topology.stage({StageKind::Preamp, 0}),
              (std::vector<RigController::SlotId>{order[0]}));
    EXPECT_EQ(topology.stage({StageKind::Amplifier, 0}),
              (std::vector<RigController::SlotId>{order[1]}));
    EXPECT_EQ(topology.stage({StageKind::Cabinet, 0}),
              (std::vector<RigController::SlotId>{order[2]}));
    EXPECT_EQ(topology.stage({StageKind::Master, 0}),
              (std::vector<RigController::SlotId>{order[3]}));
}

TEST_F(Small_RigControllerPreset, ASavedRigAloneHoldsNeitherTheTracksNorTheTempo)
{
    RigController source = rig({48000.0, 64, 2});
    TestSupport::append_slot(source, "sushidsp.dt3");

    const std::string rig_only = source.save_rig_to_json();

    EXPECT_EQ(rig_only.find("\"tracks\""), std::string::npos);
    EXPECT_EQ(rig_only.find("\"tempo\""), std::string::npos);
}

TEST_F(Small_RigControllerRigDocument, LoadingARigAloneBuildsItsSlots)
{
    RigController controller = target();

    controller.load_rig_from_json(rig_only_);

    EXPECT_EQ(controller.slot_order().size(), 1u);
}

TEST_F(Small_RigControllerRigDocument, LoadingARigAloneLeavesTheLanesOfTheSharedTimeline)
{
    RigController controller = target();

    controller.load_rig_from_json(rig_only_);

    EXPECT_EQ(timeline_->track_count(), lanes_);
}

TEST_F(Small_RigControllerRigDocument, LoadingARigAloneLeavesTheTempoOfTheSharedTimeline)
{
    RigController controller = target();

    controller.load_rig_from_json(rig_only_);

    EXPECT_EQ(timeline_->musical_clock().beats_per_minute(), K_TEMPO);
}

TEST_F(Small_RigControllerPreset, AnUnknownSlotIsWrittenBackUnchanged)
{
    RigController source = rig({48000.0, 256, 1});
    TestSupport::append_slot(source, "sushidsp.tubedreamer");
    const RigController::SlotId unknown =
        TestSupport::append_slot(source, "sushidsp.does_not_exist");
    TestSupport::append_slot(source, "sushidsp.jmc80");
    source.set_parameter(unknown, "depth", 0.75f);

    const nlohmann::json first = nlohmann::json::parse(source.save_to_json());
    RigController target = rig({48000.0, 256, 1});
    target.load_from_json(source.save_to_json());
    const nlohmann::json second = nlohmann::json::parse(target.save_to_json());

    const std::vector<std::string> expected_types{"sushidsp.tubedreamer",
                                                  "sushidsp.does_not_exist", "sushidsp.jmc80"};
    EXPECT_EQ(node_types(first), expected_types);
    EXPECT_EQ(node_types(second), expected_types);
    EXPECT_FLOAT_EQ(second.at("nodes").at(1).at("params").at("depth").get<float>(), 0.75f);
    EXPECT_EQ(second.at("edges").size(), first.at("edges").size());
    EXPECT_EQ(first.at("edges").size(), 2u);
    EXPECT_EQ(target.slot_order().size(), 3u);
}
