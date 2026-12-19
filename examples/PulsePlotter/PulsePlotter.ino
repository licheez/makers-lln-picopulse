/**
 * @file PulsePlotter.ino
 * @brief Plots a short input pulse and its longer envelope once per second.
 *
 * Connect the Nano over USB. No external components are needed.
 * Open the Arduino Serial Plotter at 115200 baud. Watch Input drop to zero
 * after 10 ms while Envelope continues to decay. Try a wider input pulse.
 */

#include <PicoPulse.h>

constexpr uint16_t PERIOD_MS = 1000; ///< Time between attacks in milliseconds.
constexpr uint16_t WIDTH_MS = 10; ///< Input pulse width in milliseconds.
constexpr uint16_t SAMPLE_MS = 2; ///< Time between plotted points in milliseconds.

PicoPulse pulse; ///< Default 7 ms decay unit and tolerance of 10.
uint32_t cycleStartMs = 0; ///< Start of the current input cycle in milliseconds.
uint16_t nextSampleMs = 0; ///< Next sample time relative to the start of the cycle.

/** @brief Starts serial output and the first input cycle. */
void setup()
{
    Serial.begin(115200);
    cycleStartMs = millis();
}

/** @brief Feeds the current input to PicoPulse and plots both signals at regular intervals. */
void loop()
{
    const uint32_t nowMs = millis();
    if (nowMs - cycleStartMs >= PERIOD_MS)
    {
        cycleStartMs += PERIOD_MS;
        nextSampleMs = 0;
    }

    const uint32_t elapsedMs = nowMs - cycleStartMs;
    const uint8_t input = elapsedMs < WIDTH_MS ? 255 : 0;
    // A measured zero rearms the next attack while the envelope keeps fading.
    const uint8_t envelope = pulse.sync(input);

    if (elapsedMs < nextSampleMs)
        return;
    nextSampleMs += SAMPLE_MS;

    // Include unchanged values so the plot shows the duration of each step.
    if (Serial.availableForWrite() < 24) // Leave room for both labels, values and line ending.
        return;

    Serial.print(F("Input:"));
    Serial.print(input);
    Serial.print(F("\tEnvelope:"));
    Serial.println(envelope);
}
