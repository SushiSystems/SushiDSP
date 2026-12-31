/**************************************************************************/
/* cone_model.cpp                                                         */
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
 * @file cone_model.cpp
 * @brief Implements the bending cone.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cone_model.hpp>

#include <cmath>
#include <utility>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

namespace SushiDSP
{
    namespace
    {
        using Complex = std::complex<double>;
        using ComplexBlock = std::array<Complex, 9>;
        using ComplexSides = std::array<Complex, 6>;
        using Row = std::array<double, 6>;
        using ElementMatrix = std::array<Row, 6>;

        constexpr std::size_t K_CAP_ELEMENTS = 6;
        constexpr std::size_t K_CONE_ELEMENTS = 42;
        constexpr std::size_t K_RINGS = K_CAP_ELEMENTS + K_CONE_ELEMENTS + 1;

        // Sources: docs/design/SUSHIDSP/COMPUTED_CABINETS.md, "The cone".
        constexpr double K_PAPER_ELASTICITY = 2.26e9;
        constexpr double K_PAPER_DENSITY = 473.0;
        constexpr double K_PAPER_CONTRACTION = 0.3;
        constexpr double K_PAPER_LOSS = 0.05;
        constexpr double K_HALF_ANGLE = 58.0 / 180.0 * Acoustics::K_PI;
        constexpr double K_CAP_RISE = 0.35;
        constexpr double K_EDGE_SHARE = 0.5;
        constexpr double K_EDGE_LOSS = 0.15;

        /// @brief Holds the stiffness that stands for a point that cannot move, in newtons a metre.
        constexpr double K_HELD = 1.0e9;

        /// @brief Holds the stiffness that keeps the cap level in its middle.
        constexpr double K_LEVEL = 1.0e6;

        /// @brief Names what each ring does: along the axis, outward and turning.
        constexpr std::size_t K_AXIAL = 0, K_OUTWARD = 1, K_TURNING = 2, K_FREEDOMS = 3;

        /// @brief Returns the place of an entry in a block.
        constexpr std::size_t at(std::size_t row, std::size_t column) noexcept
        {
            return row * K_FREEDOMS + column;
        }

        /// @brief Adds a scaled outer product to a matrix.
        void add_product(ElementMatrix& matrix, const Row& left, const Row& right, double scale)
        {
            for (std::size_t row = 0; row < left.size(); ++row)
            {
                for (std::size_t column = 0; column < right.size(); ++column)
                {
                    matrix[row][column] += scale * left[row] * right[column];
                }
            }
        }

        /// @brief Adds what a sheet of a stiffness stores when it is strained along and across.
        void add_strain(ElementMatrix& matrix, const Row& along, const Row& across, double scale)
        {
            add_product(matrix, along, along, scale);
            add_product(matrix, across, across, scale);
            add_product(matrix, along, across, scale * K_PAPER_CONTRACTION);
            add_product(matrix, across, along, scale * K_PAPER_CONTRACTION);
        }

        /// @brief Holds the stiffness and the mass of one element.
        struct Element
        {
                ElementMatrix stiffness{};
                ElementMatrix mass{};
        };

