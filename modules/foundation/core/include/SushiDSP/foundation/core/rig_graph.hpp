/**************************************************************************/
/* rig_graph.hpp                                                          */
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
 * @file rig_graph.hpp
 * @brief Declares the directed graph of audio nodes that is compiled and replayed per block.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include <SushiDSP/foundation/core/buffer_pool.hpp>
#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/parameter_change.hpp>
#include <SushiDSP/foundation/core/rt_counter.hpp>
#include <SushiDSP/foundation/core/rt_counter_report.hpp>
#include <SushiDSP/foundation/core/spsc_ring.hpp>

namespace SushiDSP
{
    /// @brief A user-editable directed graph of AudioNode instances, compiled to a topological order and replayed per block.
    class RigGraph
    {
        public:
            /// @brief Maximum parameter changes that may be pending between two process() calls.
            static constexpr std::size_t K_PARAMETER_RING_CAPACITY = 1024;

            /// @brief Maximum outgoing edges from one output port of a node, and maximum incoming
            /// edges into a node. Bounds the fixed-size input-gather array RigGraph::process() uses
            /// per node.
            static constexpr std::size_t K_MAX_FAN_IN_OUT = 8;

            /// @brief Maximum channels a node may declare on either side of its PortLayout.
            /// Bounds every fixed-size per-channel array RigGraph::process() uses.
            static constexpr std::uint32_t K_MAX_CHANNELS = 2;

            /// @brief Maximum output ports a node may declare. Bounds the fixed-size port tables
            /// RigGraph::process() fills for each node.
            static constexpr std::uint32_t K_MAX_OUTPUT_PORTS = 9;

            /// @brief Holds what every graph's process() counts instead of logging. The counters
            /// are shared by every RigGraph of the process, so a graph that a host replaces leaves
            /// its counts behind and a reporter holds one object for the whole run.
            struct Counters
            {
                    /// @brief Parameter changes dropped because their node was removed.
                    RtCounter missing_node_change;

                    /// @brief Blocks longer than block_size, processed in pieces; the peak is the
                    /// longest block asked.
                    RtCounter oversize_block;

                    /// @brief Adds both counters to @p reporter under their names.
                    void add_to(RtCounterReporter& reporter) const
                    {
                        reporter.add("missing_node_change", missing_node_change);
                        reporter.add("oversize_block", oversize_block);
                    }
            };

            /// @brief Reports whether the adaptation table covers a producer/consumer channel pair.
            /// The table is 1 into 2 (copied), 2 into 1 (summed and halved), and n into n.
            /// @param from_channels The producer's channel count.
            /// @param to_channels The consumer's channel count.
            /// @return False when the pair has no rule, which compile() turns into a refusal.
            static bool channels_adapt(std::uint32_t from_channels, std::uint32_t to_channels);

            /// @brief Constructs an empty rig graph.
            /// @param block_size Frames per process() call.
            /// @param max_live_buffers Maximum transient buffers live at once during a block.
            RigGraph(std::uint32_t block_size, std::uint32_t max_live_buffers);

            /// @brief Constructs an empty rig graph that counts into @p counts in place of counters().
            /// @param block_size Frames per process() call.
            /// @param max_live_buffers Maximum transient buffers live at once during a block.
            /// @param counts The counters process() raises; they outlive the graph.
            RigGraph(std::uint32_t block_size, std::uint32_t max_live_buffers, Counters& counts);

            /// @brief Adds a node to the graph, unconnected. Not real-time safe; call only off the processing thread.
            /// @param node The node to take ownership of.
            /// @return A handle identifying the node for connect() calls.
            NodeHandle add_node(std::unique_ptr<AudioNode> node);

            /// @brief Connects one node's output port to another's input. Not real-time safe.
            /// @param from The upstream node.
            /// @param to The downstream node.
            /// @param from_port The upstream output port the edge reads; 0 is the node's main output.
            /// compile() refuses a port the upstream node does not declare.
            void connect(NodeHandle from, NodeHandle to, std::uint32_t from_port = 0);

            /// @brief Topologically sorts the graph and calls prepare() on every node. Not real-time safe; call after every add_node/connect.
            /// @param info Sample rate, block size, and channel count for every node.
            void compile(const PrepareInfo& info);

