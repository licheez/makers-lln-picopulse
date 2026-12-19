/**
 * @file AnalogPulse.ino
 * @brief Flashes an LED when the potentiometer reading rises enough.
 *
 * Connect the outer pins of a 10 kOhm potentiometer to 5V and GND on the Nano.
 * Connect the center pin to A0. Wire D5 through a 220 ohm resistor to the
 * LED anode and connect the cathode to GND.
 *
 * Start near zero, turn the knob up quickly, then hold it still as the LED
 * fades. Turn it down to lower the reference, then up again for another flash.
 */

#include <PicoPulse.h>

constexpr uint8_t POT_PIN = A0; ///< Potentiometer wiper on the classic Nano.
constexpr uint8_t LED_PIN = 5; ///< PWM output for the LED.

PicoPulse pulse; ///< Default 7 ms decay unit and tolerance of 10.

/** @brief Configures the LED output. */
void setup()
{
    pinMode(LED_PIN, OUTPUT);
}

/** @brief Converts each fresh reading to an 8-bit amplitude and displays the envelope. */
void loop()
{
    // Drop the two lowest bits to map the Nano's 0-1023 range to 0-255.
    const uint8_t amplitude = analogRead(POT_PIN) >> 2;
    const uint8_t level = pulse.sync(amplitude);
    analogWrite(LED_PIN, level);
}
