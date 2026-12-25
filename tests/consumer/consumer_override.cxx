// SPDX-License-Identifier: MIT
// One target of a consumer overrides the ceiling the package was configured
// with. The package's value is the default for every target that says nothing,
// and this target's own LOGGING_GLOBAL_LEVEL wins without a redefinition, which
// this target's strict warnings would reject (OR-2, OR-4).
//
// The umbrella header is the only one of the library's that it includes, so a
// name below that the umbrella no longer reaches, directly or through another
// header, fails here.
#include <type_traits>

#include "pico_logging/pico_logging.hpp"

static_assert(pico_logging::VERSION_MAJOR >= 0);
static_assert(pico_logging::LOG_BUFFER_CAPACITY > 0);
static_assert(pico_logging::FLOAT_DECIMAL_DIGITS > 0);
static_assert(std::is_base_of_v<pico_logging::ISink, pico_logging::StderrSink>);

namespace {

struct NoLock {
    void lock() {}

    void unlock() {}
};

static_assert(pico_logging::RingSink<1, NoLock>::capacity() == 1);

}  // namespace

static_assert(PICO_LOGGING_EFFECTIVE_LEVEL == 1,
              "a target's own LOGGING_GLOBAL_LEVEL did not override the "
              "package's configured ceiling");

int main() { return PICO_LOG_ENABLED_ERROR ? 0 : 1; }
