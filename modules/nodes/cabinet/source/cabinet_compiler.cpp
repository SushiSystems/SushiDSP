/**************************************************************************/
/* cabinet_compiler.cpp                                                   */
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
 * @file cabinet_compiler.cpp
 * @brief Implements the compiling of a built cabinet into a response.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_compiler.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include <SushiDSP/foundation/io/response_conditioning.hpp>
#include <SushiDSP/foundation/math/fractional_delay.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_convolver.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_field.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_motion.hpp>
#include <SushiDSP/nodes/cabinet/cone_model.hpp>
#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds how many boxes and how many responses are kept.
        constexpr std::size_t K_KEPT_BOXES = 4;
        constexpr std::size_t K_KEPT_RESPONSES = 32;

        /// @brief Holds the share of a response's energy its end is cut at.
        constexpr double K_SILENCE = 1e-9;

        /// @brief Holds how long the cut end takes to fade, in samples.
        constexpr std::size_t K_END_FADE = 256;

        /// @brief Returns a build without what its response does not depend on.
        CabinetBuild heard_part(CabinetBuild build)
        {
            build.power_watts = 0.0f;
            for (CabinetSpeaker& speaker : build.speakers)
            {
                speaker.file.clear();
                speaker.hash.clear();
            }
            return build;
        }

        /// @brief Cuts a response where nothing is left to hear.
        void cut_silence(std::vector<float>& samples)
        {
            double whole = 0.0;
            for (const float sample : samples)
            {
                whole += static_cast<double>(sample) * static_cast<double>(sample);
            }
            double rest = 0.0;
            std::size_t end = samples.size();
            while (end > 0 && rest <= K_SILENCE * whole)
            {
                --end;
                rest += static_cast<double>(samples[end]) * static_cast<double>(samples[end]);
            }
            samples.resize(std::min(samples.size(), end + K_END_FADE));
            fade_out(samples, K_END_FADE);
        }

        /// @brief Adds a levelled sound, later and quieter.
        void add_sound(std::vector<float>& sum, const CabinetSource& source, double delay_s,
                       double gain)
        {
            const std::vector<float> placed =
                delayed(source.samples, delay_s * source.sample_rate, sum.size());
            for (std::size_t i = 0; i < sum.size(); ++i)
            {
                sum[i] += static_cast<float>(placed[i] * gain * source.gain);
            }
        }

        /// @brief Puts a finished entry in front and drops the oldest.
        template <typename Entry>
        void keep(std::deque<Entry>& entries, Entry entry, std::size_t most)
        {
            entries.push_front(std::move(entry));
            if (entries.size() > most)
            {
                entries.pop_back();
            }
        }
    } // namespace

    CabinetCompiler::CabinetCompiler(double sample_rate) : sample_rate_(sample_rate)
    {
    }

    CabinetCompiler::~CabinetCompiler() = default;
    CabinetCompiler::CabinetCompiler(CabinetCompiler&&) noexcept = default;
    CabinetCompiler& CabinetCompiler::operator=(CabinetCompiler&&) noexcept = default;

    const ConeModel& CabinetCompiler::cone_of(const std::string& model)
    {
        std::unique_ptr<ConeModel>& cone = cones_[model];
        if (cone == nullptr)
        {
            const SpeakerModel* const speaker = find_speaker_model(model);
            cone = std::make_unique<ConeModel>(speaker != nullptr ? *speaker
                                                                  : speaker_models().front());
        }
        return *cone;
    }

    std::shared_ptr<const CabinetMotion> CabinetCompiler::motion_of(const CabinetBuild& build,
                                                                    const std::vector<bool>& plated)
    {
        for (const Solved& solved : solved_)
        {
            if (solved.build == build && solved.plated == plated)
            {
                return solved.motion;
            }
        }
        std::vector<const ConeModel*> cones;
        for (std::size_t place = 0; place < build.speakers.size(); ++place)
        {
            cones.push_back(plated[place] ? nullptr : &cone_of(build.speakers[place].model));
        }
        auto motion = std::make_shared<const CabinetMotion>(solve_cabinet(build, cones));
        keep(solved_, Solved{build, plated, motion}, K_KEPT_BOXES);
        return motion;
    }

    CabinetSource CabinetCompiler::make(const CabinetBuild& build,
                                        const ComputedMicrophone& microphone,
                                        const CabinetSources& files)
    {
        std::vector<bool> plated;
        double nearest = std::numeric_limits<double>::infinity();
        for (std::size_t place = 0; place < files.size(); ++place)
        {
            plated.push_back(files[place] != nullptr);
            if (!plated.back())
            {
                nearest = std::min(nearest, distance_to_speaker(build, microphone, place));
            }
        }
        const double aimed = distance_to_speaker(build, microphone, microphone.speaker);
        std::vector<float> sum(CabinetConvolver::longest_response(sample_rate_), 0.0f);
        if (std::isfinite(nearest))
        {
            const std::shared_ptr<const CabinetMotion> motion = motion_of(build, plated);
            std::vector<float> heard = response_of(hear_cabinet(build, *motion, microphone),
                                                   nearest / Acoustics::K_SOUND_SPEED);
            cut_silence(heard);
            CabinetSource computed =
                make_cabinet_source(std::move(heard), K_COMPUTED_RATE, sample_rate_);
            if (std::find(plated.begin(), plated.end(), true) == plated.end())
            {
                return computed;
            }
            add_sound(sum, computed, 0.0, aimed / nearest);
        }
        for (std::size_t place = 0; place < files.size(); ++place)
        {
            if (plated[place])
            {
                // A file holds its own microphone, so only the way past the aimed one counts.
                const double distance = distance_to_speaker(build, microphone, place);
                add_sound(sum, *files[place],
                          std::max(0.0, distance - aimed) / Acoustics::K_SOUND_SPEED,
                          aimed / distance);
            }
        }
        cut_silence(sum);
        return make_cabinet_source(std::move(sum), sample_rate_, sample_rate_);
    }

    std::shared_ptr<const CabinetSource>
    CabinetCompiler::compile(const CabinetBuild& build, const ComputedMicrophone& microphone,
                             const CabinetSources& files)
    {
        const CabinetBuild heard = heard_part(within_limits(build));
        const std::size_t places = heard.speakers.size();
        const ComputedMicrophone placed = within_limits(microphone, places);
        CabinetSources sounds = files;
        sounds.resize(places, nullptr);
        std::vector<std::string> hashes;
        for (const CabinetSource* const sound : sounds)
        {
            hashes.push_back(sound != nullptr ? sound->hash : std::string());
        }
        for (const Compiled& compiled : compiled_)
        {
            if (compiled.build == heard && compiled.microphone == placed &&
                compiled.hashes == hashes)
            {
                return compiled.source;
            }
        }
        auto source = std::make_shared<const CabinetSource>(make(heard, placed, sounds));
        keep(compiled_, Compiled{heard, placed, std::move(hashes), source}, K_KEPT_RESPONSES);
        return source;
    }
} // namespace SushiDSP
