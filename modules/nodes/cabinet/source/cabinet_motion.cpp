/**************************************************************************/
/* cabinet_motion.cpp                                                     */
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
 * @file cabinet_motion.cpp
 * @brief Implements the solving of a whole cabinet.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_motion.hpp>

#include <algorithm>
#include <array>
#include <cmath>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

#include "complex_system.hpp"

namespace SushiDSP
{
    namespace
    {
        using Complex = std::complex<double>;

        /// @brief Holds the share of its energy the air behind a cone loses in a cycle.
        constexpr double K_CONE_AIR_LOSS = 0.1;

        /// @brief Holds one speaker of the system while it is solved.
        struct Driver
        {
                const ConeModel* cone;
                const SpeakerModel* speaker;
                double pocket; ///< Holds the volume of air between the cone and its basket.
        };

        /// @brief Holds how one speaker answers its voltage and the pressure behind it.
        struct Answer
        {
                ConeMotion motion;
                Complex force;         ///< Holds the force on the coil for 1 V.
                Complex force_pressed; ///< Holds the force on the coil for 1 Pa behind the cone.
                Complex flow;          ///< Holds the flow for 1 V.
                Complex flow_pressed;  ///< Holds the flow for 1 Pa behind the cone.
        };

        /// @brief Adds up the flow of a cone.
        Complex flow_of(const ConeModel& cone, const std::vector<Complex>& speeds)
        {
            Complex sum = 0.0;
            for (std::size_t ring = 0; ring < speeds.size(); ++ring)
            {
                sum += speeds[ring] * cone.rings()[ring].area_m2;
            }
            return sum;
        }

        /// @brief Joins a cone to its voice coil at one frequency.
        Answer answer_of(const Driver& driver, double hz)
        {
            Answer answer;
            answer.motion = driver.cone->move(hz);
            const double motor = driver.speaker->motor_tm;
            const Complex impedance = driver.speaker->blocked_impedance(hz);
            const Complex by_force = answer.motion.by_force[ConeModel::neck()];
            const Complex by_pressure = answer.motion.by_pressure[ConeModel::neck()];
            const Complex held = 1.0 / (impedance + motor * motor * by_force);
            answer.force = motor * held;
            answer.force_pressed = motor * motor * by_pressure * held;
            const Complex flow = flow_of(*driver.cone, answer.motion.by_force);
            answer.flow = flow * answer.force;
            // The pressure is counted against the cone, as a cone moving out leaves a vacuum.
            answer.flow_pressed =
                flow * answer.force_pressed - flow_of(*driver.cone, answer.motion.by_pressure);
            return answer;
        }

        /// @brief Holds the pressure behind every cone and the flow each one takes from the box.
        struct Coupling
        {
                std::vector<Complex> pressures;
                std::vector<Complex> flows;
        };

        /// @brief Solves the speakers of one box together.
        Coupling couple(const std::vector<Driver>& drivers, const std::vector<Answer>& answers,
                        const CavityResponse& cavity, double hz)
        {
            const std::size_t count = drivers.size();
            std::vector<Complex> pocket;
            for (const Driver& driver : drivers)
            {
                const double give = 2.0 * Acoustics::K_PI * hz * driver.pocket /
                                    (Acoustics::K_AIR_DENSITY * Acoustics::K_SOUND_SPEED *
                                     Acoustics::K_SOUND_SPEED);
                pocket.emplace_back(K_CONE_AIR_LOSS * give, give);
            }

            // p = Z (U - Y p) and U = a + c p give (1 + Z (Y - c)) p = Z a; Z holds the windows.
            std::vector<Complex> system(count * count);
            Coupling result;
            result.pressures.assign(count, 0.0);
            for (std::size_t row = 0; row < count; ++row)
            {
                for (std::size_t column = 0; column < count; ++column)
                {
                    const Complex windows(0.0, row == column
                                                   ? 2.0 * Acoustics::K_PI * hz *
                                                         drivers[row].speaker->window_mass()
                                                   : 0.0);
                    const Complex pressure = cavity.pressure[row * count + column] + windows;
                    system[row * count + column] =
                        pressure * (pocket[column] - answers[column].flow_pressed) +
                        (row == column ? 1.0 : 0.0);
                    result.pressures[row] += pressure * answers[column].flow;
                }
            }
            Detail::solve_system(system, result.pressures, count, 1);
            for (std::size_t driver = 0; driver < count; ++driver)
            {
                result.flows.push_back(answers[driver].flow +
                                       (answers[driver].flow_pressed - pocket[driver]) *
                                           result.pressures[driver]);
            }
            return result;
        }

