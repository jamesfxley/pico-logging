// SPDX-License-Identifier: MIT
#pragma once

#include "pico_logging/logging/logging.hpp"
#include "pico_logging/logging/sinks.hpp"

/// Installs a sink for the duration of a scope, restoring the default on exit.
class SinkGuard {
   public:
    explicit SinkGuard(pico_logging::ISink* sink) {
        pico_logging::set_sink(sink);
    }

    ~SinkGuard() { pico_logging::set_sink(nullptr); }

    SinkGuard(const SinkGuard&) = delete;
    SinkGuard& operator=(const SinkGuard&) = delete;
    SinkGuard(SinkGuard&&) = delete;
    SinkGuard& operator=(SinkGuard&&) = delete;
};
