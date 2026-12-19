/**
 * @file PulseTolerance.ino
 * @brief Shows which input rises trigger an attack.
 *
 * Connect the Nano over USB and open the Serial Monitor at 115200 baud.
 * With a tolerance of 10, input 10 is ignored but 11 triggers a pulse.
 * The rises to 15 and 20 leave the reference at 11, so 22 triggers again.
 * Try setting TOLERANCE to 0, 30 or 255 and compare the two columns.
 */

#include <PicoPulse.h>

constexpr uint8_t TOLERANCE = 10; ///< Largest rise to ignore, in amplitude units.
constexpr uint16_t SAMPLE_MS = 1000; ///< Allow each envelope to fade before the next sample.
constexpr uint8_t INPUTS[] = {0, 5, 10, 11, 15, 20, 22, 100, 100, 0, 100}; ///< Repeating samples.
constexpr uint8_t INPUT_COUNT = sizeof(INPUTS) / sizeof(INPUTS[0]); ///< Samples per cycle.

PicoPulse pulse(7, TOLERANCE); ///< Keep the 7 ms decay unit while testing tolerance.
uint8_t indexInCycle = 0; ///< Index of the next input sample.
uint32_t lastSampleMs = 0; ///< Time of the previous sample in milliseconds.

/** @brief Starts the Serial Monitor output and schedules the first sample immediately. */
void setup()
{
    Serial.begin(115200);
    lastSampleMs = millis() - SAMPLE_MS;
}

/** @brief Prints the input and immediate output once per second. */
void loop()
{
    const uint32_t nowMs = millis();
    if (nowMs - lastSampleMs < SAMPLE_MS)
    {
        // Advance time without clearing the reference between measurements.
        pulse.sync();
        return;
    }
    lastSampleMs += SAMPLE_MS;

    if (indexInCycle == 0)
        Serial.println(F("Input\tOutput"));

    const uint8_t input = INPUTS[indexInCycle];
    const uint8_t level = pulse.sync(input);
    Serial.print(input);
    Serial.print('\t');
    Serial.println(level);

    if (++indexInCycle == INPUT_COUNT)
        indexInCycle = 0;
}
