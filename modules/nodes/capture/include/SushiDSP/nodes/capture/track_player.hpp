/**************************************************************************/
/* track_player.hpp                                                       */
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
 * @file track_player.hpp
 * @brief Declares the mixer that plays clip timelines at the transport's position and speed.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

#include <SushiDSP/nodes/capture/block_walk.hpp>
#include <SushiDSP/nodes/capture/take.hpp>
#include <SushiDSP/nodes/capture/take_library.hpp>
#include <SushiDSP/nodes/capture/track_timeline.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>
#include <SushiDSP/nodes/capture/vari_rate_reader.hpp>
#include <SushiDSP/foundation/core/rt_counter.hpp>
#include <SushiDSP/foundation/core/rt_counter_report.hpp>
#include <SushiDSP/foundation/core/rt_swap_slot.hpp>

namespace SushiDSP
{
    /// @brief Says what a lane gave over a block.
    enum class LaneSound : std::uint8_t
    {
        None,    ///< No clip sounded.
        Dry,     ///< A clip sounded that a rig is still to run over.
        Rendered ///< A clip sounded that came out of a rig.
    };

    /// @brief Mixes up to K_MAX_TRACKS clip timelines into one output at the transport's position
    /// and the transport's playback speed. Each lane carries its own timeline, gain, pan, mute
    /// and solo; the control thread sets all five and the audio thread only reads them, so a
    /// lane can be replaced under a running mix without a lock. process() adds into the output
    /// rather than overwriting it, so the caller clears or fills the buffer first.
    /// @see the arrangement view design spec in the version history sections 5 and 5a
    class TrackPlayer
    {
        public:
            /// @brief Caps how many tracks the player mixes.
            static constexpr std::size_t K_MAX_TRACKS = 8;

            /// @brief Caps the block size prepare() sizes the speed converters for.
            static constexpr std::uint32_t K_MAX_BLOCK_FRAMES = 4096u;

            /// @brief Marks the playback speed at which a clip is copied rather than converted.
            static constexpr std::uint64_t K_UNITY_SPEED_Q32 = 1ull << 32;

            /// @brief Holds what the audio thread counts instead of logging.
            struct Counters
            {
                    /// @brief Calls that arrived with no output buffer or no channel and wrote
                    /// nothing.
                    RtCounter empty_call;

                    /// @brief Blocks played at unity speed because they were longer than the
                    /// prepared size, or because the transport's speed was 0.
                    RtCounter forced_unity_speed;

                    /// @brief Adds both counters to @p reporter under their names.
                    void add_to(RtCounterReporter& reporter) const
                    {
                        reporter.add("player_empty_call", empty_call);
                        reporter.add("player_forced_unity_speed", forced_unity_speed);
                    }
            };

            TrackPlayer() = default;

            TrackPlayer(const TrackPlayer&) = delete;
            TrackPlayer& operator=(const TrackPlayer&) = delete;

            /// @brief Sizes every lane's speed converter for the largest block process() will carry.
            /// Control thread; allocates.
            /// @param max_block_frames Largest frames a single process() will ask for; anything above
            /// K_MAX_BLOCK_FRAMES is capped there.
            void prepare(std::uint32_t max_block_frames);

            /// @brief Returns the library owning every take a lane's clips borrow. Control thread.
            TakeLibrary& takes() noexcept;

            /// @brief Replaces one lane's clips. Control thread; publishes through the lane's slot.
            /// @param track Lane index; out of range does nothing.
            /// @param timeline The lane's new clips. Null does nothing.
            void set_timeline(std::size_t track, std::unique_ptr<TrackTimeline> timeline);

            /// @brief Publishes one whole take to a lane as a single clip starting at frame 0. The
            /// take is handed to takes() and the clip borrows it back from there. Control thread.
            /// @param index Track index; out of range does nothing.
            /// @param take The take to play, already fully built. Null does nothing.
            void set_take(std::size_t index, std::unique_ptr<Take> take);

            /// @brief Sets a track's linear gain. Control thread.
            /// @param index Track index; out of range does nothing.
            /// @param gain The linear gain applied to every sample of the track.
            void set_gain(std::size_t index, float gain);

