# SPDX-License-Identifier: MIT
# One module, not two. sinks.hpp is the base and logging.hpp includes it, but
# sinks.cpp implements StderrSink in terms of logging.hpp, so splitting the
# interface from the statement stream would make each target need the other.
add_library(pico_logging_logging STATIC
    sinks.cpp
)
add_library(pico_logging::logging ALIAS pico_logging_logging)

# sinks.cpp static_asserts the umbrella header's advertised version against
# these, so the two records of the version cannot drift;
# tests/core/pico_logging_test.cpp pins the same constants from the host side.
# The umbrella header belongs to pico_logging::core, so its directory is PRIVATE
# here: only this check reads it, and a consumer of the module alone does not
# reach it in a source build.
house_cxx_version_definitions(pico_logging_logging pico_logging PRIVATE)

target_sources(pico_logging_logging PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/pico_logging/logging/detail/float_format.hpp
        include/pico_logging/logging/detail/text.hpp
        include/pico_logging/logging/detail/timestamp.hpp
        include/pico_logging/logging/limits.hpp
        include/pico_logging/logging/logging.hpp
        include/pico_logging/logging/ring_sink.hpp
        include/pico_logging/logging/sinks.hpp
)

target_include_directories(pico_logging_logging
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${PICO_LOGGING_PUBLIC_INCLUDE_DIR}
)

# Warnings fail the firmware build of this source too. There the strict target
# carries no -Werror, because the SDK compiles its own sources into the images.
house_cxx_werror_sources(sinks.cpp)

target_compile_features(pico_logging_logging PUBLIC cxx_std_20)

target_link_libraries(pico_logging_logging
    # PUBLIC: RingSink stores its slots in an emb_util::RingBuffer, so that
    # header reaches a consumer through ring_sink.hpp.
    PUBLIC emb_util::core
    PRIVATE pico_logging_strict)
