/**************************************************************************/
/* sha256.cpp                                                             */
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
 * @file sha256.cpp
 * @brief Implements SHA-256.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/io/sha256.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace SushiDSP
{
    namespace
    {
        constexpr std::size_t K_BLOCK = 64;

        constexpr std::array<std::uint32_t, 64> K_ROUND{
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
            0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
            0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
            0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
            0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
            0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
            0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
            0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
            0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

        /// @brief Rotates a word to the right.
        std::uint32_t rotate(std::uint32_t word, unsigned bits)
        {
            return (word >> bits) | (word << (32u - bits));
        }

        /// @brief Holds the hash of the blocks taken so far.
        class Digest
        {
            public:
                /// @brief Takes one block of 64 bytes.
                void take(const std::uint8_t* block)
                {
                    std::array<std::uint32_t, 64> words{};
                    for (std::size_t i = 0; i < 16; ++i)
                    {
                        words[i] = static_cast<std::uint32_t>(block[4 * i]) << 24 |
                                   static_cast<std::uint32_t>(block[4 * i + 1]) << 16 |
                                   static_cast<std::uint32_t>(block[4 * i + 2]) << 8 |
                                   static_cast<std::uint32_t>(block[4 * i + 3]);
                    }
                    for (std::size_t i = 16; i < words.size(); ++i)
                    {
                        const std::uint32_t before = words[i - 15];
                        const std::uint32_t late = words[i - 2];
                        words[i] = words[i - 16] + words[i - 7] +
                                   (rotate(before, 7) ^ rotate(before, 18) ^ (before >> 3)) +
                                   (rotate(late, 17) ^ rotate(late, 19) ^ (late >> 10));
                    }
                    std::array<std::uint32_t, 8> s = state_;
                    for (std::size_t i = 0; i < words.size(); ++i)
                    {
                        const std::uint32_t first =
                            s[7] + (rotate(s[4], 6) ^ rotate(s[4], 11) ^ rotate(s[4], 25)) +
                            ((s[4] & s[5]) ^ (~s[4] & s[6])) + K_ROUND[i] + words[i];
                        const std::uint32_t second =
                            (rotate(s[0], 2) ^ rotate(s[0], 13) ^ rotate(s[0], 22)) +
                            ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
                        s = {first + second, s[0], s[1], s[2], s[3] + first, s[4], s[5], s[6]};
                    }
                    for (std::size_t i = 0; i < state_.size(); ++i)
                    {
                        state_[i] += s[i];
                    }
                }

                /// @brief Writes the hash as hexadecimal digits.
                std::string text() const
                {
                    constexpr char K_DIGITS[] = "0123456789abcdef";
                    std::string result;
                    for (const std::uint32_t word : state_)
                    {
                        for (int shift = 28; shift >= 0; shift -= 4)
                        {
                            result.push_back(K_DIGITS[(word >> shift) & 0xFu]);
                        }
                    }
                    return result;
                }

            private:
                std::array<std::uint32_t, 8> state_{0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u,
                                                    0xa54ff53au, 0x510e527fu, 0x9b05688cu,
                                                    0x1f83d9abu, 0x5be0cd19u};
        };
    } // namespace

    std::string sha256_hex(const void* bytes, std::size_t size)
    {
        const auto* const data = static_cast<const std::uint8_t*>(bytes);
        Digest digest;
        const std::size_t whole = size / K_BLOCK;
        for (std::size_t block = 0; block < whole; ++block)
        {
            digest.take(data + block * K_BLOCK);
        }

        // The rest, a set bit, zeros and the length in bits fill one last block, or two.
        std::array<std::uint8_t, 2 * K_BLOCK> tail{};
        const std::size_t rest = size - whole * K_BLOCK;
        std::copy_n(data + whole * K_BLOCK, rest, tail.begin());
        tail[rest] = 0x80u;
        const std::size_t end = rest + 9 <= K_BLOCK ? K_BLOCK : 2 * K_BLOCK;
        const std::uint64_t bits = static_cast<std::uint64_t>(size) * 8u;
        for (std::size_t i = 0; i < 8; ++i)
        {
            tail[end - 1 - i] = static_cast<std::uint8_t>(bits >> (8 * i));
        }
        for (std::size_t block = 0; block < end; block += K_BLOCK)
        {
            digest.take(tail.data() + block);
        }
        return digest.text();
    }
} // namespace SushiDSP
