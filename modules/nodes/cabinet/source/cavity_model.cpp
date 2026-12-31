/**************************************************************************/
/* cavity_model.cpp                                                       */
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
 * @file cavity_model.cpp
 * @brief Implements the air inside a cabinet.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cavity_model.hpp>

#include <algorithm>
#include <cmath>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

#include "complex_system.hpp"

namespace SushiDSP
{
    namespace
    {
        using Complex = std::complex<double>;
        using Acoustics::K_AIR_DENSITY;
        using Acoustics::K_PI;
        using Acoustics::K_SOUND_SPEED;

        /// @brief Holds the largest side of a patch, in metres.
        constexpr double K_PATCH_M = 0.14;

        /// @brief Counts the points along each side of a patch that couple it to the others.
        constexpr std::size_t K_PATCH_SIDE = 4;

        /// @brief Holds the share of sound bare wood takes, and what full wadding adds.
        constexpr double K_WOOD_ABSORPTION = 0.08;
        constexpr double K_WADDING_ABSORPTION = 0.5;

        /// @brief Holds the frequency over which the walls take their full share.
        constexpr double K_ABSORPTION_HZ = 150.0;

        /// @brief Returns sin(x) / x.
        double sinc(double x) noexcept
        {
            return std::fabs(x) < 1e-6 ? 1.0 : std::sin(x) / x;
        }

        /// @brief Returns the pressure on one patch for a flow of one from another that many steps
        /// away, averaged over the points of both. The reactance of a patch on itself is left out.
        ///
        /// Every pair of points counts once, those of a patch with themselves too, which keeps the
        /// resistance of the whole back from ever falling under zero.
        Complex coupling_of(const BackPatch& patch, std::size_t across, std::size_t upward,
                            double hz)
        {
            const double wavenumber = 2.0 * K_PI * hz / K_SOUND_SPEED;
            constexpr int K_SIDE = static_cast<int>(K_PATCH_SIDE);
            constexpr double K_PAIRS = static_cast<double>(K_PATCH_SIDE * K_PATCH_SIDE);
            double resistance = 0.0;
            double reactance = 0.0;
            for (int column = 1 - K_SIDE; column < K_SIDE; ++column)
            {
                for (int row = 1 - K_SIDE; row < K_SIDE; ++row)
                {
                    const double share = static_cast<double>((K_SIDE - std::abs(column)) *
                                                             (K_SIDE - std::abs(row))) /
                                         (K_PAIRS * K_PAIRS);
                    const double left = static_cast<double>(across) +
                                        static_cast<double>(column) / static_cast<double>(K_SIDE);
                    const double up = static_cast<double>(upward) +
                                      static_cast<double>(row) / static_cast<double>(K_SIDE);
                    const double turns =
                        wavenumber * std::hypot(left * patch.width_m, up * patch.height_m);
                    resistance += share * sinc(turns);
                    reactance += turns > 0.0 ? share * std::cos(turns) / turns : 0.0;
                }
            }
            return Complex(resistance, reactance) * K_AIR_DENSITY * K_SOUND_SPEED * wavenumber *
                   wavenumber / (2.0 * K_PI);
        }
    } // namespace

    CavityModel::CavityModel(const CabinetBuild& build, const std::vector<CavityPiston>& pistons)
        : width_(static_cast<double>(build.width_m - 2.0f * CabinetBuild::K_WALL_M)),
          height_(static_cast<double>(build.height_m - 2.0f * CabinetBuild::K_WALL_M)),
          depth_(static_cast<double>(build.depth_m - 2.0f * CabinetBuild::K_WALL_M))
    {
        const double absorption =
            K_WOOD_ABSORPTION + K_WADDING_ABSORPTION * static_cast<double>(build.lining);
        const double walls = 2.0 * (width_ * height_ + width_ * depth_ + height_ * depth_);
        loss_ = walls * absorption / (8.0 * volume_m3());
        place_patches(static_cast<double>(build.back_opening));
        place_modes();
        for (const CavityPiston& piston : pistons)
        {
            for (const CrossMode& mode : modes_)
            {
                piston_shares_.push_back(share_at(mode, piston));
            }
        }
        for (const BackPatch& patch : patches_)
        {
            for (const CrossMode& mode : modes_)
            {
                patch_shares_.push_back(share_at(mode, patch));
            }
        }
    }

    void CavityModel::place_patches(double opening)
    {
        if (opening <= 0.0)
        {
            return;
        }
        const double open_height = opening * height_;
        const auto columns = static_cast<std::size_t>(std::ceil(width_ / K_PATCH_M));
        const auto rows = static_cast<std::size_t>(std::ceil(open_height / K_PATCH_M));
        const double width = width_ / static_cast<double>(columns);
        const double height = open_height / static_cast<double>(rows);
        patch_columns_ = columns;
        for (std::size_t row = 0; row < rows; ++row)
        {
            for (std::size_t column = 0; column < columns; ++column)
            {
                patches_.push_back({(static_cast<double>(column) + 0.5) * width - 0.5 * width_,
                                    (static_cast<double>(row) + 0.5) * height - 0.5 * open_height,
                                    width, height});
            }
        }
    }

    void CavityModel::place_modes()
    {
        const double highest = 2.0 * K_PI / K_PATCH_M;
        const auto across = static_cast<std::size_t>(highest * width_ / K_PI);
        const auto upward = static_cast<std::size_t>(highest * height_ / K_PI);
        for (std::size_t m = 0; m <= across; ++m)
        {
            for (std::size_t n = 0; n <= upward; ++n)
            {
                const double x = static_cast<double>(m) * K_PI / width_;
                const double y = static_cast<double>(n) * K_PI / height_;
                if (x * x + y * y <= highest * highest)
                {
                    const double norm = (m > 0 ? 2.0 : 1.0) * (n > 0 ? 2.0 : 1.0);
                    modes_.push_back({x, y, norm / (width_ * height_)});
                }
            }
        }
    }

