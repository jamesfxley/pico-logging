// SPDX-License-Identifier: MIT
#pragma once

/// \file float_format.hpp
/// Internal floating-point formatter behind LogLine: fixed scratch, no libc
/// formatter and no table (FR-5, AR-1).

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "pico_logging/logging/limits.hpp"

namespace pico_logging::detail {

/// A double's exponent bits. NaN and infinity are classified by bit pattern
/// because a fast-math unit folds isnan and isinf away and clang warns on them
/// even where no float is logged.
inline constexpr std::uint64_t DOUBLE_EXPONENT = 0x7FF0'0000'0000'0000ULL;
/// A double's mantissa bits.
inline constexpr std::uint64_t DOUBLE_MANTISSA = 0x000F'FFFF'FFFF'FFFFULL;

/// Whether `value` is a NaN, by its bit pattern.
[[nodiscard]] inline bool is_nan(double value) {
    const auto bits = std::bit_cast<std::uint64_t>(value);
    return (bits & DOUBLE_EXPONENT) == DOUBLE_EXPONENT &&
           (bits & DOUBLE_MANTISSA) != 0U;
}

/// Whether `value` is an infinity of either sign, by its bit pattern.
[[nodiscard]] inline bool is_inf(double value) {
    const auto bits = std::bit_cast<std::uint64_t>(value);
    return (bits & DOUBLE_EXPONENT) == DOUBLE_EXPONENT &&
           (bits & DOUBLE_MANTISSA) == 0U;
}

/// Whether IEEE floating-point semantics hold in this unit (FR-5). Dependent on
/// the logged type, so its static_assert fires only where a float is logged.
template <typename T>
inline constexpr bool IEEE_FLOAT_SEMANTICS =
#if defined(__FAST_MATH__) ||                                  \
    (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__) || \
    defined(__ASSOCIATIVE_MATH__) || defined(__NO_SIGNED_ZEROS__)
    sizeof(T) == 0;
#else
    sizeof(T) != 0;
#endif

/// Appends `value` in decimal at `length`, zero-padded to at least
/// `min_digits`, and advances `length`. Writes nothing past the buffer.
inline void append_uint(std::span<char> buffer, std::size_t& length,
                        std::uint64_t value, int min_digits) {
    // 2^64 - 1 has 20 digits.
    static constexpr int MAX_DIGITS = 20;
    std::array<char, MAX_DIGITS> digits{};

    int count = 0;
    if (value == 0) {
        digits[0] = '0';
        count = 1;
    }
    while (value != 0 && count < MAX_DIGITS) {
        digits[static_cast<std::size_t>(count)] = static_cast<char>(
            '0' + static_cast<int>(value % LOGGING_DECIMAL_RADIX));
        ++count;
        value /= LOGGING_DECIMAL_RADIX;
    }

    while (count < min_digits && count < MAX_DIGITS) {
        digits[static_cast<std::size_t>(count)] = '0';
        ++count;
    }

    while (count > 0 && length < buffer.size()) {
        --count;
        buffer[length] = digits[static_cast<std::size_t>(count)];
        ++length;
    }
}

/// What rounding dropped from `product = left * right`, by Dekker's
/// two-product, which needs no fma or libm call. Valid while no intermediate
/// overflows, as the fixed range and the [1, 10) normalisation guarantee
/// (FR-5).
[[nodiscard]] inline double product_residual(double left, double right,
                                             double product) {
    // 2^27 + 1 splits a 53-bit significand into halves of at most 26 bits, so
    // each partial product is exact.
    constexpr double SPLITTER = 134'217'729.0;

    const double left_split = left * SPLITTER;
    const double left_high = left_split - (left_split - left);
    const double left_low = left - left_high;
    const double right_split = right * SPLITTER;
    const double right_high = right_split - (right_split - right);
    const double right_low = right - right_high;

    // Left to right: each partial sum is representable only in this order.
    return (((left_high * right_high - product) + (left_high * right_low)) +
            (left_low * right_high)) +
           (left_low * right_low);
}

/// The integer nearest `product + residual`, halves away from zero.
/// \param product the scaled value, rounded to a double.
/// \param residual what that rounding dropped, from product_residual().
[[nodiscard]] inline auto correctly_rounded(double product, double residual) {
    constexpr double ROUNDING_BOUNDARY = 0.5;
    auto rounded = std::llround(product);
    // The offset and the residual are compared separately and never summed:
    // the sum rounds and can land on the boundary. The offset is a whole
    // multiple of the product's ulp and the residual at most half of one, so
    // the excess reaches the boundary only when the offset is on it, and then
    // the residual's sign decides.
    const double offset = product - static_cast<double>(rounded);
    if (offset == ROUNDING_BOUNDARY && residual >= 0.0) {
        ++rounded;
    } else if (offset == -ROUNDING_BOUNDARY && residual < 0.0) {
        --rounded;
    }
    return rounded;
}

/// Formats `value` into `buffer` and returns what it wrote (FR-5). The digits
/// are correctly rounded inside [FLOAT_FIXED_MIN, FLOAT_FIXED_MAX) and
/// approximate outside it. `buffer` must hold at least FLOAT_FORMAT_MAX
/// characters; a shorter one yields an empty view and not a prefix.
[[nodiscard]] inline std::string_view format_float(double value,
                                                   std::span<char> buffer) {
    if (buffer.size() < FLOAT_FORMAT_MAX) {
        return {};
    }

    std::size_t length = 0;
    const auto put = [&](char character) {
        if (length < buffer.size()) {
            buffer[length] = character;
            ++length;
        }
    };
    const auto put_all = [&](std::string_view text) {
        for (const char character : text) {
            put(character);
        }
    };

    // NaN carries no sign worth reporting.
    if (is_nan(value)) {
        put_all("nan");
        return {buffer.data(), length};
    }
    // Sign from signbit and not a comparison, so negative zero keeps it.
    if (std::signbit(value)) {
        put('-');
    }
    double magnitude = std::fabs(value);
    if (is_inf(magnitude)) {
        put_all("inf");
        return {buffer.data(), length};
    }

    const bool use_exponent =
        magnitude != 0.0 &&
        (magnitude >= FLOAT_FIXED_MAX || magnitude < FLOAT_FIXED_MIN);
    int exponent = 0;
    if (use_exponent) {
        // Normalise into [1, 10). A double's decimal exponent spans about -324
        // to 308, so neither loop runs more than ~324 times.
        while (magnitude >= static_cast<double>(LOGGING_DECIMAL_RADIX)) {
            magnitude /= static_cast<double>(LOGGING_DECIMAL_RADIX);
            ++exponent;
        }
        while (magnitude < 1.0) {
            magnitude *= static_cast<double>(LOGGING_DECIMAL_RADIX);
            --exponent;
        }
    }

    // std::llround and not a cast of (x + 0.5): the addition is inexact for
    // some x.
    // `magnitude` is non-negative, so the cast of `rounded` to std::uint64_t
    // below is exact.
    const auto scale = static_cast<std::uint64_t>(FLOAT_DECIMAL_SCALE);
    const double product = magnitude * FLOAT_DECIMAL_SCALE;
    const auto rounded = correctly_rounded(
        product, product_residual(magnitude, FLOAT_DECIMAL_SCALE, product));

    auto scaled = static_cast<std::uint64_t>(rounded);

    // A carry from 9.9999995 to 10.000000 leaves [1, 10) and would print two
    // integer digits.
    if (use_exponent &&
        scaled >= static_cast<std::uint64_t>(LOGGING_DECIMAL_RADIX) * scale) {
        scaled /= LOGGING_DECIMAL_RADIX;
        ++exponent;
    }

    append_uint(buffer, length, scaled / scale, 1);
    put('.');
    append_uint(buffer, length, scaled % scale, FLOAT_DECIMAL_DIGITS);

    if (use_exponent) {
        put('e');
        put(exponent < 0 ? '-' : '+');
        const auto magnitude_of_exponent =
            static_cast<std::uint64_t>(exponent < 0 ? -exponent : exponent);
        // At least two digits, as printf does; a three-digit exponent widens.
        append_uint(buffer, length, magnitude_of_exponent, 2);
    }

    return {buffer.data(), length};
}

}  // namespace pico_logging::detail
