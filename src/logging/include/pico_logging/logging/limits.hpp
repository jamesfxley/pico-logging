// SPDX-License-Identifier: MIT
#pragma once

/// \file limits.hpp
/// Sizes and domain of the timestamp and number formatting, shared by the
/// public and the internal headers. None of them is a setting.

#include <cstddef>

namespace pico_logging {

/// Milliseconds in a second.
inline constexpr int LOGGING_MILLISECONDS_PER_SECOND = 1000;
/// Radix of the digits format_timestamp and format_float emit.
inline constexpr int LOGGING_DECIMAL_RADIX = 10;
/// Bytes for "YYYY-MM-DD HH:MM:SS.mmm" (23 characters) and a NUL, rounded up.
inline constexpr std::size_t TIMESTAMP_BUFFER_SIZE = 32;
/// Bytes for "YYYY-MM-DD HH:MM:SS" (19 characters) and a NUL, rounded up.
inline constexpr std::size_t TIMESTAMP_SECONDS_SIZE = 24;

/// Digits after the point in a timestamp, derived from the divisor
/// format_timestamp's loop starts at, so the two cannot drift.
[[nodiscard]] constexpr std::size_t timestamp_millisecond_digits() {
    std::size_t digits = 0;
    for (int divisor = LOGGING_MILLISECONDS_PER_SECOND / LOGGING_DECIMAL_RADIX;
         divisor > 0; divisor /= LOGGING_DECIMAL_RADIX) {
        ++digits;
    }
    return digits;
}

/// Bytes format_timestamp appends after the seconds field: the '.' and the
/// digits. The write's guard uses it, so the two cannot drift.
inline constexpr std::size_t TIMESTAMP_FRACTION_SIZE =
    1 + timestamp_millisecond_digits();

static_assert(TIMESTAMP_SECONDS_SIZE + TIMESTAMP_FRACTION_SIZE <=
                  TIMESTAMP_BUFFER_SIZE,
              "the timestamp buffer must hold the seconds field and the "
              "fractional part together");

/// Bytes of scratch for one formatted number; the widest result fits.
inline constexpr std::size_t NUMERIC_FORMAT_SIZE = 32;

/// Digits after the decimal point, in both notations (FR-5).
inline constexpr int FLOAT_DECIMAL_DIGITS = 6;

/// Derives FLOAT_DECIMAL_SCALE from FLOAT_DECIMAL_DIGITS, so they cannot drift.
[[nodiscard]] constexpr double float_decimal_scale() {
    double scale = 1.0;
    for (int digit = 0; digit < FLOAT_DECIMAL_DIGITS; ++digit) {
        scale *= static_cast<double>(LOGGING_DECIMAL_RADIX);
    }
    return scale;
}

/// Ten raised to FLOAT_DECIMAL_DIGITS (FR-5).
inline constexpr double FLOAT_DECIMAL_SCALE = float_decimal_scale();

/// Magnitudes at or above this print in exponent notation (FR-5).
inline constexpr double FLOAT_FIXED_MAX = 1e9;

/// Smallest non-zero magnitude printed in fixed notation (FR-5).
inline constexpr double FLOAT_FIXED_MIN = 1e-4;

/// 2^53: every integer up to it is exact in a double.
inline constexpr double DOUBLE_EXACT_INTEGER_LIMIT = 9'007'199'254'740'992.0;
static_assert(
    FLOAT_FIXED_MAX * FLOAT_DECIMAL_SCALE <= DOUBLE_EXACT_INTEGER_LIMIT,
    "the fixed-notation range must stay inside exact integer doubles");
static_assert(FLOAT_FIXED_MIN < 1.0 && FLOAT_FIXED_MAX > 1.0,
              "1.0 must render in fixed notation");

/// Characters in the widest format_float result, "-1000000000.000000" (FR-5).
inline constexpr std::size_t FLOAT_FORMAT_MAX = 18;
static_assert(FLOAT_FORMAT_MAX <= NUMERIC_FORMAT_SIZE,
              "write_float's buffer must satisfy format_float's minimum");

}  // namespace pico_logging
