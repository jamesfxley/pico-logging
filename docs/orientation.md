# pico-logging

pico-logging is a C++20 logging library for RP2350 firmware and host tests. Its
one dependency is emb-util. This guide covers local commands, layout and
constraints. [architecture.md](architecture.md) explains the statement path and
the design; [technical-specification.md](technical-specification.md) owns every
guarantee.

## Commands

```sh
python3 dev.py check
python3 dev.py build
python3 dev.py lint
python3 dev.py gate consumer
```

`check` runs every offline gate that applies; `--list` names them and `--all`
adds the online ones. Build enabled trees before linting. The firmware tree
needs `PICO_SDK_PATH`; `HOUSE_MATRIX_SANITIZE=address` or `thread` enables the
sanitiser tree. Budgets and symbols checks are declared in `pico.toml`.

## Layout

- `src/logging/` holds the one compiled module: the statement macros, the
  formatters, the sinks and the level state. Headers under its `detail/` are not
  public API.
- `src/include/` holds the umbrella header, which `pico_logging::core` alone
  installs.
- `src/testing/` supplies the host capture sink.
- `tests/` has one directory per module, and `tests/core/` for the umbrella and
  the version. `tests/docs/` compiles the documents' examples.
- `tests/consumer/` and `tests/consumer-level/` are the projects that the
  consumer gate builds against the installed package. They prove the exported
  targets, which an in-tree alias build cannot. `tests/consumer-board/` adds
  this source tree on a board without an RP2350, and its configure must fail.
- `tests/firmware/` holds the cross-compiled probes, which are inspected and
  never run.
- `tests/device/` holds the firmware correctness image for CR-4; it uses the
  [pinned device-test convention](../infra/guides/device.md#device-tests).
- `examples/bench/` holds the device measurements. It is a separate build, so its
  sources are absent from this tree's compile database.

## Conventions

### House policy

The [pinned family guide](../infra/agents/AGENTS.md) routes shared policy.

### Repo specifics

- Keep the ceiling in macros; moving it into a linked entity breaks OR-2.
  See the filtering explanation in [architecture.md](architecture.md).
- Interrupt callers use `RingSink`; see the sink and lock explanation in
  [architecture.md](architecture.md) and the examples in
  [usage-guide.md](usage-guide.md).
- The formatting domain and truncation rules are in the specification;
  [architecture.md](architecture.md) explains the implementation.
- The ThreadSanitizer test uses `setarch -R` and needs permission for
  `personality(ADDR_NO_RANDOMIZE)`. Its container must allow that operation.
