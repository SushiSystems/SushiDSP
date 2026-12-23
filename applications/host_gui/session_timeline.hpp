/**************************************************************************/
/* session_timeline.hpp                                                   */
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

/** @file session_timeline.hpp
 *  @brief Declares the host's track, clip and recording state and the players it drives.
 *  @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/nodes/capture/metronome.hpp>
#include <SushiDSP/nodes/capture/musical_clock.hpp>
#include <SushiDSP/nodes/capture/take.hpp>
#include <SushiDSP/nodes/capture/track_player.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

#include "arrangement.hpp"
#include "arrangement_desk.hpp"
#include "arrangement_history.hpp"
#include "audio_files.hpp"
#include "clip_lanes.hpp"
#include "session_recorder.hpp"
#include "take_reader.hpp"
#include "take_store.hpp"
#include "tape_deck.hpp"

/// @brief Owns the host's arrangement - the lanes, their clips, the re-amp leg, the tempo and the
/// recorder - and keeps the audible players in step with it. GUI thread only. It knows nothing of
/// the rig's topology.
/// @see applications/host_gui/README.md, "What a lane plays"
class SessionTimeline final : public ClipLanes, public ArrangementDesk, public TapeDeck
{
    public:
        /// @brief Names one run of a take on a lane.
        using ClipPlacement = ::ClipPlacement;

        /// @brief Caps how many lanes the arrangement carries, which is what the player mixes.
        static constexpr std::size_t K_MAX_TRACKS = SushiDSP::TrackPlayer::K_MAX_TRACKS;

        /// @param info The sample rate, block size and channel count the timeline is prepared at.
        /// @param files Reads the takes and writes the recordings; it outlives the timeline. The
        /// default is the filesystem.
        /// @param make_reader Builds what reads the takes; the default reads each within the call
        /// that names it.
        explicit SessionTimeline(
            const SushiDSP::PrepareInfo& info,
            SushiDSP::host::AudioFiles& files = SushiDSP::host::disk_audio_files(),
            const MakeTakeReader& make_reader = make_immediate_take_reader);

        /// @brief Reports how many playback lanes the arrangement carries.
        std::size_t track_count() const noexcept override
        {
            return lanes_.size();
        }

        /// @brief Appends an empty lane at index track_count() - 1, with default_track_name() and
        /// track_palette_color() of that index. Control thread only.
        /// @param error_out Receives the failure message when the arrangement already carries
        /// K_MAX_TRACKS lanes.
        /// @return True when the arrangement now carries one more lane.
        bool add_track(std::string& error_out);

        /// @brief Removes a lane and leaves every file its clips read on disk. Every lane after it
        /// moves down one index, so a caller holding an index above the removed one must lower it by
        /// one. Control thread only.
        /// @param index Lane index; out of range does nothing and reports failure.
        /// @param error_out Receives the failure message when the index is out of range.
        /// @return True when the arrangement no longer carries that lane.
        bool remove_track(std::size_t index, std::string& error_out);

        /// @brief Removes a lane the way remove_track() does and then deletes from disk each file
        /// only that lane's clips read, leaving a file another lane still reads alone. Every lane
        /// after it moves down one index. Control thread only; it touches the filesystem.
        /// @param index Lane index; out of range does nothing and reports failure.
        /// @param error_out Receives the failure message when the index is out of range or a file
        /// could not be deleted; the lane is gone either way once the index was in range.
        /// @return True when the lane is gone and every file it alone read is deleted.
        bool remove_track_and_files(std::size_t index, std::string& error_out);

        /// @brief Reports a lane's colour.
        /// @param index Lane index.
        /// @return The colour, or 0 for an index out of range.
        TrackColor track_color(std::size_t index) const override;

        /// @brief Recolours a lane. Control thread only.
        /// @param index Lane index; out of range does nothing.
        /// @param color The new colour, packed as 0xRRGGBBAA.
        void set_track_color(std::size_t index, TrackColor color) override;

        /// @brief Reports the name add_track() gives a lane at an index, which is "Track" and the
        /// one-based index.
        /// @param index Lane index.
        /// @return The name.
        static std::string default_track_name(std::size_t index);

        /// @brief Takes in the files that were read and reclaims the takes both players have
        /// retired. Control thread only; call once per GUI frame.
        void reclaim();

        /// @brief Puts a file on a lane as one clip beginning at a timeline frame, over what is
        /// there, and names a lane that still has its first name after the file.
        /// @param error_out Receives why the file could not be read or that there is no such lane.
        /// @return True when the lane now holds the clip; the lane is left as it was otherwise.
        bool place_clip(std::size_t track, const std::string& path, std::uint64_t start_frame,
                        std::string& error_out) override;

        bool place_takes(std::size_t track, const std::vector<ClipPlacement>& takes,
                         std::string& error_out) override;

        /// @brief Removes one clip from a lane and republishes the lane. Control thread only.
        /// @param track Lane index; out of range does nothing and reports failure.
        /// @param clip_index The clip's index in start_frame order.
        /// @param error_out Receives the failure message when either index is out of range.
        /// @return True when the lane no longer holds that clip.
        bool remove_clip(std::size_t track, std::size_t clip_index, std::string& error_out);

        /// @brief Moves one clip to a new timeline frame. Control thread only.
        /// @param clip_index The clip's index in start_frame order.
        /// @param error_out Receives the failure message when either index is out of range.
        /// @return True when the clip now starts there.
        bool move_clip(std::size_t track, std::size_t clip_index, std::uint64_t start_frame,
                       std::string& error_out);

        /// @brief Reports how many clips a lane holds.
        /// @param track Lane index.
        /// @return The count, or 0 for an index out of range.
        std::size_t clip_count(std::size_t track) const;

        /// @brief Reports one of a lane's clips, in start_frame order.
        /// @param track Lane index.
        /// @param clip_index The clip's index in start_frame order.
        /// @return The clip, or a default-built one when either index is out of range.
        ClipPlacement clip(std::size_t track, std::size_t clip_index) const;

        /// @brief Has a lane play a file its rig was rendered into, from frame 0, instead of its
        /// clips; the clips stay as they are. The clips go on playing until the file is read.
        /// @param path The file, or "" to go back to the clips.
        /// @pre track is below track_count().
        void set_rendered_file(std::size_t track, const std::string& path);

        /// @brief Reads the file a lane plays instead of its clips, or "".
        /// @pre track is below track_count().
        const std::string& rendered_file(std::size_t track) const;

        /// @brief Replaces what every lane plays, as a project does when it is opened, and forgets
        /// the steps that could be undone.
        /// @pre next has as many lanes as arrangement().
        void restore(Arrangement next);

        const Arrangement& arrangement() const noexcept override;
        void commit(Arrangement next) override;
        bool can_undo() const noexcept override;
        bool can_redo() const noexcept override;
        void undo() override;
        void redo() override;
        const StoredTake* take(const std::string& path) const override;

        /// @brief The tempo and the meter every bar line, beat line and click is read from.
        SushiDSP::MusicalClock& musical_clock() noexcept override
        {
            return musical_clock_;
        }

        /// @brief The tempo and the meter, for a reader.
        const SushiDSP::MusicalClock& musical_clock() const noexcept
        {
            return musical_clock_;
        }

        /// @brief The click the host adds to the monitor path once the recorders have been written.
        SushiDSP::Metronome& metronome() noexcept override
        {
            return metronome_;
        }

        /// @brief The click, for a reader.
        const SushiDSP::Metronome& metronome() const noexcept
        {
            return metronome_;
        }

        /// @brief Empties a playback track of every clip, drops its name, returns it to the palette's
        /// colour for its index, and drops the re-amp take when that track was feeding it. Control
        /// thread only.
        /// @param index Track index; out of range does nothing.
        void clear_track(std::size_t index);

        /// @brief Reports a track's display name, which defaults to its file's stem.
        /// @param index Track index.
        /// @return The name, or "" for an index out of range.
        std::string track_name(std::size_t index) const override;

        /// @brief Renames a track. Control thread only.
        /// @param index Track index; out of range does nothing.
        /// @param name The new display name.
        void set_track_name(std::size_t index, const std::string& name) override;

        /// @brief Reports the file a track's first clip was loaded from.
        /// @param index Track index.
        /// @return The path, or "" when the track holds no clip.
        std::string track_path(std::size_t index) const;

        /// @brief Loads a track's clips a second time and publishes them at the same timeline
        /// frames, so a take recorded at a bar re-amps at that bar rather than at frame 0. Control
        /// thread only; does not change the input source.
        /// @param index Track index; an empty or out-of-range track clears the re-amp take instead.
        /// @param error_out Receives the failure message when a clip's file will not load.
        /// @return True when the re-amp leg now holds that track's arrangement.
        bool set_reamp_track(std::size_t index, std::string& error_out);

        /// @brief Drops the re-amp take, so the re-amp leg contributes silence. Control thread only.
        void clear_reamp_track();

        /// @brief Reports which track feeds the re-amp leg.
        /// @return The track index, or std::nullopt when no take is loaded there.
        std::optional<std::size_t> reamp_track() const
        {
            return reamp_track_;
        }

        /// @brief Arms a lane for recording. Control thread.
        /// @param track Lane index, or std::nullopt to arm none; an index out of range is read as
        /// std::nullopt.
        void set_record_track(std::optional<std::size_t> track) override;

        /// @brief Reports the lane armed for recording.
        std::optional<std::size_t> record_track() const override
        {
            return record_track_;
        }

        /// @brief Tells the timeline which lane is selected, where a take lands when none is armed.
        void set_selected_track(std::optional<std::size_t> track) noexcept;

        std::optional<std::size_t> landing_track() const override;

        /// @brief Returns what records takes onto the lanes.
        SessionRecorder& recorder() noexcept
        {
            return recorder_;
        }

        /// @brief Returns what records takes, for a reader.
        const SessionRecorder& recorder() const noexcept
        {
            return recorder_;
        }

        const RulerSpan& span() const noexcept override;
        void set_span(const RulerSpan& span) override;

        /// @brief The shared sample clock the audio callback advances once per block.
        SushiDSP::Transport& transport() noexcept override
        {
            return transport_;
        }

        /// @brief Reads the rate every take and the transport were prepared at, in Hz.
        double sample_rate() const noexcept override;

        /// @brief The shared sample clock, for a reader.
        const SushiDSP::Transport& transport() const noexcept override
        {
            return transport_;
        }

        /// @brief The playback tracks the callback mixes into the rig's output.
        SushiDSP::TrackPlayer& player() noexcept
        {
            return player_;
        }

        /// @brief The playback tracks, for a reader.
        const SushiDSP::TrackPlayer& player() const noexcept
        {
            return player_;
        }

        /// @brief The single-track player the callback adds into the rig's input buffer.
        SushiDSP::TrackPlayer& reamp_player() noexcept
        {
            return reamp_player_;
        }

        /// @brief Strips a path down to its file name without an extension.
        /// @param path The path to reduce.
        /// @return The stem, or "" for a path that ends in a separator.
        static std::string path_stem(const std::string& path);

    private:
        /// @brief Holds a lane's name and colour; what it plays is in arrangement_.
        struct LaneInfo
        {
                std::string name;     ///< Holds the lane's display name.
                TrackColor color = 0; ///< Holds the lane's colour, packed as 0xRRGGBBAA.
                std::string rendered; ///< Holds the file played instead of the clips, or "".
        };

        /// @brief Drops a lane from the list, plays the lanes that moved down where they now lie,
        /// silences the lane the list no longer reaches, and lowers every index that pointed above
        /// it.
        /// @return False, with the reason, when there is no such lane.
        bool erase_track(std::size_t index, std::string& error_out);

        /// @brief Lists the files a lane's clips read that no other lane's clips read.
        /// @param index Lane index.
        /// @return The paths, each once; empty for an index out of range.
        std::vector<std::string> files_only_track_reads(std::size_t index) const;

        /// @brief Shows an arrangement: asks for the files it names, lets the others go and plays
        /// it.
        void show(Arrangement next);

        /// @brief Builds what the player reads of a lane: its rendered file or its clips.
        std::unique_ptr<SushiDSP::TrackTimeline> played_lane(std::size_t index);

        /// @brief Gives the clips of files that came in their lengths, and plays every lane.
        void publish_lanes();

        /// @brief Names the rate, the block size and the width the timeline was prepared at.
        SushiDSP::PrepareInfo info_;

        SushiDSP::host::AudioFiles& files_;
        SushiDSP::Transport transport_;
        SushiDSP::MusicalClock musical_clock_;
        SushiDSP::Metronome metronome_;
        SushiDSP::TrackPlayer player_;
        SushiDSP::TrackPlayer reamp_player_;

        /// @brief Holds the lanes' names and colours, one entry for each lane of arrangement_.
        std::vector<LaneInfo> lanes_;

        Arrangement arrangement_;
        ArrangementHistory history_;

        /// @brief Holds the takes the clips play. Declared after player_, whose library owns them.
        TakeStore takes_;

        RulerSpan span_;
        std::optional<std::size_t> reamp_track_;
        std::optional<std::size_t> record_track_;
        std::optional<std::size_t> selected_track_;

        /// @brief Records onto the lanes; declared last, since it is built on the members above.
        SessionRecorder recorder_;
};
