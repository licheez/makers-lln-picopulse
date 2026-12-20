# AGENTS.md — MakersLLN PicoPulse

MakersLLN PicoPulse is a lightweight Arduino pulse envelope generator for
the classic Nano (ATmega328P). Instant attack, gentle decay.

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
- Keep the single envelope class `makerslln::picopulse::PicoPulse` in
  `src/PicoPulse.h` and `src/PicoPulse.cpp`. Use nested C++11 namespace blocks.
  Preserve the header's targeted `using` declaration so sketches can write
  `PicoPulse red;` after `#include <PicoPulse.h>`.
- Use fixed-width integers and integer arithmetic. Avoid dynamic allocation,
  floating point and dependencies on other MakersLLN libraries.
- Keep instances independent. The application supplies samples, calls either
  `sync` overload regularly and drives physical outputs. Keep the library
  cooperative and non-blocking, with no background tasks, pin access,
  interrupt handlers or timer configuration.

## Public contract

Keep the constructor explicit and declare defaults only in the header.
Configuration is immutable. The API has no separate initialization step,
getters, setters or activity flag.

| Declaration | Behavior |
| --- | --- |
| `explicit PicoPulse(uint8_t decayUnitMs = 7, uint8_t tolerance = 10)` | Start at rest. Treat a zero unit as 1 ms. Accept units up to 255 ms and tolerances from 0 to 255. |
| `uint8_t sync(uint8_t amplitude)` | Apply all due decay, process one fresh sample (0–255) and return the resulting level (0–255). |
| `uint8_t sync()` | Apply all due decay and return the level without changing the input reference, even at extinction. |
| `void reset()` | Clear the reference, level and timing history. Retain the configuration. |

Construction and reset never read the clock. Each sync call reads it exactly
once, even at rest. Use only `makerslln::picopulse::infrastructure::arduino::millis()`
through the existing adapter in `src/infrastructure/`.

## Input and attack

- Start the reference at zero. Apply tolerance from the first measurement
  and again after reset. A lower sample immediately becomes the reference
  without changing the decayed level or its deadlines. In particular,
  `sync(0)` reports measured silence and lets the envelope decay naturally.
- After handling decreases, compare the difference between the sample and
  the reference with the tolerance. A difference at or below tolerance leaves
  the reference unchanged, so small rises can accumulate. Zero tolerance
  accepts any rise. A tolerance of 255 prevents all attacks.
- A rise strictly above tolerance always updates the reference. Only a sample
  that also exceeds the level after decay starts a new attack. Set the level
  immediately to that sample and restart timing at the current timestamp.
  A qualifying sample equal to or below the level preserves every deadline.

## Decay and state

- Initialize both intervals to the decay unit on reset and on each attack.
  At each deadline, advance the timestamp by the scheduled interval, halve
  the level with a right shift and advance the Fibonacci pair by addition.
  Preserve the original schedule when catching up after a late call.
- Use unsigned 32-bit subtraction for elapsed milliseconds across rollover.
  While active, elapsed time since the attack or last scheduled halving must
  remain below one complete clock cycle. Stop at zero and retain the reference.
  An 8-bit level requires at most eight halvings per call.
- Keep the seven per-instance fields and the verified 12-byte AVR footprint
  (36 bytes for three instances). Use four 8-bit values for configuration,
  reference and level, two 16-bit intervals and one 32-bit timestamp.
  At a 255 ms unit the last useful interval is 8,670 ms and the final sum
  is 14,025 ms. No step counter, lookup table or multiplication is needed.

For a single full-scale attack with default settings, use these cumulative
deadlines as the regression reference.

| Elapsed ms | 0 | 7 | 21 | 42 | 77 | 133 | 224 | 371 | 609 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Level | 255 | 127 | 63 | 31 | 15 | 7 | 3 | 1 | 0 |

## Verification

- Use the shared `native-tests`, `native-coverage` and `arduino-avr` presets.
  Keep Google Test and the simulated core exclusive to native builds.
  Use `PICOPULSE_NATIVE_TESTS` and `PICOPULSE_COVERAGE` for the CMake options.
- Test through the public API with deterministic timestamps. Reset the fake
  clock in `tests/support/` for each scenario and count clock reads there.
  Keep expected results independent of the implementation. Preserve existing
  expectations and discuss specification changes before adjusting tests.
- Check each deadline one millisecond before, at and after it. Cover threshold
  boundaries, masked rises, silence, missing samples, catch-up, rollover,
  reset, reactivation and interleaved instances.
- Run the native suite and the `coverage` target after code changes.
- Use native Google Test and CTest with GCC, matching gcov and gcovr.
  Require 100% coverage of executable lines, functions and branches in
  instrumented code under `src/`. For each metric, check that the project
  total is positive and the covered count equals the total exactly.
- Keep the `src/` filter and use `--exclude-throw-branches` to omit only
  exception paths marked by gcov. The Nano build disables C++ exceptions.
  Use the raw diagnostic in the README to investigate changes in the
  excluded branches. Keep `coverage.txt` and `coverage.json` for CI.
- Build the validation sketch for `arduino:avr:nano:cpu=atmega328`. Keep its
  three constructor forms and AVR size assertion. Report instance size
  separately from total sketch Flash and SRAM usage. Distinguish host tests,
  coverage, AVR compilation and physical checks. Identify untested targets.

## Arduino packaging and releases

- Keep the library name `MakersLLN PicoPulse`, public include `PicoPulse.h`
  and AVR architecture in the root `library.properties`. Keep its semantic
  version in sync with `project(PicoPulse VERSION ...)` in CMake. Prefix the
  version with `v` for the Git tag (for example, `1.0.0` and `v1.0.0`).
- Use `#include <PicoPulse.h>` in examples and validation sketches. From the
  repository root, pass `--library .` to Arduino CLI to test the checkout.
  Keep each example in its own matching folder under `examples/` and list
  it in the README. Keep diagnostic sketches under `extras/validation/`.
- CI builds every example for the classic Nano and runs Arduino Lint with
  `--compliance specification --library-manager false`. Use `strict` only
  for optional diagnostics. It treats the space in the library name as an error.
- Run release checks from the library root of a freshly extracted candidate
  ZIP. Omit the trailing `.` and keep build products outside that directory.
  For the first submission, run
  `arduino-lint --compliance specification --library-manager submit`.
  Replace `submit` with `update` after the library is indexed.
- Two naming warnings are expected in specification mode. LP015 flags the
  space in `MakersLLN PicoPulse`, which follows the MakersLLN family naming
  convention. LS008 expects `MakersLLN_PicoPulse.h`. Keep the short public
  header `PicoPulse.h` declared in `includes`. Review any other findings.
- Before tagging, install the candidate ZIP in an isolated sketchbook.
  Compile the examples and README quick start without `--library` and verify
  the resolved library path. Announce Library Manager installation only
  after confirming that the released version is indexed.
- Obtain explicit approval before tagging, publishing a GitHub release or
  submitting the repository to the Arduino Library Registry.
