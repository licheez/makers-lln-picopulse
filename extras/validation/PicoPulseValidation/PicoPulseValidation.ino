/**
 * @file PicoPulseValidation.ino
 * @brief Compares three PicoPulse decay units on the classic Nano snowman.
 *
 * Wire each active-high LED through its own 220 ohm resistor to GND.
 * Red uses D5, green D6 and blue D9. Stage the repository's src directory
 * beside this sketch as for BuildSmokeTest, then compile for the ATmega328P.
 *
 * The wiring check runs once before simultaneous pulses. No terminal is needed.
 * At 115200 baud send 0 stop, 1 wiring, 2 simultaneous, 3 staggered,
 * 4 blue retriggers, 5 sustained signal, 6 rhythm, 7 uniform, r rotate, v trace or ? help.
 * Test 7 pulses all LEDs together every 3 s. Press 7 for D (5 ms), then r
 * for E (10 ms), F (20 ms) and D again. Tests 1-6 keep their own rotation.
 * Compare the same LED across rotations A, B and C. Trace rows report
 * observed elapsed milliseconds and PWM commands (R,G,B), not light output.
 */

#include <Arduino.h>
#include <stdio.h>
#include "src/PicoPulse.h"

constexpr uint8_t RED = 0;
constexpr uint8_t GREEN = 1;
constexpr uint8_t BLUE = 2;
constexpr uint8_t CHANNELS = 3;
constexpr uint8_t LED_PINS[CHANNELS] = {5, 6, 9};
constexpr uint8_t UNITS_MS[CHANNELS] = {5, 10, 20};
constexpr uint16_t RHYTHM_MS[CHANNELS] = {500, 1000, 2000};
constexpr uint16_t STAGGER_MS[CHANNELS] = {400, 200, 0};
constexpr uint16_t CYCLE_MS = 10000;
constexpr uint16_t UNIFORM_CYCLE_MS = 3000;
constexpr uint8_t UNIFORM_TEST = 7;
constexpr uint8_t REARM_MS = 10;

PicoPulse pulse5ms(5);
PicoPulse pulse10ms(10);
PicoPulse pulse20ms(20);
PicoPulse* const pulses[CHANNELS] = {&pulse5ms, &pulse10ms, &pulse20ms};

uint8_t rotation = 0;
uint8_t uniformIndex = 0; ///< Shared output envelope for D, E or F.
uint8_t scenario = 0;
uint32_t startedMs = 0;
uint8_t outputs[CHANNELS] = {};

// Scheduling state follows the physical LED, regardless of rotation.
uint32_t cycleStartMs[CHANNELS] = {};
uint8_t attacksSent[CHANNELS] = {};
bool rearmPending[CHANNELS] = {};
uint32_t attackMs[CHANNELS] = {};
bool finalAttackSent = false;

bool tracing = false;
uint32_t droppedLines = 0;
bool statusPending = false;
uint8_t helpLine = 0;

/** @brief Returns the index of the envelope assigned to a physical channel. */
uint8_t envelopeIndex(uint8_t channel)
{
    if (scenario == UNIFORM_TEST)
        return uniformIndex;
    return (channel + rotation) % CHANNELS;
}

/**
 * @brief Writes one complete CSV row if it fits, otherwise counts the loss.
 * @param elapsedMs Observed time since the scenario started, in milliseconds.
 */
void traceOutputs(uint32_t elapsedMs)
{
    char line[25]; // 10 timestamp digits, three comma-prefixed bytes, CRLF and NUL.
    const int length = snprintf_P(line, sizeof(line), PSTR("%lu,%u,%u,%u\r\n"),
                                  static_cast<unsigned long>(elapsedMs),
                                  static_cast<unsigned>(outputs[RED]),
                                  static_cast<unsigned>(outputs[GREEN]),
                                  static_cast<unsigned>(outputs[BLUE]));
    if (Serial.availableForWrite() >= length)
        Serial.print(line);
    else
        ++droppedLines;
}

