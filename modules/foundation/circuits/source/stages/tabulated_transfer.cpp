/**************************************************************************/
/* tabulated_transfer.cpp                                                 */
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
 * @file tabulated_transfer.cpp
 * @brief Implements the tabulation of a stage's output over its input.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/stages/tabulated_transfer.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace SushiDSP
{
    namespace
    {
        /// @brief The most intervals a cell is cut into.
        constexpr int K_MOST_INTERVALS_IN_CELL = 256;

        /// @brief One knot of the table: where the grid stands, and the stage there.
        struct Knot
        {
                double excursion;
                StagePoint point;
        };

        /// @brief Finds the excursion an input asks for, inside [low, high]: Newton's step while it
        /// at least halves the one before it, and half the bracket otherwise.
        Knot knot_at(const StageTransfer& transfer, double input_volts, double low, double high)
        {
            constexpr int K_MOST_STEPS = 200;
            constexpr double K_SETTLED = 1.0e-13;
            Knot knot{low, transfer.at(low)};
            double last_step = high - low;
            for (int count = 0; count < K_MOST_STEPS; ++count)
            {
                const double error = knot.point.input_volts - input_volts;
                (error < 0.0 ? low : high) = knot.excursion;
                double step = -error / knot.point.input_slope;
                const double landing = knot.excursion + step;
                if (!(landing >= low && landing <= high) ||
                    std::fabs(step) > 0.5 * std::fabs(last_step))
                {
                    step = 0.5 * (low + high) - knot.excursion;
                }
                last_step = step;
                const double next = knot.excursion + step;
                knot = {next, transfer.at(next)};
                if (std::fabs(step) <= K_SETTLED * (1.0 + std::fabs(next)))
                {
                    break;
                }
            }
            return knot;
        }

        /// @brief Integrates the output over the input between two excursions, by eight-point
        /// Gauss-Legendre quadrature on panels no wider than two bends.
        double area_between(const StageTransfer& transfer, double low, double high)
        {
            constexpr std::array<double, 4> K_ABSCISSAE{0.1834346424956498, 0.5255324099163290,
                                                        0.7966664774136267, 0.9602898564975363};
            constexpr std::array<double, 4> K_WEIGHTS{0.3626837833783620, 0.3137066458778873,
                                                      0.2223810344533745, 0.1012285362903763};
            const int panels = std::max(
                1, static_cast<int>(std::ceil((high - low) / (2.0 * transfer.bend_volts()))));
            const double half = 0.5 * (high - low) / panels;
            double area = 0.0;
            for (int panel = 0; panel < panels; ++panel)
            {
                const double centre = low + half * (2.0 * panel + 1.0);
                for (std::size_t point = 0; point < K_ABSCISSAE.size(); ++point)
                {
                    for (const double side : {-1.0, 1.0})
                    {
                        const StagePoint at = transfer.at(centre + side * half * K_ABSCISSAE[point]);
                        area += half * K_WEIGHTS[point] * at.output_volts * at.input_slope;
                    }
                }
            }
            return area;
        }

        /// @brief Returns the quintic over a unit interval that meets the integral, the output and
        /// the output's slope at both of its knots.
        /// @param start The integral at the first knot.
        /// @param width The interval's width in volts of input.
        std::array<double, 6> quintic_between(const StagePoint& first, const StagePoint& last,
                                              double start, double area, double width)
        {
            const double slope = first.output_volts * width;
            const double curvature = first.output_slope * width * width;
            const double value_left = area - slope - 0.5 * curvature;
            const double slope_left = last.output_volts * width - slope - curvature;
            const double curvature_left = last.output_slope * width * width - curvature;
            return {start,
                    slope,
                    0.5 * curvature,
                    10.0 * value_left - 4.0 * slope_left + 0.5 * curvature_left,
                    -15.0 * value_left + 7.0 * slope_left - curvature_left,
                    6.0 * value_left - 3.0 * slope_left + 0.5 * curvature_left};
        }

        /// @brief Returns the largest distance between a quintic's slope and the stage's output at
        /// three places between the knots.
        double error_between(const StageTransfer& transfer, const std::array<double, 6>& c,
                             const Knot& first, const Knot& last, double width)
        {
            double largest = 0.0;
            for (const double t : {0.2, 0.5, 0.8})
            {
                const Knot inside = knot_at(transfer, first.point.input_volts + t * width,
                                            first.excursion, last.excursion);
                const double slope =
                    (c[1] +
                     t * (2.0 * c[2] + t * (3.0 * c[3] + t * (4.0 * c[4] + t * 5.0 * c[5])))) /
                    width;
                largest = std::max(largest, std::fabs(slope - inside.point.output_volts));
            }
            return largest;
        }
    } // namespace

    TabulatedTransfer::TabulatedTransfer(const StageTransfer& transfer)
    {
        const Knot lowest{transfer.lowest_excursion_volts(),
                          transfer.at(transfer.lowest_excursion_volts())};
        const Knot highest{transfer.highest_excursion_volts(),
                           transfer.at(transfer.highest_excursion_volts())};
        lowest_input_ = lowest.point.input_volts;
        highest_input_ = highest.point.input_volts;
        lowest_output_ = lowest.point.output_volts;
        highest_output_ = highest.point.output_volts;
        const double cell_width = (highest_input_ - lowest_input_) / K_CELL_COUNT;
        cells_per_volt_ = 1.0 / cell_width;
        const double allowed =
            K_RELATIVE_ERROR * std::min(std::fabs(lowest_output_), std::fabs(highest_output_));

        Knot cell_start = lowest;
        for (std::size_t cell = 0; cell < K_CELL_COUNT; ++cell)
        {
            const double first_input = lowest_input_ + cell_width * static_cast<double>(cell);
            for (int count = 1;; count *= 2)
            {
                const double width = cell_width / count;
                std::vector<Interval> cut;
                Knot low = cell_start;
                double integral = highest_antiderivative_;
                double error = 0.0;
                for (int index = 1; index <= count; ++index)
                {
                    const Knot high = knot_at(transfer, first_input + width * index, low.excursion,
                                              highest.excursion);
                    const double area = area_between(transfer, low.excursion, high.excursion);
                    cut.push_back(quintic_between(low.point, high.point, integral, area, width));
                    error = std::max(error, error_between(transfer, cut.back(), low, high, width));
                    integral += area;
                    low = high;
                }
                if (error <= allowed || count == K_MOST_INTERVALS_IN_CELL)
                {
                    cells_[cell] = {static_cast<double>(count), intervals_.size()};
                    intervals_.insert(intervals_.end(), cut.begin(), cut.end());
                    highest_antiderivative_ = integral;
                    cell_start = low;
                    break;
                }
            }
        }
        // An input one rounding under the table's end reads the last knot's values from here.
        const StagePoint& end = highest.point;
        cells_[K_CELL_COUNT] = {1.0, intervals_.size()};
        intervals_.push_back(quintic_between(end, end, highest_antiderivative_,
                                             end.output_volts * cell_width, cell_width));
    }
} // namespace SushiDSP