            /// @brief Sets a track's pan position. Control thread.
            /// @param index Track index; out of range does nothing.
            /// @param pan -1 hard left, 0 centre, +1 hard right; clamped to that range.
            void set_pan(std::size_t index, float pan);

            /// @brief Silences or unsilences a track. Control thread.
            /// @param index Track index; out of range does nothing.
            /// @param muted True to drop the track from the mix.
            void set_mute(std::size_t index, bool muted);

            /// @brief Marks a track as soloed. Control thread.
            /// @param index Track index; out of range does nothing.
            /// @param soloed True to make this track one of the only ones heard.
            void set_solo(std::size_t index, bool soloed);

            /// @brief Frees what the audio thread has provably moved past. Reclaims every lane slot
            /// first and only then collects the library: the other order would free a take a retired
            /// timeline still names. Control thread; call it periodically, for instance once per GUI
            /// frame.
            /// @see the arrangement view design spec in the version history section 5
            void reclaim();

            /// @brief Adds every audible lane's clips into the output at the transport's position.
            /// @param outputs One writable buffer of at least frames samples per output channel.
            /// @pre prepare() has been called with at least frames whenever the speed is not unity.
            /// @see modules/nodes/capture/README.md, "What `TrackPlayer::process` mixes"
            void process(float* const* outputs, std::uint32_t channels, std::uint32_t frames,
                         Transport& transport);

            /// @brief Adds one lane's clips into the output at the transport's position, before the
            /// lane's fader: at unity gain, a mono take on every channel, whatever the lane's gain,
            /// pan, mute and solo say. This is what feeds a lane into a rig of its own.
            /// @param track Lane index; out of range adds nothing.
            /// @param outputs One writable buffer of at least frames samples per output channel.
            /// @pre Each lane is rendered at most once a block, by this call or by process().
            /// @return What sounded, which LaneSource of the lane decides.
            LaneSound process_lane(std::size_t track, float* const* outputs,
                                   std::uint32_t channels, std::uint32_t frames,
                                   Transport& transport);

            /// @brief Reports a track's gain. Either thread.
            /// @param index Track index.
            /// @return The linear gain, or 0 for an index out of range.
            float gain(std::size_t index) const;

            /// @brief Reports a track's pan position. Either thread.
            /// @param index Track index.
            /// @return The pan in [-1, 1], or 0 for an index out of range.
            float pan(std::size_t index) const;

            /// @brief Reports whether a track is muted. Either thread.
            /// @param index Track index.
            /// @return True when the track is muted; false for an index out of range.
            bool muted(std::size_t index) const;

            /// @brief Reports whether a track is soloed. Either thread.
            /// @param index Track index.
            /// @return True when the track is soloed; false for an index out of range.
            bool soloed(std::size_t index) const;

            /// @brief Returns what the audio thread counted; read it on the control thread.
            [[nodiscard]] const Counters& counters() const noexcept;

        private:
            /// @brief Converts one clip to the transport's speed and remembers where it stands.
            /// Audio thread only.
            struct SpeedLeg
            {
                    VariRateReader reader;          ///< Holds the converter and its history.
                    std::uint64_t take_frame{0};    ///< Holds the take frame it continues from.
                    std::uint64_t position{0};      ///< Holds the timeline frame it expects next.
                    std::uint64_t clip_start{0};    ///< Holds the start of the clip it is inside.
                    std::uint64_t speed_q32{0};     ///< Holds the speed its history was filled at.
                    bool primed{false};             ///< Marks its history as one to go on from.
            };

            /// @brief One lane's clips, its speed converters and its four mix controls.
            struct Track
            {
                    /// @brief Holds the clips the audio thread reads, swappable under a running mix.
                    RtSwapSlot<TrackTimeline> timeline;

                    /// @brief Converts the lane's clips: two, so that both sides of a cross-fade
                    /// keep their history. A clip takes the one of its index's parity.
                    std::array<SpeedLeg, 2> legs;

                    /// @brief Holds the linear gain applied to every sample of the track.
                    std::atomic<float> gain{1.0f};

                    /// @brief Holds the pan position in [-1, 1].
                    std::atomic<float> pan{0.0f};

                    /// @brief Marks the track as dropped from the mix.
                    std::atomic<bool> muted{false};

                    /// @brief Marks the track as one of the only ones heard.
                    std::atomic<bool> soloed{false};
            };

