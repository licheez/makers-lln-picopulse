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
