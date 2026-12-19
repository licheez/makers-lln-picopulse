/**
 * @file BasicPulse.ino
 * @brief Prints the elapsed time and level of a single pulse as it fades.
 *
 * Connect the Nano over USB. No external components are needed.
 * Open the Serial Monitor at 115200 baud and press RESET to replay the pulse.
 * Watch the level halve at longer intervals until it reaches zero around 609 ms.
 * Try changing the amplitude to 128 or 64.
 */

#include <PicoPulse.h>

constexpr uint8_t AMPLITUDE = 255; ///< Initial input level (0-255).

PicoPulse pulse; ///< Default 7 ms decay unit and tolerance of 10.
uint32_t startMs = 0; ///< Time of the attack in milliseconds.
uint8_t lastLevel = 0; ///< Most recently printed output level.

/** @brief Starts the pulse once and prints its initial level. */
void setup()
{
    Serial.begin(115200);
    startMs = millis();
    lastLevel = pulse.sync(AMPLITUDE);
    Serial.print(F("0 ms\t"));
    Serial.println(lastLevel);
}

/** @brief Advances time without new input and prints only changes in level. */
void loop()
{
    const uint8_t level = pulse.sync();
    if (level == lastLevel)
        return;

    lastLevel = level;
    Serial.print(millis() - startMs);
    Serial.print(F(" ms\t"));
    Serial.println(level);
}