        /// @brief Integrates one conical shell element between two rings.
        Element element_between(const ConeRing& inner, const ConeRing& outer, double thickness)
        {
            constexpr double K_OUTER_POINT = 0.77459666924148338;
            constexpr std::array<std::pair<double, double>, 3> K_POINTS{
                {{-K_OUTER_POINT, 5.0 / 9.0}, {0.0, 8.0 / 9.0}, {K_OUTER_POINT, 5.0 / 9.0}}};
            const double across = outer.radius_m - inner.radius_m;
            const double along = outer.front_m - inner.front_m;
            const double length = std::hypot(across, along);
            const double sine = across / length;
            const double cosine = along / length;
            const double sheet =
                K_PAPER_ELASTICITY * thickness / (1.0 - K_PAPER_CONTRACTION * K_PAPER_CONTRACTION);
            const double plate = sheet * thickness * thickness / 12.0;

            // Turns motion along the axis and outward into motion along the sheet and off it.
            const auto turned = [sine, cosine](const Row& row)
            {
                Row result{};
                for (std::size_t end = 0; end < 6; end += K_FREEDOMS)
                {
                    result[end + K_AXIAL] = cosine * row[end] + sine * row[end + 1];
                    result[end + K_OUTWARD] = sine * row[end] - cosine * row[end + 1];
                    result[end + K_TURNING] = row[end + 2];
                }
                return result;
            };

            Element element;
            for (const auto& [point, weight] : K_POINTS)
            {
                const double t = 0.5 * (point + 1.0);
                const double t2 = t * t;
                const double t3 = t2 * t;
                const double radius = inner.radius_m + across * t;
                const double area = 2.0 * Acoustics::K_PI * radius * length * 0.5 * weight;
                const Row slide{1.0 - t, 0.0, 0.0, t, 0.0, 0.0};
                const Row bend{0.0, 1.0 - 3.0 * t2 + 2.0 * t3, length * (t - 2.0 * t2 + t3),
                               0.0, 3.0 * t2 - 2.0 * t3,       length * (t3 - t2)};
                const Row stretch{-1.0 / length, 0.0, 0.0, 1.0 / length, 0.0, 0.0};
                const Row slope{0.0, 6.0 * (t2 - t) / length, 1.0 - 4.0 * t + 3.0 * t2,
                                0.0, 6.0 * (t - t2) / length, 3.0 * t2 - 2.0 * t};
                const Row curve{
                    0.0, (12.0 * t - 6.0) / (length * length), (6.0 * t - 4.0) / length,
                    0.0, (6.0 - 12.0 * t) / (length * length), (6.0 * t - 2.0) / length};
                Row hoop{};
                Row hoop_curve{};
                for (std::size_t k = 0; k < 6; ++k)
                {
                    hoop[k] = (sine * slide[k] - cosine * bend[k]) / radius;
                    hoop_curve[k] = sine / radius * slope[k];
                }
                add_strain(element.stiffness, turned(stretch), turned(hoop), area * sheet);
                add_strain(element.stiffness, turned(curve), turned(hoop_curve), area * plate);
                const double mass = area * K_PAPER_DENSITY * thickness;
                add_product(element.mass, turned(slide), turned(slide), mass);
                add_product(element.mass, turned(bend), turned(bend), mass);
            }
            return element;
        }

        /// @brief Returns the inverse of a block.
        ComplexBlock inverse_of(const ComplexBlock& m)
        {
            const Complex a = m[4] * m[8] - m[5] * m[7];
            const Complex b = m[5] * m[6] - m[3] * m[8];
            const Complex c = m[3] * m[7] - m[4] * m[6];
            const Complex scale = 1.0 / (m[0] * a + m[1] * b + m[2] * c);
            return {a * scale,
                    (m[2] * m[7] - m[1] * m[8]) * scale,
                    (m[1] * m[5] - m[2] * m[4]) * scale,
                    b * scale,
                    (m[0] * m[8] - m[2] * m[6]) * scale,
                    (m[2] * m[3] - m[0] * m[5]) * scale,
                    c * scale,
                    (m[1] * m[6] - m[0] * m[7]) * scale,
                    (m[0] * m[4] - m[1] * m[3]) * scale};
        }

        /// @brief Returns a block times a block or times two right sides.
        template <std::size_t Entries>
        std::array<Complex, Entries> product(const ComplexBlock& left,
                                             const std::array<Complex, Entries>& right)
        {
            constexpr std::size_t K_COLUMNS = Entries / K_FREEDOMS;
            std::array<Complex, Entries> result{};
            for (std::size_t row = 0; row < K_FREEDOMS; ++row)
            {
                for (std::size_t k = 0; k < K_FREEDOMS; ++k)
                {
                    for (std::size_t column = 0; column < K_COLUMNS; ++column)
                    {
                        result[row * K_COLUMNS + column] +=
                            left[at(row, k)] * right[k * K_COLUMNS + column];
                    }
                }
            }
            return result;
        }

