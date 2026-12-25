// SPDX-License-Identifier: MIT
// The umbrella header compiles under analysis, and the version it advertises is
// the build system's. tests/consumer/consumer_override.cxx includes nothing
// else of the library and names something from each header that the umbrella
// includes; here misc-include-cleaner requires the direct includes.
#include "pico_logging/pico_logging.hpp"

#include <mutex>
#include <string>

#include <gtest/gtest.h>

#include "pico_logging/logging/logging.hpp"
#include "pico_logging/logging/ring_sink.hpp"
#include "pico_logging/testing/capture_sink.hpp"

namespace {

// Compared against the value CMake holds, not a literal copied from the header,
// which would compare the header with itself.
TEST(PicoLogging, VersionMatchesTheBuildSystem) {
    EXPECT_EQ(pico_logging::VERSION_MAJOR, PICO_LOGGING_CMAKE_VERSION_MAJOR);
    EXPECT_EQ(pico_logging::VERSION_MINOR, PICO_LOGGING_CMAKE_VERSION_MINOR);
    EXPECT_EQ(pico_logging::VERSION_PATCH, PICO_LOGGING_CMAKE_VERSION_PATCH);
}

// The umbrella target links what a statement and both shipped sinks need.
TEST(PicoLogging, TheUmbrellaTargetLogsThroughARing) {
    pico_logging::testing::CaptureSink target;
    std::mutex lock;
    pico_logging::RingSink<2, std::mutex> ring(target, lock);
    pico_logging::set_sink(&ring);

    PICO_LOG_ERROR << "through the ring";
    pico_logging::set_sink(nullptr);

    EXPECT_EQ(ring.drain(), 1U);
    EXPECT_NE(target.str().find("through the ring"), std::string::npos);
}

}  // namespace
