// SPDX-License-Identifier: MIT
// CaptureSink is a shipped fake, so its behaviour is pinned here: a double
// nothing pins drifts from the seam it stands in for.
#include "pico_logging/testing/capture_sink.hpp"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "pico_logging/logging/sinks.hpp"

namespace {

using pico_logging::testing::CaptureSink;

// One entry per write(), in order (FR-10).
TEST(CaptureSink, RecordsEachLineWholeAndInOrder) {
    CaptureSink sink;
    EXPECT_TRUE(sink.empty());

    sink.write("first\n");
    sink.write("second\n");

    EXPECT_EQ(sink.writes(), 2U);
    ASSERT_EQ(sink.lines().size(), 2U);
    EXPECT_EQ(sink.lines()[0], "first\n");
    EXPECT_EQ(sink.lines()[1], "second\n");
    EXPECT_EQ(sink.str(), "first\nsecond\n");
    EXPECT_EQ(sink.last(), "second\n");
    EXPECT_FALSE(sink.empty());
}

// Framing is what lines() asserts on and str() cannot: two records that arrived
// as one call would concatenate identically (FR-10).
TEST(CaptureSink, LinesDistinguishesFramingThatStrCannot) {
    CaptureSink split;
    split.write("a\n");
    split.write("b\n");

    CaptureSink joined;
    joined.write("a\nb\n");

    EXPECT_EQ(split.str(), joined.str());
    EXPECT_NE(split.writes(), joined.writes());
    EXPECT_EQ(split.writes(), 2U);
    EXPECT_EQ(joined.writes(), 1U);
}

// The source is overwritten after the call, not only freed, so a sink that
// stored the view reads the new bytes in any build and not only under a
// sanitiser (FR-9).
TEST(CaptureSink, CopiesRatherThanBorrowingTheView) {
    CaptureSink sink;
    const std::string original(64, 'a');
    std::string transient = original;
    sink.write(transient);
    transient.assign(transient.size(), 'z');

    EXPECT_EQ(sink.str(), original);
    EXPECT_EQ(sink.last(), original);
}

// A flush adds to its own count and adds no line (FR-11).
TEST(CaptureSink, CountsFlushesSeparately) {
    CaptureSink sink;
    sink.write("x\n");
    sink.flush();
    sink.flush();
    EXPECT_EQ(sink.writes(), 1U);
    EXPECT_EQ(sink.flushes(), 2U);
}

// clear() returns the sink to its first state (FR-11).
TEST(CaptureSink, ClearDiscardsEverythingIncludingFlushes) {
    CaptureSink sink;
    sink.write("x\n");
    sink.flush();
    sink.clear();

    EXPECT_TRUE(sink.empty());
    EXPECT_EQ(sink.writes(), 0U);
    EXPECT_EQ(sink.flushes(), 0U);
    EXPECT_EQ(sink.str(), "");
    EXPECT_EQ(sink.last(), "");
}

// Empty is a state, not a special case: last() on it must not dereference
// (FR-11).
TEST(CaptureSink, LastOnAnEmptySinkIsAnEmptyView) {
    const CaptureSink sink;
    EXPECT_TRUE(sink.last().empty());
    EXPECT_EQ(sink.writes(), 0U);
}

// Usable as an ISink through the base pointer the library installs (FR-11).
TEST(CaptureSink, WorksThroughTheSinkInterface) {
    CaptureSink sink;
    pico_logging::ISink& seam = sink;
    seam.write("through-the-seam\n");
    seam.flush();
    EXPECT_EQ(sink.str(), "through-the-seam\n");
    EXPECT_EQ(sink.flushes(), 1U);
}

}  // namespace
