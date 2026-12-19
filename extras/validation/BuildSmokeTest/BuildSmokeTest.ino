/**
 * @file BuildSmokeTest.ino
 * @brief Checks the PicoPulse API and instance size on the classic Nano.
 */

#include "src/PicoPulse.h"

static_assert(sizeof(PicoPulse) == 12, "Expected a 12-byte PicoPulse on AVR");

PicoPulse red;            ///< Default configuration.
PicoPulse green(5);       ///< Explicit decay unit with default tolerance.
PicoPulse blue(10, 15);   ///< Custom decay unit and tolerance.
volatile uint8_t level;   ///< Keeps the returned levels observable under optimization.

/** @brief Exercises reset and starts three independent envelopes. */
void setup()
{
    red.reset();
    level = red.sync(255);
    level = green.sync(128);
    level = blue.sync(64);
}

/** @brief Exercises time-only updates without accessing any pins. */
void loop()
{
    level = red.sync();
    level = green.sync();
    level = blue.sync();
}