            /// @brief Removes a node and every edge touching it. Not real-time safe; call only off
            /// the processing thread. The handle becomes invalid; other handles are unaffected.
            /// @param handle The node to remove.
            void remove_node(NodeHandle handle);

            /// @brief Removes every edge from one node to another, whichever output ports they read.
            /// Not real-time safe.
            /// @param from The upstream node.
            /// @param to The downstream node.
            void disconnect(NodeHandle from, NodeHandle to);

            /// @brief Chooses which host input channel a root node reads as its live input. Not real-time
            /// safe; call after add_node() and before compile(). A root of one channel reads host channel
            /// host_channel; a root of two channels reads host channels 0 and 1 and ignores this. The
            /// default is 0. The host passes at least host_channel + 1 input channels to process().
            /// @param handle The root node.
            /// @param host_channel The host input channel, below K_MAX_CHANNELS.
            /// @throws std::runtime_error if handle names no live node.
            void bind_input(NodeHandle handle, std::uint32_t host_channel);

            /// @brief Looks up a live node by handle.
            /// @param handle The node's handle.
            /// @return The node, or nullptr if handle is out of range or was removed.
            AudioNode* node(NodeHandle handle) const;

            /// @brief Lists every live (non-removed) node handle, in add_node() order.
            /// @return The live handles.
            std::vector<NodeHandle> nodes() const;

            /// @brief Reports whether compile() produced an empty schedule, i.e. the graph holds no
            /// live node and process() would write nothing. Real-time safe: reads one vector's size
            /// and allocates nothing.
            /// @return True when process() would write nothing.
            bool is_empty() const noexcept;

            /// @brief Lists the handles of every node with an edge into handle, in connect() call
            /// order. Not real-time safe; call only off the processing thread.
            /// @param handle The downstream node to query.
            /// @return The upstream handles, or an empty vector if handle has no upstream edge.
            std::vector<NodeHandle> upstream_of(NodeHandle handle) const;

            /// @brief Queues a parameter write for the next process() call. Control thread only;
            /// lock-free and allocation-free.
            /// @param change The node, parameter index, and value to apply.
            /// @return true if queued, false if the ring is full and the change was dropped.
            bool push_parameter_change(const ParameterChange& change);

            /// @brief Processes one block through every node in topological order. Real-time safe.
            /// A block longer than block_size is processed in pieces of block_size and counted in
            /// counters().oversize_block; the output and the parameter changes are those of the
            /// pieces in order.
            /// @param context The block's output buffers and frame count.
            void process(ProcessContext& context);

            /// @brief Returns what every graph's process() counted; read it on the control thread.
            [[nodiscard]] static const Counters& counters() noexcept;

            /// @brief Longest path through the compiled graph, in base-rate samples: a node's latency
            /// plus the largest latency among its upstream paths, taken at the sink. Allocation-free;
            /// call after compile(), which caches the value.
            /// @return Total latency in base-rate samples.
            std::uint32_t latency_samples() const;

            /// @brief Reports the single-channel buffers the compiled graph needs live at once: one
            /// per channel of each output port something reads, plus the reserve the edge adaptation
            /// borrows while gathering one node's inputs. compile() sizes buffer_pool_ from it; a
            /// host may read it to size its own pool. Valid only after a successful compile().
            /// @return The buffer count.
            std::uint32_t live_buffer_count() const;

        private:
            struct Edge
            {
                    NodeHandle from;
                    NodeHandle to;
                    /// @brief Holds the upstream output port the edge reads.
                    std::uint32_t from_port;
            };

            /// @brief The channel widths and input slot count RigGraph derives from a node's PortLayout.
            struct NodeChannels
            {
                    /// @brief Holds how many channels one input slot carries.
                    std::uint32_t input_width;

                    /// @brief Holds how many channels the node writes.
                    std::uint32_t output_width;

                    /// @brief Holds how many separate inputs the node reads.
                    std::uint32_t input_slots;
            };

            /// @brief Processes one block of at most block_size frames. Real-time safe.
            void process_block(ProcessContext& context);

