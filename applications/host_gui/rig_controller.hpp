/**************************************************************************/
/* rig_controller.hpp                                                     */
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

/** @file rig_controller.hpp
 *  @brief Declares the host's rig facade over the slot graph and the preset codec.
 *  @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/core/rt_graph_slot.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_host.hpp>

#include "cabinet_desk.hpp"
#include "gear_desk.hpp"
#include "rig_persistence.hpp"
#include "slot_graph.hpp"
#include "slot_settings.hpp"

/// @brief The host's single handle on a rig: it holds the slot graph and the preset codec, and
/// forwards to whichever of the two owns the call. It knows no timeline. GUI thread only.
/// A slot is named by a SlotId, stable across every edit, and unrelated to the SushiDSP::NodeHandle
/// RigGraph::add_node() assigns fresh on each rebuild.
class RigController : public SlotSettings, public CabinetDesk, public GearDesk
{
    public:
        /// @brief The slot identity type, owned by ui::Geometry so the layout layer can name it
        /// without including this header.
        using SlotId = SlotGraph::SlotId;

        /// @brief Holds what a slot is rebuilt from: descriptor, parameters, cabinet, flags, room.
        using SlotSnapshot = SlotGraph::SlotSnapshot;

        /// @brief Names where the room publish interval reads the time; tests inject their own.
        using ClockSource = SlotGraph::ClockSource;

        /// @brief Builds an empty rig.
        /// @param clock Returns the present time for the room publish interval; empty reads the
        /// steady clock.
        /// @param programs Loads the code people put into gear.
        /// @pre The catalogue, the files and the loader outlive the rig.
        explicit RigController(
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
        /// when done. Every existing single-call use is unaffected — the default republishes
        /// immediately, exactly as before.
        /// @return The new slot's id.
        SlotId add_node(const std::string& descriptor_id, bool publish_now = true);

        /// @brief Connects one slot's output to another's input and republishes. An edge the rig
        /// already holds is a no-op: the rig never carries the same edge twice.
        /// @param publish_now Pass false to batch several structural edits into one rebuild; call
        /// publish() once when done.
        /// @param from_port The upstream output port, K_LOOP_SEND_PORT for an amplifier's send.
        /// @param to_port The downstream input port, K_LOOP_RETURN_PORT for its return.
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
        /// call it explicitly after a batch of edits made with publish_now = false.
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

        /// @brief Reports whether a slot is bypassed.
        /// @param slot The slot.
        /// @return True when the slot is live and bypassed.
        bool is_bypassed(SlotId slot) const override;

        /// @brief Switches a slot off or on. The signal ends at a slot that is off, and the
        /// published graph holds neither it, nor what only it feeds, nor what only it hears.
        /// @param slot The slot; a slot that is not live is ignored.
        /// @param publish_now Pass false to batch this with other structural edits.
        /// @throws std::runtime_error if the graph does not compile; the flag is left unchanged
        /// and the previous graph keeps playing.
        void set_switched_off(SlotId slot, bool switched_off, bool publish_now = true);

        /// @brief Reports whether a slot is switched off; false for one that is not live.
        bool is_switched_off(SlotId slot) const;

        /// @brief Sets a parameter on `slot`. Does NOT republish (no structural change) and never
        /// touches the live node directly: the value is stored in the slot graph's own state and
        /// queued on the active RigGraph's lock-free parameter ring, where the audio thread applies
        /// it at the top of its next process() call. If the ring is full the change is dropped and
        /// dropped_parameter_changes() is incremented; the call never blocks.
        void set_parameter(SlotId slot, const char* param_id, float value) override;

        /// @brief Chooses the host input channel a slot reads when it is a root of the graph. Publishes
        /// when publish_now is true; otherwise the next publish() picks it up.
        /// @param slot The slot to bind.
        /// @param channel The host input channel, below RigGraph::K_MAX_CHANNELS.
        /// @param publish_now Publishes the graph when true.
        void set_input_channel(SlotId slot, std::uint32_t channel, bool publish_now = true);

        /// @brief Reads the stored value for a parameter on `slot`.
        float get_parameter(SlotId slot, const char* param_id) const override;

        SushiDSP::GearDesign gear_design(SlotId slot) const override;
        bool set_gear_design(SlotId slot, const SushiDSP::GearDesign& design,
                             std::string& reason_out) override;
        std::uint64_t gear_revision(SlotId slot) const override;
        std::string refusal_of(const SushiDSP::GearDesign& design) const override;
        std::optional<GearInside> gear_inside(SlotId slot) const override;
        bool has_stopped_program(SlotId slot) override;
        bool plays_stock(SlotId slot) const override;
        void set_plays_stock(SlotId slot, bool stock) override;
        std::optional<SushiDSP::BakeReport> check_gear(SlotId slot,
                                                       std::string& reason_out) const override;

        SushiDSP::CabinetDesign cabinet_design(SlotId slot) const override;
        bool set_cabinet_design(SlotId slot, const SushiDSP::CabinetDesign& design,
                                std::string& reason_out) override;
        std::optional<SushiDSP::CabinetResponse> read_response(const std::string& path,
                                                               std::string& reason_out) override;
        std::vector<std::size_t> missing_responses(const SushiDSP::CabinetDesign& design) override;
        std::vector<std::size_t> missing_speakers(const SushiDSP::CabinetDesign& design) override;
        SushiDSP::Ir render_design(const SushiDSP::CabinetDesign& design) override;
        SushiDSP::CabinetDesign align_design(const SushiDSP::CabinetDesign& design) override;
        bool export_design(const SushiDSP::CabinetDesign& design, const std::string& path,
                           std::string& reason_out) override;
        std::optional<SushiDSP::PackagedCabinet> pack_design(const SushiDSP::CabinetDesign& design,
                                                             std::string& reason_out) override;
        std::optional<SushiDSP::CabinetDesign>
        unpack_design(const SushiDSP::PackagedCabinet& cabinet, std::string& reason_out) override;

        /// @brief Names the folder an impulse response is looked for in, by what it holds, when its
        /// file is not where a preset says.
        void set_response_library(const std::string& folder);

        /// @brief Reclaims retired graphs and the retired cabinets of every live node that hosts
        /// one. Control thread only; call once per GUI frame.
        void reclaim();

        /// @brief Counts parameter changes dropped because the audio thread's ring was full.
        std::size_t dropped_parameter_changes() const;

        /// @brief Every live slot's id, in a stable (insertion-derived) enumeration order — for a
        /// purely linear chain (the only shape any current GUI edit path constructs), this is also
        /// the chain's visual left-to-right order.
        std::vector<SlotId> slot_order() const;

        /// @brief Lists the nodes a slot runs as in the active graph: one, two for an amplifier
        /// whose loop is in use, or none for a slot the graph leaves out.
        std::vector<SushiDSP::NodeHandle> nodes_of(SlotId slot) const;

        /// @brief A slot's NodeDescriptor id.
        /// @return The id, or "" if slot is not live.
        std::string descriptor_id(SlotId slot) const override;

        /// @brief Bounds how many scenes a second one slot's room takes; a drag inside 1 / K_ROOM_PUBLISH_HZ
        /// of the last publish keeps the newest scene for reclaim() to publish.
        static constexpr double K_ROOM_PUBLISH_HZ = SlotGraph::K_ROOM_PUBLISH_HZ;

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
        /// a second, keeping the newest for reclaim() when a publish lands inside the interval.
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

        /// @brief Records the rig's shape: its stages, its DI choice and its hidden slots.
        /// @param shape The shape, naming this rig's slot ids.
        void set_shape(const RigShape& shape);

        /// @brief Reads the shape last recorded, or loaded from a preset.
        /// @return The shape, or nullopt for a rig nothing has laid out.
        const std::optional<RigShape>& shape() const noexcept;

        /// @brief Hands over the room a preset written before the cabinet section carried, once.
        /// @return The old room, or nullopt when there is none left to hand over.
        std::optional<LegacyRoom> take_legacy_room();

        /// @brief Every edge the rig holds with the upstream port it reads, in stored order.
        /// @return The records.
        std::vector<SlotGraph::EdgeRecord> edge_records() const;

        /// @brief Captures what a live slot needs to be rebuilt.
        /// @param slot The slot to capture.
        /// @return The snapshot, or std::nullopt when the slot is not live.
        std::optional<SlotSnapshot> snapshot(SlotId slot) const;

        /// @brief Re-adds a slot from a snapshot, unconnected, restoring its parameters over the
        /// seeded defaults, its cabinet, its bypass and off flags and its room scene, applying
        /// them on the publish that builds the node - the way load_rig_from_json() does.
        /// @param snapshot The captured slot state.
        /// @param publish_now Pass false to batch this with other structural edits; call publish()
        /// once when done.
        /// @return The new slot's id.
        SlotId restore(const SlotSnapshot& snapshot, bool publish_now = true);

        /// @brief Drops every edge the rig holds, leaving every slot live but unconnected.
        /// @param publish_now Pass false to batch this with other structural edits; call publish()
        /// once when done.
        void clear_edges(bool publish_now = true);

        /// @brief The currently active, published RigGraph (for the RT thread to acquire from).
        SushiDSP::RigGraph* active_graph();

        /// @brief The RtGraphSlot the audio callback should acquire_for_audio_thread() from.
        SushiDSP::RtGraphSlot& graph_slot();

        /// @brief Remembers the folder the cabinet browser should open in. Saved with the preset, so
        /// a tone reopens where its impulse responses live. Does not republish: this changes no
        /// audio. The path is stored raw, machine-local as it is, because the machine owner asked
        /// for exactly that; a preset carried to another machine finds no such folder and the
        /// browser falls back.
        void set_ir_folder(const std::string& path) override;

        /// @brief The remembered impulse-response folder, or "" when the preset carried none.
        std::string ir_folder() const override;

        /// @brief Serializes the rig.
        /// @return The rig as preset text a track or a plugin carries.
        /// @throws std::runtime_error as RigPersistence::save_to_json() does.
        std::string save_rig_to_json() const;

        /// @brief Replaces the rig from preset text.
        /// @param json_text A preset; the keys of a session beside the rig are not read.
        /// @throws std::runtime_error as RigPersistence::load_from_json() does.
        void load_rig_from_json(const std::string& json_text);

    private:
        /// @brief Owns the slots, the edges and the graph published to the audio thread.
        SlotGraph graph_;

        /// @brief Reads and writes the graph as a preset; declared last so that the graph outlives
        /// it.
        RigPersistence persistence_;
};