/**
 * @brief Applies the three physical PWM commands and traces only changes.
 * @param levels Output values in red, green, blue order.
 * @param elapsedMs Observed scenario time in milliseconds.
 */
void writeOutputs(const uint8_t* levels, uint32_t elapsedMs)
{
    bool changed = false;
    for (uint8_t channel = 0; channel < CHANNELS; ++channel)
    {
        if (outputs[channel] != levels[channel])
            changed = true;
        outputs[channel] = levels[channel];
        analogWrite(LED_PINS[channel], levels[channel]);
    }
    if (tracing && changed)
        traceOutputs(elapsedMs);
}

/**
 * @brief Starts a scenario from rest, preserving rotation and trace settings.
 * @param selection Scenario number from 0 (stop) to 7.
 * @param now Current millisecond timestamp.
 */
void selectScenario(uint8_t selection, uint32_t now)
{
    for (uint8_t i = 0; i < CHANNELS; ++i)
    {
        pulses[i]->reset();
        cycleStartMs[i] = 0;
        attacksSent[i] = 0;
        rearmPending[i] = false;
        attackMs[i] = 0;
    }
    finalAttackSent = false;
    scenario = selection;
    startedMs = now;
    const uint8_t off[CHANNELS] = {};
    writeOutputs(off, 0);
    statusPending = true;
}

/** @brief Handles at most one received character without waiting for input. */
void readCommand(uint32_t now)
{
    const int command = Serial.read();
    if (command == '7')
    {
        uniformIndex = 0;
        selectScenario(UNIFORM_TEST, now);
    }
    else if (command >= '0' && command <= '6')
        selectScenario(command - '0', now);
    else if (command == 'r')
    {
        if (scenario == UNIFORM_TEST)
            uniformIndex = (uniformIndex + 1) % CHANNELS;
        else
            rotation = (rotation + 1) % CHANNELS;
        selectScenario(scenario, now);
    }
    else if (command == 'v')
    {
        tracing = !tracing;
        statusPending = true;
    }
    else if (command == '?')
    {
        statusPending = true;
        helpLine = 1;
    }
}

/** @brief Sends at most one short status or help line when the Nano TX buffer has room. */
void sendMessage()
{
    if ((!statusPending && !helpLine) || Serial.availableForWrite() < 56)
        return;

    if (statusPending)
    {
        char line[57];
        snprintf_P(line, sizeof(line), PSTR("test=%u %c R=%u G=%u B=%u ms v=%u lost=%lu\r\n"),
                   static_cast<unsigned>(scenario), scenario == UNIFORM_TEST ? 'D' + uniformIndex : 'A' + rotation,
                   static_cast<unsigned>(UNITS_MS[envelopeIndex(RED)]),
                   static_cast<unsigned>(UNITS_MS[envelopeIndex(GREEN)]),
                   static_cast<unsigned>(UNITS_MS[envelopeIndex(BLUE)]),
                   static_cast<unsigned>(tracing), static_cast<unsigned long>(droppedLines));
        Serial.print(line);
        statusPending = false;
    }
    else if (helpLine == 1)
    {
        Serial.println(F("0 stop  1 wiring  2 simultaneous  3 staggered"));
        ++helpLine;
    }
    else if (helpLine == 2)
    {
        Serial.println(F("4 blue retriggers  5 sustained  6 rhythm  7 uniform"));
        ++helpLine;
    }
    else
    {
        Serial.println(F("r rotate  v trace t_ms,R,G,B  ? help/status"));
        helpLine = 0;
    }
}

/** @brief Drives red, green, blue and all LEDs for 500 ms each, then dark for 1 s. */
void checkWiring(uint32_t elapsedMs)
{
    const uint8_t phase = elapsedMs / 500;
    uint8_t levels[CHANNELS] = {};
    for (uint8_t channel = 0; channel < CHANNELS; ++channel)
        if (phase == channel || phase == CHANNELS)
            levels[channel] = 255;
    writeOutputs(levels, elapsedMs);
}