            /// @brief Points gathered_inputs_ at the producers feeding @p handle, summing a
            /// fan-in into pool buffers it borrows.
            /// @param width The channels one input slot of the node carries.
            /// @param slots The input slots of the node.
            /// @return The edges gathered, or 1 for a root that reads the host's input; 0 when
            /// the node has no input at all.
            std::uint32_t gather_inputs(NodeHandle handle, std::uint32_t width,
                                        std::uint32_t slots, const ProcessContext& context);

            /// @brief Records which output ports an edge or the host reads. Port 0 of a node with
            /// one port counts as read.
            void mark_read_ports();

            /// @brief Processes a block longer than block_size as consecutive pieces.
            void process_pieces(ProcessContext& context);

            /// @brief Derives the widths and slot count RigGraph routes by from a node's PortLayout.
            /// @param layout The node's declared layout.
            /// @return The derived widths; see the stereo tracks design spec in the version history §3.
            static NodeChannels channels_of(const PortLayout& layout);

            std::uint32_t block_size_;
            std::uint32_t initial_max_live_buffers_;
            BufferPool buffer_pool_;
            std::vector<std::unique_ptr<AudioNode>> nodes_;
            std::vector<Edge> edges_;
            std::vector<NodeHandle> topological_order_;
            NodeHandle sink_handle_ = 0;
            std::uint32_t cached_latency_samples_ = 0;
            /// @brief Holds the widths and slot count derived from each node's PortLayout.
            std::vector<NodeChannels> node_channels_;

            /// @brief Holds the widest output_width in the compiled graph.
            std::uint32_t max_output_channels_ = 1;

            /// @brief Holds how many channels the host asks process() to fill.
            std::uint32_t host_output_channels_ = 1;

            /// @brief Holds the buffer count compile() sized the pool from.
            std::uint32_t live_buffer_count_ = 0;

            /// @brief Holds the host input channel each node reads as a root, indexed by handle.
            std::vector<std::uint32_t> input_binding_;

            /// @brief Holds the output port count each node declared at compile(), indexed by handle.
            std::vector<std::uint32_t> port_count_;

            /// @brief Holds the channel width of each output port, indexed handle * K_MAX_OUTPUT_PORTS + port.
            std::vector<std::uint32_t> port_widths_;

            /// @brief Holds whether anything reads each output port, indexed as port_widths_.
            std::vector<bool> port_is_read_;

            /// @brief Holds one buffer per channel of each read port, indexed
            /// (handle * K_MAX_OUTPUT_PORTS + port) * max_output_channels_ + channel.
            std::vector<float*> node_output_scratch_;

            /// @brief Holds the channel pointers of each port of the node process() is running.
            float* port_output_ptrs_[K_MAX_OUTPUT_PORTS][K_MAX_CHANNELS] = {};

            /// @brief Holds the table handed to the node as ProcessContext::port_outputs.
            float* const* port_output_table_[K_MAX_OUTPUT_PORTS] = {};

            /// @brief Holds the input pointers one node's gather hands to process().
            const float* gathered_inputs_[K_MAX_FAN_IN_OUT * K_MAX_CHANNELS] = {};

            /// @brief Holds the pool buffers the current gather borrowed, for release after the node runs.
            float* gather_scratch_[K_MAX_FAN_IN_OUT * K_MAX_CHANNELS] = {};
            SpscRing<ParameterChange> parameter_ring_{K_PARAMETER_RING_CAPACITY};

            /// @brief Holds what every graph's process() counted.
            static Counters counters_;

            /// @brief Holds the counters this graph raises: counters_, or the ones its constructor was given.
            Counters* counts_ = &counters_;

            /// @brief Holds the sample rate compile() was given, for the time of a later piece.
            double sample_rate_ = 0.0;

            /// @brief Holds the interned type_id() of each node, indexed by handle, for its zone.
            std::vector<std::uint32_t> node_zone_names_;

            /// @brief Holds the host output channel pointers of the piece process_pieces() runs.
            std::vector<float*> piece_outputs_;

            /// @brief Holds the host input channel pointers of the piece process_pieces() runs.
            std::vector<const float*> piece_inputs_;
    };
} // namespace SushiDSP
