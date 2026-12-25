// SPDX-License-Identifier: MIT
#pragma once

/// \file text.hpp
/// Internal view of a char array operand (FR-4).

#include <cstddef>
#include <cstring>
#include <string_view>

namespace pico_logging::detail {

/// View of `data` up to its first NUL or `capacity` bytes. It reads no further,
/// so an array with no terminator is safe (FR-4).
[[nodiscard]] inline std::string_view bounded_view(
    const char* data, std::size_t capacity) noexcept {
    if (data == nullptr || capacity == 0) {
        return {};
    }
    const void* terminator = std::memchr(data, '\0', capacity);
    const std::size_t length =
        terminator != nullptr ? static_cast<std::size_t>(
                                    static_cast<const char*>(terminator) - data)
                              : capacity;
    return {data, length};
}

}  // namespace pico_logging::detail
