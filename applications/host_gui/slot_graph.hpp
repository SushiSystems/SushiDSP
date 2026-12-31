/**************************************************************************/
/* slot_graph.hpp                                                         */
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

/** @file slot_graph.hpp
 *  @brief Declares the rig graph: its edits, and the publishing of what they make.
 *  @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/core/rt_graph_slot.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_host.hpp>
#include <SushiDSP/session/gear_package/gear_design.hpp>
#include <SushiDSP/session/gear_runtime/program_runtime.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "audio_files.hpp"
#include "gear_maker.hpp"
#include "hrtf_files.hpp"
#include "rig_graph_builder.hpp"
#include "rig_shape.hpp"
#include "slot_cabinets.hpp"
#include "slot_rooms.hpp"
#include "slot_snapshot.hpp"
#include "slot_store.hpp"
#include "ui/geometry.hpp"

/// @brief Edits a rig's SlotStore and republishes a freshly compiled SushiDSP::RigGraph through an
/// SushiDSP::RtGraphSlot on every structural edit. RigGraphBuilder builds the graph, SlotCabinets
/// and SlotRooms give its nodes their responses and rooms. GUI thread only.
/// A slot is named by a SlotId, stable across every edit, and unrelated to the SushiDSP::NodeHandle
/// RigGraph::add_node() assigns fresh on each rebuild.
/// @see the stereo tracks design spec in the version history
class SlotGraph
{
    public:
        /// @brief The slot identity type, owned by ui::Geometry so the layout layer can name it
        /// without including this header.
        using SlotId = ui::SlotId;

        /// @brief Names what a slot is rebuilt from.
        using SlotSnapshot = ::SlotSnapshot;

        /// @brief Names the nodes one slot runs as in a built graph.
        using SlotNodes = ::SlotNodes;

        /// @brief Names where the room publish interval reads the time; tests inject their own.
        using ClockSource = SlotRooms::ClockSource;

        /// @brief Builds a graph prepared at @p info.
        /// @param clock Returns the present time for the room publish interval; empty reads the
        /// steady clock.
        /// @param catalogue Resolves each slot's descriptor id; it outlives the graph.
        /// @param files Reads the cabinets' impulse responses; it outlives the graph.
        /// @param hrtf_files Reads the HRTF asset; it outlives the graph.
        /// @param programs Loads the code people put into gear; it outlives the graph.
        explicit SlotGraph(
            const SushiDSP::PrepareInfo& info, ClockSource clock = {},
            const SushiDSP::NodeCatalogue& catalogue = SushiDSP::registry_node_catalogue(),
            SushiDSP::host::AudioFiles& files = SushiDSP::host::disk_audio_files(),
            SushiDSP::host::HrtfFiles& hrtf_files = SushiDSP::host::disk_hrtf_files(),
            SushiDSP::ProgramLoader& programs = SushiDSP::program_runtime());

        /// @brief Adds a new, unconnected slot and republishes.
        /// @param descriptor_id The NodeDescriptor id to construct.
        /// @param publish_now Pass false to batch several structural edits (e.g. building a
        /// multi-node shape where every individual add_node()/connect() call would otherwise leave
        /// the graph in a state RigGraph::compile() rejects) into one rebuild; call publish() once
        /// when done.
        /// @return The new slot's id.
        SlotId add_node(const std::string& descriptor_id, bool publish_now = true);

        /// @brief Connects one slot's output to another's input and republishes. An edge the rig
        /// already holds is a no-op.
        /// @param publish_now Pass false to batch edits, as add_node() does.
        /// @param from_port The upstream output port; K_LOOP_SEND_PORT is an amplifier's send.
        /// @param to_port The downstream input port; an edge into an amplifier's K_LOOP_RETURN_PORT
        /// makes it run as two nodes with the loop between them.
        void connect(SlotId from, SlotId to, bool publish_now = true, std::uint32_t from_port = 0,
                     std::uint32_t to_port = 0);

        /// @brief Removes a live slot and every edge touching it, then republishes. A slot with one
        /// upstream and one downstream edge leaves its two neighbours joined, so the chain around the
        /// gap keeps working.
        /// @param slot The slot to remove.
        /// @param publish_now False batches this edit with the ones after it, so a shape
        /// RigGraph::compile() would reject halfway through is published only once it is whole.
        void remove(SlotId slot, bool publish_now = true);

        /// @brief Rebuilds a fresh RigGraph from the current slots and edges, compiles it, and
        /// publishes it through the RtGraphSlot. Called automatically by every edit that publishes;
        /// call it explicitly after a batch of add_node()/connect()/remove() calls made
        /// with publish_now = false.
        /// @throws std::runtime_error if the resulting graph does not compile (e.g. it has no sink).
        void publish();

        /// @brief Marks a slot bypassed or active and republishes. A bypassed slot keeps its
        /// parameters, its cabinet and its edges; the published graph simply leaves it out and
        /// connects its upstream neighbours straight to its downstream neighbours.
        /// @param slot The slot; a slot that is not live is ignored.
        /// @param bypassed True to bypass.
        /// @throws std::runtime_error if the bridged graph does not compile; the flag is left
        /// unchanged and the previous graph keeps playing.
        void set_bypassed(SlotId slot, bool bypassed);

        /// @brief Switches a slot off or on. The signal ends at a slot that is off, and the
        /// published graph holds neither it, nor what only it feeds, nor what only it hears.
        /// @param slot The slot; a slot that is not live is ignored.
        /// @param publish_now Pass false to batch edits, as add_node() does.
        /// @throws std::runtime_error if the graph does not compile; the flag is left unchanged
        /// and the previous graph keeps playing.
        void set_switched_off(SlotId slot, bool switched_off, bool publish_now = true);

        /// @brief Reports whether a slot is switched off; false for one that is not live.
        bool is_switched_off(SlotId slot) const;

        /// @brief Chooses the host input channel a slot reads when the graph roots it.
        /// @param slot The slot; an unknown slot is a no-op.
        /// @param channel The host input channel, below RigGraph::K_MAX_CHANNELS.
        /// @param publish_now Publishes the graph when true.
        void set_input_channel(SlotId slot, std::uint32_t channel, bool publish_now = true);

        /// @brief Reports whether a slot is bypassed.
        /// @param slot The slot.
        /// @return True when the slot is live and bypassed.
        bool is_bypassed(SlotId slot) const;

        /// @brief Sets a parameter on `slot`. Does NOT republish (no structural change) and never
        /// touches the live node directly: the value is stored in this graph's own slot state
        /// and queued on the active RigGraph's lock-free parameter ring, where the audio thread
        /// applies it at the top of its next process() call. If the ring is full the change is
        /// dropped and dropped_parameter_changes() is incremented; the call never blocks.
        void set_parameter(SlotId slot, const char* param_id, float value);

        /// @brief Reads this graph's stored value for a parameter on `slot`.
        float get_parameter(SlotId slot, const char* param_id) const;

        /// @brief Gives a slot's cabinet a recipe, heard at once and kept for a rebuild or a
        /// preset. A bypassed slot takes it on the publish that brings it back.
        /// @param reason_out Receives the reason when the result is false: no such slot, a node
        /// that hosts no cabinet, or the node's own refusal.
        /// @return True when the node took the sound, or the bypassed slot kept the recipe.
        bool set_cabinet_design(SlotId slot, const SushiDSP::CabinetDesign& design,
                                std::string& reason_out);

        /// @brief Reads what was changed in a slot's gear, with its product and its knobs.
        SushiDSP::GearDesign gear_design(SlotId slot) const;

        /// @brief Builds a slot's gear with other changes and republishes. A design that differs
        /// only in its name, its author, its licence or its notes rebuilds nothing.
        /// @param reason_out Receives why it cannot be built; the slot then keeps what it has.
        /// @return True when the slot took the design.
        bool set_gear_design(SlotId slot, const SushiDSP::GearDesign& design,
                             std::string& reason_out);

        /// @brief Reads a number that is another one after every change of a slot's gear, and that
        /// no two slots share; 0 for a slot that is not live.
        std::uint64_t gear_revision(SlotId slot) const;

        /// @brief Reports whether code in a slot broke off while it played.
        bool has_stopped_program(SlotId slot);

        /// @brief Reports whether a slot is heard without its changes.
        bool plays_stock(SlotId slot) const;

        /// @brief Lets a slot be heard as the product came, or with its changes again, and
        /// republishes. A preset does not keep this.
        void set_plays_stock(SlotId slot, bool stock);

        /// @brief Hands out what builds this rig's gear.
        const GearMaker& maker() const noexcept;

        /// @brief Hands out what reads and renders the recipes of this rig's cabinets.
        SlotCabinets& cabinets() noexcept;

        /// @brief Reclaims retired graphs and the retired cabinets of every live node that hosts
        /// one. Control thread only; call once per GUI frame.
        void reclaim();

        /// @brief Counts parameter changes dropped because the audio thread's ring was full.
        std::size_t dropped_parameter_changes() const;

        /// @brief Every live slot's id, in a stable (insertion-derived) enumeration order — for a
        /// purely linear chain (the only shape any current GUI edit path constructs), this is also
        /// the chain's visual left-to-right order.
        std::vector<SlotId> slot_order() const;

        /// @brief A slot's NodeDescriptor id.
        /// @return The id, or "" if slot is not live.
        std::string descriptor_id(SlotId slot) const;

        /// @brief Reads a slot's cabinet; one without a response for a slot that has none.
        SushiDSP::CabinetDesign cabinet_design(SlotId slot) const;

        /// @brief Bounds how many scenes a second one slot's room takes; a drag inside
        /// 1 / K_ROOM_PUBLISH_HZ of the last publish keeps the newest one for reclaim() to publish.
        static constexpr double K_ROOM_PUBLISH_HZ = SlotRooms::K_PUBLISH_HZ;

        /// @brief Reports whether a slot renders a room.
        /// @param slot The slot.
        /// @return True when the node this slot last published implements SushiDSP::room::RoomHost,
        /// or when the slot was given an arrangement before it ever had a node.
        bool hosts_room(SlotId slot) const;

        /// @brief The room node in a slot, or nullptr when that slot holds something else or has no
        /// node in the active graph. Control thread only.
        SushiDSP::room::RoomHost* room_host(SlotId slot);

        /// @brief Reads the largest sample a slot played since the last call, and starts over.
        /// @return The peak; 0 for a slot whose node has no meter. Control thread only.
        float take_peak(SlotId slot);

        /// @brief The arrangement a slot's room carries, the stored one whether or not the last
        /// drag has reached the node yet; a slot with none reads the bare starter room.
        /// @param slot The slot.
        /// @return The arrangement.
        SushiDSP::Room::Arrangement room_arrangement(SlotId slot) const;

        /// @brief Stores an arrangement for a slot and publishes it at most K_ROOM_PUBLISH_HZ times
        /// a second, keeping the newest for reclaim() when a publish lands inside the interval. A
        /// bypassed slot keeps the arrangement and takes it on the publish that brings it back.
        /// Control thread.
        /// @param slot The slot.
        /// @param arrangement The shell, the listener, the cabinets and the microphones.
        /// @param error_out Receives the reason when the arrangement is refused; "" otherwise.
        /// @return True when the arrangement was stored, which needs it to be valid.
        bool set_room_arrangement(SlotId slot, const SushiDSP::Room::Arrangement& arrangement,
                                  std::string& error_out);

        /// @brief Counts the scenes handed to a slot's room node since the slot went live, so a
        /// test or a status line can see how many of a drag's edits reached the node.
        std::size_t room_publishes(SlotId slot) const;

        /// @brief Reads an HRTF asset at the prepared sample rate and installs it into every room
        /// the rig holds now or builds later; the way a cabinet survives a rebuild. A file that
        /// will not load leaves every room on its spherical-head fallback. Control thread.
        /// @param error_out Receives the loader's reason on failure; "" otherwise.
        /// @return True when the set is in place.
        bool set_hrtf_path(const std::string& path, std::string& error_out);

        /// @brief The HRTF asset in place, or "" when every room runs on its fallback.
        std::string hrtf_path() const;

        /// @brief Lists the ids of every slot with an edge into `slot`, in connect() call order.
        std::vector<SlotId> upstream_of(SlotId slot) const;

        /// @brief Every edge the rig holds, in stored (connect() call) order.
        std::vector<std::pair<SlotId, SlotId>> edges() const;

        /// @brief Names one edge with the ports it joins.
        using EdgeRecord = SlotStore::Edge;

        /// @brief Every edge the graph holds, with its ports, in stored order.
        /// @return The records.
        std::vector<EdgeRecord> edge_records() const;

        /// @brief Records the rig's shape: its stages, its DI choice and its hidden slots. Whoever
        /// lays the rig out writes it after each layout, and a preset carries it.
        /// @param shape The shape, naming this graph's slot ids.
        void set_shape(const RigShape& shape);

        /// @brief Reads the shape last recorded, or loaded from a preset.
        /// @return The shape, or nullopt for a rig nothing has laid out.
        const std::optional<RigShape>& shape() const noexcept;

        /// @brief Records the room a preset written before the cabinet section carried.
        /// @param legacy The old room.
        void set_legacy_room(const LegacyRoom& legacy);

        /// @brief Hands over the old room a loaded preset carried, once.
        /// @return The old room, or nullopt when there is none left to hand over.
        std::optional<LegacyRoom> take_legacy_room();

        /// @brief Captures what a live slot needs to be rebuilt.
        /// @param slot The slot to capture.
        /// @return The snapshot, or std::nullopt when the slot is not live.
        std::optional<SlotSnapshot> snapshot(SlotId slot) const;

        /// @brief Re-adds a slot from a snapshot, unconnected, restoring its parameters over the
        /// seeded defaults, its cabinet, its bypass and off flags and its room scene, applying
        /// them on the publish that builds the node.
        /// @param snapshot The captured slot state.
        /// @param publish_now Pass false to batch this with other structural edits; call publish()
        /// once when done.
        /// @return The new slot's id.
        SlotId restore(const SlotSnapshot& snapshot, bool publish_now = true);

        /// @brief Drops every edge the rig holds, leaving every slot live but unconnected.
        /// @param publish_now Pass false to batch this with other structural edits; call publish()
        /// once when done.
        void clear_edges(bool publish_now = true);

        /// @brief Drops every slot and every edge and restarts slot numbering at zero, without
        /// publishing; the caller restores the slots it wants and publishes once.
        void clear();

        /// @brief Builds a fresh RigGraph from the current slots and edges and compiles it, skipping
        /// any slot whose descriptor_id the node registry does not know.
        /// @param as_played True leaves out the bypassed slots and what the slots that are off cut;
        /// false adds every live slot, the shape a preset records.
        /// @param nodes_out Receives the nodes each slot runs as in the graph that was built.
        /// @throws std::runtime_error if the edges exceed RigGraph::K_MAX_FAN_IN_OUT or the graph does
        /// not compile.
        std::unique_ptr<SushiDSP::RigGraph>
        build_graph(bool as_played, RigGraphBuilder::NodesBySlot& nodes_out) const;

        /// @brief Lists the nodes a slot runs as in the active graph: one, two for an amplifier
        /// whose loop is in use, or none for a slot the graph leaves out.
        std::vector<SushiDSP::NodeHandle> nodes_of(SlotId slot) const;

        /// @brief The currently active, published RigGraph (for the RT thread to acquire from).
        SushiDSP::RigGraph* active_graph();

        /// @brief The RtGraphSlot the audio callback should acquire_for_audio_thread() from.
        SushiDSP::RtGraphSlot& graph_slot();

        /// @brief Remembers the folder the cabinet browser should open in. Saved with the preset, so
        /// a tone reopens where its impulse responses live. Does not republish: this changes no
        /// audio. The path is stored raw, machine-local as it is, because the machine owner asked
        /// for exactly that; a preset carried to another machine finds no such folder and the
        /// browser falls back.
        void set_ir_folder(const std::string& path);

        /// @brief The remembered impulse-response folder, or "" when the preset carried none.
        std::string ir_folder() const;

    private:
        /// @brief Finds the node a slot runs as in the active graph.
        /// @return The node, or nullptr for a slot the graph leaves out.
        SushiDSP::AudioNode* live_node(SlotId slot);

        /// @brief Exchanges a cabinet's box in every room it stands in.
        void fit_rooms(SlotId cabinet, const SushiDSP::room::CabinetGeometry& box);

        /// @brief Sets one of a slot's flags and publishes, putting the flag back when the graph
        /// does not compile.
        void set_flag(SlotId slot, bool SlotStore::Slot::* flag, bool value, bool publish_now);

        /// @brief Gives freshly built nodes the parameter values their slots hold.
        void apply_parameters(SushiDSP::RigGraph& graph, SlotId slot, const SlotNodes& nodes);

        /// @brief Logs, once each, the slots whose product the catalogue does not list.
        void report_unavailable();

        /// @brief Resolves descriptor ids; the registry unless a caller injected another.
        const SushiDSP::NodeCatalogue& catalogue_;

        SlotStore store_;
        GearMaker maker_;
        RigGraphBuilder builder_;
        SlotCabinets cabinets_;
        SlotRooms rooms_;

        /// @brief Holds the shape last recorded or loaded.
        std::optional<RigShape> shape_;

        /// @brief Holds the old room a loaded preset carried, until a host takes it.
        std::optional<LegacyRoom> legacy_room_;

        std::string ir_folder_;
        RigGraphBuilder::NodesBySlot slot_nodes_;
        SushiDSP::RtGraphSlot graph_slot_;
        SushiDSP::RigGraph* active_graph_ = nullptr;
        std::size_t dropped_parameter_changes_ = 0;

        /// @brief Counts the changes of any slot's gear since the graph was made.
        std::uint64_t gear_revisions_ = 0;

        /// @brief Records that a write to an unknown slot has been logged since the last good one.
        bool unknown_slot_reported_ = false;

        /// @brief Records that a write to an unknown parameter has been logged since the last
        /// good one.
        bool unknown_parameter_reported_ = false;

        /// @brief Holds the slots whose unknown descriptor has been logged, so publish() warns
        /// once per slot and not on every republish.
        std::set<SlotId> unavailable_reported_;
};
