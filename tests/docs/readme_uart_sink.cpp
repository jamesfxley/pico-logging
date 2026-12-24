// SPDX-License-Identifier: MIT
// The README's custom sink, over a UART write the application provides.
#include <string_view>

#include "pico_logging/logging/logging.hpp"

namespace doc_examples {
void uart_write(std::string_view text);

#include "readme_uart_sink.inc"
}  // namespace doc_examples