/**
 * @brief Schedules isolated attacks by physical color and one zero per attack.
 * @param channel Physical red, green or blue index.
 * @param elapsedMs Unsigned milliseconds since selection.
 * @return Fresh amplitude (0–255), or -1 to advance time only.
 */
int16_t isolatedSample(uint8_t channel, uint32_t elapsedMs)
{
    if (rearmPending[channel])
    {
        if (elapsedMs - attackMs[channel] < REARM_MS)
            return -1;

        rearmPending[channel] = false;
        return 0;
    }

    uint16_t period = CYCLE_MS;
    if (scenario == 6)
        period = RHYTHM_MS[channel];
    else if (scenario == UNIFORM_TEST)
        period = UNIFORM_CYCLE_MS;
    uint32_t phase = elapsedMs - cycleStartMs[channel];
    if (phase >= period)
    {
        // Skip expired cycles while keeping the original cadence.
        phase %= period;
        cycleStartMs[channel] = elapsedMs - phase;
        attacksSent[channel] = 0;
    }

    uint8_t amplitude = 255;
    if (scenario == 4)
    {
        if (channel != BLUE || attacksSent[channel] >= 3)
            return -1;

        const uint16_t spacing = 6 * UNITS_MS[envelopeIndex(BLUE)];
        if (phase < attacksSent[channel] * spacing)
            return -1;

        // If several deadlines passed, use only the most recent attack.
        if (phase >= 2 * spacing)
            attacksSent[channel] = 2;
        else if (phase >= spacing)
            attacksSent[channel] = 1;

        if (attacksSent[channel] == 1)
            amplitude = 180;
    }
    else if (attacksSent[channel] || (scenario == 3 && phase < STAGGER_MS[channel]))
        return -1;

    ++attacksSent[channel];
    attackMs[channel] = elapsedMs;
    rearmPending[channel] = true;
    return amplitude;
}

/**
 * @brief Supplies the shared input for the non-repeating sustained test.
 * @return A measured level or -1 after the single final attack.
 */
int16_t sustainedSample(uint32_t elapsedMs)
{
    if (finalAttackSent)
        return -1;
    if (elapsedMs < 10000)
        return 255;
    if (elapsedMs < 11000)
        return 0;

    finalAttackSent = true;
    return 255;
}

/** @brief Advances each assigned envelope exactly once and applies the raw levels. */
void updateEnvelopes(uint32_t elapsedMs)
{
    const int16_t sharedSample = scenario == 5 ? sustainedSample(elapsedMs) : -1;
    uint8_t levels[CHANNELS];
    for (uint8_t channel = 0; channel < CHANNELS; ++channel)
    {
        PicoPulse& pulse = *pulses[scenario == UNIFORM_TEST ? channel : envelopeIndex(channel)];
        const int16_t sample = scenario == 5 ? sharedSample : isolatedSample(channel, elapsedMs);
        levels[channel] = sample < 0 ? pulse.sync() : pulse.sync(static_cast<uint8_t>(sample));
    }

    if (scenario == UNIFORM_TEST)
    {
        // Broadcast one result so even a clock tick between sync calls cannot split the LEDs.
        const uint8_t selected = levels[uniformIndex];
        for (uint8_t& level : levels)
            level = selected;
    }
    writeOutputs(levels, elapsedMs);
}

/** @brief Starts the serial port and wiring check without waiting for a terminal. */
void setup()
{
    Serial.begin(115200);
    for (uint8_t pin : LED_PINS)
        pinMode(pin, OUTPUT);
    selectScenario(1, millis());
}

/** @brief Services commands, the active test and pending replies without waiting. */
void loop()
{
    const uint32_t now = millis();
    readCommand(now);
    uint32_t elapsedMs = now - startedMs;
    if (scenario == 1 && elapsedMs >= 3000)
    {
        // The wiring check never touched the envelopes. Keep them at rest until here.
        scenario = 2;
        startedMs += 3000;
        elapsedMs = now - startedMs;
        statusPending = true;
    }

    if (scenario == 1)
        checkWiring(elapsedMs);
    else if (scenario != 0)
        updateEnvelopes(elapsedMs);

    sendMessage();
}
