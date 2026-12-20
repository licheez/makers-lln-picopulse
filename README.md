# MakersLLN — PicoPulse

### Instant attack, gentle decay.

![Arduino AVR](https://img.shields.io/badge/Arduino-AVR-00979D?logo=arduino&logoColor=white)
![C++11](https://img.shields.io/badge/C++-11-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake&logoColor=white)
[![License MIT](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

[![Arduino Library Manager](https://www.ardu-badge.com/badge/MakersLLN%20PicoPulse.svg)](#-arduino-library-manager)
[![Latest GitHub release](https://img.shields.io/github/v/release/licheez/makers-lln-picopulse?logo=github&label=Release)](https://github.com/licheez/makers-lln-picopulse/releases/latest)
[![CI on main](https://github.com/licheez/makers-lln-picopulse/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/licheez/makers-lln-picopulse/actions/workflows/ci.yml)
[![Native coverage](https://img.shields.io/badge/Native_coverage-100%25_required-brightgreen)](#-native-tests-and-coverage)

**Contents**

[Introduction](#-introduction) · [Key features](#-key-features) ·
[How it works](#-how-it-works) · [Installation](#-installation) ·
[Quick start](#-quick-start) · [Examples](#-examples) ·
[Public API](#-public-api) · [Choosing the right settings](#-choosing-the-right-settings) ·
[Performance and limitations](#-performance-and-limitations) ·
[Development](#-development) · [Continuous integration](#-continuous-integration) ·
[MakersLLN Pico family](#-makerslln-pico-family) · [License and author](#-license-and-author)

## 📘 Introduction

A button press can last several seconds. What if you want the LED to flash
just once and fade while the button is still down?

PicoPulse turns a significant rise in an 8-bit signal into a pulse envelope. The output
jumps to the new level, then fades in steps while your sketch keeps running.
Use it for LED feedback, rhythm displays or visualizing sensor activity.

PicoPulse is part of the [MakersLLN Pico family](#-makerslln-pico-family).
Try [PulseLed](#-quick-start) with one LED or explore the waveform over USB
with [PulsePlotter](examples/PulsePlotter/PulsePlotter.ino).

## ✨ Key features

- Feed in a level from 0 to 255 and send the result straight to `analogWrite()`.
- Set the decay speed and the largest input rise to ignore.
- Run several independent envelopes at different rhythms.
- Update cooperatively with `millis()`, without blocking waits or extra timers.
- Use **12 bytes per instance** on the classic Nano (ATmega328P).
- Build with C++11 and the Arduino core. All arithmetic is integer-only,
  with no dynamic allocation or external dependencies.

## 📈 How it works

### ⚡ Instant attack

Start at rest and supply a level of 255 for just 10 ms. PicoPulse returns
255 on the first call. By the time the input falls to zero, the output has
already dropped to 127. It keeps fading until **609 ms** after the attack.

![A 10 ms input pulse and the default envelope. The output falls from 255 to 15 in 77 ms, then reaches zero at 609 ms.](extras/documentation/pulse-envelope.svg)

Both panels show the same pulse. The left panel shows the attack in detail.
The right panel starts at 77 ms and magnifies the remaining levels from 15
down to zero. The dashed line shows the input.

### 📉 Fibonacci-based decay

Each step halves the output, rounding down. The first two intervals last
one and two decay units. Each later interval is the sum of the previous two.
With the default **7 ms** unit, a full-scale attack follows this schedule.

| Step | Interval (ms) | Elapsed time (ms) | Output |
| --- | ---: | ---: | ---: |
| Attack | — | 0 | 255 |
| 1 | 7 | 7 | 127 |
| 2 | 14 | 21 | 63 |
| 3 | 21 | 42 | 31 |
| 4 | 35 | 77 | 15 |
| 5 | 56 | 133 | 7 |
| 6 | 91 | 224 | 3 |
| 7 | 147 | 371 | 1 |
| 8 | 238 | 609 | 0 |

The eight intervals add up to 87 units. For an uninterrupted attack at 255,
**time to zero = 87 × decay unit**. Smaller starting levels can reach zero sooner.

### 🎯 Input tolerance

PicoPulse compares a new sample with an input reference that starts at zero.
A lower sample immediately lowers the reference. Small rises leave it unchanged,
so several small increases can add up to a significant rise.

Try these inputs one second apart, as in [PulseTolerance](examples/PulseTolerance/PulseTolerance.ino).
Each envelope has time to finish. With a tolerance of 10, the rise must be
**strictly greater than 10**.

| Input | Reference before sample | Immediate output | What happened |
| ---: | ---: | ---: | --- |
| 0 | 0 | 0 | Silence |
| 5 | 0 | 0 | Rise below tolerance |
| 10 | 0 | 0 | Rise exactly at tolerance |
| 11 | 0 | 11 | First attack |
| 15 | 11 | 0 | Rise of 4 |
| 20 | 11 | 0 | Rise of 9 |
| 22 | 11 | 22 | Rise of 11 triggers another attack |

### 🔁 Retriggering

PicoPulse applies overdue decay before comparing a fresh sample with the
output. A rise above tolerance always updates the reference. It starts a
new envelope only if the sample also exceeds the current output.

For example, after a full-scale attack and a return to silence, the output
is 127 at 10 ms. A sample of 100 then sets the reference to 100 and keeps
the next halving at 21 ms. A sample of 180 at 12 ms would restart the
envelope at 180, with the next halving at 19 ms.

## 📦 Installation

### 📚 Arduino Library Manager

1. Open **Library Manager** in the Arduino IDE.
2. Search for **MakersLLN PicoPulse** and click **Install**.
3. Open **File → Examples → MakersLLN PicoPulse** to find all seven sketches.

Try **BasicPulse** with just a USB cable, or follow the [Quick start](#-quick-start)
to flash an LED with **PulseLed**.

### 💻 Arduino CLI

```sh
arduino-cli lib update-index
arduino-cli lib install "MakersLLN PicoPulse"
```

### 📂 Install from a ZIP file

1. Open the [latest stable release](https://github.com/licheez/makers-lln-picopulse/releases/latest).
2. Under **Assets**, download **Source code (zip)** and leave it compressed.
3. In the Arduino IDE, choose **Sketch → Include Library → Add .ZIP Library…**
   and select the downloaded file.

### 🛠 Use a local checkout

Clone the repository into the `libraries` folder of your Arduino sketchbook
and restart the IDE. Keep the entire repository together, with
[`library.properties`](library.properties) at its root. If you already have
a checkout elsewhere, [compile with Arduino CLI](#-compile-without-hardware)
directly from that directory to avoid installing a second copy.

## 🚀 Quick start

### 💡 Pulse an LED on the Nano

Use a classic Nano, one LED, a 220 Ω resistor and a USB data cable.
Disconnect power before wiring. Connect **D5** through the resistor to the
LED anode and connect the cathode to **GND**.

```text
D5 ────[220 Ω]────|>|──── GND
                  LED
```

In the Arduino IDE, open **File → Examples → MakersLLN PicoPulse → PulseLed**.
Select **Arduino Nano** and its port, then upload. The LED should flash
immediately and fade once per second. Try changing the decay unit to 20 ms
and watch the next attack arrive before the envelope reaches zero.

```cpp
/**
 * @file PulseLed.ino
 * @brief Flashes an LED once per second with instant attack and gradual decay.
 *
 * Connect D5 through a 220 ohm resistor to the LED anode and the cathode to GND.
 * Watch the LED fade to black. Try PicoPulse pulse(20) to start the next
 * flash before the previous envelope reaches zero.
 */

#include <PicoPulse.h>

constexpr uint8_t LED_PIN = 5; ///< PWM output on the classic Nano.
constexpr uint16_t PERIOD_MS = 1000; ///< Time between attacks in milliseconds.

PicoPulse pulse; ///< Default 7 ms decay unit and tolerance of 10.
uint32_t lastPulseMs = 0; ///< Start of the current pulse in milliseconds.
bool rearm = false; ///< Send a single zero on the pass after an attack.

/** @brief Configures the LED and schedules the first flash immediately. */
void setup()
{
    pinMode(LED_PIN, OUTPUT);
    lastPulseMs = millis() - PERIOD_MS;
}

/** @brief Starts one flash per second and updates the LED on every pass. */
void loop()
{
    const uint32_t nowMs = millis();
    uint8_t level;
    if (nowMs - lastPulseMs >= PERIOD_MS)
    {
        lastPulseMs += PERIOD_MS;
        level = pulse.sync(255);
        rearm = true;
    }
    else if (rearm)
    {
        // Zero rearms the next attack without cutting the current fade short.
        level = pulse.sync(0);
        rearm = false;
    }
    else
        level = pulse.sync();

    analogWrite(LED_PIN, level);
}
```

### 💻 Try it without external components

Connect the Nano over USB and open either sketch from the same Examples
menu. Set the serial tool to **115200 baud**.

- [BasicPulse](examples/BasicPulse/BasicPulse.ino) prints the time and level
  of each change. Open the Serial Monitor and press RESET to replay the pulse.
- [PulsePlotter](examples/PulsePlotter/PulsePlotter.ino) plots the input and
  envelope every 2 ms. Open the Serial Plotter to compare the two curves.

## 🧩 Examples

Each sketch runs independently. Use a separate **220 Ω resistor per LED**.
The single LED examples use D5. Serial examples use 115200 baud.

| Sketch | Hardware beyond the Nano | What to try |
| --- | --- | --- |
| [BasicPulse](examples/BasicPulse/BasicPulse.ino) | None | Change 255 to 64 and count the halvings. |
| [PulsePlotter](examples/PulsePlotter/PulsePlotter.ino) | None | Widen the 10 ms input and compare the two traces. |
| [PulseLed](examples/PulseLed/PulseLed.ino) | LED on D5 | Change the decay speed while keeping the one-second beat. |
| [ButtonPulse](examples/ButtonPulse/ButtonPulse.ino) | LED and button from D3 to GND | Hold the button through the fade. Release and press again. |
| [PulseTolerance](examples/PulseTolerance/PulseTolerance.ino) | None | Compare the responses to 10 and 11. |
| [AnalogPulse](examples/AnalogPulse/AnalogPulse.ino) | LED and 10 kΩ potentiometer with wiper on A0 | Turn the knob up, hold it still, then turn it down and up again. |
| [MultiplePulses](examples/MultiplePulses/MultiplePulses.ino) | LEDs on D5, D6 and D9 | Count four red flashes for every blue flash. |

### 🔧 Compile without hardware

Install Arduino CLI and the AVR core. These commands use the core version
tested on the classic Nano.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
```

From the repository root, use `--library .` to compile against this checkout
without installing it or uploading firmware. Replace `PulseLed` with any
sketch name in the table.

```sh
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 --library . examples/PulseLed
```

## 📖 Public API

Include `<PicoPulse.h>` in your sketch. The [public header](src/PicoPulse.h)
defines `makerslln::picopulse::PicoPulse` and exposes the short name `PicoPulse`.

### 🏗️ Constructor

`explicit PicoPulse(uint8_t decayUnitMs = 7, uint8_t tolerance = 10)`

| Parameter | Default | Accepted values |
| --- | ---: | --- |
| `decayUnitMs` | 7 | 1–255 ms. Passing 0 selects 1 ms. |
| `tolerance` | 10 | 0–255 amplitude units. |

Each instance starts at rest and keeps its configuration for its lifetime.
Construction reads no hardware. You can declare a global instance and use
it directly in `loop()` without a `begin()` call.

### 🔄 Synchronization

| Call | When to use it | Result |
| --- | --- | --- |
| `sync(uint8_t amplitude)` | You have a fresh sample from 0 to 255. | Current `uint8_t` output after decay and input processing |
| `sync()` | No sample is available on this pass. | Current `uint8_t` output after decay |
| `reset()` | You want to cancel the pulse immediately. | Clears the state and returns `void` |

### 🔇 Silence and reset

| Call | Input reference | Envelope |
| --- | --- | --- |
| `sync()` | Preserved | Continues fading |
| `sync(0)` | Cleared | Continues fading |
| `reset()` | Cleared | Goes straight to zero |

After `sync(255)`, calling only `sync()` lets the level reach zero but leaves
the reference at 255. Another `sync(255)` then produces no attack. Send
`sync(0)` when the signal returns to silence to rearm the next pulse.

Use `reset()` to cancel an effect. It preserves both settings and leaves
the physical output under your control. Write zero to the LED pin yourself
if it must go dark immediately.

### ⏱️ Timing and polling

Call one overload of `sync` on every pass through `loop()`. Each call reads
`millis()` once. Late calls catch up from the scheduled deadlines, which
prevents drift. A call at 44 ms after a full-scale attack returns 31 with
the default settings. The next change remains due at 77 ms.

The sketch can display only the levels it receives. Keep the loop fast
enough to show the short first steps. Unsigned subtraction handles clock
rollover while the elapsed time since the attack or most recent scheduled
halving stays below one complete 32-bit millisecond cycle.

## 🎛 Choosing the right settings

### ⏳ Decay unit

We chose **7 ms** after comparing LED fades on a classic Nano. The table
gives the time to digital zero from 255. Try different values on your LEDs
under the lighting conditions you expect to use.

| Unit | Time to zero | What to try |
| ---: | ---: | --- |
| 1 ms | 87 ms | Very short impulses |
| 3 ms | 261 ms | Fast visual feedback |
| 5 ms | 435 ms | Short rhythmic flashes |
| **7 ms** | **609 ms** | **Default** |
| 10 ms | 870 ms | Longer visual persistence |
| 20 ms | 1,740 ms | Distinct decay steps |
| 50 ms | 4,350 ms | Extended effects |
| 255 ms | 22,185 ms | Longest supported fade |

### 🎯 Tolerance

Choose a tolerance large enough to ignore small fluctuations in your input.
To keep the default timing and ignore rises of up to 30, declare
`PicoPulse pulse(7, 30);`.

| Tolerance | Minimum qualifying rise |
| ---: | --- |
| 0 | Any positive rise |
| 1–9 | 2–10 units, respectively |
| **10** | **At least 11 units** |
| 11–254 | Tolerance plus one unit |
| 255 | No rise can qualify |

The sample must also exceed the decayed output to restart the envelope.

### 🎶 Multiple independent envelopes

[MultiplePulses](examples/MultiplePulses/MultiplePulses.ino) uses three
independent instances. The period sets the beat. The decay unit sets how
long the flash lasts.

| LED | Pin | Instance | Period | Rhythm |
| --- | --- | --- | ---: | ---: |
| Red | D5 | `PicoPulse red(20);` | 500 ms | 120 BPM |
| Green | D6 | `PicoPulse green(5);` | 1,000 ms | 60 BPM |
| Blue | D9 | `PicoPulse blue(10);` | 2,000 ms | 30 BPM |

Red starts a new attack while the previous pulse is still fading.
Green and blue reach zero before their next beats.

## 📊 Performance and limitations

### 💾 Memory footprint

On the Nano ATmega328P, one instance occupies **12 bytes** of SRAM and
three occupy **36 bytes**. [BuildSmokeTest](extras/validation/BuildSmokeTest/BuildSmokeTest.ino)
checks the instance size at compile time. Total sketch memory also includes
the Arduino core, application state and any other libraries.

### ⏱️ Timing and arithmetic

The [engine](src/PicoPulse.cpp) halves the level with a right shift and
adds two intervals to generate the next one. It needs no lookup table,
floating-point operations or multiplication. A call processes at most
eight halvings, even after a long pause.

### 🔎 Practical limitations

- The classic Arduino Nano ATmega328P is the reference board tested here.
- Your sketch reads the sensor and drives the output. PicoPulse adds no
  interrupts and does no work between calls.
- A steady input can trigger at most one attack. Use a new rise to trigger another.
- A long decay unit makes individual steps easier to see. An LED can appear
  dark before the output reaches zero, depending on the LED and ambient light.

## 🛠 Development

Use CMake 3.21 or newer, Ninja, Git and a C++11 compiler. Run the commands
from the repository root. CMake fetches Google Test 1.12.1 on the first
native configuration.

| [CMake preset](CMakePresets.json) | Purpose | Output directory |
| --- | --- | --- |
| `native-tests` | Build and run Google Test on the host | `build/native-tests/` |
| `native-coverage` | Check line, function and branch coverage with GCC | `build/native-coverage/` |
| `arduino-avr` | Build the AVR library and Nano validation sketch | `build/arduino-avr/` |

In CLion, open the repository root and enable the three presets under
**Settings → Build, Execution, Deployment → CMake**. Use `native-tests`
with `picopulse_tests` for debugging. Keep local settings in the toolchain
or in the ignored `CMakeUserPresets.json`.

### 🧪 Native tests and coverage

[FakeArduino](tests/support/FakeArduino.h) supplies a deterministic clock
for the [adapter](tests/ArduinoAdapterTests.cpp) and [envelope tests](tests/PicoPulseTests.cpp).
The [smoke test](tests/SmokeTests.cpp) checks the public header and constructor forms.

```sh
cmake --preset native-tests
cmake --build --preset native-tests
ctest --preset native-tests
```

For coverage, use GCC with its matching gcov. Install gcovr in an active
Python environment on your PATH or use the local environment below on Windows.

```powershell
python -m venv build-tools/venv
.\build-tools\venv\Scripts\python.exe -m pip install gcovr==8.6
cmake --preset native-coverage
cmake --build --preset native-coverage --target coverage
```

The [coverage target](cmake/coverage.cmake) clears old counters, runs CTest
and writes `coverage.txt` and `coverage.json` under `build/native-coverage/`.
The build requires **100% coverage of executable lines, functions and
branches** in instrumented code under `src/`. Each project-wide total
must be positive and match its covered count exactly.

The Nano build disables C++ exceptions. The native report uses
`--exclude-throw-branches` to omit exception paths marked by gcov.
To inspect all branches, including those paths, run the following command
from the repository root after the coverage build. Use the same `gcov`
on `PATH` as the build. With the local Windows environment above, replace
`gcovr` with `.\build-tools\venv\Scripts\gcovr.exe`. This command leaves
the two reports intact.

```sh
gcovr --root . --filter "src/" --txt-metric branch build/native-coverage
```

### 🔌 Arduino Nano

Install Arduino CLI and the AVR core as described under
[Compile without hardware](#-compile-without-hardware). Keep `arduino-cli`
on PATH so the [AVR toolchain](cmake/arduino-avr.cmake) can find the board
headers and compiler.

```sh
cmake --preset arduino-avr
cmake --build --preset arduino-avr
```

This builds the static library and runs `arduino-smoke`, which compiles
[BuildSmokeTest](extras/validation/BuildSmokeTest/BuildSmokeTest.ino) against
the repository library for `arduino:avr:nano:cpu=atmega328`. No board
connection or upload is required.

### 💡 Hardware validation

Compile [PicoPulseValidation](extras/validation/PicoPulseValidation/PicoPulseValidation.ino)
from the repository root with the same local library.

```sh
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 --library . extras/validation/PicoPulseValidation
```

For a physical test, connect red, green and blue LEDs to D5, D6 and D9
respectively, each with a 220 Ω series resistor to GND. With PicoPulse
[installed](#-installation), open the validation sketch in the Arduino IDE
and upload it to the Nano.

The wiring check runs once, then the LEDs pulse together. Send single
characters at **115200 baud** to change the test.

| Command | Action |
| --- | --- |
| `0` / `1` | Stop and clear all outputs / repeat the wiring check |
| `2` / `3` | Simultaneous / staggered attacks |
| `4` / `5` | Blue retriggers / sustained input followed by silence and a new attack |
| `6` / `7` | Independent rhythms / identical pulses on all LEDs every three seconds |
| `r` | Rotate the 5, 10 and 20 ms units across LEDs, or cycle the common unit in test 7 |
| `v` / `?` | Toggle PWM traces / show help, assignments and dropped trace count |

Trace rows report elapsed milliseconds and the three PWM commands in RGB
order. Use them to check software timing. Measuring actual brightness or
electrical waveforms requires separate instruments.

## 🔄 Continuous integration

The [GitHub Actions workflow](https://github.com/licheez/makers-lln-picopulse/blob/main/.github/workflows/ci.yml)
runs on pushes to `main` and on pull requests.
The native job runs tests,
checks [line, function and branch coverage](#-native-tests-and-coverage)
and uploads available reports as `pico-pulse-coverage` even if the coverage
check fails. The AVR job compiles the library, `BuildSmokeTest` and all
seven [examples](#-examples) for the classic Nano.

A separate job runs Arduino Lint in `specification` mode. To reproduce the
CI check, run this command from the library root of a fresh checkout or an
extracted ZIP. Local build folders can contain executables and extra
sketches that Arduino Lint also scans.

```sh
arduino-lint --compliance specification --library-manager false
```

Two naming warnings are expected. The space in `MakersLLN PicoPulse`
follows the family naming convention (LP015). Sketches use the shorter
header `PicoPulse.h` declared in [`library.properties`](library.properties)
instead of `MakersLLN_PicoPulse.h` (LS008).

## 🔗 MakersLLN Pico family

Each library works independently. Search for **MakersLLN** in the Arduino
Library Manager to find all three.

| Library | What you can do |
| --- | --- |
| **MakersLLN PicoPulse** | Turn a rise in an 8-bit signal into a pulse with instant attack and gradual decay. |
| [MakersLLN PicoSonic](https://github.com/licheez/makers-lln-picosonic) | Measure distance with an HC-SR04 ultrasonic sensor while your sketch keeps running. |
| [MakersLLN PicoSound](https://github.com/licheez/makers-lln-picosound) | Measure how sound levels change in low, mid and high frequency bands. |

## 📄 License and author

PicoPulse is distributed under the [MIT License](LICENSE). © 2026 pvWay.

**MakersLLN** · [makerslln.be](https://makerslln.be) · [contact@makerslln.be](mailto:contact@makerslln.be)