        /// @brief Returns a block with rows and columns exchanged.
        ComplexBlock flipped(const ComplexBlock& block)
        {
            return {block[0], block[3], block[6], block[1], block[4],
                    block[7], block[2], block[5], block[8]};
        }
    } // namespace

    ConeModel::ConeModel(const SpeakerModel& speaker) : speaker_(speaker)
    {
        place_rings();
        assemble();
    }

    std::size_t ConeModel::neck() noexcept
    {
        return K_CAP_ELEMENTS;
    }

    const std::vector<ConeRing>& ConeModel::rings() const noexcept
    {
        return rings_;
    }

    const SpeakerModel& ConeModel::speaker() const noexcept
    {
        return speaker_;
    }

    double ConeModel::thickness_m() const noexcept
    {
        return thickness_m_;
    }

    void ConeModel::place_rings()
    {
        const double coil = 0.5 * speaker_.coil_diameter_m;
        const double rim = speaker_.cone_radius_m();
        const double depth = (rim - coil) / std::tan(K_HALF_ANGLE);
        for (std::size_t ring = 0; ring < K_RINGS; ++ring)
        {
            if (ring <= K_CAP_ELEMENTS)
            {
                const double t = static_cast<double>(ring) / static_cast<double>(K_CAP_ELEMENTS);
                rings_.push_back({coil * t, K_CAP_RISE * coil * (1.0 - t * t) - depth, 0.0});
                continue;
            }
            const double t =
                static_cast<double>(ring - K_CAP_ELEMENTS) / static_cast<double>(K_CONE_ELEMENTS);
            rings_.push_back({coil + (rim - coil) * t, depth * (t - 1.0), 0.0});
        }

        double paper = 0.0;
        for (std::size_t ring = 0; ring + 1 < K_RINGS; ++ring)
        {
            ConeRing& inner = rings_[ring];
            ConeRing& outer = rings_[ring + 1];
            const double width = outer.radius_m - inner.radius_m;
            const double turn = 2.0 * Acoustics::K_PI * width;
            // A speed that runs straight from ring to ring moves this much air at each end.
            inner.area_m2 += turn * (inner.radius_m / 3.0 + outer.radius_m / 6.0);
            outer.area_m2 += turn * (inner.radius_m / 6.0 + outer.radius_m / 3.0);
            paper += Acoustics::K_PI * (inner.radius_m + outer.radius_m) *
                     std::hypot(width, outer.front_m - inner.front_m);
        }
        const double air = 8.0 / 3.0 * Acoustics::K_AIR_DENSITY * rim * rim * rim +
                           speaker_.window_mass() * speaker_.cone_area_m2 * speaker_.cone_area_m2;
        thickness_m_ =
            (speaker_.moving_mass_kg - air - speaker_.coil_mass_kg) / (K_PAPER_DENSITY * paper);
    }

    void ConeModel::assemble()
    {
        stiffness_.assign(K_RINGS, Block{});
        mass_.assign(K_RINGS, Block{});
        stiffness_beside_.assign(K_RINGS, Block{});
        mass_beside_.assign(K_RINGS, Block{});
        for (std::size_t ring = 0; ring + 1 < K_RINGS; ++ring)
        {
            const Element element = element_between(rings_[ring], rings_[ring + 1], thickness_m_);
            const auto spread = [ring](const ElementMatrix& from, std::vector<Block>& own,
                                       std::vector<Block>& beside)
            {
                for (std::size_t row = 0; row < K_FREEDOMS; ++row)
                {
                    for (std::size_t column = 0; column < K_FREEDOMS; ++column)
                    {
                        const std::size_t entry = at(row, column);
                        own[ring][entry] += from[row][column];
                        own[ring + 1][entry] += from[row + K_FREEDOMS][column + K_FREEDOMS];
                        beside[ring][entry] += from[row][column + K_FREEDOMS];
                    }
                }
            };
            spread(element.stiffness, stiffness_, stiffness_beside_);
            spread(element.mass, mass_, mass_beside_);
        }
    }