        /// @brief Joins the rings of a cone two by two, which is finer than any wave heard.
        std::vector<ConeRing> joined(const std::vector<ConeRing>& rings)
        {
            std::vector<ConeRing> result;
            for (std::size_t ring = 0; ring < rings.size(); ring += 2)
            {
                ConeRing sum = rings[ring];
                if (ring + 1 < rings.size())
                {
                    const ConeRing& next = rings[ring + 1];
                    const double area = sum.area_m2 + next.area_m2;
                    sum.radius_m =
                        (sum.radius_m * sum.area_m2 + next.radius_m * next.area_m2) / area;
                    sum.front_m = (sum.front_m * sum.area_m2 + next.front_m * next.area_m2) / area;
                    sum.area_m2 = area;
                }
                result.push_back(sum);
            }
            return result;
        }

        /// @brief Adds one frequency to what a speaker moves.
        void add_flows(SpeakerFlow& speaker, const Driver& driver, const Answer& answer,
                       Complex pressure)
        {
            const Complex force = answer.force + answer.force_pressed * pressure;
            const std::vector<ConeRing>& rings = driver.cone->rings();
            const auto flow = [&](std::size_t ring)
            {
                return ring < rings.size() ? (answer.motion.by_force[ring] * force -
                                              answer.motion.by_pressure[ring] * pressure) *
                                                 rings[ring].area_m2
                                           : Complex(0.0);
            };
            for (std::size_t ring = 0; ring < rings.size(); ring += 2)
            {
                speaker.flows.push_back(flow(ring) + flow(ring + 1));
            }
            speaker.currents.push_back(force / driver.speaker->motor_tm);
        }

        /// @brief Lists the steps: each one where the box rings, wider ones above.
        std::vector<std::size_t> make_bins()
        {
            struct Stretch
            {
                    std::size_t end;
                    std::size_t step;
            };
            constexpr std::array<Stretch, 4> K_STRETCHES{
                {{344, 1}, {688, 4}, {1376, 8}, {3424, 16}}};
            std::vector<std::size_t> bins;
            std::size_t bin = 1;
            for (const Stretch& stretch : K_STRETCHES)
            {
                // Each stretch starts on a multiple of its own step.
                bin = (bin + stretch.step - 1) / stretch.step * stretch.step;
                for (; bin < stretch.end; bin += stretch.step)
                {
                    bins.push_back(bin);
                }
            }
            bins.push_back(K_STRETCHES.back().end);
            return bins;
        }
    } // namespace

    const std::vector<std::size_t>& solved_bins()
    {
        static const std::vector<std::size_t> K_BINS = make_bins();
        return K_BINS;
    }

    double bin_frequency(std::size_t bin) noexcept
    {
        return static_cast<double>(bin) * K_COMPUTED_RATE / static_cast<double>(K_COMPUTED_LENGTH);
    }

    CabinetMotion solve_cabinet(const CabinetBuild& build,
                                const std::vector<const ConeModel*>& cones)
    {
        CabinetMotion motion;
        std::vector<Driver> drivers;
        std::vector<CavityPiston> pistons;
        for (std::size_t place = 0; place < cones.size(); ++place)
        {
            if (cones[place] == nullptr)
            {
                continue;
            }
            const ConeModel& cone = *cones[place];
            const SpeakerModel& speaker = cone.speaker();
            const double depth = -cone.rings()[ConeModel::neck()].front_m;
            // The magnet fills the rest of the basket.
            drivers.push_back({&cone, &speaker, speaker.cone_area_m2 * depth / 3.0});
            pistons.push_back({speaker_place(build, place), speaker.cone_radius_m()});
            motion.speakers.push_back({speaker_place(build, place), joined(cone.rings()), {}, {}});
        }
        const CavityModel cavity(build, pistons);
        motion.patches = cavity.patches();
        if (drivers.empty())
        {
            motion.patch_flows.assign(solved_bins().size() * motion.patches.size(), 0.0);
            return motion;
        }

        for (const std::size_t bin : solved_bins())
        {
            const double hz = bin_frequency(bin);
            std::vector<Answer> answers;
            for (std::size_t place = 0; place < drivers.size(); ++place)
            {
                // Speakers of one kind answer alike.
                const auto same = std::find_if(drivers.begin(),
                                               drivers.begin() + static_cast<std::ptrdiff_t>(place),
                                               [&](const Driver& other)
                                               {
                                                   return other.cone == drivers[place].cone;
                                               });
                const auto known = static_cast<std::size_t>(same - drivers.begin());
                answers.push_back(known < place ? answers[known] : answer_of(drivers[place], hz));
            }
            const CavityResponse air = cavity.respond(hz);
            const Coupling coupling = couple(drivers, answers, air, hz);
            for (std::size_t place = 0; place < drivers.size(); ++place)
            {
                add_flows(motion.speakers[place], drivers[place], answers[place],
                          coupling.pressures[place]);
            }
            for (std::size_t patch = 0; patch < motion.patches.size(); ++patch)
            {
                Complex flow = 0.0;
                for (std::size_t place = 0; place < drivers.size(); ++place)
                {
                    flow -= air.opening[patch * drivers.size() + place] * coupling.flows[place];
                }
                motion.patch_flows.push_back(flow);
            }
        }
        return motion;
    }
} // namespace SushiDSP
