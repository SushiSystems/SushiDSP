/**************************************************************************/
/* sushidsp_profile_names.hpp                                             */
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
 * @file sushidsp_profile_names.hpp
 * @brief Declares the names of the timelines, groups, zones and counters SushiDSP records.
 * @author Mustafa Garip
 * @see modules/foundation/profile/README.md
 */

#pragma once

/// @brief Holds the names SushiDSP's records and its checks files agree on.
namespace SushiDSP::profile::names
{
    /// @brief The timeline a device marks once per block, on arrival.
    inline constexpr const char* K_BLOCK_TIMELINE = "dsp.block";

    /// @brief The timeline the benchmark harness marks once per repetition.
    inline constexpr const char* K_BENCH_TIMELINE = "bench.block";

    /// @brief The zone around the work one block costs, in a session renderer or a host callback.
    inline constexpr const char* K_PROCESS_ZONE = "dsp.process";

    /// @brief The zone around one RigGraph::process call.
    inline constexpr const char* K_GRAPH_PROCESS_ZONE = "graph.process";

    /// @brief The zone around one node's process, named at run time by the node's type id.
    inline constexpr const char* K_NODE_ZONE = "dsp.node";

    /// @brief The zone around the fan-in and fan-out sums of a graph.
    inline constexpr const char* K_GATHER_ZONE = "dsp.gather";

    /// @brief The zone around the lane read of one track.
    inline constexpr const char* K_SESSION_LANE_ZONE = "session.lane";

    /// @brief The zone around the rig of one track.
    inline constexpr const char* K_SESSION_RIG_ZONE = "session.rig";

    /// @brief The zone around the strip gain and the sum into the master of one track.
    inline constexpr const char* K_SESSION_MIX_ZONE = "session.mix";

    /// @brief The zone around the recorder write.
    inline constexpr const char* K_SESSION_RECORDER_ZONE = "session.recorder";

    /// @brief The zone around the metronome.
    inline constexpr const char* K_SESSION_METRONOME_ZONE = "session.metronome";

    /// @brief The group of the zones of a graph pass.
    inline constexpr const char* K_GRAPH_GROUP = "Graph";

    /// @brief The group of the zones of a session renderer.
    inline constexpr const char* K_SESSION_GROUP = "Session";

    /// @brief The group of the zones inside a node.
    inline constexpr const char* K_NODE_GROUP = "Node";

    /// @brief The group of the zones inside the room node.
    inline constexpr const char* K_ROOM_GROUP = "Room";

    /// @brief The zone around the tail render of one source stage.
    inline constexpr const char* K_ROOM_TAIL_ZONE = "room.tail";

    /// @brief The zone around the modal render of one source stage.
    inline constexpr const char* K_ROOM_MODAL_ZONE = "room.modal";

    /// @brief The zone around the pair renders that feed the ears.
    inline constexpr const char* K_ROOM_PAIR_ZONE = "room.pair";

    /// @brief The zone around the ears output.
    inline constexpr const char* K_ROOM_EARS_ZONE = "room.ears";

    /// @brief The zone around the microphone outputs.
    inline constexpr const char* K_ROOM_MICROPHONES_ZONE = "room.microphones";

    /// @brief The unit of a count.
    inline constexpr const char* K_COUNT_UNIT = "count";

    /// @brief The counter of blocks that arrived more than 1.5 block periods after the last.
    inline constexpr const char* K_ARRIVAL_GAP_COUNTER = "device.arrival_gap";

    /// @brief The counter of blocks whose processing passed their block period.
    inline constexpr const char* K_OVERRUN_COUNTER = "device.overrun";

    /// @brief The counter of Newton solves that did not converge.
    inline constexpr const char* K_NON_CONVERGED_COUNTER = "solver.non_converged";

    /// @brief The counter of Newton solves that fell back to the last finite state.
    inline constexpr const char* K_NAN_FALLBACK_COUNTER = "solver.nan_fallback";

    /// @brief The counter of Newton solves.
    inline constexpr const char* K_SOLVES_COUNTER = "solver.solves";

    /// @brief The counter of the most iterations one solve took.
    inline constexpr const char* K_WORST_ITERATIONS_COUNTER = "solver.worst_iterations";

    /// @brief The counter of Newton solves of the tube stages.
    inline constexpr const char* K_NEWTON_SOLVES_COUNTER = "newton.solves";

    /// @brief The counter of Newton solves that stopped at their iteration cap.
    inline constexpr const char* K_NEWTON_CAPS_COUNTER = "newton.iteration_caps";

    /// @brief The counter of Newton solves that met a non-finite step.
    inline constexpr const char* K_NEWTON_NON_FINITE_COUNTER = "newton.non_finite_steps";

    /// @brief The counter of the most iterations one Newton solve took.
    inline constexpr const char* K_NEWTON_WORST_ITERATIONS_COUNTER = "newton.worst_iterations";