    ConeMotion ConeModel::move(double hz) const
    {
        const double speed = 2.0 * Acoustics::K_PI * hz;
        const Complex turn(0.0, speed);
        const Complex paper(1.0, K_PAPER_LOSS);
        const double suspension = speaker_.suspension_stiffness();
        const double friction = 2.0 * Acoustics::K_PI * speaker_.resonance_hz *
                                speaker_.moving_mass_kg / speaker_.mechanical_q;
        const Complex air = Acoustics::piston_impedance(speaker_.cone_radius_m(), hz);

        const auto dynamic = [speed, paper](const Block& stiffness, const Block& mass)
        {
            ComplexBlock block;
            for (std::size_t entry = 0; entry < block.size(); ++entry)
            {
                block[entry] = paper * stiffness[entry] - speed * speed * mass[entry];
            }
            return block;
        };

        std::vector<ComplexBlock> own(K_RINGS);
        std::vector<ComplexBlock> beside(K_RINGS);
        std::vector<ComplexSides> right(K_RINGS, ComplexSides{});
        for (std::size_t ring = 0; ring < K_RINGS; ++ring)
        {
            own[ring] = dynamic(stiffness_[ring], mass_[ring]);
            beside[ring] = dynamic(stiffness_beside_[ring], mass_beside_[ring]);
            own[ring][at(K_AXIAL, K_AXIAL)] += turn * air * rings_[ring].area_m2;
            right[ring][1] = rings_[ring].area_m2;
        }
        own.front()[at(K_OUTWARD, K_OUTWARD)] += K_HELD;
        own.front()[at(K_TURNING, K_TURNING)] += K_LEVEL;
        ComplexBlock& coil = own[neck()];
        coil[at(K_AXIAL, K_AXIAL)] += (1.0 - K_EDGE_SHARE) * suspension + 0.5 * turn * friction -
                                      speed * speed * speaker_.coil_mass_kg;
        coil[at(K_OUTWARD, K_OUTWARD)] += K_HELD;
        own.back()[at(K_AXIAL, K_AXIAL)] +=
            K_EDGE_SHARE * suspension * Complex(1.0, K_EDGE_LOSS) + 0.5 * turn * friction;
        right[neck()][0] = 1.0;

        // Eliminates ring after ring, then reads the answers back from the rim.
        for (std::size_t ring = 0; ring + 1 < K_RINGS; ++ring)
        {
            own[ring] = inverse_of(own[ring]);
            const ComplexBlock factor = product(flipped(beside[ring]), own[ring]);
            const ComplexBlock taken = product(factor, beside[ring]);
            const ComplexSides moved = product(factor, right[ring]);
            for (std::size_t entry = 0; entry < taken.size(); ++entry)
            {
                own[ring + 1][entry] -= taken[entry];
            }
            for (std::size_t entry = 0; entry < moved.size(); ++entry)
            {
                right[ring + 1][entry] -= moved[entry];
            }
        }
        own.back() = inverse_of(own.back());
        right.back() = product(own.back(), right.back());
        for (std::size_t ring = K_RINGS - 1; ring-- > 0;)
        {
            const ComplexSides taken = product(beside[ring], right[ring + 1]);
            for (std::size_t entry = 0; entry < taken.size(); ++entry)
            {
                right[ring][entry] -= taken[entry];
            }
            right[ring] = product(own[ring], right[ring]);
        }

        ConeMotion motion;
        motion.by_force.reserve(K_RINGS);
        motion.by_pressure.reserve(K_RINGS);
        for (const ComplexSides& ring : right)
        {
            motion.by_force.push_back(turn * ring[0]);
            motion.by_pressure.push_back(turn * ring[1]);
        }
        return motion;
    }
} // namespace SushiDSP