            /// @brief Carries the three gains one lane mixes at, so a run signature stays short.
            struct MixGains
            {
                    float left;  ///< Holds the left gain, pan and track gain folded in.
                    float right; ///< Holds the right gain, pan and track gain folded in.
                    float mono;  ///< Holds the track gain alone, for an output of one channel.
            };

            /// @brief Adds the lanes in [first, last) into the output. With the fader, a lane is
            /// mixed at its gain and pan when mute and solo leave it audible; without, every lane
            /// in the range is added at unity.
            /// @return What the last of those lanes to sound gave.
            LaneSound mix_lanes(std::size_t first, std::size_t last, bool with_fader,
                                float* const* outputs, std::uint32_t channels,
                                std::uint32_t frames, Transport& transport);

            /// @brief Adds what a lane plays over one run of the block.
            /// @param unity True to copy the clips rather than convert them.
            /// @return True when a clip sounds in the run.
            bool mix_lane_run(Track& track, const TrackTimeline& lane, const BlockRun& run,
                              bool unity, float* const* outputs, std::uint32_t channels,
                              MixGains gains) noexcept;

            /// @brief Returns the timeline distance a run of output frames covers.
            /// @param speed_q32 Timeline frames per output frame, in 32.32 fixed point.
            static std::uint64_t distance_covered(std::uint32_t output_frames,
                                                  std::uint64_t speed_q32) noexcept;

            /// @brief Adds one clip's samples into the output over a contiguous run of frames.
            /// @param left_source The left samples to read, starting at the run's first frame.
            /// @param right_source The right samples to read, starting at the run's first frame.
            /// @param offset The first output frame this run writes.
            /// @param clip The clip the run belongs to, which carries its level and its fades.
            /// @param clip_frame How far into the clip the run's first frame lies.
            /// @param speed_q32 Timeline frames per output frame, in 32.32 fixed point.
            /// @param gains The lane's three mix gains.
            static void mix_run(const float* left_source, const float* right_source,
                                float* const* outputs, std::uint32_t channels, std::uint32_t offset,
                                std::uint32_t count, const Clip& clip, std::uint64_t clip_frame,
                                std::uint64_t speed_q32, MixGains gains) noexcept;

            /// @brief Adds one clip's samples into the output by copying the take, which is what
            /// makes unity speed carry the take's own samples bit for bit.
            /// @param offset The first output frame this run writes.
            /// @param count How many frames this run covers.
            /// @param clip_frame How far into the clip the run's first frame lies.
            /// @param gains The lane's three mix gains.
            static void mix_clip_at_unity(const Clip& clip, float* const* outputs,
                                          std::uint32_t channels, std::uint32_t offset,
                                          std::uint32_t count, std::uint64_t clip_frame,
                                          MixGains gains) noexcept;

            /// @brief Adds one clip's samples into the output through the lane's speed converter,
            /// resetting that converter whenever the run does not continue the one before it.
            /// @param leg The converter that carries the clip's history.
            /// @param offset The first output frame this run writes.
            /// @param clip_frame How far into the clip the run's first frame lies.
            /// @param position The timeline frame the run's first output frame belongs to.
            /// @param speed_q32 Timeline frames per output frame, in 32.32 fixed point.
            void mix_clip_at_speed(SpeedLeg& leg, const Clip& clip, float* const* outputs,
                                   std::uint32_t channels, std::uint32_t offset,
                                   std::uint32_t count, std::uint64_t clip_frame,
                                   std::uint64_t position, std::uint64_t speed_q32,
                                   MixGains gains) noexcept;

            /// @brief Owns every take the lanes' clips borrow. Declared before tracks_ so that it
            /// outlives every TrackTimeline whose destructor releases into it.
            TakeLibrary takes_;

            /// @brief Holds every lane's clips, converter and mix controls.
            std::array<Track, K_MAX_TRACKS> tracks_;

            /// @brief Holds what the audio thread counted.
            Counters counters_;

            /// @brief Receives one converted run before it is mixed, so no lane allocates.
            std::array<std::array<float, K_MAX_BLOCK_FRAMES>, 2> scratch_{};

            /// @brief Holds the largest block prepare() sized the converters for.
            std::uint32_t prepared_block_frames_{0};
    };
} // namespace SushiDSP
