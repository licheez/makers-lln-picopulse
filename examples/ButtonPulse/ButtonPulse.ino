/**
 * @file ButtonPulse.ino
 * @brief Flashes an LED once per button press, even when held down.
 *
 * Connect D5 through a 220 ohm resistor to the LED anode and the cathode to GND.
 * Connect a pushbutton between D3 and GND. Hold it until the LED fades out,
 * then release and press again. Try a second press during the fade.
 */

#include <PicoPulse.h>

constexpr uint8_t LED_PIN = 5; ///< PWM output on the classic Nano.
constexpr uint8_t BUTTON_PIN = 3; ///< Active-low button with the internal pull-up.
constexpr uint16_t DEBOUNCE_MS = 20; ///< Stable time required for both press and release.

PicoPulse pulse; ///< Default 7 ms decay unit and tolerance of 10.
bool lastReading = false; ///< Most recent raw button state (true when pressed).
bool pressed = false; ///< Debounced button state.
uint32_t lastChangeMs = 0; ///< Time of the last raw transition in milliseconds.

/** @brief Enables the pull-up and configures the LED output. */
void setup()
{
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(LED_PIN, OUTPUT);
}

/** @brief Filters contact bounce while the envelope continues to decay. */
void loop()
{
    const bool reading = digitalRead(BUTTON_PIN) == LOW;
    const uint32_t nowMs = millis();
    if (reading != lastReading)
    {
        lastReading = reading;
        lastChangeMs = nowMs;
    }

    if (nowMs - lastChangeMs >= DEBOUNCE_MS)
        pressed = reading;

    // A held button supplies a steady 255. Releasing it rearms the next press.
    const uint8_t level = pulse.sync(pressed ? 255 : 0);
    analogWrite(LED_PIN, level);
}
