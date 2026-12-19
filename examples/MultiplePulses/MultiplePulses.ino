/**
 * @file MultiplePulses.ino
 * @brief Drives three LEDs with independent rhythms and decay times.
 *
 * Connect D5 (red), D6 (green) and D9 (blue) through separate 220 ohm
 * resistors to the LED anodes. Connect all three cathodes to GND.
 * All LEDs flash together every two seconds. Red flashes four times
 * per blue flash and starts each new attack before it fades to zero.
 */

#include <PicoPulse.h>

constexpr uint8_t RED_PIN = 5; ///< Red LED PWM output.
constexpr uint8_t GREEN_PIN = 6; ///< Green LED PWM output.
constexpr uint8_t BLUE_PIN = 9; ///< Blue LED PWM output.
constexpr uint16_t RED_PERIOD_MS = 500; ///< 120 beats per minute.
constexpr uint16_t GREEN_PERIOD_MS = 1000; ///< 60 beats per minute.
constexpr uint16_t BLUE_PERIOD_MS = 2000; ///< 30 beats per minute.
constexpr uint8_t REARM_MS = 10; ///< Send a zero 10 ms after each attack.

PicoPulse red(20); ///< Long fade with a 20 ms decay unit.
PicoPulse green(5); ///< Short fade with a 5 ms decay unit.
PicoPulse blue(10); ///< Intermediate fade with a 10 ms decay unit.

uint32_t lastRedMs = 0; ///< Scheduled start of the red pulse.
uint32_t lastGreenMs = 0; ///< Scheduled start of the green pulse.
uint32_t lastBlueMs = 0; ///< Scheduled start of the blue pulse.
bool rearmRed = false; ///< Red is waiting for its zero sample.
bool rearmGreen = false; ///< Green is waiting for its zero sample.
bool rearmBlue = false; ///< Blue is waiting for its zero sample.

/**
 * @brief Advances one envelope without waiting for the next beat.
 * @param pulse Envelope assigned to this LED.
 * @param nowMs Clock reading shared by all three rhythms.
 * @param periodMs Milliseconds between attacks.
 * @param lastPulseMs Scheduled attack time, advanced by one period per beat.
 * @param rearm True until the zero sample clears the input reference.
 * @return PWM level from 0 to 255.
 */
uint8_t updatePulse(PicoPulse& pulse, uint32_t nowMs, uint16_t periodMs,
                    uint32_t& lastPulseMs, bool& rearm)
{
    const uint32_t elapsedMs = nowMs - lastPulseMs;
    if (elapsedMs >= periodMs)
    {
        lastPulseMs += periodMs;
        rearm = true;
        return pulse.sync(255);
    }

    if (rearm && elapsedMs >= REARM_MS)
    {
        rearm = false;
        return pulse.sync(0);
    }

    return pulse.sync();
}

/** @brief Configures the PWM pins and schedules all three first beats together. */
void setup()
{
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(BLUE_PIN, OUTPUT);

    const uint32_t nowMs = millis();
    lastRedMs = nowMs - RED_PERIOD_MS;
    lastGreenMs = nowMs - GREEN_PERIOD_MS;
    lastBlueMs = nowMs - BLUE_PERIOD_MS;
}

/** @brief Updates each LED on every pass, including between beats. */
void loop()
{
    const uint32_t nowMs = millis();
    analogWrite(RED_PIN, updatePulse(red, nowMs, RED_PERIOD_MS, lastRedMs, rearmRed));
    analogWrite(GREEN_PIN, updatePulse(green, nowMs, GREEN_PERIOD_MS, lastGreenMs, rearmGreen));
    analogWrite(BLUE_PIN, updatePulse(blue, nowMs, BLUE_PERIOD_MS, lastBlueMs, rearmBlue));
}
