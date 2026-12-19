# MakersLLN — PicoPulse

### Instant attack, gentle decay.

![Arduino AVR](https://img.shields.io/badge/Arduino-AVR-00979D?logo=arduino&logoColor=white)
![C++11](https://img.shields.io/badge/C++-11-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake&logoColor=white)
[![License MIT](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

## 📘 Introduction

PicoPulse generates non-blocking 8-bit pulse envelopes for Arduino using
integer arithmetic. A rise strictly above the configured tolerance starts
an attack if the input exceeds the current output. The level then halves
at Fibonacci intervals, starting at 5 and 10 ms by default.

Call `sync(amplitude)` for a fresh measurement or `sync()` to advance time
without a measurement. A measured zero clears the input reference while
decay continues. Each instance has its own state. The application controls
the output device. See [PicoPulse.h](src/PicoPulse.h) for the full contract.

## 🛠️ Development

Use CMake 3.21 or newer, Ninja, Git and a C++11 compiler. The first native
configuration fetches Google Test 1.12.1. In CLion, open the repository root
and enable the three CMake presets under **Settings → Build, Execution,
Deployment → CMake**.

| Preset | Target | Purpose |
| --- | --- | --- |
| `native-tests` | `picopulse_tests` | Run Google Test through CTest with a simulated clock |
| `native-coverage` | `coverage` | Require 100% line coverage under `src/` |
| `arduino-avr` | `all` | Build the static library and link a validation sketch for the classic Nano |

Run these commands from the repository root with the tools on your PATH.

### Native tests

```sh
cmake --preset native-tests
cmake --build --preset native-tests
ctest --preset native-tests
```

### Line coverage

Use GCC with its matching gcov. The coverage target finds gcovr on PATH
or in a local Python virtual environment. For example, on Windows with Python
3.12 or newer, run the following in PowerShell.

```powershell
python -m venv build-tools/venv
.\build-tools\venv\Scripts\python.exe -m pip install gcovr==8.6
cmake --preset native-coverage
cmake --build --preset native-coverage --target coverage
```

The target resets counters, runs CTest and writes `coverage.txt` and
`coverage.json` under `build/native-coverage/`.

### Arduino Nano ATmega328P

Install Arduino CLI and run the following commands.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
cmake --preset arduino-avr
cmake --build --preset arduino-avr
```

The build assembles the validation sketch and sources under
`build/arduino-avr/BuildSmokeTest/` and compiles them for
`arduino:avr:nano:cpu=atmega328`. No board connection or upload is required.

## 📄 License

[MIT License](LICENSE) © 2026 pvWay.