    double CavityModel::share_at(const CrossMode& mode, const CavityPiston& piston) const noexcept
    {
        return std::cos(mode.across * (piston.place.left_m + 0.5 * width_)) *
               std::cos(mode.upward * (piston.place.up_m + 0.5 * height_)) *
               Acoustics::jinc(std::hypot(mode.across, mode.upward) * piston.radius_m);
    }

    double CavityModel::share_at(const CrossMode& mode, const BackPatch& patch) const noexcept
    {
        return std::cos(mode.across * (patch.left_m + 0.5 * width_)) *
               std::cos(mode.upward * (patch.up_m + 0.5 * height_)) *
               sinc(0.5 * mode.across * patch.width_m) * sinc(0.5 * mode.upward * patch.height_m);
    }

    std::vector<Complex> CavityModel::couple(const std::vector<double>& rows,
                                             const std::vector<double>& columns,
                                             const std::vector<Complex>& strengths) const
    {
        const std::size_t count = modes_.size();
        const std::size_t width = columns.size() / count;
        std::vector<Complex> result(rows.size() / count * width);
        for (std::size_t row = 0; row * count < rows.size(); ++row)
        {
            for (std::size_t column = 0; column < width; ++column)
            {
                double real = 0.0;
                double imaginary = 0.0;
                for (std::size_t mode = 0; mode < count; ++mode)
                {
                    const double share = rows[row * count + mode] * columns[column * count + mode];
                    real += share * strengths[mode].real();
                    imaginary += share * strengths[mode].imag();
                }
                result[row * width + column] = {real, imaginary};
            }
        }
        return result;
    }

    std::vector<Complex> CavityModel::outside(double hz) const
    {
        const std::size_t count = patches_.size();
        const BackPatch& patch = patches_.front();
        const double area = patch.width_m * patch.height_m;
        const double reactance =
            (Acoustics::piston_impedance(std::sqrt(area / K_PI), hz) / area).imag();

        // The patches are alike, so two of them couple by their steps from each other alone.
        std::vector<Complex> by_step(count);
        for (std::size_t step = 0; step < count; ++step)
        {
            by_step[step] = coupling_of(patch, step % patch_columns_, step / patch_columns_, hz);
        }
        by_step[0] = {by_step[0].real(), reactance};

        const auto apart = [](std::size_t one, std::size_t other)
        {
            return one > other ? one - other : other - one;
        };
        std::vector<Complex> result;
        for (std::size_t entry = 0; entry < count * count; ++entry)
        {
            const std::size_t heard = entry / count;
            const std::size_t moved = entry % count;
            const std::size_t across = apart(heard % patch_columns_, moved % patch_columns_);
            const std::size_t upward = apart(heard / patch_columns_, moved / patch_columns_);
            result.push_back(by_step[upward * patch_columns_ + across]);
        }
        return result;
    }

    CavityResponse CavityModel::respond(double hz) const
    {
        const double speed = 2.0 * K_PI * hz;
        const double taken = loss_ * hz * hz / (hz * hz + K_ABSORPTION_HZ * K_ABSORPTION_HZ);
        const Complex wavenumber(speed / K_SOUND_SPEED, -taken);
        std::vector<Complex> same_wall;
        std::vector<Complex> other_wall;
        for (const CrossMode& mode : modes_)
        {
            const double square = mode.across * mode.across + mode.upward * mode.upward;
            Complex along = std::sqrt(wavenumber * wavenumber - square);
            // The root that dies away with depth is the wave that leaves its wall.
            along = along.imag() > 0.0 ? -along : along;
            const Complex once = std::exp(Complex(0.0, -1.0) * along * depth_);
            const Complex there_and_back = once * once;
            const Complex scale =
                speed * K_AIR_DENSITY * mode.weight / ((1.0 - there_and_back) * along);
            same_wall.push_back(scale * (1.0 + there_and_back));
            other_wall.push_back(scale * 2.0 * once);
        }

        CavityResponse response;
        response.pressure = couple(piston_shares_, piston_shares_, same_wall);
        const std::size_t count = patches_.size();
        const std::size_t pistons = piston_shares_.size() / modes_.size();
        if (count == 0 || pistons == 0)
        {
            return response;
        }
        const std::vector<Complex> across = couple(patch_shares_, piston_shares_, other_wall);
        std::vector<Complex> held = couple(patch_shares_, patch_shares_, same_wall);
        const std::vector<Complex> radiated = outside(hz);
        for (std::size_t entry = 0; entry < held.size(); ++entry)
        {
            held[entry] += radiated[entry];
        }
        response.opening = across;
        Detail::solve_system(held, response.opening, count, pistons);
        for (std::size_t row = 0; row < pistons; ++row)
        {
            for (std::size_t column = 0; column < pistons; ++column)
            {
                for (std::size_t patch = 0; patch < count; ++patch)
                {
                    response.pressure[row * pistons + column] -=
                        across[patch * pistons + row] * response.opening[patch * pistons + column];
                }
            }
        }
        return response;
    }

    const std::vector<BackPatch>& CavityModel::patches() const noexcept
    {
        return patches_;
    }

    double CavityModel::volume_m3() const noexcept
    {
        return width_ * height_ * depth_;
    }
} // namespace SushiDSP
