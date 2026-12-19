# AGENTS.md — MakersLLN PicoPulse

MakersLLN PicoPulse is a lightweight Arduino pulse envelope generator for
the classic Nano (ATmega328P). The current stage covers infrastructure only.

## Development workflow

- Discuss design and naming with Pierre in French. Write identifiers, comments,
  API documentation and project documentation in English.
- Inspect existing code and tests first. Work in small, coherent steps.
  Discuss API changes, new abstractions and significant design changes before
  implementing them. Leave architectural decisions to the maintainer.
- Document declarations with English Doxygen comments. Keep contracts explicit.
  Pass mandatory construction-time dependencies through the constructor.
- Create branches, commit or push only on explicit request.

## Project conventions

- Use `makers-lln-picopulse` for the repository, `PicoPulse` for the CMake
  project, `picopulse` for the static library and `picopulse_tests` for host tests.
- Reserve `src/PicoPulse.h` and `makerslln::picopulse::PicoPulse` for the
  future public class. Use nested C++11 namespace blocks. Discuss the API
  before adding declarations to the placeholder header.
- Keep the library independent of other MakersLLN libraries and output devices.
  Use C++11, integer arithmetic and no dynamic allocation in library code.
- Keep signal processing cooperative and non-blocking. The intended behavior
  is instant attack and progressive halving with Fibonacci intervals starting
  at 5 and 10 ms. Inputs and outputs are 8-bit values. Keep instances independent.
- Isolate Arduino clock access in `src/infrastructure/ArduinoAdapter` under
  `makerslln::picopulse::infrastructure::arduino`. Treat milliseconds as a
  wrapping 32-bit counter. Keep the simulated core under `tests/support/`.

## Verification

- Use the shared `native-tests`, `native-coverage` and `arduino-avr` presets.
  Keep Google Test and the simulated core exclusive to native builds.
  Use `PICOPULSE_NATIVE_TESTS` and `PICOPULSE_COVERAGE` for the CMake options.
- Prefer black-box tests for public behavior, boundaries and state transitions.
  Preserve existing expectations and discuss specification changes.
- Run relevant tests and the coverage target after changes. Require 100% of
  executable lines under `src/` with GCC, gcov and gcovr.
- Compile the validation sketch for `arduino:avr:nano:cpu=atmega328`.
  Report host tests, coverage, AVR compilation and hardware validation
  separately. Identify untested configurations.
