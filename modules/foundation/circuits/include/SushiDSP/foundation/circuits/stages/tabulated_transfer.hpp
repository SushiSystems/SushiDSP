/**************************************************************************/
/* tabulated_transfer.hpp                                                 */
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
 * @file tabulated_transfer.hpp
 * @brief Declares a stage's output over its input, and the integral of it, as a table.
 * @author Mustafa Garip
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include <SushiDSP/foundation/circuits/stages/stage_transfer.hpp>

namespace SushiDSP
{
    /// @brief The output of a stage and its antiderivative over the input, read from quintics that
    /// meet in the integral, the output and the output's slope. Cells of one width are found by a
    /// multiplication, and each is cut into as many intervals as its bends need.
    class TabulatedTransfer
    {
        public:
            /// @brief Bounds the error of output() at three places between two knots, as a share of
            /// the smaller of the two outputs the table ends at.
            static constexpr double K_RELATIVE_ERROR = 1.0e-7;

            /// @brief Tabulates a stage between the inputs its lowest and highest excursion need.
            /// Control thread only; allocates.
            explicit TabulatedTransfer(const StageTransfer& transfer);

            /// @brief Returns the stage's output for one input. Audio-thread safe.
            [[nodiscard]] double output(double input_volts) const noexcept
            {
                if (!(input_volts > lowest_input_))
                {
                    return lowest_output_;
                }
                if (!(input_volts < highest_input_))
                {
                    return highest_output_;
                }
                const Place place = find(input_volts);
                const Interval& c = *place.interval;
                const double t = place.fraction;
                return (c[1] +
                        t * (2.0 * c[2] + t * (3.0 * c[3] + t * (4.0 * c[4] + t * 5.0 * c[5])))) *
                       place.intervals_in_cell * cells_per_volt_;
            }

            /// @brief Returns the integral of output() up to one input. Audio-thread safe.
            [[nodiscard]] double antiderivative(double input_volts) const noexcept
            {
                if (!(input_volts > lowest_input_))
                {
                    return (input_volts - lowest_input_) * lowest_output_;
                }
                if (!(input_volts < highest_input_))
                {
                    return highest_antiderivative_ + (input_volts - highest_input_) * highest_output_;
                }
                const Place place = find(input_volts);
                const Interval& c = *place.interval;
                const double t = place.fraction;
                const double squared = t * t;
                return (c[0] + t * c[1]) +
                       squared * ((c[2] + t * c[3]) + squared * (c[4] + t * c[5]));
            }

        private:
            /// @brief The antiderivative's coefficients over one interval, the constant first.
            using Interval = std::array<double, 6>;

            /// @brief How many cells of one width the inputs are divided into.
            static constexpr std::size_t K_CELL_COUNT = 128;

            /// @brief Says which intervals cover one cell.
            struct Cell
            {
                    double interval_count; ///< The intervals of the cell, a power of two.
                    std::size_t first;     ///< The cell's first interval.
            };

            /// @brief An input's interval and the place inside it.
            struct Place
            {
                    const Interval* interval; ///< The coefficients.
                    double fraction;          ///< How far into the interval the input lies, 0 to 1.
                    double intervals_in_cell; ///< The intervals of the cell.
            };

            /// @brief Finds the interval of an input inside the table.
            Place find(double input_volts) const noexcept
            {
                const double cells = (input_volts - lowest_input_) * cells_per_volt_;
                const int cell_index = static_cast<int>(cells);
                const Cell& cell = cells_[static_cast<std::size_t>(cell_index)];
                const double intervals = (cells - cell_index) * cell.interval_count;
                const int interval = static_cast<int>(intervals);
                return {&intervals_[cell.first + static_cast<std::size_t>(interval)],
                        intervals - interval, cell.interval_count};
            }

            /// @brief The inputs the table begins and ends at.
            double lowest_input_, highest_input_;

            /// @brief The outputs held under and over the table.
            double lowest_output_, highest_output_;

            /// @brief The integral of the output over the whole table.
            double highest_antiderivative_ = 0.0;

            /// @brief The reciprocal of a cell's width.
            double cells_per_volt_;

            /// @brief The cells, and one more for an input that rounds up to the table's end.
            std::array<Cell, K_CELL_COUNT + 1> cells_{};

            /// @brief The intervals of every cell in order, the last one twice.
            std::vector<Interval> intervals_;
    };
} // namespace SushiDSP
