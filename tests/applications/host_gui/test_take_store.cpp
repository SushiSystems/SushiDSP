/**************************************************************************/
/* test_take_store.cpp                                                    */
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
 * @file test_take_store.cpp
 * @brief Tests which takes TakeStore holds and for how long.
 * @author Mustafa Garip & Sushi Systems
 */

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "take_store.hpp"

namespace
{
    /// @brief Reads a file only when the test says so.
    class HeldTakeReader final : public TakeReader
    {
        public:
            void request(const std::string& path) override
            {
                requests_.push_back(path);
            }

            std::vector<ReadTake> collect() override
            {
                return std::exchange(done_, {});
            }

            /// @brief Finishes a file of a hundred frames.
            void finish(const std::string& path)
            {
                ReadTake read;
                read.path = path;
                read.take = std::make_unique<SushiDSP::Take>(1u, 48000.0, 100u);
                done_.push_back(std::move(read));
            }

            /// @brief Fails a file.
            void fail(const std::string& path)
            {
                ReadTake read;
                read.path = path;
                read.problem = "no such file";
                done_.push_back(std::move(read));
            }

            /// @brief Names the files asked for.
            const std::vector<std::string>& requests() const noexcept
            {
                return requests_;
            }

        private:
            std::vector<std::string> requests_;
            std::vector<ReadTake> done_;
    };

    class Small_TakeStore : public ::testing::Test
    {
        protected:
            Small_TakeStore() : store_(hand_over(), library_)
            {
            }

            /// @brief Builds the reader the store owns and the test drives.
            std::unique_ptr<TakeReader> hand_over()
            {
                auto reader = std::make_unique<HeldTakeReader>();
                reader_ = reader.get();
                return reader;
            }

            HeldTakeReader* reader_ = nullptr;
            SushiDSP::TakeLibrary library_;
            TakeStore store_;
    };
} // namespace

TEST_F(Small_TakeStore, AFileIsReadOnceHoweverOftenItIsNeeded)
{
    store_.need("a.wav");
    store_.need("a.wav");

    EXPECT_EQ(reader_->requests(), std::vector<std::string>{"a.wav"});
}

TEST_F(Small_TakeStore, AFileIsReadingUntilThePollThatTakesItIn)
{
    store_.need("a.wav");
    EXPECT_EQ(store_.find("a.wav")->state, TakeState::Reading);
    EXPECT_FALSE(store_.poll());

    reader_->finish("a.wav");

    EXPECT_TRUE(store_.poll());
    EXPECT_EQ(store_.find("a.wav")->state, TakeState::Ready);
    EXPECT_EQ(store_.find("a.wav")->frames(), 100u);
}

TEST_F(Small_TakeStore, AFileThatCannotBeReadIsMissingWithItsReason)
{
    store_.need("a.wav");
    reader_->fail("a.wav");
    store_.poll();

    EXPECT_EQ(store_.find("a.wav")->state, TakeState::Missing);
    EXPECT_EQ(store_.find("a.wav")->problem, "no such file");
    EXPECT_EQ(store_.find("a.wav")->frames(), 0u);
}

TEST_F(Small_TakeStore, AFileLetGoLeavesTheLibrary)
{
    store_.need("a.wav");
    store_.need("b.wav");
    reader_->finish("a.wav");
    reader_->finish("b.wav");
    store_.poll();

    store_.keep_only({"b.wav"});
    library_.collect();

    EXPECT_EQ(store_.find("a.wav"), nullptr);
    EXPECT_EQ(library_.size(), 1u);
}

TEST_F(Small_TakeStore, AFileLetGoWhileItWasReadIsDropped)
{
    store_.need("a.wav");
    store_.keep_only({});
    reader_->finish("a.wav");

    EXPECT_FALSE(store_.poll());
    EXPECT_EQ(library_.size(), 0u);
}
