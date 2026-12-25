// SPDX-License-Identifier: MIT
#pragma once

/// \file timestamp.hpp
/// Internal formatter of the line header's local time (FR-8).

#include <chrono>
#include <cstddef>
#include <ctime>
#include <span>
#include <string_view>

#include "pico_logging/logging/limits.hpp"

namespace pico_logging::detail {

/// Formats "YYYY-MM-DD HH:MM:SS.mmm" local time into `buffer` and returns what
/// it wrote. `buffer` must hold at least TIMESTAMP_BUFFER_SIZE bytes; a shorter
/// one, or a clock the platform cannot convert to local time, yields an empty
/// view (FR-8). Allocates nothing.
[[nodiscard]] inline std::string_view format_timestamp(std::span<char> buffer) {
    if (buffer.size() < TIMESTAMP_BUFFER_SIZE) {
        return {};
    }

    const auto current_time_point = std::chrono::system_clock::now();
    const auto current_time_seconds =
        std::chrono::system_clock::to_time_t(current_time_point);
    std::tm local_tm{};

    // A failed conversion leaves local_tm zeroed, which would print as a 1900
    // date (FR-8).
    bool have_local_time = false;
#if defined(_WIN32)
    have_local_time = localtime_s(&local_tm, &current_time_seconds) == 0;
#else
    have_local_time = localtime_r(&current_time_seconds, &local_tm) != nullptr;
#endif
    if (!have_local_time) {
        return {};
    }

    // strftime returns 0 with unspecified buffer contents when the text does
    // not fit, so nothing may be read on 0.
    const std::size_t seconds_length = std::strftime(
        buffer.data(), buffer.size(), "%Y-%m-%d %H:%M:%S", &local_tm);
    if (seconds_length == 0) {
        return {};
    }

    // A time_point before the epoch gives a negative remainder; fold it into
    // [0, 1000).
    const auto raw_milliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            current_time_point.time_since_epoch())
            .count() %
        LOGGING_MILLISECONDS_PER_SECOND;
    const int millisecond_component = static_cast<int>(
        raw_milliseconds < 0
            ? raw_milliseconds + LOGGING_MILLISECONDS_PER_SECOND
            : raw_milliseconds);

    // ".mmm", emitted digit by digit and not through snprintf (AR-1).
    std::size_t length = seconds_length;
    if (buffer.size() - length < TIMESTAMP_FRACTION_SIZE) {
        return {buffer.data(), length};
    }
    buffer[length++] = '.';
    for (int divisor = LOGGING_MILLISECONDS_PER_SECOND / LOGGING_DECIMAL_RADIX;
         divisor > 0; divisor /= LOGGING_DECIMAL_RADIX) {
        buffer[length++] = static_cast<char>(
            '0' + ((millisecond_component / divisor) % LOGGING_DECIMAL_RADIX));
    }
    return {buffer.data(), length};
}

}  // namespace pico_logging::detail