    /// @brief The counter of samples an output clamp cut or found non-finite.
    inline constexpr const char* K_CLAMPED_COUNTER = "output.clamped";
    /// @brief Holds the names of the regions of the JMC 80 node.
    namespace jmc80
    {
        /// @brief The group of the JMC 80 regions.
        inline constexpr const char* K_GROUP = "Jmc80";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "jmc80.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "jmc80.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "jmc80.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "jmc80.downsample";

        /// @brief The zone around the linear stages after the decimator.
        inline constexpr const char* K_POST_ZONE = "jmc80.post";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "jmc80.clamp";
    } // namespace jmc80

    /// @brief Holds the names of the regions of the 5051 node.
    namespace amp5051
    {
        /// @brief The group of the 5051 regions.
        inline constexpr const char* K_GROUP = "Amp5051";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "amp5051.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "amp5051.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "amp5051.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "amp5051.downsample";

        /// @brief The zone around the linear stages after the decimator.
        inline constexpr const char* K_POST_ZONE = "amp5051.post";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "amp5051.clamp";
    } // namespace amp5051

    /// @brief Holds the names of the regions of the Mark IIK node.
    namespace mark2k
    {
        /// @brief The group of the Mark IIK regions.
        inline constexpr const char* K_GROUP = "Mark2k";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "mark2k.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "mark2k.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "mark2k.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "mark2k.downsample";

        /// @brief The zone around the linear stages after the decimator.
        inline constexpr const char* K_POST_ZONE = "mark2k.post";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "mark2k.clamp";
    } // namespace mark2k

    /// @brief Holds the names of the regions of the HV-4 node.
    namespace hv4
    {
        /// @brief The group of the HV-4 regions.
        inline constexpr const char* K_GROUP = "Hv4";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "hv4.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "hv4.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "hv4.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "hv4.downsample";

        /// @brief The zone around the linear stages after the decimator.
        inline constexpr const char* K_POST_ZONE = "hv4.post";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "hv4.clamp";
    } // namespace hv4

    /// @brief Holds the names of the regions of the JMC 90 node.
    namespace jmc90
    {
        /// @brief The group of the JMC 90 regions.
        inline constexpr const char* K_GROUP = "Jmc90";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "jmc90.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "jmc90.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "jmc90.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "jmc90.downsample";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "jmc90.clamp";
    } // namespace jmc90

    /// @brief Holds the names of the regions of the Mark VK node.
    namespace mark5k
    {
        /// @brief The group of the Mark VK regions.
        inline constexpr const char* K_GROUP = "Mark5k";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "mark5k.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "mark5k.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "mark5k.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "mark5k.downsample";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "mark5k.clamp";
    } // namespace mark5k

    /// @brief Holds the names of the regions of the Rektifier node.
    namespace rektifier
    {
        /// @brief The group of the Rektifier regions.
        inline constexpr const char* K_GROUP = "Rektifier";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "rektifier.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "rektifier.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "rektifier.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "rektifier.downsample";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "rektifier.clamp";
    } // namespace rektifier

    /// @brief Holds the names of the regions of the Triple Krown node.
    namespace triple_krown
    {
        /// @brief The group of the Triple Krown regions.
        inline constexpr const char* K_GROUP = "TripleKrown";

        /// @brief The zone around the input scale and the stages before the oversampler.
        inline constexpr const char* K_INPUT_ZONE = "triple_krown.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "triple_krown.upsample";

        /// @brief The zone around the oversampled loop of every stage.
        inline constexpr const char* K_LOOP_ZONE = "triple_krown.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "triple_krown.downsample";

        /// @brief The zone around the output clamp.
        inline constexpr const char* K_CLAMP_ZONE = "triple_krown.clamp";
    } // namespace triple_krown

    /// @brief Holds the names of the regions of the Tube Dreamer node.
    namespace tubedreamer
    {
        /// @brief The group of the Tube Dreamer regions.
        inline constexpr const char* K_GROUP = "TubeDreamer";

        /// @brief The zone around the input scale.
        inline constexpr const char* K_INPUT_ZONE = "tubedreamer.input";

        /// @brief The zone around the upsampler.
        inline constexpr const char* K_UPSAMPLE_ZONE = "tubedreamer.upsample";

        /// @brief The zone around the clip and tone blocks run per oversampled sample.
        inline constexpr const char* K_LOOP_ZONE = "tubedreamer.oversampled_loop";

        /// @brief The zone around the decimator.
        inline constexpr const char* K_DOWNSAMPLE_ZONE = "tubedreamer.downsample";

        /// @brief The zone around the level gain.
        inline constexpr const char* K_OUTPUT_ZONE = "tubedreamer.output";
    } // namespace tubedreamer
} // namespace SushiDSP::profile::names
